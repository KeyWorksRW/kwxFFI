#!/usr/bin/env python3
"""Fail when a kwxgen backend wraps less of the FFI surface than TypeScript.

Runs `kwxgen coverage --profile full --require-parity`, which compares every
backend with the TypeScript reference: each TypeScript-wrapped class must be
wrapped (or explicitly consumer-provided) in every other backend, and each
class must expose at least as many valid methods as the parsed model declares,
including mixin methods. Free-function, event, key and constant counts are
checked against the model too.

A second, cheaper assertion pins the gate itself: `coverage --lang typescript
--require-parity` narrows the report to the reference backend, so it has nothing
to compare and must be refused. That form used to exit 0, which made a parity
run capable of passing while verifying nothing; the checker fails if it does
again.

Exit codes: 0 when parity holds, 1 when any backend lags the reference or the
vacuous form is accepted, and 77 when no kwxgen binary is available (CTest
treats 77 as a skip).
"""

from __future__ import annotations

import argparse
import subprocess
import sys
import tempfile
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
DEFAULT_ROOT = SCRIPT_DIR.parent.parent

# Reuse the discovery rules from run_checks.py so both entry points agree on
# which kwxgen binary is "newest".
if str(SCRIPT_DIR.parent) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR.parent))

from run_checks import SKIP_RETURN_CODE, discover_kwxgen


def parse_arguments(argv: list[str] | None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Check that every kwxgen backend covers the TypeScript surface."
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


def vacuous_parity_is_refused(
    kwxgen: Path, headers_dir: Path, defs_file: Path, work_dir: str
) -> str | None:
    """Return an error message when the vacuous parity form is not refused.

    `--lang typescript` narrows the report to the reference backend, so the
    parity gate has nothing to compare. kwxgen must reject that run rather than
    exit 0 having verified nothing; a 0 here means the gate is vacuous again.
    """
    command = [
        str(kwxgen),
        "coverage",
        "--headers",
        str(headers_dir),
        "--defs",
        str(defs_file),
        "--lang",
        "typescript",
        "--require-parity",
    ]
    print(f"running {' '.join(command)}  (cwd: {work_dir})")
    try:
        completed = subprocess.run(command, cwd=work_dir, check=False)
    except OSError as launch_error:
        return f"cannot run {kwxgen}: {launch_error}"
    if completed.returncode == 0:
        return (
            "coverage --lang typescript --require-parity exited 0: the parity gate "
            "compared the TypeScript reference with itself and verified nothing. "
            "kwxgen must refuse a parity run with no subject backend."
        )
    return None


def main(argv: list[str] | None = None) -> int:
    options = parse_arguments(argv)
    root = options.root.resolve()

    kwxgen = discover_kwxgen(root, options.kwxgen)
    if kwxgen is None:
        print("SKIP: no kwxgen binary found; build kwxgen first", file=sys.stderr)
        return SKIP_RETURN_CODE

    headers_dir = root / "include"
    defs_file = root / "src" / "kwx_defs.cpp"
    for required_path in (headers_dir, defs_file):
        if not required_path.exists():
            print(f"error: required input not found at {required_path}", file=sys.stderr)
            return 1

    # kwxFFI/kwxgen.config.json sets `lang: cpp` for `generate-app`, and kwxgen loads
    # that config from the CURRENT DIRECTORY before parsing argv. `cpp` is a host backend
    # with no binding surface, so `coverage` rejects it. Naming a single consumer backend
    # would be worse: `coverage` now ignores a config-file `lang`, and the gate refuses
    # `--lang typescript` outright rather than comparing TypeScript with itself -- the
    # second assertion below pins that refusal. Running from a directory with no
    # kwxgen.config.json and passing no --lang remains the only invocation that parses
    # all six backends and compares them.
    with tempfile.TemporaryDirectory(prefix="kwxffi_binding_coverage_") as work_dir:
        command = [
            str(kwxgen),
            "coverage",
            "--headers",
            str(headers_dir),
            "--defs",
            str(defs_file),
            "--profile",
            "full",
            "--require-parity",
        ]
        print(f"running {' '.join(command)}  (cwd: {work_dir})")
        try:
            completed = subprocess.run(command, cwd=work_dir, check=False)
        except OSError as launch_error:
            print(f"error: cannot run {kwxgen}: {launch_error}", file=sys.stderr)
            return 1
        returncode = completed.returncode

        # Even a passing run proves nothing unless the gate also refuses a report
        # that holds only the reference backend. Check that in the same directory.
        if returncode == 0:
            vacuity_error = vacuous_parity_is_refused(
                kwxgen, headers_dir, defs_file, work_dir
            )
            if vacuity_error is not None:
                print(f"error: {vacuity_error}", file=sys.stderr)
                return 1

    if returncode != 0:
        print(
            f"error: binding coverage parity failed (kwxgen exit {returncode})",
            file=sys.stderr,
        )
        return 1

    return 0


if __name__ == "__main__":
    sys.exit(main())
