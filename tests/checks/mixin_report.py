#!/usr/bin/env python3
"""Validate `kwxgen mixin-report` and pin the mixin-table candidate count (Q3).

`BuildMixinMap` in `kwxgen/src/class_parser.cpp` stays hand-maintained because the wxWidgets
header index is a text index, not a C++ front end. `mixin-report` is the evidence that the
table has not silently drifted: it names the mixin links the headers reach but the model does
not, and the mixin_map names that resolve to no parsed class. This check proves the report
works, that every candidate is internally consistent, and that the candidate set has not
changed without a deliberate review:

* the command exits 0 and is deterministic across two runs;
* `MIXIN-SUMMARY` parses and its counts agree with the emitted lines and the model;
* every candidate consumer is a parsed model class and every candidate mixin is a class with
  `is_mixin`;
* no candidate pair is already linked in `mixin_map`;
* the candidate count equals `EXPECTED_CANDIDATES`. When that fails: review the new
  candidate and decide whether it needs a `BuildMixinMap` link in
  `kwxgen/src/class_parser.cpp`; if it does not, update this constant.

Exit codes: 0 when every assertion holds, 1 on a defect, 77 (CTest SKIP) when kwxgen or the
wxWidgets headers are unavailable.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
DEFAULT_ROOT = SCRIPT_DIR.parent.parent

if str(SCRIPT_DIR.parent) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR.parent))

from run_checks import SKIP_RETURN_CODE, discover_kwxgen

# Two candidates, both reviewed and both deliberately left unlinked by the table.
#
# 1. `wxItemContainer` -> `wxItemContainerImmutable` — a mixin the derived container
#    classes already reach through their real base classes, so linking it would
#    duplicate the model.
# 2. `wxVListBoxComboPopup` -> `wxComboPopup` — the popup that a popup
#    `wxOwnerDrawnComboBox` builds for itself. It is accepted rather than linked for
#    two reasons: linking it would be a functional model change that alters generated
#    bindings in all six consumer repos and the export digest, and the surface a caller
#    actually uses is already wrapped by hand in `include/kwx_combo_extra.h`
#    (`wxVListBoxComboPopup_Create`, `_Append`, `_GetSelection`, `_SetPopupControl`, ...).
#
# Changing this number requires the review the failure message describes.
EXPECTED_CANDIDATES = 2

SUMMARY_PATTERN = re.compile(r"^MIXIN-SUMMARY mixins=(\d+) links=(\d+) candidates=(\d+)$")
CANDIDATE_PREFIX = "MIXIN-CANDIDATE "
PHANTOM_PREFIX = "MIXIN-PHANTOM "


def parse_arguments(argv: list[str] | None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Validate kwxgen mixin-report output and pin its candidate count."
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


def run_tool(command: list[str], root: Path) -> subprocess.CompletedProcess[str] | None:
    print(f"running {' '.join(command)}")
    try:
        return subprocess.run(
            command,
            cwd=str(root),
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
    except OSError as launch_error:
        print(f"error: cannot run {command[0]}: {launch_error}", file=sys.stderr)
        return None


def load_model(kwxgen: Path, root: Path, model_path: Path) -> dict | None:
    """Obtain the model facts from `kwxgen parse`, never by parsing C++ here."""
    command = [
        str(kwxgen),
        "parse",
        "--headers",
        str(root / "include"),
        "--defs",
        str(root / "src" / "kwx_defs.cpp"),
        "--out",
        str(model_path),
    ]
    completed = run_tool(command, root)
    if completed is None:
        return None
    if completed.returncode != 0:
        print(f"error: kwxgen parse failed (exit {completed.returncode})", file=sys.stderr)
        return None
    try:
        return json.loads(model_path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as parse_error:
        print(f"error: cannot read the model JSON: {parse_error}", file=sys.stderr)
        return None


def parse_report(stdout: str) -> tuple[list[tuple[str, str, str]], list[str], dict[str, int]] | None:
    candidates: list[tuple[str, str, str]] = []
    phantoms: list[str] = []
    summary: dict[str, int] = {}
    for line in stdout.splitlines():
        if not line:
            continue
        if line.startswith(CANDIDATE_PREFIX):
            columns = line.split("\t")
            if len(columns) != 3:
                print(f"error: malformed candidate line: {line!r}", file=sys.stderr)
                return None
            consumer = columns[0][len(CANDIDATE_PREFIX):]
            mixin = columns[1]
            location = columns[2]
            header, separator, number = location.rpartition(":")
            if not consumer or not mixin or not separator or not number.isdigit():
                print(f"error: malformed candidate location: {line!r}", file=sys.stderr)
                return None
            candidates.append((consumer, mixin, header))
            continue
        if line.startswith(PHANTOM_PREFIX):
            phantoms.append(line[len(PHANTOM_PREFIX):])
            continue
        match = SUMMARY_PATTERN.match(line)
        if match:
            summary = {
                "mixins": int(match.group(1)),
                "links": int(match.group(2)),
                "candidates": int(match.group(3)),
            }
            continue
        print(f"error: unexpected report line: {line!r}", file=sys.stderr)
        return None

    if not summary:
        print("error: no MIXIN-SUMMARY line in the report", file=sys.stderr)
        return None
    return candidates, phantoms, summary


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

    report_command = [
        str(kwxgen),
        "mixin-report",
        "--headers",
        str(root / "include"),
        "--defs",
        str(root / "src" / "kwx_defs.cpp"),
        "--wx-headers",
        str(wx_headers),
    ]

    with tempfile.TemporaryDirectory(prefix="kwxffi_mixin_report_") as temp_name:
        temp_dir = Path(temp_name)

        first = run_tool(report_command, root)
        if first is None:
            return 1
        if first.returncode != 0:
            print(f"error: mixin-report failed (exit {first.returncode})", file=sys.stderr)
            print(first.stderr, file=sys.stderr)
            return 1

        second = run_tool(report_command, root)
        if second is None:
            return 1
        if second.returncode != 0:
            print(f"error: second mixin-report failed (exit {second.returncode})", file=sys.stderr)
            return 1
        if first.stdout != second.stdout:
            print("error: mixin-report is not deterministic", file=sys.stderr)
            return 1

        model = load_model(kwxgen, root, temp_dir / "model.json")
        if model is None:
            return 1

    parsed = parse_report(first.stdout)
    if parsed is None:
        return 1
    candidates, phantoms, summary = parsed

    if phantoms:
        print(f"error: {len(phantoms)} phantom mixin link(s): {phantoms[:5]}", file=sys.stderr)
        return 1

    classes = {entry["name"]: entry for entry in model["classes"]}
    mixin_classes = {name for name, entry in classes.items() if entry.get("is_mixin")}
    mixin_map = model.get("mixin_map", {})
    link_count = sum(len(mixins) for mixins in mixin_map.values())

    if summary["mixins"] != len(mixin_classes):
        print(
            f"error: summary says {summary['mixins']} mixin classes, the model has "
            f"{len(mixin_classes)}",
            file=sys.stderr,
        )
        return 1
    if summary["links"] != link_count:
        print(
            f"error: summary says {summary['links']} links, mixin_map has {link_count}",
            file=sys.stderr,
        )
        return 1
    if summary["candidates"] != len(candidates):
        print(
            f"error: summary says {summary['candidates']} candidates, {len(candidates)} "
            "MIXIN-CANDIDATE lines were emitted",
            file=sys.stderr,
        )
        return 1

    if candidates != sorted(candidates):
        print("error: MIXIN-CANDIDATE lines are not sorted", file=sys.stderr)
        return 1

    for consumer, mixin, _header in candidates:
        if consumer not in classes:
            print(f"error: candidate consumer {consumer} is not a model class", file=sys.stderr)
            return 1
        if mixin not in classes:
            print(f"error: candidate mixin {mixin} is not a model class", file=sys.stderr)
            return 1
        if mixin not in mixin_classes:
            print(
                f"error: candidate mixin {mixin} (for {consumer}) is not an is_mixin class",
                file=sys.stderr,
            )
            return 1
        if mixin in mixin_map.get(consumer, []):
            print(
                f"error: candidate pair {consumer} -> {mixin} is already linked in mixin_map",
                file=sys.stderr,
            )
            return 1

    if len(candidates) != EXPECTED_CANDIDATES:
        print(
            f"error: {len(candidates)} mixin candidate(s), expected {EXPECTED_CANDIDATES}: "
            "review the new candidate, decide whether it needs a `BuildMixinMap` link in "
            "`kwxgen/src/class_parser.cpp`, then update `EXPECTED_CANDIDATES`",
            file=sys.stderr,
        )
        for consumer, mixin, _header in candidates:
            print(f"  candidate: {consumer} -> {mixin}", file=sys.stderr)
        return 1

    print(
        f"OK: {summary['mixins']} mixins, {summary['links']} links, "
        f"{len(candidates)} candidate(s), no phantoms"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
