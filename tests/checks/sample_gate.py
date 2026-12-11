#!/usr/bin/env python3
"""Per-language sample compile gate (plan §4.4, M4).

Runs the six adapters in `tests/sample_gate/<lang>.json` over a cheap subset of the
wxWidgets samples and requires each adapter to produce a *verdict*:

* exit 0   — the reference compiled: PASS
* exit 1   — the gate ran and found missing symbols / a rejecting compiler: RED
* exit 77  — the adapter printed `SKIP(<toolchain>: ...)`: the toolchain is unavailable

The gate is red by design while Phases 4-8 close the surface gaps, so this check does not
require exit 0 for every language. It fails only when an adapter cannot produce a verdict
at all (a crash, an unrecognised exit code, or a skip with no explanation), and it
separately requires the TypeScript adapter to pass on `minimal` — that single assertion is
what proves the harness itself works. Phase 8 flips `EXPECT_ALL_PASS`.

The Go adapter is the exception to the per-sample model: it builds one package for the
whole `--only-sample` selection and attributes toolchain diagnostics to a sample by the
exact reference filename `sample_gate_<sample>_sample_gate_gen.go` in the raw `go build`
output. That one package is an 18,777-symbol cgo translation whose cold build measured
1,267 s on this machine, so `go` carries its own wall-clock budget in `LANGUAGE_TIMEOUTS`.

`--language` restricts the run to one or more adapters (repeatable).  Each adapter writes
into `.private/sample_gate/<language>`, so a language can be checked in its own process
without disturbing another run; the TypeScript-only harness proof and the receiver-scope
fixtures are skipped when `typescript` is not selected.

`check_reference_identifiers` guards the emitted references against the process locale: a
default-constructed `std::ostringstream` inherits it, and thousands grouping turned
`_gate_drawing_m1,000` into an identifier no backend accepts.  The guard emits the
`drawing` reference for TypeScript, Go and Rust without `--compile` and rejects any
`identifier,123` sequence.

Exit codes: 77 when the sample corpus or kwxgen is unavailable, otherwise 0/1.
"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
DEFAULT_ROOT = SCRIPT_DIR.parent.parent

SKIP_RETURN_CODE = 77

# Cheap, diverse subset.  Every entry is a small sample that exercises at least one frame,
# one sizer and one control, so a real regression in the surface shows up without compiling
# the whole corpus.
CHEAP_SUBSET = (
    "minimal",
    "wrapsizer",
    "caret",
    "erase",
    "splash",
    "font",
    "config",
    "artprov",
)

LANGUAGES = ("typescript", "rust", "go", "julia", "lua", "fortran")

# An adapter that builds one aggregate artifact for the whole selection needs more wall time
# than a per-sample adapter; `run_gate` uses the larger of --timeout and this budget.
LANGUAGE_TIMEOUTS = {"go": 3600}  # one cold cgo build of the generated package measured at 1,267 s

# Phase 8: every adapter must be green over the corpus it runs (the cheap subset by default,
# the full corpus with --full).
EXPECT_ALL_PASS = True

VERDICT_PASS = "PASS"
VERDICT_RED = "RED"
VERDICT_SKIP = "SKIP"


def parse_arguments(argv: list[str] | None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Run the per-language sample compile gate.")
    parser.add_argument(
        "--root",
        type=Path,
        default=DEFAULT_ROOT,
        help="Repository root (default: the parent of this script's directory)",
    )
    parser.add_argument("--kwxgen", required=True, help="Path to the kwxgen executable")
    parser.add_argument(
        "--samples",
        default=None,
        help="Sample corpus root (default: $KWX_SAMPLES, else ../wxSamples/src)",
    )
    parser.add_argument(
        "--timeout",
        type=int,
        default=1800,
        help="Per-language wall-clock budget in seconds (default: 1800)",
    )
    parser.add_argument(
        "--full",
        action="store_true",
        help="Run the full sample corpus (omit --only-sample) instead of the cheap subset",
    )
    parser.add_argument(
        "--language",
        choices=LANGUAGES,
        action="append",
        default=None,
        help="restrict to these languages; repeatable",
    )
    return parser.parse_args(argv)


def resolve_path(root: Path, path: Path) -> Path:
    return path if path.is_absolute() else (root / path).resolve()


def find_samples(root: Path, explicit: str | None) -> Path | None:
    if explicit:
        candidate = resolve_path(root, Path(explicit))
        return candidate if candidate.is_dir() else None
    from_env = os.environ.get("KWX_SAMPLES")
    if from_env:
        candidate = resolve_path(root, Path(from_env))
        if candidate.is_dir():
            return candidate
    for candidate_root in (root.parent, root.parent.parent):
        candidate = (candidate_root / "wxSamples" / "src").resolve()
        if candidate.is_dir():
            return candidate
    return None


def run_gate(
    kwxgen: Path,
    root: Path,
    samples: Path,
    language: str,
    only_sample: str | None,
    timeout: int,
) -> tuple[int, str]:
    command = [
        str(kwxgen),
        "sample-gate",
        "--headers",
        str(root / "include"),
        "--defs",
        str(root / "src" / "kwx_defs.cpp"),
        "--lang",
        language,
        "--samples",
        str(samples),
        "--out",
        str(root / ".private" / "sample_gate" / language),
    ]
    if only_sample is not None:
        command.extend(["--only-sample", only_sample])
    command.append("--compile")
    print(f"--- {language}: {' '.join(command)}")
    budget = max(timeout, LANGUAGE_TIMEOUTS.get(language, 0))
    try:
        completed = subprocess.run(
            command,
            cwd=str(root),
            check=False,
            capture_output=True,
            text=True,
            timeout=budget,
        )
    except subprocess.TimeoutExpired:
        print(f"    timed out after {budget} s", file=sys.stderr)
        return -1, ""
    output = (completed.stdout or "") + (completed.stderr or "")
    tail = "\n".join(line for line in output.splitlines() if line.strip())[-4000:]
    if tail:
        print(tail)
    return completed.returncode, output


def classify(returncode: int, output: str) -> tuple[str, str]:
    if returncode == 0:
        return VERDICT_PASS, ""
    if returncode == 1:
        return VERDICT_RED, ""
    if returncode == SKIP_RETURN_CODE:
        for line in output.splitlines():
            if line.strip().startswith("SKIP("):
                return VERDICT_SKIP, line.strip()
        return VERDICT_SKIP, "SKIP (no explanation printed)"
    return "ERROR", f"unexpected exit code {returncode}"


def check_receiver_scope_fixtures(root: Path, kwxgen: Path, timeout: int) -> list[str]:
    """Pin the gate's lexical and receiver-scoping fixes against two small fixtures.

    Each fixture is scanned without `--compile`, so only the emitted reference is
    inspected. Every file the run emits is read, but token and note assertions apply to
    the per-sample reference only: the tree always contains one binding file per class,
    so a bare `wxButton` test over the whole tree could never pass.

    * `shadow`: an earlier function declares `wxRichTextImage* image`, a later one declares
      `wxImage image` and calls `image.GetType()`. The call must not be attributed to
      wxRichTextImage (the declaration itself is still a demanded class row).
    * `literal`: a `SetStatusText("brace } { ( , wxButton")` call must not leak `wxButton`
      or the literal's punctuation into the scan.
    """
    fixtures_root = root / "tests" / "issue_tests" / "receiver_scope"
    if not fixtures_root.is_dir():
        return [f"receiver-scope fixture directory is missing: {fixtures_root}"]

    problems: list[str] = []
    for name in ("shadow", "literal"):
        out_dir = Path(tempfile.mkdtemp(prefix=f"kwxgen_receiver_scope_{name}_"))
        command = [
            str(kwxgen),
            "sample-gate",
            "--headers",
            str(root / "include"),
            "--defs",
            str(root / "src" / "kwx_defs.cpp"),
            "--lang",
            "typescript",
            "--samples",
            str(fixtures_root),
            "--only-sample",
            name,
            "--out",
            str(out_dir),
        ]
        print(f"--- receiver-scope fixture: {name}")
        try:
            completed = subprocess.run(
                command,
                cwd=str(root),
                check=False,
                capture_output=True,
                text=True,
                timeout=timeout,
            )
        except subprocess.TimeoutExpired:
            problems.append(f"{name}: sample-gate timed out after {timeout} s")
            shutil.rmtree(out_dir, ignore_errors=True)
            continue

        output = (completed.stdout or "") + (completed.stderr or "")
        reference_text = ""
        for path in sorted(out_dir.rglob("*")):
            if not path.is_file():
                continue
            content = path.read_text(encoding="utf-8", errors="replace")
            if path.name == f"sample_gate_{name}.ts":
                reference_text = content

        if completed.returncode not in (0, 1):
            problems.append(f"{name}: sample-gate exited {completed.returncode}")
        if f'reference for sample "{name}"' not in reference_text:
            problems.append(f"{name}: no sample_gate_{name}.ts reference was emitted")

        # A MISSING row in the command output or in this sample's reference is a failure.
        # The generated binding tree is not consulted: its class files contain the word
        # MISSING for unrelated reasons, so only the sample's own reference is meaningful.
        if "MISSING" in output or "MISSING" in reference_text:
            problems.append(f"{name}: a MISSING row was emitted")

        # No receiver-unknown advisory for the `image` call (or anything named sizer).
        for line in reference_text.splitlines():
            if "receiver type unknown" in line and ("GetType" in line or "sizer" in line):
                problems.append(
                    f"{name}: receiver-type-unknown advisory for image/sizer: {line.strip()}"
                )

        if name == "shadow":
            # The earlier wxRichTextImage declaration legitimately demands the class, so the
            # regression is a member call attributed to it, not the class row itself.
            for line in reference_text.splitlines():
                stripped = line.strip()
                if stripped.startswith("// member wxRichTextImage"):
                    problems.append(f"shadow: member attributed to wxRichTextImage: {stripped}")
                if stripped.startswith("declare const _gate_o") and "wxRichTextImage" in stripped:
                    problems.append(f"shadow: receiver typed wxRichTextImage: {stripped}")

        if name == "literal" and "wxButton" in reference_text:
            problems.append("literal: a wxButton token leaked out of the string literal")

        shutil.rmtree(out_dir, ignore_errors=True)

    return problems


def check_reference_identifiers(root: Path, kwxgen: Path, timeout: int) -> list[str]:
    """Reject a locale thousands separator in an emitted reference identifier.

    `kwxgen` installs the user's global locale and a default-constructed stream inherits
    it, so a counter serialised into emitted source can arrive as `_gate_m1,000` — not a
    valid identifier in TypeScript, Go or Rust.  The `drawing` sample demands more than
    999 items, which makes the guard non-vacuous.  No `--compile`: only the text matters.
    """
    samples = find_samples(root, None)
    if samples is None:
        return ["reference-identifier guard: wxWidgets sample corpus not found"]

    problems: list[str] = []
    guarded_languages = (
        ("typescript", (".ts",)),
        ("go", ("_sample_gate_gen.go",)),
        ("rust", (".rs",)),
    )
    for language, suffixes in guarded_languages:
        out_dir = Path(tempfile.mkdtemp(prefix=f"kwxgen_reference_ids_{language}_"))
        command = [
            str(kwxgen),
            "sample-gate",
            "--headers",
            str(root / "include"),
            "--defs",
            str(root / "src" / "kwx_defs.cpp"),
            "--lang",
            language,
            "--samples",
            str(samples),
            "--only-sample",
            "drawing",
            "--out",
            str(out_dir),
        ]
        print(f"--- reference identifiers: {language} --only-sample drawing")
        try:
            completed = subprocess.run(
                command,
                cwd=str(root),
                check=False,
                capture_output=True,
                text=True,
                timeout=timeout,
            )
        except subprocess.TimeoutExpired:
            problems.append(f"{language}: sample-gate timed out after {timeout} s")
            shutil.rmtree(out_dir, ignore_errors=True)
            continue
        if completed.returncode not in (0, 1):
            problems.append(f"{language}: sample-gate exited {completed.returncode}")

        reference_count = 0
        for path in sorted(out_dir.rglob("*")):
            if not path.is_file() or not path.name.startswith("sample_gate_"):
                continue
            if not path.name.endswith(suffixes):
                continue
            reference_count += 1
            text = path.read_text(encoding="utf-8", errors="replace")
            for line_number, line in enumerate(text.splitlines(), start=1):
                if re.search(r"[A-Za-z0-9_],\d{3}\b", line):
                    problems.append(
                        f"{language}: grouped digits in {path.name}:{line_number}: {line.strip()}"
                    )
        if reference_count == 0:
            problems.append(f"{language}: no sample_gate_* reference emitted for drawing")
        shutil.rmtree(out_dir, ignore_errors=True)

    return problems


def main(argv: list[str] | None = None) -> int:
    options = parse_arguments(argv)
    root = options.root.resolve()
    kwxgen = resolve_path(root, Path(options.kwxgen))
    if not kwxgen.is_file():
        print(f"error: kwxgen executable not found at {kwxgen}", file=sys.stderr)
        return 1

    samples = find_samples(root, options.samples)
    if samples is None:
        print(
            "SKIP: wxWidgets sample corpus not found "
            "(set KWX_SAMPLES or check out ../wxSamples/src)",
            file=sys.stderr,
        )
        return SKIP_RETURN_CODE

    subset: str | None = None if options.full else ",".join(CHEAP_SUBSET)
    print(
        f"--- corpus: {'full' if options.full else 'cheap subset (' + subset + ')'}"
    )
    results: list[tuple[str, str, str]] = []
    failures: list[str] = []
    selected = tuple(options.language) if options.language else LANGUAGES

    for language in selected:
        returncode, output = run_gate(kwxgen, root, samples, language, subset, options.timeout)
        verdict, note = classify(returncode, output)
        results.append((language, verdict, note))
        if verdict == "ERROR":
            failures.append(f"{language}: {note}")
        if verdict == VERDICT_SKIP and not note.startswith("SKIP("):
            failures.append(f"{language}: skipped without a SKIP(<toolchain>) line")
        if EXPECT_ALL_PASS and verdict != VERDICT_PASS:
            failures.append(f"{language}: gate is not green ({verdict})")

    # The harness proof: TypeScript must pass on `minimal`.  Without it the checker could be
    # reporting red for a broken adapter instead of a real surface gap.  Both this proof and
    # the receiver-scope fixtures are TypeScript-only, so a run restricted to another
    # language skips them.
    proof_ok = True
    if "typescript" in selected:
        print("--- typescript harness proof: --only-sample minimal")
        proof_code, proof_output = run_gate(
            kwxgen, root, samples, "typescript", "minimal", options.timeout
        )
        proof_ok = proof_code == 0
        if not proof_ok:
            failures.append(
                "typescript adapter does not pass on `minimal` — the harness, not the gate, is broken"
            )
            print("\n".join(proof_output.splitlines()[-10:]), file=sys.stderr)

        failures.extend(check_receiver_scope_fixtures(root, kwxgen, options.timeout))

    failures.extend(check_reference_identifiers(root, kwxgen, options.timeout))

    print()
    width = max(len(language) for language in selected)
    for language, verdict, note in results:
        suffix = f"  {note}" if note else ""
        print(f"{language.ljust(width)}  {verdict}{suffix}")
    if "typescript" in selected:
        print(f"{'minimal/ts'.ljust(width)}  {'PASS' if proof_ok else 'FAIL'}  (harness proof)")

    red = sum(1 for _, verdict, _ in results if verdict == VERDICT_RED)
    passed = sum(1 for _, verdict, _ in results if verdict == VERDICT_PASS)
    skipped = sum(1 for _, verdict, _ in results if verdict == VERDICT_SKIP)
    print(
        f"\n{passed} passed, {red} red (expected while the surface is incomplete), "
        f"{skipped} skipped"
    )

    if failures:
        for failure in failures:
            print(f"FAIL: {failure}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
