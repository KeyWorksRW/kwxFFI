#!/usr/bin/env python3
"""One-case probe child: load kwxFFI.dll, record asserts, write one report.

Started only by ``_probe_run.run_case``; never imported by an orchestrating
process.  This wx Release build compiles asserts in and its default handler is
a blocking ``::MessageBox``, so the parent owns the hard timeout and this child
must install the recording handler before its first library call.

The report is written atomically to ``--report`` and the process leaves through
``os._exit`` so wx static destructors do not run after the report.

Standard library only; Python 3.9+.
"""

from __future__ import annotations

import argparse
import ctypes
import json
import os
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

from _probe_actions import dispatch  # noqa: E402  (after sys.path setup)

# SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX.
# The second flag suppresses the WER/GPF dialog so a crashing probe exits with
# its NTSTATUS code instead of waiting for a user.
ERROR_MODE_FLAGS = 0x0001 | 0x0002 | 0x8000
SKIP_EXIT_CODE = 78
DEFAULT_ASSERT_MODE = 1
DEFAULT_BOOT = "app"


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Run one kwxFFI probe case.")
    parser.add_argument("--library", required=True, help="Path to kwxFFI.dll")
    parser.add_argument("--case", required=True, help="Case JSON object or path to one")
    parser.add_argument("--report", required=True, help="Report JSON path")
    parser.add_argument(
        "--dll-dir",
        action="append",
        default=[],
        dest="dll_dirs",
        help="Dependency directory; repeat for each directory",
    )
    return parser.parse_args(argv)


def load_case(raw: str) -> dict:
    try:
        case = json.loads(raw)
    except json.JSONDecodeError:
        with open(raw, encoding="utf-8") as handle:
            case = json.load(handle)
    if not isinstance(case, dict):
        raise ValueError("probe case must be a JSON object")
    return case


def apply_error_mode() -> None:
    """Suppress Windows error dialogs so a crashing child exits immediately."""
    if sys.platform != "win32" or not hasattr(ctypes, "WinDLL"):
        return
    kernel32 = ctypes.WinDLL("kernel32")
    if hasattr(kernel32, "SetErrorMode"):
        kernel32.SetErrorMode(ERROR_MODE_FLAGS)


def add_dll_directories(directories: list[str]) -> list:
    """Register dependency directories; the returned handles must stay alive."""
    handles: list = []
    add_directory = getattr(os, "add_dll_directory", None)
    if add_directory is None:
        return handles
    for directory in directories:
        if not directory or not os.path.isdir(directory):
            continue
        try:
            handles.append(add_directory(directory))
        except OSError:
            # A relative or otherwise unusable path must not abort the child;
            # CDLL will report a genuinely missing dependency.
            continue
    return handles


def write_json_atomically(path: str, payload: dict) -> None:
    absolute = os.path.abspath(path)
    directory = os.path.dirname(absolute)
    if directory:
        os.makedirs(directory, exist_ok=True)
    temporary = absolute + ".tmp"
    with open(temporary, "w", encoding="utf-8", newline="\n") as handle:
        json.dump(payload, handle, sort_keys=True)
        handle.flush()
        os.fsync(handle.fileno())
    os.replace(temporary, absolute)


def write_child_pid(report_path: str) -> None:
    """Leave the child pid beside the report so the parent can prove it was reaped."""
    try:
        with open(report_path + ".pid", "w", encoding="utf-8") as handle:
            handle.write(str(os.getpid()))
    except OSError:
        pass


def bind_assert_mode(library) -> object | None:
    try:
        function = library.expSetAssertMode
    except AttributeError:
        return None
    function.argtypes = [ctypes.c_int]
    function.restype = None
    return function


def bind_function(library, name: str, argtypes: list, restype: object) -> object | None:
    """Resolve one export with an explicit prototype; return None when absent."""
    try:
        function = getattr(library, name)
    except AttributeError:
        return None
    function.argtypes = argtypes
    function.restype = restype
    return function


def boot_probe_app(library) -> tuple[bool, str]:
    """Start a GUI application before the case runs.

    This build compiles asserts in, and the GUI factories, timers, sockets, config and
    locale helpers all require a live ``wxApp``.  The order is deliberate:

    1. the caller has already installed the recording handler (mode 1), so nothing the
       boot does can reach the interactive ``::MessageBox``;
    2. ``kwxLogUseStderr`` runs before the application exists, because once a GUI app is
       current wx's default log target is a GUI one whose ``wxLogError`` opens a modal
       message box exactly like the assert dialog;
    3. ``kwxApp_Create`` installs the process application object;
    4. ``kwxConsoleInitialize`` runs ``wxEntryStart``/``CallOnInit`` on it.

    Returns ``(ok, detail)``; ``detail`` names the failing step.
    """
    use_stderr = bind_function(library, "kwxLogUseStderr", [], None)
    create_app = bind_function(library, "kwxApp_Create", [ctypes.c_void_p], ctypes.c_void_p)
    initialize = bind_function(
        library, "kwxConsoleInitialize", [ctypes.c_int, ctypes.c_void_p], ctypes.c_int
    )
    if use_stderr is None or create_app is None or initialize is None:
        return False, "boot exports missing (kwxLogUseStderr/kwxApp_Create/kwxConsoleInitialize)"

    use_stderr()
    application = create_app(None)
    if not application:
        return False, "kwxApp_Create returned NULL"
    if initialize(0, None) != 1:
        return False, "kwxConsoleInitialize(0, NULL) did not return 1"
    # wxEntryStart() deletes the log target installed before initialization
    # (wxwidgets-src/src/common/init.cpp:411-417) and leaves none active, so the next
    # wxLog call would create the app traits' GUI target and open a modal message box.
    # Re-attach stderr now that the application is fully initialized.
    use_stderr()
    return True, ""


def take_asserts(library) -> list[str]:
    """Read the recorder exactly once; the take clears it."""
    try:
        function = library.expTakeAssertReport
    except AttributeError:
        return []
    function.argtypes = []
    function.restype = ctypes.c_char_p
    raw = function()
    if not raw:
        return []
    return raw.decode("utf-8", "replace").splitlines()


def flush_streams() -> None:
    try:
        sys.stdout.flush()
        sys.stderr.flush()
    except (OSError, ValueError):
        pass


def main(argv: list[str]) -> None:
    args = parse_args(argv)
    write_child_pid(args.report)

    case = load_case(args.case)
    case_id = str(case.get("id") or case.get("action") or "case")
    assert_mode = int(case.get("assert_mode", DEFAULT_ASSERT_MODE))

    # Order matters: error mode, then dependency directories, then the load.
    apply_error_mode()
    # The handles must stay referenced until the process exits; dropping them
    # would remove the dependency directories before CDLL resolves the import.
    dll_handles = add_dll_directories(args.dll_dirs)
    try:
        library = ctypes.CDLL(args.library)
    except OSError as error:
        write_json_atomically(
            args.report,
            {
                "case": case_id,
                "ok": False,
                "detail": f"library load failed: {error}",
                "asserts": [],
                "assert_mode": assert_mode,
            },
        )
        flush_streams()
        os._exit(0)

    set_assert_mode = bind_assert_mode(library)
    if set_assert_mode is None:
        write_json_atomically(args.report, {"skipped": "assert-control-missing"})
        flush_streams()
        os._exit(SKIP_EXIT_CODE)

    # Mode 1 first: the recorder must exist before the application boot can assert.
    set_assert_mode(DEFAULT_ASSERT_MODE)

    boot = str(case.get("boot", DEFAULT_BOOT)).strip().lower()
    if boot != "none":
        booted, boot_detail = boot_probe_app(library)
        if not booted:
            write_json_atomically(
                args.report,
                {
                    "case": case_id,
                    "ok": False,
                    "detail": f"probe boot failed: {boot_detail}",
                    "asserts": [],
                    "assert_mode": assert_mode,
                },
            )
            flush_streams()
            os._exit(0)

    # The case's own mode: 1 records, 2 disables a deliberately driven invariant.
    if assert_mode != DEFAULT_ASSERT_MODE:
        set_assert_mode(assert_mode)

    ok = True
    detail = ""
    try:
        detail = dispatch(library, case)
    except Exception as error:  # noqa: BLE001 - the child reports every failure
        ok = False
        detail = f"{type(error).__name__}: {error}"

    try:
        asserts = take_asserts(library)
    except Exception as error:  # noqa: BLE001
        ok = False
        suffix = f"assert report failed: {error}"
        detail = f"{detail}; {suffix}" if detail else suffix
        asserts = []

    write_json_atomically(
        args.report,
        {
            "case": case_id,
            "ok": ok,
            "detail": detail,
            "asserts": asserts,
            "assert_mode": assert_mode,
        },
    )
    flush_streams()
    os._exit(0)


if __name__ == "__main__":
    main(sys.argv[1:])
