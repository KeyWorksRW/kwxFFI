#!/usr/bin/env python3
"""kwxLua report: `wxBackstage:AddButton` crashed on a nil icon.

kwxLua 1.0 listed this as a known gap rather than a port choice:

    `wxBackstage:AddButton` dereferences its icon pointer unconditionally -- `nil`
    crashes natively, so an empty bundle is passed. This is a kwxFFI wrapper bug,
    not a port choice.

It was a generator defect, not a per-member one. `wxBackstage::AddButton` declares
`const wxBitmapBundle& icon = wxBitmapBundle{}`, so the C++ caller may omit the
argument; the emitted body was `*icon`, which made the argument mandatory at the C
boundary and crashed on NULL. Every other member in the backstage family had the same
shape and the same defect.

`surface-gen` now reads the header default it was already parsing
(`CppParam::default_value`) and, when the default is a default construction of the
parameter's own type (`T{}` or `T()`), emits `(arg ? *arg : T())` instead. Any other
default (`= wxID_ANY`, `= wxDefaultPosition`, a literal) stays strict, because
substituting `T()` there would pick a *different* value than the header's default.

This reproducer proves both halves:

  A. Generated body -- the generated source contains the null test for every member
     whose header default is `T{}`/`T()`, and still dereferences a parameter whose
     default is something else.
  B. Runtime -- load the built shared library and call the members with NULL for each
     defaulted argument. Before the fix this crashed; now each call succeeds and the
     substituted defaults are observable (an empty description, an empty userString).

Usage:
    python tests/issue_tests/verify_backstage_defaults/repro.py [--root <repo>]
                                                              [--kwxgen <exe>]
                                                              [--library <path>]

Exit codes: 0 fixed, 1 still broken, 77 skipped (neither kwxgen nor library).
"""

import argparse
import ctypes
import os
import sys
from pathlib import Path

SKIP_RETURN_CODE = 77

KWXGEN_GLOBS = (
    "bin/*/kwxgen",
    "bin/*/kwxgen.exe",
    "kwxgen/bin/*/kwxgen*",
    "build/tests/bin/*/kwxgen*",
    "build/**/bin/*/kwxgen*",
)

LIBRARY_GLOBS = (
    "lib/shared/Release/kwxFFI.dll",
    "lib/shared/Debug/kwxFFI.dll",
    "lib/Release/kwxFFI.dll",
    "lib/Debug/kwxFFI.dll",
    "lib/kwxFFI.dll",
    "build/**/kwxFFI.dll",
    "lib/shared/Release/libkwxFFI.so",
    "lib/shared/Debug/libkwxFFI.so",
    "lib/libkwxFFI.so",
    "build/**/libkwxFFI.so",
)

GENERATED_SOURCE = Path("src/gen/kwx_gen_classes.cpp")

# --- Mechanism A: the emitted body -------------------------------------------
# (label, arguments the call must be made with)
EXPECTED_NULL_TESTS = (
    ("wxBackstage_AddButton leaves the icon optional",
     "pObject->AddButton(id, *label, (icon ? *icon : wxBitmapBundle()))"),
    ("wxBackstageButton_Create leaves the icon and description optional",
     "(icon ? *icon : wxBitmapBundle()), static_cast<wxBackstageButtonStyle>(style), "
     "(description ? *description : wxString())"),
    ("wxBackstageButton_CreateOnExisting leaves them optional",
     "(icon ? *icon : wxBitmapBundle()), static_cast<wxBackstageButtonStyle>(style), "
     "(description ? *description : wxString())"),
    ("wxBackstageCallout_Create leaves the message optional",
     "*title, (message ? *message : wxString())"),
    ("wxBackstageItemList_AddItem leaves four arguments optional",
     "*title, (subtitle ? *subtitle : wxString()), "
     "(rightText ? *rightText : wxString()), (icon ? *icon : wxBitmapBundle()), "
     "(userString ? *userString : wxString())"),
    ("wxNotificationMessageBase_AddAction leaves the label optional",
     "pObject->AddAction(actionid, (label ? *label : wxString()))"),
    ("wxPenInfo_CreateDefault leaves the colour optional",
     "new wxPenInfo((colour ? *colour : wxColour()), width"),
    ("wxPowerResourceBlocker_Create leaves the reason optional",
     "(reason ? *reason : wxString())"),
    ("wxSVGAccessibleGroup_Create leaves title and desc optional",
     "(title ? *title : wxString()), (desc ? *desc : wxString())"),
    ("wxThumbBarButton_Create leaves the tooltip optional",
     "(tooltip ? *tooltip : wxString())"),
    ("wxWebCredentials_CreateDefault leaves both arguments optional",
     "(user ? *user : wxString()), (password ? *password : wxSecretValue())"),
    ("wxWebSession_New leaves the backend optional",
     "wxWebSession::New((backend ? *backend : wxString()))"),
)

# A parameter whose default is NOT a default construction of its own type must stay
# strict. wxColourPickerCtrl declares `col = *wxBLACK`, `pos = wxDefaultPosition`,
# `validator = wxDefaultValidator` and `name = wxASCII_STR(...)`; substituting `T()`
# for any of those would silently pass a different value than the header's default, so
# every one must still be dereferenced.
EXPECTED_STRICT = (
    ("a *wxBLACK / wxDefaultPosition / wxDefaultValidator default is never substituted",
     "wxColourPickerCtrl_Create",
     "parent, id, *col, wxPoint(x, y), wxSize(width, height), style, *validator, *name"),
)

# --- Mechanism B: the runtime behaviour --------------------------------------
# (label, symbol, result type, argument types)
REQUIRED_EXPORTS = (
    ("wxString_CreateUTF8", ctypes.c_void_p, [ctypes.c_char_p]),
    ("wxString_Delete", None, [ctypes.c_void_p]),
    ("wxString_GetString", ctypes.c_int, [ctypes.c_void_p, ctypes.c_char_p]),
    ("expSetAssertMode", None, [ctypes.c_int]),
    ("kwxLogUseStderr", None, []),
    ("kwxApp_Create", ctypes.c_void_p, [ctypes.c_void_p]),
    ("kwxConsoleInitialize", ctypes.c_int, [ctypes.c_int, ctypes.c_void_p]),
    ("wxFrame_Create", ctypes.c_void_p,
     [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p, ctypes.c_int, ctypes.c_int,
      ctypes.c_int, ctypes.c_int, ctypes.c_int]),
    ("wxBackstage_Create", ctypes.c_void_p, [ctypes.c_void_p, ctypes.c_int]),
    ("wxBackstage_AddButton", ctypes.c_int,
     [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p]),
    ("wxBackstageButton_Create", ctypes.c_void_p,
     [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_int,
      ctypes.c_void_p]),
    ("wxBackstageButton_GetDescription", ctypes.c_void_p, [ctypes.c_void_p]),
    ("wxBackstageItemList_Create", ctypes.c_void_p, [ctypes.c_void_p, ctypes.c_int]),
    ("wxBackstageItemList_AddItem", ctypes.c_size_t,
     [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p,
      ctypes.c_void_p, ctypes.c_void_p]),
    ("wxBackstageItemList_GetItemCount", ctypes.c_size_t, [ctypes.c_void_p]),
    ("wxBackstageItemList_GetItemString", ctypes.c_void_p,
     [ctypes.c_void_p, ctypes.c_size_t]),
)


def expect(label, condition, detail=""):
    if condition:
        print("ok   %s" % label)
        return 0
    print("FAIL %s%s" % (label, (": " + detail) if detail else ""))
    return 1


def discover_kwxgen(root, explicit):
    if explicit:
        candidate = Path(explicit)
        if not candidate.is_absolute():
            candidate = root / candidate
        return candidate.resolve() if candidate.is_file() else None
    found = []
    for pattern in KWXGEN_GLOBS:
        for candidate in root.glob(pattern):
            if candidate.is_file() and candidate.name.startswith("kwxgen"):
                found.append(candidate.resolve())
    if not found:
        return None
    unique = sorted(set(found))
    release = [item for item in unique if "release" in str(item).lower()]
    return max(release or unique, key=lambda item: item.stat().st_mtime)


def discover_library(root, explicit):
    if explicit:
        candidate = Path(explicit)
        if not candidate.is_absolute():
            candidate = root / candidate
        return candidate.resolve() if candidate.is_file() else None
    for pattern in LIBRARY_GLOBS:
        matches = [item.resolve() for item in root.glob(pattern) if item.is_file()]
        if matches:
            # Prefer the newest build, since the fix lives in the generated bodies.
            return max(matches, key=lambda item: item.stat().st_mtime)
    return None


def check_generated_body(root):
    """Mechanism A: the generated source carries the null test where it must."""
    source = root / GENERATED_SOURCE
    try:
        text = source.read_text(encoding="utf-8", errors="replace")
    except OSError as error:
        return expect("%s is readable" % GENERATED_SOURCE, False, str(error))

    failures = 0
    for label, snippet in EXPECTED_NULL_TESTS:
        failures += expect(label, snippet in text,
                           "expected %r in %s" % (snippet, GENERATED_SOURCE))

    for label, export, must_keep in EXPECTED_STRICT:
        # Match the export name followed by its parameter list, so the search cannot
        # settle on a longer sibling such as `<Name>Default`.
        start = text.find(export + "(")
        if start < 0:
            failures += expect(label, False, "export %s not found" % export)
            continue
        body_end = text.find("\n    }", start)
        body = text[start:body_end if body_end > 0 else start + 2000]
        failures += expect(label, must_keep in body,
                           "%s no longer keeps its non-default arguments strict" % export)
    return failures


def add_windows_dll_directories(library_path):
    if os.name != "nt":
        return []
    add_directory = getattr(os, "add_dll_directory", None)
    if add_directory is None:
        return []
    candidates = [str(library_path.parent)]
    candidates.extend(os.environ.get("PATH", "").split(os.pathsep))
    handles = []
    for candidate in candidates:
        if candidate and os.path.isdir(candidate):
            try:
                handles.append(add_directory(candidate))
            except OSError:
                continue
    return handles


def bind(library, name, restype, argtypes):
    function = getattr(library, name)
    function.restype = restype
    function.argtypes = argtypes
    return function


def read_wxstring(library, handle):
    buffer = ctypes.create_string_buffer(256)
    library.wxString_GetString(handle, buffer)
    return buffer.value


def check_runtime(library_path):
    """Mechanism B: NULL selects the header default instead of crashing."""
    dll_handles = add_windows_dll_directories(library_path)
    try:
        library = ctypes.CDLL(str(library_path))
    except OSError as error:
        return expect("%s loads with ctypes" % library_path.name, False, str(error))

    missing = [name for name, _, _ in REQUIRED_EXPORTS if not hasattr(library, name)]
    failures = expect("the shared library exports every symbol this check needs",
                      not missing,
                      "all present" if not missing else "missing: " + ", ".join(missing[:10]))
    if missing:
        return failures

    calls = {}
    for name, restype, argtypes in REQUIRED_EXPORTS:
        calls[name] = bind(library, name, restype, argtypes)

    # A Debug wxWidgets build compiles asserts in and blocks on a message box; the
    # recording handler keeps it non-interactive.
    calls["expSetAssertMode"](1)
    # wxEntryStart() drops the log target installed before it, so re-attach stderr.
    calls["kwxLogUseStderr"]()
    application = calls["kwxApp_Create"](None)
    failures += expect("kwxApp_Create installed the application", bool(application))
    if not application:
        return failures
    failures += expect("kwxConsoleInitialize succeeded",
                       calls["kwxConsoleInitialize"](0, None) == 1)
    calls["kwxLogUseStderr"]()

    title = calls["wxString_CreateUTF8"](b"backstage defaults probe")
    frame = calls["wxFrame_Create"](None, -1, title, 0, 0, 400, 300, 0)
    failures += expect("wxFrame_Create returned a frame", bool(frame))
    if not frame:
        return failures

    backstage = calls["wxBackstage_Create"](frame, -1)
    failures += expect("wxBackstage_Create returned a backstage", bool(backstage))
    if backstage:
        label = calls["wxString_CreateUTF8"](b"Info")
        # The reported crash: AddButton(id, label, nil).
        failures += expect("wxBackstage_AddButton accepts a NULL icon",
                           calls["wxBackstage_AddButton"](backstage, 100, label, None) == 1)
        label2 = calls["wxString_CreateUTF8"](b"Recent")
        failures += expect("wxBackstage_AddButton still accepts a real label",
                           calls["wxBackstage_AddButton"](backstage, 101, label2, None) == 1)
        calls["wxString_Delete"](label)
        calls["wxString_Delete"](label2)

    button_label = calls["wxString_CreateUTF8"](b"Tile")
    button = calls["wxBackstageButton_Create"](frame, -1, button_label, None, 0, None)
    failures += expect("wxBackstageButton_Create accepts NULL icon and description",
                       bool(button))
    if button:
        description = calls["wxBackstageButton_GetDescription"](button)
        # The header default is wxString{}, so the substituted value must be empty.
        failures += expect("the substituted description is empty",
                           read_wxstring(library, description) == b"")
        calls["wxString_Delete"](description)
    calls["wxString_Delete"](button_label)

    item_list = calls["wxBackstageItemList_Create"](frame, -1)
    failures += expect("wxBackstageItemList_Create returned a list", bool(item_list))
    if item_list:
        first = calls["wxString_CreateUTF8"](b"Document.txt")
        index = calls["wxBackstageItemList_AddItem"](item_list, first, None, None, None, None)
        failures += expect("wxBackstageItemList_AddItem accepts four NULL defaults",
                           index == 0)
        failures += expect("AddItem appended exactly one row",
                           calls["wxBackstageItemList_GetItemCount"](item_list) == 1)
        # GetItemString returns the row's userString, which the NULL default left empty.
        user_string = calls["wxBackstageItemList_GetItemString"](item_list, 0)
        failures += expect("the substituted userString is empty",
                           read_wxstring(library, user_string) == b"")
        calls["wxString_Delete"](user_string)
        calls["wxString_Delete"](first)

    calls["wxString_Delete"](title)
    failures += expect("dll handles kept alive", bool(dll_handles) or os.name != "nt",
                       "windows handles = %d" % len(dll_handles))
    return failures


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="kwxLua wxBackstage:AddButton nil-icon reproducer")
    parser.add_argument("--root", type=Path,
                        default=Path(__file__).resolve().parents[3],
                        help="Repository root (default: three levels above this file)")
    parser.add_argument("--kwxgen", default=None, help="Path to the kwxgen executable")
    parser.add_argument("--library", default=None, help="Path to the kwxFFI shared library")
    options = parser.parse_args(argv)

    root = options.root.resolve()
    kwxgen = discover_kwxgen(root, options.kwxgen)
    library_path = discover_library(root, options.library)

    if kwxgen is None and library_path is None:
        print("SKIP: no kwxgen executable and no shared library found under %s" % root)
        return SKIP_RETURN_CODE

    failures = 0
    # Mechanism A reads the committed generated source, so it needs no kwxgen run: the
    # file under test is exactly what the library compiled.
    print("=== A. generated bodies ===")
    failures += check_generated_body(root)

    if library_path is None:
        print("SKIP: mechanism B (runtime defaults) - no shared library found")
    else:
        print("=== B. runtime behaviour ===")
        failures += check_runtime(library_path)

    print("=== RESULT: %s ===" % ("FIXED" if failures == 0 else "STILL BROKEN"))
    return 0 if failures == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
