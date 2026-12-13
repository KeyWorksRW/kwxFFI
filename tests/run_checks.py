#!/usr/bin/env python3
"""Run the kwxFFI checks without requiring a CMake build.

`--static` runs only the checks that read the source tree: the three
source-tree checkers (the two guard checkers and their signature counterpart),
the C-header includability check, their self-test, the sibling
`app_config` check (which needs no kwxgen binary, only each consumer's
`kwxgen.config.json`) and the hook-signature drift gate (which reads only the
generated corpus and the headers; it exits 77 instead of running when no kwxgen
binary can be found). Without it the cross-language coverage guard, the
export-surface digest and the `deno check` wrapper run too, using the newest
kwxgen binary that can be found under `bin/` or `build/`. The digest check
compares a count and a sha256 hash with `tests/expected/symbols.sha256`, so a
mismatch means the exported FFI surface changed.

`sample_gate` compiles samples in six languages serially and its Go leg alone is
budgeted at 3600 s, so it runs only with `--slow`; a bare run prints that it was
skipped instead of spending hours.

Exit code is 1 when any check failed, 0 otherwise (skips are not failures).
"""

from __future__ import annotations

import argparse
import subprocess
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
DEFAULT_ROOT = SCRIPT_DIR.parent

SKIP_RETURN_CODE = 77

# Ordered by preference: a checked-in release binary first, then test builds.
KWXGEN_GLOBS = (
    "bin/*/kwxgen",
    "bin/*/kwxgen.exe",
    "build/tests/bin/*/kwxgen*",
    "build/**/bin/*/kwxgen*",
)


def discover_kwxgen(root: Path, explicit: str | None) -> Path | None:
    """Return a kwxgen executable path, or None when there is none."""
    if explicit:
        candidate = Path(explicit)
        if not candidate.is_absolute():
            candidate = root / candidate
        if candidate.is_file():
            return candidate.resolve()
        print(f"warning: kwxgen binary not found at {candidate}", file=sys.stderr)
        return None

    found: list[Path] = []
    for pattern in KWXGEN_GLOBS:
        for candidate in root.glob(pattern):
            if candidate.is_file() and candidate.name.startswith("kwxgen"):
                found.append(candidate.resolve())

    if not found:
        return None

    unique = sorted(set(found))
    release_builds = [item for item in unique if "release" in str(item).lower()]
    candidates = release_builds or unique
    return max(candidates, key=lambda item: item.stat().st_mtime)


def run_check(label: str, script: Path, arguments: list[str], root: Path) -> str:
    """Run one checker and return its status line text."""
    if not script.is_file():
        return "SKIP (not implemented yet)"

    command = [sys.executable, str(script), *arguments]
    print(f"--- {label}")
    print(f"    {' '.join(command)}")
    completed = subprocess.run(command, cwd=str(root), check=False)

    if completed.returncode == 0:
        return "PASS"
    if completed.returncode == SKIP_RETURN_CODE:
        return "SKIP (exit 77)"
    return f"FAIL (exit {completed.returncode})"


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Run the kwxFFI source checks.")
    parser.add_argument(
        "--root",
        type=Path,
        default=DEFAULT_ROOT,
        help="Repository root (default: the parent of this script's directory)",
    )
    parser.add_argument(
        "--static",
        action="store_true",
        help="Run only the checks that need no built kwxgen binary",
    )
    parser.add_argument(
        "--slow",
        action="store_true",
        help="Also run the slow checks: sample_gate compiles samples in six languages serially",
    )
    parser.add_argument(
        "--kwxgen",
        default=None,
        help="Path to a kwxgen executable (default: auto-discover under bin/ or build/)",
    )
    options = parser.parse_args(argv)

    root = options.root.resolve()
    checks_dir = SCRIPT_DIR / "checks"

    results: list[tuple[str, str]] = []

    # These read the source tree only, so they run in every mode. app_config belongs
    # here rather than in the kwxgen-only list: it inspects the sibling checkouts'
    # kwxgen.config.json and never invokes kwxgen, so gating it behind a kwxgen binary
    # would report a skip for a check that can always run. A checkout with no sibling
    # present exits 77 (SKIP), which is the same code CTest already honours.
    # hook_signature_coverage likewise reads only the tree; it exits 77 (SKIP) on a
    # machine with no kwxgen binary built, matching binding_coverage.
    for name in (
        "guard_lint",
        "guard_parity",
        "signature_parity",
        "checker_self_test",
        "c_includability",
        "app_config",
        "hook_signature_coverage",
    ):
        status = run_check(name, checks_dir / f"{name}.py", ["--root", str(root)], root)
        results.append((name, status))

    kwxgen = discover_kwxgen(root, options.kwxgen)

    # The backstage-default reproducer reads the generated source (no kwxgen run) and,
    # when a shared library exists, boots one to prove a NULL argument selects the
    # header default. It exits 77 when neither is available, so it runs in every mode.
    status = run_check(
        "backstage_default_args",
        SCRIPT_DIR / "issue_tests" / "verify_backstage_defaults" / "repro.py",
        ["--root", str(root)],
        root,
    )
    results.append(("backstage_default_args", status))

    if options.static:
        print("--- binding_coverage: not run (--static)")
        print("--- export_snapshot: not run (--static)")
        print("--- deno_check: not run (--static)")
        print("--- member_inventory: not run (--static)")
        print("--- sample_gate: not run (--static)")
        print("--- mixin_report: not run (--static)")
        print("--- surface_fidelity: not run (--static)")
        print("--- surface_rules: not run (--static)")
        print("--- surface_manifest: not run (--static)")
    elif kwxgen is None:
        results.append(("binding_coverage", "SKIP (kwxgen binary not found)"))
        results.append(("export_snapshot", "SKIP (kwxgen binary not found)"))
        results.append(("deno_check", "SKIP (kwxgen binary not found)"))
        results.append(("member_inventory", "SKIP (kwxgen binary not found)"))
        if options.slow:
            results.append(("sample_gate", "SKIP (kwxgen binary not found)"))
        else:
            print("--- sample_gate: not run (pass --slow)")
        results.append(("mixin_report", "SKIP (kwxgen binary not found)"))
        results.append(("surface_fidelity", "SKIP (kwxgen binary not found)"))
        results.append(("surface_rules", "SKIP (kwxgen binary not found)"))
        results.append(("surface_manifest", "SKIP (kwxgen binary not found)"))
    else:
        for name in (
            "binding_coverage",
            "export_snapshot",
            "deno_check",
            "member_inventory",
            "mixin_report",
            "surface_fidelity",
            "surface_rules",
            "surface_manifest",
        ):
            status = run_check(
                name,
                checks_dir / f"{name}.py",
                ["--root", str(root), "--kwxgen", str(kwxgen)],
                root,
            )
            results.append((name, status))

        # sample_gate compiles samples in six languages serially; its Go leg alone
        # budgets 3600 s against a measured 1267 s cold cgo build. It is opt-in so a
        # bare `run_checks.py` stays a usable gate.
        if options.slow:
            status = run_check(
                "sample_gate",
                checks_dir / "sample_gate.py",
                ["--root", str(root), "--kwxgen", str(kwxgen)],
                root,
            )
            results.append(("sample_gate", status))
        else:
            print("--- sample_gate: not run (pass --slow)")

    print()
    width = max(len(name) for name, _ in results)
    for name, status in results:
        print(f"{name.ljust(width)}  {status}")

    passed = sum(1 for _, status in results if status == "PASS")
    failed = sum(1 for _, status in results if status.startswith("FAIL"))
    skipped = sum(1 for _, status in results if status.startswith("SKIP"))
    print(f"\n{passed} passed, {failed} failed, {skipped} skipped")

    return 1 if failed > 0 else 0


if __name__ == "__main__":
    sys.exit(main())
