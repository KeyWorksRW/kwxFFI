#!/usr/bin/env python3
"""Validate `kwxgen member-inventory` against the wxWidgets headers.

The command is the exact replacement for the plan's §1.2 member-density heuristic: for a
class it lists every public member declaration the wx headers carry (on the class and its wx
bases, one row per declaration so overloads stay visible) and says whether the model wraps
it. This check proves the instrument works and stays deterministic:

* the output is a 7-column TSV with only the documented status/reason vocabulary;
* a wrapped row names its C export, an excluded row names a legal exclusion reason;
* the measured declaration counts for `wxString`, `wxFrame` and `wxTextCtrl` are large
  enough to show the inherited surface is included;
* `wxString` coverage is tiny (the §1.2 defect) while `wxFrame` covers a meaningful part;
* two runs into different directories are byte-identical.

Exit codes: 0 when every assertion holds, 1 on a defect, 77 (CTest SKIP) when kwxgen or the
wxWidgets headers are unavailable.
"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
import tempfile
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
DEFAULT_ROOT = SCRIPT_DIR.parent.parent

if str(SCRIPT_DIR.parent) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR.parent))

from run_checks import SKIP_RETURN_CODE, discover_kwxgen

FUNCTION_KINDS = {
    "method",
    "static-method",
    "virtual-method",
    "ctor",
    "dtor",
    "operator",
}
MEMBER_KINDS = FUNCTION_KINDS | {"field", "class"}
STATUSES = {"wrapped", "excluded", "absent"}
REASONS = {
    "",
    "unexplained",
    "language-native",
    "non-portable",
    "internal",
    "deprecated-dead",
    "platform-absent",
}
REQUIRED_CLASSES = (
    "wxString",
    "wxFrame",
    "wxTextCtrl",
    "wxMenu",
    "wxDialog",
    "wxButton",
    "wxAcceleratorTable",
)


def parse_arguments(argv: list[str] | None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Validate kwxgen member-inventory output for a fixed class set."
    )
    parser.add_argument(
        "--root",
        type=Path,
        default=DEFAULT_ROOT,
        help="Repository root (default: the parent of this script's directory)",
    )
    parser.add_argument(
        "--kwxgen",
        default=None,
        help="Path to a kwxgen executable (default: auto-discover under bin/ or build/)",
    )
    return parser.parse_args(argv)


def find_wx_headers(root: Path) -> Path | None:
    """Resolve the wxWidgets headers using the same order the tool documents."""
    candidates = []
    environment = os.environ.get("KWX_WX_HEADERS")
    if environment:
        candidates.append(Path(environment))
    candidates.append(root / "build" / "_deps" / "wxwidgets-src" / "include")
    for candidate in candidates:
        if (candidate / "wx").is_dir():
            return candidate
    return None


def run_inventory(kwxgen: Path, root: Path, wx_headers: Path, classes_file: Path, out_path: Path) -> int:
    command = [
        str(kwxgen),
        "member-inventory",
        "--headers",
        str(root / "include"),
        "--defs",
        str(root / "src" / "kwx_defs.cpp"),
        "--wx-headers",
        str(wx_headers),
        "--classes",
        str(classes_file),
        "--out",
        str(out_path),
    ]
    print(f"running {' '.join(command)}")
    try:
        completed = subprocess.run(command, cwd=str(root), check=False)
    except OSError as launch_error:
        print(f"error: cannot run {kwxgen}: {launch_error}", file=sys.stderr)
        return 1
    return completed.returncode


def read_rows(path: Path) -> list[list[str]]:
    rows: list[list[str]] = []
    with path.open(encoding="utf-8", newline="") as source:
        for number, raw_line in enumerate(source, 1):
            line = raw_line.rstrip("\n")
            if line.endswith("\r"):
                return []
            if not line or line.startswith("#"):
                continue
            columns = line.split("\t")
            if len(columns) != 7:
                raise ValueError(f"{path}:{number}: expected 7 columns, got {len(columns)}")
            rows.append(columns)
    return rows


def check_rows(rows: list[list[str]]) -> list[str]:
    """Return a list of problems; empty means the schema holds."""
    problems: list[str] = []
    for class_name, member, kind, declared, wrapped_name, status, reason in rows:
        if not class_name or not member or not kind or not declared:
            problems.append(f"empty column in row: {class_name}/{member}/{kind}")
            continue
        if kind not in MEMBER_KINDS:
            problems.append(f"unknown kind '{kind}' for {class_name}/{member}")
        if status not in STATUSES:
            problems.append(f"unknown status '{status}' for {class_name}/{member}")
        if reason not in REASONS:
            problems.append(f"unknown reason '{reason}' for {class_name}/{member}")
        if status == "wrapped" and not wrapped_name:
            problems.append(f"wrapped row without an export: {class_name}/{member}")
        if status != "wrapped" and wrapped_name:
            problems.append(f"non-wrapped row names an export: {class_name}/{member}")
        if status == "excluded" and reason not in REASONS - {"", "unexplained"}:
            problems.append(f"excluded row has no legal reason: {class_name}/{member}")
    return problems


def class_stats(rows: list[list[str]], class_name: str) -> tuple[int, int]:
    declared = 0
    wrapped = 0
    for row_class, _member, kind, _declared, _wrapped, status, _reason in rows:
        if row_class != class_name or kind not in FUNCTION_KINDS:
            continue
        declared += 1
        if status == "wrapped":
            wrapped += 1
    return declared, wrapped


def find_row(rows: list[list[str]], class_name: str, member: str) -> list[str] | None:
    for row in rows:
        if row[0] == class_name and row[1] == member:
            return row
    return None


def main(argv: list[str] | None = None) -> int:
    options = parse_arguments(argv)
    root = options.root.resolve()

    kwxgen = discover_kwxgen(root, options.kwxgen)
    if kwxgen is None:
        print("SKIP: no kwxgen binary found; build kwxgen first", file=sys.stderr)
        return SKIP_RETURN_CODE

    wx_headers = find_wx_headers(root)
    if wx_headers is None:
        print(
            "SKIP: wxWidgets headers not found (set KWX_WX_HEADERS or fetch wxWidgets)",
            file=sys.stderr,
        )
        return SKIP_RETURN_CODE

    for required in (root / "include", root / "src" / "kwx_defs.cpp"):
        if not required.exists():
            print(f"error: required input not found at {required}", file=sys.stderr)
            return 1

    with tempfile.TemporaryDirectory(prefix="kwxffi_member_inventory_") as temp_name:
        temp_dir = Path(temp_name)
        classes_file = temp_dir / "classes.txt"
        classes_file.write_text("\n".join(REQUIRED_CLASSES) + "\n", encoding="utf-8", newline="\n")

        first_path = temp_dir / "first.tsv"
        second_path = temp_dir / "second.tsv"
        for out_path in (first_path, second_path):
            return_code = run_inventory(kwxgen, root, wx_headers, classes_file, out_path)
            if return_code != 0:
                print(f"error: member-inventory failed (exit {return_code})", file=sys.stderr)
                return 1

        if first_path.read_bytes() != second_path.read_bytes():
            print("error: member-inventory is not deterministic", file=sys.stderr)
            return 1

        try:
            rows = read_rows(first_path)
        except ValueError as parse_error:
            print(f"error: {parse_error}", file=sys.stderr)
            return 1

    if not rows:
        print("error: member-inventory wrote no rows", file=sys.stderr)
        return 1

    problems = check_rows(rows)
    if problems:
        for problem in problems[:20]:
            print(f"error: {problem}", file=sys.stderr)
        print(f"error: {len(problems)} schema problem(s)", file=sys.stderr)
        return 1

    present = {row[0] for row in rows}
    for class_name in REQUIRED_CLASSES:
        if class_name not in present:
            print(f"error: no rows for {class_name}", file=sys.stderr)
            return 1

    string_declared, string_wrapped = class_stats(rows, "wxString")
    frame_declared, frame_wrapped = class_stats(rows, "wxFrame")
    text_declared, text_wrapped = class_stats(rows, "wxTextCtrl")

    # The plan's §1.2 defect: wxString is the most-used class and almost nothing is wrapped.
    if string_declared < 200:
        print(
            f"error: wxString declares only {string_declared} members; the header parse "
            "is not seeing the class body",
            file=sys.stderr,
        )
        return 1
    # The plan's §1.2 defect (wxString is the most-used class and almost nothing is wrapped)
    # was removed in Phase 6, so the old "coverage looks too high" ceiling no longer applies.
    # What must still be caught is the failure mode it existed to detect: name-only matching
    # inflating coverage by pairing a wxString member with an unrelated export.  Every wrapped
    # wxString row must therefore name a wxString_* export (the schema check above already
    # rejects a wrapped row with no export at all).
    if string_wrapped == 0:
        print(
            f"error: wxString has no wrapped member ({string_wrapped}/{string_declared})",
            file=sys.stderr,
        )
        return 1
    foreign_exports = [
        f"{row[1]}->{row[4]}"
        for row in rows
        if row[0] == "wxString" and row[5] == "wrapped" and not row[4].startswith("wxString_")
    ]
    if foreign_exports:
        print(
            f"error: {len(foreign_exports)} wxString row(s) claim an export outside "
            f"wxString_* (e.g. {foreign_exports[0]}); name-only matching may be inflating "
            "coverage",
            file=sys.stderr,
        )
        return 1
    if frame_declared < 200 or frame_wrapped == 0:
        print(
            f"error: wxFrame inventory looks wrong ({frame_wrapped}/{frame_declared})",
            file=sys.stderr,
        )
        return 1
    if text_declared < 400 or text_wrapped == 0:
        print(
            f"error: wxTextCtrl inventory looks wrong ({text_wrapped}/{text_declared})",
            file=sys.stderr,
        )
        return 1

    # Regression guard for the class-reference shape bug: `wxAcceleratorTable_GetEntry` takes
    # `const wxKeyEvent&`, which `CTypeClass` used to reject as non-portable because a reference
    # has no `*` to match on. A class-typed parameter is a borrowed `TClass(...)` handle, so this
    # row must pair with its export.
    get_entry = find_row(rows, "wxAcceleratorTable", "GetEntry")
    if get_entry is None:
        print("error: no wxAcceleratorTable::GetEntry row", file=sys.stderr)
        return 1
    if get_entry[5] != "wrapped" or get_entry[4] != "wxAcceleratorTable_GetEntry":
        print(
            f"error: wxAcceleratorTable::GetEntry is {get_entry[5]!r} with export "
            f"{get_entry[4]!r}; a const class-reference parameter must pair as a borrowed "
            "TClass(...) handle",
            file=sys.stderr,
        )
        return 1

    print(
        "OK: wxString "
        f"{string_wrapped}/{string_declared}, wxFrame {frame_wrapped}/{frame_declared}, "
        f"wxTextCtrl {text_wrapped}/{text_declared}, {len(rows)} rows"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
