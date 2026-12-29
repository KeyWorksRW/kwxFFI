#!/usr/bin/env python3
"""Reproducer for kwxFFI issue #107.

Issue #107 — "lib: wxEvtHandler_Bind records and parked wxClosure handles are
never released when the owning dialog/window is destroyed".

Two retention points were reported:

  1. `s_bound_records` (src/kwx_wrapper.cpp) grows by one entry per
     `wxEvtHandler_Bind()` and was only pruned by kwxFFI's own Unbind /
     UnbindClosure exports.  wxWidgets deletes the `wxCallback` (the event user
     data) in `~wxEvtHandler`, `DoUnbind` and `OnSinkDestroyed` with no callback
     into kwxFFI, so a record for a destroyed handler stayed forever.
  2. `wxClosure::DecRef()` parked every closure on its last unbind instead of
     deleting it; the registry freed parked handles only at process exit.
     Per-connection helpers (Fortran `wx_connect` / `wx_bind`) create a fresh
     closure and discard the pointer, so those closures were retained for the
     life of the process.

The fix adds an owned path (`wxClosure_CreateOwned`,
`wxEvtHandler_BindOwned`, `wxEvtHandler_ConnectOwned`) that delivers the
null-event notification first and then deletes the closure inside `DecRef()`,
makes `~wxCallback` purge every `kwxBoundRecord` naming it, derives `wxClosure`
from `wxObject` (so `wxObject_Delete` is legal, matching the header), and
exports two diagnostic counters so any binding can write the same acceptance
test.

Checks:
  A. Headers: `wxClosure` derives from `wxObject`; the three owned exports and
     the two diagnostic getters are declared.
  B. Sources: `~wxCallback` purges its bound records before `DecRef`, an owned
     closure deletes itself after `NotifyDestroyed()`, and the exports exist.
  C. Generator: the export manifest contains the five new symbols; the Fortran
     emitter wires `wx_connect`/`wx_bind` to the owned entry points.
  D. Runtime (when the built shared library is present): create an event
     handler, bind N owned closures, delete the handler and assert the bound
     record count and parked closure count return to zero; the same through
     the Connect path; an owned closure delivers its null-event notification
     before it is freed; and `wxEvtHandler_UnbindClosure` no longer leaves a
     record behind.

Usage:
    python tests/issue_tests/verify_107/repro.py [--root <repo>]
                                                  [--kwxgen <exe>]
                                                  [--library <path>]

Exit codes: 0 fixed, 1 still broken, 77 skipped (no kwxgen and no library).
"""

from __future__ import annotations

import argparse
import ctypes
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

NEW_SYMBOLS = (
    "wxClosure_CreateOwned",
    "wxEvtHandler_BindOwned",
    "wxEvtHandler_ConnectOwned",
    "kwxDebug_GetParkedClosureCount",
    "kwxDebug_GetBoundRecordCount",
)

KWXGEN_GLOBS = (
    "bin/*/kwxgen",
    "bin/*/kwxgen.exe",
    "kwxgen/bin/*/kwxgen*",
    "build/tests/bin/*/kwxgen*",
    "build/**/bin/*/kwxgen*",
)

LIBRARY_GLOBS = (
    "lib/shared/Debug/kwxFFI.dll",
    "lib/shared/Release/kwxFFI.dll",
    "lib/Debug/kwxFFI.dll",
    "lib/Release/kwxFFI.dll",
    "lib/kwxFFI.dll",
    "lib/shared/Release/libkwxFFI.so",
    "lib/shared/Debug/libkwxFFI.so",
    "lib/libkwxFFI.so",
)

failures: list[str] = []
skips: list[str] = []


def expect(label: str, condition: bool, detail: str = "ok") -> bool:
    if condition:
        print(f"PASS: {label}")
        return True
    print(f"FAIL: {label} ({detail})")
    failures.append(label)
    return False


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace")


def find_first(root: Path, globs: tuple[str, ...]) -> Path | None:
    matches: list[Path] = []
    for pattern in globs:
        for candidate in root.glob(pattern):
            if candidate.is_file() and candidate.name.startswith(("kwxgen", "kwxFFI", "libkwxFFI")):
                matches.append(candidate.resolve())
    if not matches:
        return None
    # Pick the newest build: a Debug DLL rebuilt after the fix must win over a
    # stale Release one, and kwxgen is rebuilt in the same pass.
    return max(matches, key=lambda item: item.stat().st_mtime)


def check_headers(root: Path) -> None:
    print("\n== A. headers ==")
    wrapper = read(root / "include" / "kwx_wrapper.h")
    classes = read(root / "include" / "kwx_classes.h")
    constants = read(root / "include" / "kwx_constants.h")

    expect(
        "include/kwx_wrapper.h derives wxClosure from wxObject",
        re.search(r"class\s+wxClosure\s*:\s*public\s+wxObject\b", wrapper) is not None,
        "wxClosure still derives from wxClientData",
    )
    expect(
        "include/kwx_wrapper.h documents the owned path and its notify-before-free ordering",
        "wxClosure_CreateOwned" in wrapper
        and "null-event notification FIRST" in wrapper
        and "use-after-free" in wrapper,
    )
    expect(
        "include/kwx_classes.h declares wxClosure_CreateOwned",
        re.search(r"wxClosure_CreateOwned\s*\(", classes) is not None,
    )
    expect(
        "include/kwx_classes.h declares wxEvtHandler_BindOwned",
        re.search(
            r"int\s+wxEvtHandler_BindOwned\(\s*TSelf\(wxEvtHandler\)\s+pObject\s*,\s*int\s+first\s*,"
            r"\s*int\s+last\s*,\s*int\s+type\s*,\s*TClass\(wxClosure\)\s+closure\s*\)",
            classes,
            re.S,
        )
        is not None,
    )
    expect(
        "include/kwx_classes.h declares wxEvtHandler_ConnectOwned",
        re.search(r"wxEvtHandler_ConnectOwned\s*\(", classes) is not None,
    )
    for symbol in ("kwxDebug_GetParkedClosureCount", "kwxDebug_GetBoundRecordCount"):
        expect(
            f"include/kwx_constants.h declares {symbol} as a free function",
            re.search(r"int\s+" + symbol + r"\s*\(\s*\)\s*;", constants) is not None,
        )
    expect(
        "include/kwx_classes.h still declares wxClosure as extending wxObject",
        re.search(r"TClassDefExtend\(\s*wxClosure\s*,\s*wxObject\s*\)", classes) is not None,
    )


def check_sources(root: Path) -> None:
    print("\n== B. sources ==")
    wrapper = read(root / "src" / "kwx_wrapper.cpp")

    expect(
        "wxCallback::~wxCallback purges bound records for this callback",
        re.search(r"wxCallback::~wxCallback\(\)\s*\{[^}]*kwxForgetBoundRecordsForCallback\s*\(\s*this\s*\)",
                  wrapper, re.S)
        is not None,
    )
    destructor = re.search(
        r"wxCallback::~wxCallback\(\)\s*\{(.*?)\n\s*\}", wrapper, re.S
    )
    if destructor is not None:
        body = destructor.group(1)
        purge_at = body.find("kwxForgetBoundRecordsForCallback")
        decref_at = body.find("DecRef")
        expect(
            "the bound-record purge runs before DecRef (no record outlives the callback)",
            purge_at != -1 and decref_at != -1 and purge_at < decref_at,
            f"purge={purge_at}, decref={decref_at}",
        )
    else:
        expect("wxCallback::~wxCallback body found", False, "destructor not found")

    decref = re.search(r"void\s+wxClosure::DecRef\(\)\s*\{(.*?)\n\}", wrapper, re.S)
    body = decref.group(1) if decref else ""
    notify_at = body.find("NotifyDestroyed")
    delete_at = body.find("delete this")
    expect(
        "an owned closure deletes itself inside DecRef after NotifyDestroyed()",
        notify_at != -1 and delete_at != -1 and notify_at < delete_at,
        f"notify={notify_at}, delete={delete_at}",
    )
    expect(
        "the unowned path still parks the handle",
        "KwxClosureRegistry::Instance().Park(this)" in body,
    )

    for symbol in NEW_SYMBOLS:
        expect(
            f"src/kwx_wrapper.cpp defines EXPORT {symbol}",
            re.search(r"EXPORT\s+[^\n]*\b" + symbol + r"\s*\(", wrapper) is not None,
        )

    unbind_closure = re.search(
        r"EXPORT\s+int\s+wxEvtHandler_UnbindClosure\([^)]*\)\s*\{(.*?)\n\s*\}", wrapper, re.S
    )
    expect(
        "wxEvtHandler_UnbindClosure no longer erases the record before Unbind()",
        unbind_closure is not None and "s_bound_records.erase" not in unbind_closure.group(1),
    )


def generate(kwxgen: Path, root: Path, language: str, profile: str, out_dir: Path):
    command = [
        str(kwxgen), "generate",
        "--headers", str(root / "include"),
        "--defs", str(root / "src" / "kwx_defs.cpp"),
        "--lang", language,
        "--profile", profile,
        "--out", str(out_dir),
    ]
    return subprocess.run(command, cwd=str(root), check=False, capture_output=True, text=True,
                          timeout=900)


def generate_app(kwxgen: Path, root: Path, language: str, out_dir: Path):
    command = [
        str(kwxgen), "generate-app",
        "--headers", str(root / "include"),
        "--defs", str(root / "src" / "kwx_defs.cpp"),
        "--lang", language,
        "--out", str(out_dir),
    ]
    return subprocess.run(command, cwd=str(root), check=False, capture_output=True, text=True,
                          timeout=900)


def check_generated(kwxgen: Path, root: Path, work: Path) -> None:
    print("\n== C. generator and export manifest ==")
    out_dir = work / "exports"
    completed = subprocess.run(
        [str(kwxgen), "exports",
         "--headers", str(root / "include"),
         "--defs", str(root / "src" / "kwx_defs.cpp"),
         "--out", str(out_dir)],
        cwd=str(root), check=False, capture_output=True, text=True, timeout=900,
    )
    if not expect("kwxgen exports exits 0", completed.returncode == 0,
                  (completed.stderr or completed.stdout)[-1000:]):
        return
    def_files = sorted(out_dir.glob("*.def"))
    manifest = read(def_files[0]) if def_files else ""
    for symbol in NEW_SYMBOLS:
        expect(f"export manifest contains {symbol}", symbol in manifest)

    fortran_dir = work / "fortran"
    completed = generate(kwxgen, root, "fortran", "full", fortran_dir)
    if not expect("kwxgen generate --lang fortran exits 0", completed.returncode == 0,
                  (completed.stderr or completed.stdout)[-1000:]):
        return
    events_file = fortran_dir / "wx_events.f90"
    events_text = read(events_file) if events_file.is_file() else ""
    expect(
        "wx_events.f90 wires wx_connect to wxEvtHandler_ConnectOwned",
        "wxEvtHandler_ConnectOwned(" in events_text,
    )
    expect(
        "wx_events.f90 wires wx_bind to wxEvtHandler_BindOwned",
        "wxEvtHandler_BindOwned(" in events_text,
    )
    expect(
        "the generated raw interface declares wxEvtHandler_BindOwned",
        any("wxEvtHandler_BindOwned" in read(path)
            for path in fortran_dir.glob("*.f90") if path.name != "wx_events.f90"),
    )

    # The other per-connection backends: each owns the closure it creates and
    # binds/connects it through the owned entry point.
    julia_events_dir = work / "julia_events"
    completed = generate_app(kwxgen, root, "julia", julia_events_dir)
    if expect("kwxgen generate-app --lang julia exits 0", completed.returncode == 0,
              (completed.stderr or completed.stdout)[-1000:]):
        julia_events = julia_events_dir / "wx_events_gen.jl"
        julia_text = read(julia_events) if julia_events.is_file() else ""
        expect(
            "wx_events_gen.jl creates the closure with wxClosure_CreateOwned",
            "wxClosure_CreateOwned(" in julia_text,
        )
        expect(
            "wx_events_gen.jl wires wx_connect! to bind_owned",
            "bind_owned(" in julia_text,
        )

    for language, rel_path, checks in (
        ("lua", Path("events.lua"), (
            ("events.lua creates connect() closures with wxClosure_CreateOwned",
             "wxClosure_CreateOwned(cb, nil)"),
            ("events.lua creates connect_shared() closures with wxClosure_CreateOwned",
             "wxClosure_CreateOwned(shared.cb, handle)"),
            ("events.lua wires connect() to wxEvtHandler_ConnectOwned",
             "wxEvtHandler_ConnectOwned("),
            ("events.lua never calls the unowned wxEvtHandler_Connect",
             None),
        )),
        ("lua_capi", Path("events.lua"), (
            ("lua_capi events.lua creates connect() closures with wxClosure_CreateOwned",
             "wxClosure_CreateOwned(address, nil)"),
            ("lua_capi events.lua creates connect_shared() closures with wxClosure_CreateOwned",
             "wxClosure_CreateOwned(shared.address, box)"),
            ("lua_capi events.lua wires connect() to wxEvtHandler_ConnectOwned",
             "wxEvtHandler_ConnectOwned("),
            ("lua_capi events.lua never calls the unowned wxEvtHandler_Connect",
             None),
        )),
    ):
        app_dir = work / ("app_" + language)
        completed = generate_app(kwxgen, root, language, app_dir)
        if not expect(f"kwxgen generate-app --lang {language} exits 0",
                      completed.returncode == 0,
                      (completed.stderr or completed.stdout)[-1000:]):
            continue
        events_file = app_dir / rel_path
        events_text = read(events_file) if events_file.is_file() else ""
        for label, needle in checks:
            if needle is None:
                expect(label, "wxEvtHandler_Connect(" not in events_text,
                       "still calls wxEvtHandler_Connect(")
            else:
                expect(label, needle in events_text)

    go_dir = work / "go"
    completed = generate(kwxgen, root, "go", "full", go_dir)
    if expect("kwxgen generate --lang go exits 0", completed.returncode == 0,
              (completed.stderr or completed.stdout)[-1000:]):
        glue_go = go_dir / "cgo_glue_gen.go"
        glue_text = read(glue_go) if glue_go.is_file() else ""
        expect(
            "the Go raw glue declares wxClosure_CreateOwned",
            "wxClosure_CreateOwned" in glue_text,
        )
        evthandler_go = go_dir / "evthandler_gen.go"
        evthandler_text = read(evthandler_go) if evthandler_go.is_file() else ""
        expect("the Go EvtHandler wrapper exposes BindOwned",
               "BindOwned(" in evthandler_text)
        expect("the Go EvtHandler wrapper exposes ConnectOwned",
               "ConnectOwned(" in evthandler_text)

    for label, language, rel_path, needles in (
        ("Rust", "rust", Path("src/closure.rs"), ("pub fn create_owned(",)),
        ("Rust", "rust", Path("src/evt_handler.rs"),
         ("pub fn bind_owned(", "pub fn connect_owned(")),
        ("TypeScript", "typescript", Path("wxClosure_gen.ts"),
         ("export function createWxClosureOwned(",)),
        ("TypeScript", "typescript", Path("wxEvtHandler_gen.ts"),
         ("BindOwned(", "ConnectOwned(")),
    ):
        out_dir = work / ("api_" + language)
        if not out_dir.exists():
            completed = generate(kwxgen, root, language, "full", out_dir)
            if not expect(f"kwxgen generate --lang {language} exits 0",
                          completed.returncode == 0,
                          (completed.stderr or completed.stdout)[-1000:]):
                continue
        path = out_dir / rel_path
        if not path.is_file() and language == "typescript":
            path = out_dir / rel_path.name
        text = read(path) if path.is_file() else ""
        for needle in needles:
            expect(f"the generated {label} {rel_path.name} declares {needle.strip('(')}",
                   needle in text)


def add_windows_dll_directories(library_path: Path):
    if os.name != "nt":
        return []
    add_directory = getattr(os, "add_dll_directory", None)
    if add_directory is None:
        return []
    handles = []
    for candidate in [str(library_path.parent), *os.environ.get("PATH", "").split(os.pathsep)]:
        if candidate and os.path.isdir(candidate):
            try:
                handles.append(add_directory(candidate))
            except OSError:
                continue
    return handles


def check_runtime(library_path: Path) -> None:
    print("\n== D. runtime release of records and owned closures ==")
    dll_handles = add_windows_dll_directories(library_path)
    try:
        library = ctypes.CDLL(str(library_path))
    except OSError as error:
        expect(f"{library_path.name} loads with ctypes", False, str(error))
        return

    required = (
        "expSetAssertMode", "kwxLogUseStderr", "kwxApp_Create", "kwxConsoleInitialize",
        "wxEvtHandler_Create", "wxEvtHandler_Delete",
        "wxClosure_Create", "wxClosure_CreateOwned",
        "wxEvtHandler_Bind", "wxEvtHandler_BindOwned",
        "wxEvtHandler_Connect", "wxEvtHandler_ConnectOwned",
        "wxEvtHandler_Unbind", "wxEvtHandler_UnbindClosure",
        "kwxDebug_GetParkedClosureCount", "kwxDebug_GetBoundRecordCount",
        "exp_wxEVT_BUTTON",
    )
    missing = [name for name in required if not hasattr(library, name)]
    expect(
        "the shared library exports every symbol the runtime check needs",
        not missing,
        "missing: " + ", ".join(missing),
    )
    if missing:
        return

    void_p = ctypes.c_void_p
    int_t = ctypes.c_int
    closure_fun_t = ctypes.CFUNCTYPE(None, void_p, void_p, void_p)

    def bind(name, restype, argtypes):
        fn = getattr(library, name)
        fn.restype = restype
        fn.argtypes = argtypes
        return fn

    set_assert_mode = bind("expSetAssertMode", None, [int_t])
    log_stderr = bind("kwxLogUseStderr", None, [])
    app_create = bind("kwxApp_Create", void_p, [void_p])
    console_init = bind("kwxConsoleInitialize", int_t, [int_t, void_p])
    handler_create = bind("wxEvtHandler_Create", void_p, [])
    handler_delete = bind("wxEvtHandler_Delete", None, [void_p])
    closure_create = bind("wxClosure_Create", void_p, [void_p, void_p])
    closure_create_owned = bind("wxClosure_CreateOwned", void_p, [void_p, void_p])
    bind_evt = bind("wxEvtHandler_Bind", int_t, [void_p, int_t, int_t, int_t, void_p])
    bind_owned = bind("wxEvtHandler_BindOwned", int_t, [void_p, int_t, int_t, int_t, void_p])
    connect_owned = bind("wxEvtHandler_ConnectOwned", int_t, [void_p, int_t, int_t, int_t, void_p])
    unbind = bind("wxEvtHandler_Unbind", int_t, [void_p, int_t, int_t, int_t])
    unbind_closure = bind("wxEvtHandler_UnbindClosure", int_t, [void_p, int_t, int_t, int_t, void_p])
    parked_count = bind("kwxDebug_GetParkedClosureCount", int_t, [])
    record_count = bind("kwxDebug_GetBoundRecordCount", int_t, [])
    evt_button = bind("exp_wxEVT_BUTTON", int_t, [])

    set_assert_mode(1)
    log_stderr()
    application = app_create(None)
    expect("kwxApp_Create installed the application", bool(application))
    if not application:
        return
    expect("kwxConsoleInitialize succeeded", console_init(0, None) == 1)
    log_stderr()

    expect("no bound records at start of a fresh process", record_count() == 0,
           f"record_count={record_count()}")
    expect("no parked closures at start of a fresh process", parked_count() == 0,
           f"parked_count={parked_count()}")

    notifications: list[int] = []

    def make_notifier():
        def callback(_fun, _data, evt):
            if not evt:
                notifications.append(1)
        return closure_fun_t(callback)

    # --- Bind path: one owned closure per bind, handler then deleted ---
    n_buttons = 5
    keep_alive = []
    handler = handler_create()
    expect("wxEvtHandler_Create returned a handler", bool(handler))
    for index in range(n_buttons):
        notifier = make_notifier()
        keep_alive.append(notifier)
        closure = closure_create_owned(ctypes.cast(notifier, void_p), None)
        bind_owned(handler, 100 + index, 100 + index, evt_button(), closure)
    expect(
        "N BindOwned calls produce N bound records",
        record_count() == n_buttons,
        f"record_count={record_count()}, expected {n_buttons}",
    )
    expect(
        "owned closures are not parked while bound",
        parked_count() == 0,
        f"parked_count={parked_count()}",
    )

    handler_delete(handler)
    expect(
        "deleting the owning handler releases every bound record",
        record_count() == 0,
        f"record_count={record_count()} after wxEvtHandler_Delete",
    )
    expect(
        "deleting the owning handler frees every owned closure (none parked)",
        parked_count() == 0,
        f"parked_count={parked_count()} after wxEvtHandler_Delete",
    )
    expect(
        "every owned closure delivered its null-event notification before being freed",
        len(notifications) == n_buttons,
        f"notifications={len(notifications)}, expected {n_buttons}",
    )

    # --- Connect path: same closure half ---
    notifications.clear()
    handler = handler_create()
    keep_alive.clear()
    for index in range(n_buttons):
        notifier = make_notifier()
        keep_alive.append(notifier)
        closure = closure_create_owned(ctypes.cast(notifier, void_p), None)
        connect_owned(handler, 200 + index, 200 + index, evt_button(), closure)
    handler_delete(handler)
    expect(
        "ConnectOwned closures are freed with their handler (none parked)",
        parked_count() == 0,
        f"parked_count={parked_count()}",
    )
    expect(
        "ConnectOwned closures delivered the null-event notification",
        len(notifications) == n_buttons,
        f"notifications={len(notifications)}",
    )

    # --- UnbindClosure on a live handler, then a dead one ---
    handler = handler_create()
    notifier = make_notifier()
    keep_alive.append(notifier)
    closure = closure_create_owned(ctypes.cast(notifier, void_p), None)
    bind_owned(handler, 300, 300, evt_button(), closure)
    expect("BindOwned recorded one record", record_count() == 1, f"record_count={record_count()}")
    removed = unbind_closure(handler, 300, 300, evt_button(), closure)
    expect("wxEvtHandler_UnbindClosure removed the live connection", removed == 1)
    expect(
        "wxEvtHandler_UnbindClosure leaves no stale record behind",
        record_count() == 0,
        f"record_count={record_count()}",
    )
    handler_delete(handler)

    # --- Unowned Bind keeps park-and-revive semantics; Unbind prunes the record ---
    handler = handler_create()
    notifier = make_notifier()
    keep_alive.append(notifier)
    unowned = closure_create(ctypes.cast(notifier, void_p), None)
    bind_evt(handler, 400, 400, evt_button(), unowned)
    expect("unowned Bind still records one entry", record_count() == 1)
    unbind(handler, 400, 400, evt_button())
    expect("wxEvtHandler_Unbind releases the record", record_count() == 0,
           f"record_count={record_count()}")
    expect("the unowned closure is parked (not freed) after its last unbind",
           parked_count() == 1, f"parked_count={parked_count()}")
    handler_delete(handler)

    expect("dll handles kept alive", bool(dll_handles) or os.name != "nt",
           "windows handles = %d" % len(dll_handles))


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description="kwxFFI issue #107 reproducer")
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument("--kwxgen", type=Path, default=None)
    parser.add_argument("--library", type=Path, default=None)
    options = parser.parse_args(argv)
    root = options.root.resolve()

    check_headers(root)
    check_sources(root)

    kwxgen = options.kwxgen.resolve() if options.kwxgen else find_first(root, KWXGEN_GLOBS)
    library = options.library.resolve() if options.library else find_first(root, LIBRARY_GLOBS)

    if kwxgen is None:
        print("SKIP: no kwxgen executable found; skipping the generated-surface checks")
        skips.append("kwxgen")
    else:
        with tempfile.TemporaryDirectory(prefix="issue107-") as temp:
            check_generated(kwxgen, root, Path(temp))

    if library is None:
        print("SKIP: no built kwxFFI shared library found; skipping the runtime checks")
        skips.append("library")
    else:
        check_runtime(library)

    print()
    if failures:
        print(f"RESULT: {len(failures)} check(s) failed -- issue 107 is not fixed")
        return 1
    if len(skips) == 2:
        print("RESULT: source checks passed; generator and runtime checks skipped")
        return 77
    print("RESULT: all checks passed -- issue 107 is fixed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
