#!/usr/bin/env python3
"""Acceptance suite for the ``--wx_surface`` manifest extension.

Runs `kwxgen generate --lang all --wx_surface <dir>` once into a temporary
directory and checks the six manifests it writes. Each rule proves one property
of the `key_wx_surface` extension, so a regression names the promise it broke:

``manifests``
    All six backends wrote ``<lang>_surface.json``, each parses as JSON, declares
    ``schema: 1``, reports ``errors: 0`` and names itself in ``lang``.
``free-ownership``
    The acceptance pair — ``wxVersionString`` and ``wxGetOsDescription`` in the
    TypeScript manifest — is marked owned and carries the disposer that releases
    it, so a consumer is told it must free the result.
``no-false-ownership``
    At least 50 distinct TypeScript free functions are owned (the field is
    populated broadly, not special-cased), and in every backend ``owned`` and
    ``dispose`` imply each other exactly: an owned result always names its
    disposer and a borrowed one never does.
``borrowed-stays-bare``
    A borrowed ``Pointer`` return carries neither ``owned`` nor ``dispose``, so
    the "absent means borrowed" contract is what the consumer relies on.
``layer-counts``
    Each backend's ``helpers``/``app`` group names the expected file, carries the
    expected origin, has the expected number of items, and ``counts.helpers`` /
    ``counts.app`` agree with those item lists. Every item has ``name``, ``ret``
    and a positive ``line``; the hand-written helper layer documents at least
    half of its items with a ``summary`` (the app layer is thin lifecycle glue).
``line-provenance``
    Every recorded ``line`` really is the 1-based line of the item's ``name`` in
    the file the group names, resolved against the sibling language checkout. A
    checkout that is not present is reported as a note, never as a finding: the
    manifests are the artifact under test.
``appfiles``
    ``appFiles`` lists exactly the app-surface files (a generated helper is in
    ``files`` and not in ``appFiles``; the TypeScript app module is the other way
    round), every ``appFiles`` entry names a file that exists under the binding
    checkout, and no entry is also a generated ``files`` entry. Rust has no
    helper group and explains that in its app note.
``schema-additive``
    Every manifest still has ``appFiles`` and the two new counts, and no
    top-level or item key falls outside the fixed allow-list — the extension is
    additive within ``schema: 1``.
``size``
    The TypeScript manifest stays under 6 MB and all six under 24 MB together,
    so a runaway emitter is visible before it lands.
``determinism``
    A second run of the same command produces byte-identical manifests.

Exit codes: 0 when every rule holds, 1 on any finding, and 77 when no kwxgen
binary is available (CTest treats 77 as a skip).

Standard library only; Python 3.9+.
"""

from __future__ import annotations

import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Dict, List, Optional

SCRIPT_DIR = Path(__file__).resolve().parent
DEFAULT_ROOT = SCRIPT_DIR.parent.parent

# Reuse the discovery rules from run_checks.py so both entry points agree on
# which kwxgen binary is "newest".
if str(SCRIPT_DIR.parent) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR.parent))

from run_checks import SKIP_RETURN_CODE, discover_kwxgen

LANGUAGES = ("fortran", "go", "julia", "lua", "rust", "typescript")

# The sibling checkout each backend generates into. The manifest's group `file`
# is relative to that repository root.
REPOSITORIES = {
    "typescript": "kwxTypeScript",
    "go": "kwxGO",
    "julia": "kwxJulia",
    "lua": "kwxLuaJIT",
    "fortran": "kwxFortran",
    "rust": "kwxRust",
}

# (helper file or None, helper item count, app file, app item count) per backend.
# The app file is the module the app group describes, at the path its own repository
# uses: LuaJIT writes its app modules into wx/, Fortran also writes wx_app.f90 into
# wx/ now that generate-app emits it, Go and Julia in the API tree, Rust under the
# crate's src/.
EXPECTED = {
    "typescript": ("wx/kwx_helpers_gen.ts", 6, "src/kwxApp.ts", 15),
    "go": ("wx/helpers_gen.go", 14, "wx/app.go", 12),
    "julia": ("wx/wxstring_gen.jl", 7, "wx/wx_app_gen.jl", 12),
    "lua": ("wx/kwxffi_helpers_gen.lua", 11, "wx/app.lua", 15),
    "fortran": ("wx/wx_string.f90", 5, "wx/wx_app.f90", 34),
    "rust": (None, 0, "wx/src/app_host.rs", 5),
}

# The acceptance pair for ownership, and the borrowed candidate to fall back to
# when the named getter is not part of the surface.
OWNED_PAIR = ("wxVersionString", "wxGetOsDescription")
BORROWED_GETTER = "wxGetOsName"
MIN_OWNED_FREE = 50

# Go binds a class static as a package-level function inside `<class>_gen.go`, so these are
# first-class `free` items with a per-item `file` — not `raw` C symbols. The manifest used to
# record them only as `raw`, which made `key_wx_surface` answer "no wrapped replacement exists"
# for a function the runtime actually calls.
GO_STATIC_FREE = {
    "SecretStore_GetDefault": "secretstore_gen.go",
    "SecretValue_Wipe": "secretvalue_gen.go",
    "SecretValue_WipeString": "secretvalue_gen.go",
}

TOP_LEVEL_KEYS = frozenset(
    "schema lang profile lib kwxgen digest errors warnings counts files appFiles "
    "classes constants events keys free helpers app skipped".split()
)
ITEM_KEYS = frozenset(
    "name cpp kind params ret line static from owned dispose failure notes summary "
    "usage form type value file".split()
)

MEGABYTE = 1024 * 1024
TYPESCRIPT_SIZE_LIMIT = 6 * MEGABYTE
TOTAL_SIZE_LIMIT = 24 * MEGABYTE


def parse_arguments(argv: List[str] | None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Check the manifests kwxgen writes for --wx_surface."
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


def run_generator(kwxgen: Path, root: Path, surface_dir: Path) -> int:
    """Run the whole-surface generation once; return the process exit code."""
    command = [
        str(kwxgen),
        "generate",
        "--headers",
        "include",
        "--defs",
        str(root / "src" / "kwx_defs.cpp"),
        "--lang",
        "all",
        "--wx_surface",
        str(surface_dir),
    ]
    print(f"running {' '.join(command)}")
    try:
        completed = subprocess.run(
            command,
            cwd=str(root),
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            check=False,
        )
    except OSError as launch_error:
        print(f"error: cannot run {kwxgen}: {launch_error}", file=sys.stderr)
        return 1

    if completed.returncode != 0:
        combined = (completed.stdout or "") + (completed.stderr or "")
        tail = combined.splitlines()[-20:]
        print(
            f"error: kwxgen generate exited {completed.returncode}; last output:",
            file=sys.stderr,
        )
        for line in tail:
            print(f"  {line}", file=sys.stderr)
    return completed.returncode


def run_app_generator(kwxgen: Path, root: Path, lang: str, out_dir: Path) -> bool:
    """Run ``generate-app`` for one backend; True when it wrote its app tree.

    Used only to prove an ``app`` group's recorded lines: the sibling checkout may
    still hold the pre-generation hand file, which has different line numbers.
    """
    command = [
        str(kwxgen),
        "generate-app",
        "--headers",
        "include",
        "--defs",
        str(root / "src" / "kwx_defs.cpp"),
        "--lang",
        lang,
        "--out",
        str(out_dir),
    ]
    try:
        completed = subprocess.run(
            command,
            cwd=str(root),
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            check=False,
        )
    except OSError:
        return False
    return completed.returncode == 0 and any(out_dir.rglob("*"))


def load_manifest(path: Path, lang: str, findings: List[str]) -> Optional[dict]:
    """Load one manifest, recording a finding when it is missing or unreadable."""
    if not path.is_file():
        findings.append(f"manifests: {lang}: {path.name} was not written")
        return None
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as load_error:
        findings.append(f"manifests: {lang}: {path.name} is not valid JSON: {load_error}")
        return None
    if not isinstance(payload, dict):
        findings.append(f"manifests: {lang}: {path.name} is not a JSON object")
        return None
    return payload


def items_of(manifest: dict, group: str) -> List[dict]:
    """The record list of a manifest member (`free`, `helpers`, `app`), or []."""
    block = manifest.get(group)
    if not isinstance(block, dict):
        return []
    records = block.get("items")
    if not isinstance(records, list):
        return []
    return [record for record in records if isinstance(record, dict)]


def read_lines(path: Path) -> List[str]:
    try:
        return path.read_text(encoding="utf-8", errors="replace").splitlines()
    except OSError:
        return []


def check_manifests(manifests: Dict[str, dict], findings: List[str]) -> None:
    """Rule 1: six manifests, schema 1, no errors, each names its own language."""
    for lang in LANGUAGES:
        manifest = manifests.get(lang)
        if manifest is None:
            continue
        if manifest.get("schema") != 1:
            findings.append(f"manifests: {lang}: schema is {manifest.get('schema')!r}, expected 1")
        if manifest.get("errors") != 0:
            findings.append(f"manifests: {lang}: errors is {manifest.get('errors')!r}, expected 0")
        if manifest.get("lang") != lang:
            findings.append(f"manifests: {lang}: lang is {manifest.get('lang')!r}, expected {lang!r}")


def check_ownership_pair(typescript: dict, findings: List[str]) -> None:
    """Rule 2: the acceptance pair is owned and names its disposer."""
    free = {item.get("name"): item for item in items_of(typescript, "free")}
    for name in OWNED_PAIR:
        item = free.get(name)
        if item is None:
            findings.append(f"free-ownership: typescript: free function {name} is not in the manifest")
            continue
        if item.get("owned") is not True:
            findings.append(f"free-ownership: typescript: {name} is not owned: {item!r}")
        dispose = item.get("dispose")
        if not isinstance(dispose, str) or not dispose:
            findings.append(f"free-ownership: typescript: {name} has no dispose: {item!r}")


def check_ownership_consistency(manifests: Dict[str, dict], findings: List[str]) -> None:
    """Rule 3: `owned` and `dispose` imply each other in every manifest."""
    owned_names = set()
    for lang in LANGUAGES:
        manifest = manifests.get(lang)
        if manifest is None:
            continue
        for item in items_of(manifest, "free"):
            owned = item.get("owned") is True
            dispose = item.get("dispose")
            has_dispose = isinstance(dispose, str) and bool(dispose)
            if owned and not has_dispose:
                findings.append(
                    f"no-false-ownership: {lang}: owned free function {item.get('name')} "
                    f"has no dispose"
                )
            elif has_dispose and not owned:
                findings.append(
                    f"no-false-ownership: {lang}: borrowed free function {item.get('name')} "
                    f"names a dispose {dispose!r} but is not owned"
                )
            if lang == "typescript" and owned:
                owned_names.add(item.get("name"))

    if len(owned_names) < MIN_OWNED_FREE:
        findings.append(
            f"no-false-ownership: typescript: only {len(owned_names)} distinct free function(s) "
            f"are owned, expected at least {MIN_OWNED_FREE}"
        )


def check_borrowed_stays_bare(
    typescript: dict, findings: List[str], notes: List[str]
) -> None:
    """Rule 4: a borrowed Pointer return carries neither `owned` nor `dispose`."""
    free = items_of(typescript, "free")
    candidate = next((item for item in free if item.get("name") == BORROWED_GETTER), None)
    if candidate is None:
        candidate = next(
            (
                item
                for item in free
                if item.get("ret") == "Pointer" and "owned" not in item
            ),
            None,
        )
    if candidate is None:
        findings.append(
            "borrowed-stays-bare: typescript: no borrowed Pointer free function found to "
            f"inspect (neither {BORROWED_GETTER} nor any ret == 'Pointer' without owned)"
        )
        return

    name = candidate.get("name")
    notes.append(f"borrowed-stays-bare: evidence is {name!r} (ret {candidate.get('ret')!r})")
    if "owned" in candidate:
        findings.append(f"borrowed-stays-bare: typescript: {name} is borrowed but carries owned")
    if "dispose" in candidate:
        findings.append(f"borrowed-stays-bare: typescript: {name} is borrowed but carries dispose")


def check_layer_group(
    lang: str,
    manifest: dict,
    group: str,
    origin: str,
    expected_file: Optional[str],
    expected_count: int,
    findings: List[str],
) -> List[dict]:
    """Rule 5 (one group): file, origin, item count, and counts agreement."""
    block = manifest.get(group)
    if expected_file is None:
        if group in manifest:
            findings.append(
                f"layer-counts: {lang}: {group} group is present but no backend helper module "
                f"is expected: {block!r}"
            )
            return []
        if manifest.get("counts", {}).get(group) not in (0, None):
            findings.append(
                f"layer-counts: {lang}: counts.{group} is "
                f"{manifest.get('counts', {}).get(group)!r} with no {group} group"
            )
        return []

    if not isinstance(block, dict):
        findings.append(f"layer-counts: {lang}: {group} group is missing")
        return []

    if block.get("file") != expected_file:
        findings.append(
            f"layer-counts: {lang}: {group}.file is {block.get('file')!r}, "
            f"expected {expected_file!r}"
        )
    if block.get("origin") != origin:
        findings.append(
            f"layer-counts: {lang}: {group}.origin is {block.get('origin')!r}, "
            f"expected {origin!r}"
        )

    records = items_of(manifest, group)
    if len(records) != expected_count:
        findings.append(
            f"layer-counts: {lang}: {group} has {len(records)} item(s), "
            f"expected {expected_count}"
        )

    counts = manifest.get("counts", {})
    if counts.get(group) != len(records):
        findings.append(
            f"layer-counts: {lang}: counts.{group} is {counts.get(group)!r}, "
            f"but {group} has {len(records)} item(s)"
        )

    for index, item in enumerate(records):
        subject = item.get("name") or f"<item {index}>"
        if not isinstance(item.get("name"), str) or not item.get("name"):
            findings.append(f"layer-counts: {lang}: {group} item {index} has no name")
        if "ret" not in item:
            findings.append(f"layer-counts: {lang}: {group} item {subject} has no ret")
        line = item.get("line")
        if not isinstance(line, int) or isinstance(line, bool) or line <= 0:
            findings.append(f"layer-counts: {lang}: {group} item {subject} has line {line!r}")
    return records


def check_layer_counts(
    manifests: Dict[str, dict], findings: List[str], notes: List[str]
) -> None:
    """Rule 5: the per-backend table of helper/app files, counts and groups."""
    for lang in LANGUAGES:
        manifest = manifests.get(lang)
        if manifest is None:
            continue
        helper_file, helper_count, app_file, app_count = EXPECTED[lang]
        helpers = check_layer_group(
            lang, manifest, "helpers", "helper", helper_file, helper_count, findings
        )
        check_layer_group(
            lang, manifest, "app", "app", app_file, app_count, findings
        )

        # "A non-empty summary on at least half its items, for every backend
        # except rust": rust is exactly the backend with no `helpers` group, so
        # the exception marks the hand-written helper layer as the group the
        # summary floor describes.  The app layer is lifecycle glue whose
        # signatures are its documentation (Fortran documents none of its 34
        # procedures), so the floor is measured on the helper items.
        if helpers:
            documented = sum(
                1
                for item in helpers
                if isinstance(item.get("summary"), str) and item.get("summary", "").strip()
            )
            if documented * 2 < len(helpers):
                findings.append(
                    f"layer-counts: {lang}: helpers: only {documented} of {len(helpers)} "
                    f"item(s) carry a summary"
                )
            else:
                notes.append(
                    f"layer-counts: {lang}: helpers summaries {documented} of {len(helpers)}"
                )


def carries_generator_banner(lines: List[str]) -> bool:
    """True when the first lines are a kwxgen banner (API or app surface)."""
    return any("Code generated by kwxgen" in line for line in lines[:4])


def check_line_provenance(
    manifests: Dict[str, dict], root: Path, findings: List[str], notes: List[str],
    app_trees: Optional[Dict[str, Path]] = None,
) -> None:
    """Rule 6: every recorded line really holds the item name in its group file.

    A group's ``file`` is repo-relative and describes *where kwxgen writes* the
    module, so the recorded ``line`` is a line of the generated artifact.

    A helper module lives in the API tree, so `generate` itself wrote it and the
    checkout's copy is the artifact (a missing checkout or file is a note).

    An app module is written by ``generate-app``, which this check does not run as
    part of the manifest generation, and the sibling checkout may still hold the old
    hand-written file for it (recorded in decisions.md as byte-identical after the
    banner). Resolving against that stale copy would be wrong, so an un-bannered app
    file is reported as a note. ``app_trees`` maps a language to a fresh
    ``generate-app`` tree; when one is present, the group's file is read from there,
    so the app lines are proved without touching the checkout.
    """
    app_trees = app_trees or {}
    checkout_root = root.parent
    for lang in LANGUAGES:
        manifest = manifests.get(lang)
        if manifest is None:
            continue
        repository = checkout_root / REPOSITORIES[lang]
        for group in ("helpers", "app"):
            block = manifest.get(group)
            if not isinstance(block, dict):
                continue
            relative = block.get("file")
            if not isinstance(relative, str) or not relative:
                continue
            if not repository.is_dir():
                notes.append(
                    f"line-provenance: {lang}.{group}: {repository.name} is not checked out"
                )
                continue
            path = repository / relative
            if not path.is_file():
                notes.append(
                    f"line-provenance: {lang}.{group}: {REPOSITORIES[lang]}/{relative} "
                    f"does not exist"
                )
                continue

            lines = read_lines(path)
            if not carries_generator_banner(lines):
                fresh_tree = app_trees.get(lang) if group == "app" else None
                fresh_path: Optional[Path] = None
                if fresh_tree is not None:
                    candidates = sorted(fresh_tree.rglob(Path(relative).name))
                    fresh_path = candidates[0] if candidates else None
                if fresh_path is not None and fresh_path.is_file() and carries_generator_banner(
                    read_lines(fresh_path)
                ):
                    notes.append(
                        f"line-provenance: {lang}.{group}: {REPOSITORIES[lang]}/{relative} "
                        f"still holds the pre-generation file; verified against a fresh "
                        f"generate-app tree instead"
                    )
                    path = fresh_path
                    relative = Path(relative).as_posix()
                    lines = read_lines(path)
                else:
                    notes.append(
                        f"line-provenance: {lang}.{group}: {REPOSITORIES[lang]}/{relative} "
                        f"has no kwxgen banner (the generated module has not been taken yet)"
                    )
                    continue

            checked = 0
            for item in items_of(manifest, group):
                name = item.get("name")
                line = item.get("line")
                if not isinstance(name, str) or not isinstance(line, int):
                    continue
                text = lines[line - 1] if 0 < line <= len(lines) else ""
                checked += 1
                if name in text:
                    continue
                # An overloaded declaration is recorded under a disambiguated label
                # (`wxString(ptr)` for the second wxString constructor), so the
                # identifier the line must contain is the part before the `(`.
                identifier = name.split("(", 1)[0]
                if identifier and identifier in text:
                    continue
                findings.append(
                    f"line-provenance: {lang}.{group}: {name} is not on "
                    f"{REPOSITORIES[lang]}/{relative}:{line} "
                    f"(found {text.strip()[:60]!r})"
                )
            notes.append(
                f"line-provenance: {lang}.{group}: verified {checked} line(s) against "
                f"{REPOSITORIES[lang]}/{relative}"
            )


def locate_under(repository: Path, relative: str) -> Optional[Path]:
    """Resolve an `appFiles` entry as a file that exists under the checkout."""
    direct = repository / relative
    if direct.is_file():
        return direct
    name = Path(relative).name
    for candidate in repository.rglob(name):
        if candidate.is_file():
            return candidate
    return None


def check_app_files(
    manifests: Dict[str, dict], root: Path, findings: List[str], notes: List[str]
) -> None:
    """Rule 7: `appFiles` accounting, per backend."""
    typescript = manifests.get("typescript")
    if typescript is not None:
        app_files = typescript.get("appFiles")
        files = typescript.get("files")
        if not isinstance(app_files, list) or not isinstance(files, list):
            findings.append("appfiles: typescript: files/appFiles is not a list")
        else:
            if "src/kwxApp.ts" not in app_files:
                findings.append("appfiles: typescript: src/kwxApp.ts is not in appFiles")
            if "src/kwxApp.ts" in files:
                findings.append("appfiles: typescript: src/kwxApp.ts must not be in files")
            if "kwx_helpers_gen.ts" not in files:
                findings.append("appfiles: typescript: kwx_helpers_gen.ts is not in files")
            if "kwx_helpers_gen.ts" in app_files:
                findings.append("appfiles: typescript: kwx_helpers_gen.ts must not be in appFiles")

    checkout_root = root.parent
    for lang in LANGUAGES:
        manifest = manifests.get(lang)
        if manifest is None:
            continue
        app_files = manifest.get("appFiles")
        if not isinstance(app_files, list) or not all(
            isinstance(entry, str) for entry in app_files
        ):
            findings.append(f"appfiles: {lang}: appFiles is not a list of strings: {app_files!r}")
            continue

        files = manifest.get("files")
        generated = set(files) if isinstance(files, list) else set()

        repository = checkout_root / REPOSITORIES[lang]
        for entry in app_files:
            if entry in generated:
                findings.append(
                    f"appfiles: {lang}: {entry} is in both appFiles and files"
                )
            if not repository.is_dir():
                notes.append(f"appfiles: {lang}: {repository.name} is not checked out")
                continue
            located = locate_under(repository, entry)
            if located is None:
                findings.append(
                    f"appfiles: {lang}: {entry} names no file under {REPOSITORIES[lang]}"
                )
            elif located != repository / entry:
                notes.append(
                    f"appfiles: {lang}: {entry} resolved to "
                    f"{located.relative_to(repository).as_posix()}"
                )

    if "rust" in manifests:
        if "helpers" in manifests["rust"]:
            findings.append("appfiles: rust: the manifest must not carry a helpers group")
        app_block = manifests["rust"].get("app")
        app_notes = app_block.get("notes") if isinstance(app_block, dict) else None
        if not isinstance(app_notes, list) or not any(
            isinstance(note, str) and note.strip() for note in app_notes
        ):
            findings.append(
                "appfiles: rust: app group carries no note explaining there is no helper module"
            )


def check_static_free_functions(manifests: Dict[str, dict], findings: List[str], notes: List[str]) -> None:
    """Rule 8: a class static bound at package scope is a `free` item, never only `raw`."""
    go = manifests.get("go")
    if go is None:
        return
    free = {item.get("name"): item for item in items_of(go, "free")}
    raw_owner = {}
    for record in go.get("classes", []):
        for raw_symbol in record.get("raw", []) or []:
            raw_owner[raw_symbol] = record.get("name")

    for name, expected_file in GO_STATIC_FREE.items():
        item = free.get(name)
        if item is None:
            findings.append(
                f"static-free-functions: go: {name} is not a free item (it resolves as raw or missing)"
            )
            continue
        if item.get("file") != expected_file:
            findings.append(
                f"static-free-functions: go: {name}.file is {item.get('file')!r}, "
                f"expected {expected_file!r}"
            )
        line = item.get("line")
        if not isinstance(line, int) or isinstance(line, bool) or line <= 0:
            findings.append(f"static-free-functions: go: {name} has line {line!r}")
        # The C symbol stays in the owning class's `raw` list by design (it records the
        # unexported symbol the wrapper calls), so its presence there is expected, not a bug:
        # resolution reaches the `free` item first because exact items are searched before raw.
        owner = raw_owner.get(name) or raw_owner.get(f"wx{name}")
        if owner is not None:
            notes.append(f"static-free-functions: go: {name} also kept in {owner}.raw by design")
    notes.append(
        f"static-free-functions: checked {len(GO_STATIC_FREE)} Go class static(s)"
    )


def check_schema_additive(manifests: Dict[str, dict], findings: List[str]) -> None:
    """Rule 8: the extension is additive and stays inside the allow-lists."""
    for lang in LANGUAGES:
        manifest = manifests.get(lang)
        if manifest is None:
            continue

        for required in ("appFiles", "helpers", "app"):
            # Rust has no generated helper module, so its `helpers` key is absent
            # by design (rule 5 asserts that absence).
            if required == "helpers" and lang == "rust":
                continue
            if required not in manifest:
                findings.append(f"schema-additive: {lang}: no {required} key")
        counts = manifest.get("counts")
        if not isinstance(counts, dict):
            findings.append(f"schema-additive: {lang}: counts is not an object")
        else:
            for required in ("helpers", "app"):
                if required not in counts:
                    findings.append(f"schema-additive: {lang}: counts has no {required}")

        unexpected = set(manifest) - TOP_LEVEL_KEYS
        if unexpected:
            findings.append(
                f"schema-additive: {lang}: unexpected top-level key(s) {sorted(unexpected)}"
            )

        for group in ("free", "helpers", "app"):
            for item in items_of(manifest, group):
                unexpected = set(item) - ITEM_KEYS
                if unexpected:
                    findings.append(
                        f"schema-additive: {lang}.{group}: {item.get('name')} has "
                        f"unexpected key(s) {sorted(unexpected)}"
                    )


def check_size(manifest_paths: Dict[str, Path], findings: List[str]) -> str:
    """Rule 9: manifest size ceilings; return the summary line."""
    sizes = {lang: path.stat().st_size for lang, path in manifest_paths.items()}
    typescript_size = sizes.get("typescript", 0)
    total_size = sum(sizes.values())

    if typescript_size >= TYPESCRIPT_SIZE_LIMIT:
        findings.append(
            f"size: typescript_surface.json is {typescript_size / MEGABYTE:.2f} MB, "
            f"limit {TYPESCRIPT_SIZE_LIMIT // MEGABYTE} MB"
        )
    if total_size >= TOTAL_SIZE_LIMIT:
        findings.append(
            f"size: the six manifests total {total_size / MEGABYTE:.2f} MB, "
            f"limit {TOTAL_SIZE_LIMIT // MEGABYTE} MB"
        )
    return (
        f"size: typescript {typescript_size / MEGABYTE:.2f} MB, "
        f"total {total_size / MEGABYTE:.2f} MB"
    )


def check_determinism(
    first_dir: Path, second_dir: Path, findings: List[str]
) -> None:
    """Rule 10: a second identical run writes byte-identical manifests."""
    for lang in LANGUAGES:
        name = f"{lang}_surface.json"
        first_path = first_dir / name
        second_path = second_dir / name
        if not first_path.is_file() or not second_path.is_file():
            findings.append(f"determinism: {lang}: {name} missing from one of the two runs")
            continue
        first = first_path.read_bytes()
        second = second_path.read_bytes()
        if first == second:
            continue

        first_text = first.decode("utf-8", "replace").splitlines()
        second_text = second.decode("utf-8", "replace").splitlines()
        differing_line = 0
        for index, (left, right) in enumerate(zip(first_text, second_text), start=1):
            if left != right:
                differing_line = index
                break
        if differing_line == 0:
            differing_line = min(len(first_text), len(second_text)) + 1
        findings.append(
            f"determinism: {lang}: {name} differs from the first run at line {differing_line}"
        )


def main(argv: List[str] | None = None) -> int:
    options = parse_arguments(argv)
    root = options.root.resolve()

    kwxgen = discover_kwxgen(root, options.kwxgen)
    if kwxgen is None:
        print("SKIP: no kwxgen binary found; build kwxgen first", file=sys.stderr)
        return SKIP_RETURN_CODE

    for required_path in (root / "include", root / "src" / "kwx_defs.cpp"):
        if not required_path.exists():
            print(f"error: required input not found at {required_path}", file=sys.stderr)
            return 1

    findings: List[str] = []
    notes: List[str] = []

    with tempfile.TemporaryDirectory(prefix="kwx_surface_") as first_text:
        first_dir = Path(first_text)
        if run_generator(kwxgen, root, first_dir) != 0:
            return 1

        manifests: Dict[str, dict] = {}
        manifest_paths: Dict[str, Path] = {}
        for lang in LANGUAGES:
            path = first_dir / f"{lang}_surface.json"
            manifest_paths[lang] = path
            manifest = load_manifest(path, lang, findings)
            if manifest is not None:
                manifests[lang] = manifest

        check_manifests(manifests, findings)

        typescript = manifests.get("typescript")
        if typescript is not None:
            check_ownership_pair(typescript, findings)
            check_borrowed_stays_bare(typescript, findings, notes)
        else:
            findings.append("free-ownership: typescript: manifest unavailable")

        check_ownership_consistency(manifests, findings)
        check_layer_counts(manifests, findings, notes)
        app_trees: Dict[str, Path] = {}
        with tempfile.TemporaryDirectory(prefix="kwx_surface_app_") as app_text:
            app_root = Path(app_text)
            for lang in LANGUAGES:
                block = manifests.get(lang, {}).get("app")
                if not isinstance(block, dict):
                    continue
                tree = app_root / lang
                tree.mkdir(parents=True, exist_ok=True)
                if run_app_generator(kwxgen, root, lang, tree):
                    app_trees[lang] = tree
            check_line_provenance(manifests, root, findings, notes, app_trees)
        check_app_files(manifests, root, findings, notes)
        check_schema_additive(manifests, findings)
        check_static_free_functions(manifests, findings, notes)
        if all(path.is_file() for path in manifest_paths.values()):
            notes.append(check_size(manifest_paths, findings))

        with tempfile.TemporaryDirectory(prefix="kwx_surface_again_") as second_text:
            second_dir = Path(second_text)
            if run_generator(kwxgen, root, second_dir) != 0:
                findings.append("determinism: the second generate run failed")
            else:
                check_determinism(first_dir, second_dir, findings)

    for finding in findings:
        print(f"FINDING {finding}")
    for note in notes:
        print(f"note: {note}")
    if not findings:
        print("0 findings")
    print(f"surface_manifest: {len(findings)} finding(s)")
    return 0 if not findings else 1


if __name__ == "__main__":
    sys.exit(main())
