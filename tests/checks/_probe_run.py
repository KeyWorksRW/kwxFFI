#!/usr/bin/env python3
"""Parent-side probe runner: one child process per case, timeout owned here.

This module must never import ``ctypes`` or load kwxFFI.dll.  This wx Release
build compiles asserts in and its default handler is a blocking
``::MessageBox``; an in-process assert would hang the orchestrator forever with
no output.  Every case therefore runs through ``subprocess.run(timeout=...)``
and only the child ever touches the library.

``run_case`` returns a dict whose ``status`` is one of ``PASS``,
``FAIL_ASSERT``, ``FAIL_CRASH``, ``FAIL_TIMEOUT``, ``FAIL_REPORT`` or ``SKIP``.

Standard library only; Python 3.9+.
"""

from __future__ import annotations

import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
CHILD_SCRIPT = SCRIPT_DIR / "_probe_child.py"

DEFAULT_TIMEOUT = 120.0
SKIP_EXIT_CODE = 78
CHILD_ENVIRONMENT = {
    "WXSUPPRESS_SIZER_FLAGS_CHECK": "1",
    "PYTHONFAULTHANDLER": "1",
    "PYTHONIOENCODING": "utf-8",
    "KWX_PROBE_CHILD": "1",
}
TOOLCHAIN_BIN_FALLBACK = Path("C:/msys64/clang64/bin")


def render_exit_code(exit_code: int) -> str:
    """Render a Windows exit code as an unsigned 32-bit hex string."""
    return f"0x{exit_code & 0xFFFFFFFF:08X}"


def probe_dll_directories(library: Path) -> list[str]:
    """Dependency directories for the child: the library itself and its toolchain."""
    candidates: list[Path] = [Path(library).parent]
    configured = os.environ.get("KWX_PROBE_DLL_DIRS", "")
    for entry in configured.split(os.pathsep):
        if entry:
            candidates.append(Path(entry))
    clang = shutil.which("clang")
    if clang:
        candidates.append(Path(clang).parent)
    candidates.append(TOOLCHAIN_BIN_FALLBACK)

    directories: list[str] = []
    seen: set[str] = set()
    for candidate in candidates:
        try:
            resolved = candidate.resolve()
        except OSError:
            continue
        key = str(resolved).casefold()
        if key in seen or not resolved.is_dir():
            continue
        seen.add(key)
        directories.append(str(resolved))
    return directories


def read_report(report_path: Path) -> dict | None:
    try:
        text = report_path.read_text(encoding="utf-8")
    except OSError:
        return None
    try:
        payload = json.loads(text)
    except json.JSONDecodeError:
        return None
    return payload if isinstance(payload, dict) else None


def read_child_pid(report_path: Path) -> int | None:
    try:
        return int(report_path.with_name(report_path.name + ".pid").read_text(encoding="utf-8").strip())
    except (OSError, ValueError):
        return None


def make_result(
    status: str,
    case_id: str,
    assert_mode: int,
    detail: str,
    asserts: list | None = None,
    exit_code: int | None = None,
    child_pid: int | None = None,
    stdout: str = "",
    stderr: str = "",
) -> dict:
    return {
        "status": status,
        "case": case_id,
        "assert_mode": assert_mode,
        "detail": detail,
        "asserts": list(asserts or []),
        "exit_code": exit_code,
        "child_pid": child_pid,
        "stdout": stdout,
        "stderr": stderr,
    }


def run_case(case: dict, library, root, timeout: float = DEFAULT_TIMEOUT) -> dict:
    """Run one probe case in a fresh child process and classify the outcome."""
    if timeout is None:
        raise ValueError(
            "run_case requires a finite timeout; passing None would put the hang "
            "back in the orchestrating process"
        )
    timeout_seconds = float(timeout)
    case_id = str(case.get("id") or case.get("action") or "case")
    assert_mode = int(case.get("assert_mode", 1))
    library_path = Path(library)
    root_path = Path(root)

    with tempfile.TemporaryDirectory(prefix="kwx_probe_") as temp_directory:
        report_path = Path(temp_directory) / "report.json"
        command = [
            sys.executable,
            str(CHILD_SCRIPT),
            "--library",
            str(library_path),
            "--case",
            json.dumps(case, sort_keys=True),
            "--report",
            str(report_path),
        ]
        for directory in probe_dll_directories(library_path):
            command.extend(["--dll-dir", directory])

        environment = os.environ.copy()
        environment.update(CHILD_ENVIRONMENT)
        try:
            completed = subprocess.run(
                command,
                capture_output=True,
                text=True,
                timeout=timeout_seconds,
                cwd=str(root_path),
                env=environment,
                check=False,
            )
        except subprocess.TimeoutExpired:
            # subprocess.run already killed and reaped the child on timeout.
            return make_result(
                "FAIL_TIMEOUT",
                case_id,
                assert_mode,
                f"child did not finish within {timeout_seconds:g}s",
                child_pid=read_child_pid(report_path),
            )

        child_pid = read_child_pid(report_path)
        report = read_report(report_path)
        exit_code = completed.returncode

        if exit_code == SKIP_EXIT_CODE:
            reason = "assert-control-missing"
            if report is not None and isinstance(report.get("skipped"), str):
                reason = report["skipped"]
            return make_result(
                "SKIP",
                case_id,
                assert_mode,
                reason,
                exit_code=exit_code,
                child_pid=child_pid,
                stdout=completed.stdout,
                stderr=completed.stderr,
            )

        if exit_code != 0:
            return make_result(
                "FAIL_CRASH",
                case_id,
                assert_mode,
                f"child exited with {render_exit_code(exit_code)}",
                exit_code=exit_code,
                child_pid=child_pid,
                stdout=completed.stdout,
                stderr=completed.stderr,
            )

        if report is None:
            return make_result(
                "FAIL_REPORT",
                case_id,
                assert_mode,
                "child exited 0 without a readable JSON report",
                exit_code=exit_code,
                child_pid=child_pid,
                stdout=completed.stdout,
                stderr=completed.stderr,
            )

        asserts = report.get("asserts") or []
        if not isinstance(asserts, list):
            asserts = []
        try:
            report_mode = int(report.get("assert_mode", assert_mode))
        except (TypeError, ValueError):
            report_mode = assert_mode

        if asserts and report_mode == 1:
            return make_result(
                "FAIL_ASSERT",
                case_id,
                report_mode,
                "\n".join(str(line) for line in asserts),
                asserts=asserts,
                exit_code=exit_code,
                child_pid=child_pid,
                stdout=completed.stdout,
                stderr=completed.stderr,
            )

        if asserts:
            return make_result(
                "FAIL_REPORT",
                case_id,
                report_mode,
                "asserts recorded while assert_mode is not 1",
                asserts=asserts,
                exit_code=exit_code,
                child_pid=child_pid,
                stdout=completed.stdout,
                stderr=completed.stderr,
            )

        if report.get("ok") is True:
            return make_result(
                "PASS",
                case_id,
                report_mode,
                str(report.get("detail") or ""),
                exit_code=exit_code,
                child_pid=child_pid,
                stdout=completed.stdout,
                stderr=completed.stderr,
            )

        return make_result(
            "FAIL_REPORT",
            case_id,
            report_mode,
            str(report.get("detail") or "action failed without a detail"),
            exit_code=exit_code,
            child_pid=child_pid,
            stdout=completed.stdout,
            stderr=completed.stderr,
        )
