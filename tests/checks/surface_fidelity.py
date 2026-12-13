#!/usr/bin/env python3
"""Phase 7 behaviour probes, executed only through ``_probe_run.run_case``.

This module must never load kwxFFI.dll.  This wx Release build compiles asserts in and its
default handler is a blocking ``::MessageBox``; an in-process call would hang the orchestrator
with no output.  Every case therefore runs in a child process whose hard timeout lives in
``_probe_run``, and only the child ever touches the library.

Two modes, both driven by ``tests/surface/probe_cases.json``:

``--shadow`` runs every case, ignores expected values, and aggregates every recorded assert
into a triage table with columns

    case_id  symbol  file  line  cond  msg  classification

``classification`` is ``expected`` when the case deliberately exercises the wx invariant
(``assert_mode`` 2, which the generator emits only together with a written
``assert_reason``) and ``unclassified`` otherwise.  An ``unclassified`` row is the signal the
triage is incomplete: fix the harness, guard the wrapper, or justify the case — never
suppress globally.

Without ``--shadow`` the module is the behaviour gate: one child process per selected case,
one printed line per ``FAIL_*`` and a final status summary.  ``FAIL_ASSERT``,
``FAIL_CRASH``, ``FAIL_TIMEOUT`` and ``FAIL_REPORT`` fail the gate; ``PASS`` and ``SKIP`` do
not.  Exit 77 means no library was found, or every case skipped because the library predates
assert control (rebuild, do not retry).  ``--report`` writes one aggregate JSON atomically;
without the flag nothing is written, so ``run_checks.py`` leaves the tree clean.

Standard library only; Python 3.9+.
"""

from __future__ import annotations

import argparse
import concurrent.futures
import json
import os
import re
import sys
from pathlib import Path
from typing import Any, Dict, List, Tuple

SCRIPT_DIR = Path(__file__).resolve().parent
DEFAULT_ROOT = SCRIPT_DIR.parent.parent

if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from _probe_actions import ACTIONS, action_names  # noqa: E402
from _probe_run import DEFAULT_TIMEOUT, run_case  # noqa: E402  (after sys.path setup)

# `file:line: func: cond -- msg` — the Phase 1 recorder's line format.  The file component
# may itself contain colons (a Windows drive letter), so the line number anchor is the
# discriminator, not a left-to-right split.
ASSERT_PATTERN = re.compile(
    r"^(?P<file>.+?):(?P<line>\d+): (?P<func>[^:]*): (?P<cond>.*?) -- (?P<msg>.*)$"
)

TSV_COLUMNS = ("case_id", "symbol", "file", "line", "cond", "msg", "classification")

# Preference order for the built library.  The shared Release output is the one the main
# build refreshes; the others are historical layouts kept so an older tree still resolves.
LIBRARY_CANDIDATES = (
    "lib/shared/Release/kwxFFI.dll",
    "lib/Release/kwxFFI.dll",
    "bin/Release/kwxFFI.dll",
    "build/lib/shared/Release/kwxFFI.dll",
)


class ShadowError(Exception):
    """A defect in the corpus or the triage table; never a library failure."""


def parse_arguments(argv: List[str] | None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Run the kwxFFI behaviour probes in child processes (Phase 7)."
    )
    parser.add_argument("--root", type=Path, default=DEFAULT_ROOT, help="Repository root")
    parser.add_argument(
        "--cases",
        type=Path,
        default=None,
        help="Probe corpus (default: <root>/tests/surface/probe_cases.json)",
    )
    parser.add_argument(
        "--library",
        type=Path,
        default=None,
        help="Path to kwxFFI.dll (default: the newest known Release layout)",
    )
    parser.add_argument(
        "--shadow",
        action="store_true",
        help="Shadow mode: ignore expected values and write the assert triage table",
    )
    parser.add_argument(
        "--out",
        type=Path,
        default=None,
        help="Triage table path (default: <root>/.private/resume/p7_asserts.tsv)",
    )
    parser.add_argument(
        "--timeout",
        type=float,
        default=DEFAULT_TIMEOUT,
        help=f"Per-case hard timeout in seconds (default: {DEFAULT_TIMEOUT:g})",
    )
    parser.add_argument(
        "--jobs",
        type=int,
        default=4,
        help="Cases to run concurrently; each case is its own child process (default: 4)",
    )
    parser.add_argument(
        "--filter",
        default="",
        help="Only run cases whose id contains this substring (triage aid)",
    )
    parser.add_argument(
        "--limit",
        type=int,
        default=0,
        help="Run at most this many cases after --filter (0 means no limit)",
    )
    parser.add_argument(
        "--report",
        type=Path,
        default=None,
        help="Write the aggregate gate report JSON here (default: write nothing)",
    )
    # run_checks.py appends --kwxgen to every registered check.  This check needs no
    # generator, so the flag is accepted and ignored; an unknown argument would make
    # argparse exit 2 and the check would read as FAIL.
    parser.add_argument(
        "--kwxgen",
        default=None,
        help="Ignored; accepted so run_checks.py can pass it to every check",
    )
    return parser.parse_args(argv)


def discover_library(root: Path) -> Path | None:
    for relative in LIBRARY_CANDIDATES:
        candidate = root / relative
        if candidate.is_file():
            return candidate
    return None


def load_cases(path: Path) -> List[Dict[str, Any]]:
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except OSError as read_error:
        raise ShadowError(f"cannot read the probe corpus {path}: {read_error}") from None
    except ValueError as parse_error:
        raise ShadowError(f"the probe corpus {path} is not valid JSON: {parse_error}") from None
    if not isinstance(payload, dict):
        raise ShadowError(f"the probe corpus {path} is not a JSON object")
    cases = payload.get("cases")
    if not isinstance(cases, list):
        raise ShadowError(f"the probe corpus {path} has no 'cases' array")
    for case in cases:
        if not isinstance(case, dict) or not case.get("id") or not case.get("action"):
            raise ShadowError(f"the probe corpus {path} carries a malformed case: {case!r}")
    return cases


def select_cases(cases: List[Dict[str, Any]], contains: str, limit: int) -> List[Dict[str, Any]]:
    selected = [case for case in cases if not contains or contains in str(case["id"])]
    if limit > 0:
        selected = selected[:limit]
    return selected


def case_symbol(case: Dict[str, Any]) -> str:
    probe = case.get("probe") or {}
    symbol = probe.get("symbol")
    if isinstance(symbol, str) and symbol:
        return symbol
    create = case.get("create") or {}
    symbol = create.get("symbol")
    return symbol if isinstance(symbol, str) else ""


def clean_field(value: Any) -> str:
    """A TSV field must stay on one line and must not contain a tab."""
    return str(value).replace("\t", " ").replace("\r", " ").replace("\n", " ").strip()


def record_assert(case: Dict[str, Any], line: str) -> Dict[str, str]:
    parsed = ASSERT_PATTERN.match(line.strip())
    expected = int(case.get("assert_mode", 1)) == 2
    if parsed is None:
        return {
            "case_id": str(case["id"]),
            "symbol": case_symbol(case),
            "file": "",
            "line": "",
            "cond": "",
            "msg": line.strip(),
            "classification": "expected" if expected else "unclassified",
        }
    return {
        "case_id": str(case["id"]),
        "symbol": case_symbol(case),
        "file": parsed.group("file"),
        "line": parsed.group("line"),
        "cond": parsed.group("cond"),
        "msg": parsed.group("msg"),
        "classification": "expected" if expected else "unclassified",
    }


def run_cases(
    cases: List[Dict[str, Any]],
    library: Path,
    root: Path,
    timeout: float,
    jobs: int,
) -> List[Tuple[Dict[str, Any], Dict[str, Any]]]:
    """Run every case through the child runner; return (case, outcome) pairs, id-sorted."""
    results: List[Tuple[Dict[str, Any], Dict[str, Any]]] = []
    workers = max(1, jobs)
    with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as pool:
        submitted = {
            pool.submit(run_case, case, library, root, timeout): case for case in cases
        }
        for future in concurrent.futures.as_completed(submitted):
            case = submitted[future]
            try:
                outcome = future.result()
            except Exception as run_error:  # noqa: BLE001 - a driver defect is reported, not hidden
                raise ShadowError(f"{case['id']}: probe driver failed: {run_error}") from None
            results.append((case, outcome))
    results.sort(key=lambda entry: str(entry[0]["id"]))
    return results


def collect_shadow_rows(
    cases: List[Dict[str, Any]],
    library: Path,
    root: Path,
    timeout: float,
    jobs: int,
) -> Tuple[List[Dict[str, str]], List[Tuple[Dict[str, Any], Dict[str, Any]]]]:
    """Run every case and return its assert rows plus the per-case results, id-sorted."""
    results = run_cases(cases, library, root, timeout, jobs)

    rows: List[Dict[str, str]] = []
    for case, outcome in results:
        for line in outcome.get("asserts") or []:
            rows.append(record_assert(case, str(line)))
    return rows, results


def aggregate_rows(rows: List[Dict[str, str]]) -> List[Dict[str, str]]:
    """One row per distinct (file, line, cond), classified exactly once.

    A distinct assert is ``expected`` only when every case that raised it is a justified
    mode-2 case; a single mode-1 occurrence makes the assert ``unclassified`` and blocks the
    triage from closing.
    """
    groups: Dict[Tuple[str, str, str], List[Dict[str, str]]] = {}
    for row in rows:
        key = (row["file"], row["line"], row["cond"])
        groups.setdefault(key, []).append(row)

    aggregated: List[Dict[str, str]] = []
    for key in sorted(groups):
        occurrences = sorted(groups[key], key=lambda item: item["case_id"])
        first = dict(occurrences[0])
        expected = all(item["classification"] == "expected" for item in occurrences)
        first["classification"] = "expected" if expected else "unclassified"
        first["msg"] = first["msg"] or occurrences[0]["msg"]
        aggregated.append(first)
    return aggregated


def write_tsv(path: Path, rows: List[Dict[str, str]]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    lines = ["\t".join(TSV_COLUMNS)]
    for row in rows:
        lines.append("\t".join(clean_field(row.get(column, "")) for column in TSV_COLUMNS))
    path.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def report_status_counts(results: List[Tuple[Dict[str, Any], Dict[str, Any]]]) -> None:
    counts: Dict[str, int] = {}
    for _case, outcome in results:
        status = str(outcome.get("status", "UNKNOWN"))
        counts[status] = counts.get(status, 0) + 1
    print("status counts:")
    for status in sorted(counts):
        print(f"  {status:<14} {counts[status]}")

    failures = [
        (case, outcome)
        for case, outcome in results
        if str(outcome.get("status")) not in ("PASS", "SKIP")
    ]
    if failures:
        print(f"non-PASS cases ({len(failures)}; first 20):")
        for case, outcome in failures[:20]:
            detail = str(outcome.get("detail", "")).splitlines()
            first_line = detail[0] if detail else ""
            print(f"  {outcome.get('status'):<12} {case['id']}: {first_line}")


def run_shadow(options: argparse.Namespace, root: Path) -> int:
    cases_path = options.cases or (root / "tests" / "surface" / "probe_cases.json")
    out_path = options.out or (root / ".private" / "resume" / "p7_asserts.tsv")

    library = options.library
    if library is None:
        library = discover_library(root)
    if library is None:
        print(
            "SKIP: no kwxFFI library found; build the Release library first",
            file=sys.stderr,
        )
        return 77
    if not Path(library).is_file():
        raise ShadowError(f"the library {library} does not exist")

    cases = select_cases(load_cases(cases_path), options.filter, options.limit)
    if not cases:
        raise ShadowError("no probe cases selected")
    unknown_actions = sorted({str(case["action"]) for case in cases} - set(ACTIONS))
    if unknown_actions:
        raise ShadowError(
            "probe corpus uses actions the shared vocabulary does not define: "
            f"{', '.join(unknown_actions)} (known: {', '.join(action_names())})"
        )

    print(f"shadow: {len(cases)} case(s) on {Path(library).name}")
    rows, results = collect_shadow_rows(cases, Path(library), root, options.timeout, options.jobs)
    aggregated = aggregate_rows(rows)
    write_tsv(out_path, aggregated)

    report_status_counts(results)

    unclassified = [row for row in aggregated if row["classification"] != "expected"]
    print(f"asserts: {len(rows)} occurrence(s), {len(aggregated)} distinct")
    print(f"triage table: {out_path}")
    for row in aggregated:
        print(f"  {row['classification']:<13} {row['file']}:{row['line']} {row['cond']}"
              f"  [{row['case_id']}]")
    if unclassified:
        print(
            f"TRIAGE INCOMPLETE: {len(unclassified)} distinct assert(s) are unclassified",
            file=sys.stderr,
        )
        return 1
    print("TRIAGE COMPLETE: every recorded assert is a justified mode-2 invariant")
    return 0


FAILURE_STATUSES = ("FAIL_ASSERT", "FAIL_CRASH", "FAIL_TIMEOUT", "FAIL_REPORT")


def status_counts(results: List[Tuple[Dict[str, Any], Dict[str, Any]]]) -> Dict[str, int]:
    counts: Dict[str, int] = {}
    for _case, outcome in results:
        status = str(outcome.get("status", "UNKNOWN"))
        counts[status] = counts.get(status, 0) + 1
    return counts


def gate_failures(
    results: List[Tuple[Dict[str, Any], Dict[str, Any]]],
) -> List[Tuple[Dict[str, Any], Dict[str, Any]]]:
    return [
        (case, outcome)
        for case, outcome in results
        if str(outcome.get("status")) in FAILURE_STATUSES
    ]


def write_report_atomically(path: Path, payload: Dict[str, Any]) -> None:
    """Write the aggregate report through a temp file so a reader never sees half of it."""
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    with open(temporary, "w", encoding="utf-8", newline="\n") as handle:
        json.dump(payload, handle, indent=2, sort_keys=True)
        handle.write("\n")
        handle.flush()
        os.fsync(handle.fileno())
    os.replace(temporary, path)


def build_report(
    results: List[Tuple[Dict[str, Any], Dict[str, Any]]],
) -> Dict[str, Any]:
    cases: List[Dict[str, Any]] = []
    for case, outcome in results:
        cases.append(
            {
                "id": str(case["id"]),
                "class": str(case.get("class", "")),
                "action": str(case.get("action", "")),
                "status": str(outcome.get("status", "UNKNOWN")),
                "assert_mode": int(outcome.get("assert_mode", 1)),
                "exit_code": outcome.get("exit_code"),
                "asserts": [str(line) for line in (outcome.get("asserts") or [])],
                "detail": str(outcome.get("detail", "")),
            }
        )
    failures = [
        {
            "id": str(case["id"]),
            "status": str(outcome.get("status")),
            "detail": str(outcome.get("detail", "")),
        }
        for case, outcome in gate_failures(results)
    ]
    return {"cases": cases, "counts": status_counts(results), "failures": failures}


def run_gate(options: argparse.Namespace, root: Path) -> int:
    """Run every selected case once in a child and fail on any ``FAIL_*`` status."""
    cases_path = options.cases or (root / "tests" / "surface" / "probe_cases.json")

    library = options.library
    if library is None:
        library = discover_library(root)
    if library is None:
        print(
            "SKIP: no kwxFFI library found; build the Release library first",
            file=sys.stderr,
        )
        return 77
    if not Path(library).is_file():
        raise ShadowError(f"the library {library} does not exist")

    cases = select_cases(load_cases(cases_path), options.filter, options.limit)
    if not cases:
        raise ShadowError("no probe cases selected")
    unknown_actions = sorted({str(case["action"]) for case in cases} - set(ACTIONS))
    if unknown_actions:
        raise ShadowError(
            "probe corpus uses actions the shared vocabulary does not define: "
            f"{', '.join(unknown_actions)} (known: {', '.join(action_names())})"
        )

    print(f"probes: {len(cases)} case(s) on {Path(library).name}")
    results = run_cases(cases, Path(library), root, options.timeout, options.jobs)

    failures = gate_failures(results)
    for case, outcome in failures:
        detail = str(outcome.get("detail", "")).splitlines()
        first_line = detail[0] if detail else ""
        print(f"{outcome.get('status'):<12} {case['id']}: {first_line}")

    counts = status_counts(results)
    summary = ", ".join(f"{status} {counts[status]}" for status in sorted(counts))
    print(f"summary: {summary}")

    if options.report is not None:
        write_report_atomically(options.report, build_report(results))
        print(f"report: {options.report}")

    if failures:
        print(f"FAIL: {len(failures)} case(s) did not pass", file=sys.stderr)
        return 1

    skipped = counts.get("SKIP", 0)
    if counts.get("PASS", 0) == 0 and skipped > 0:
        print(
            "SKIP: every case skipped; the library predates assert control -- rebuild it",
            file=sys.stderr,
        )
        return 77
    if skipped:
        print(f"note: {skipped} case(s) skipped (library predates assert control; rebuild)")
    print("PASS: every probe case passed or skipped")
    return 0


def main(argv: List[str] | None = None) -> int:
    options = parse_arguments(argv)
    root = options.root.resolve()
    try:
        if options.shadow:
            return run_shadow(options, root)
        return run_gate(options, root)
    except ShadowError as shadow_error:
        print(f"error: {shadow_error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
