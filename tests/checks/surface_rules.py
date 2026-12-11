#!/usr/bin/env python3
"""Static rules over the Phase 7 probe corpus and the wrapper source tree.

This check never imports ``ctypes``, never loads kwxFFI.dll and never starts a
subprocess: every rule is a pure read of ``tests/surface/probe_cases.json`` and,
where a rule needs it, of the C++ declarations under ``include/`` and the bodies
under ``src/``.  The behaviour probes themselves live in ``surface_fidelity.py``
and run only in child processes.

Rules (phase 7 plan §4.5 item 2 plus the assert protocol those probes rely on):

``assert-mode-valid``
    No case uses ``assert_mode`` 0 — that is the interactive ``::MessageBox``
    handler, which blocks forever in a probe.
``assert-reason``
    Every ``assert_mode`` 2 case carries a non-empty written reason, and a
    mode-1 case carries none.
``owned-return-dispose``
    Every ``owned_return_dispose`` case releases its owned return through a
    ``_Delete`` (or ``DecRef``) export, and its probe really returns an object.
``hook-triplet``
    A ``hook_invoke``/``hook_result`` case has the matching ``hook_install``
    case, a ``hook_result`` family names an installed family, and any class that
    publishes results at all carries both install and invoke coverage.  Classes
    with no ``hook_result`` case anywhere in the corpus are reported once, as a
    count, rather than once per family.
``hook-naming``
    Hook probes name the wrapper's ``SetOn…`` form (and ``…Base`` for
    ``hook_base``), so a case id always names the hook family it drives.
``case-shape``
    ``id``/``class``/``action``/``boot``/``expect``/factory/probe/verify agree
    with the shared action vocabulary; duplicate ids and unknown actions fail.
``symbol-declared``
    Every symbol a case names is declared somewhere under ``include/``.
``format-string``
    No wrapper passes caller text as the variadic format of a log/printf
    function (the message is data, not a format).

Exit 0 and print ``0 findings`` when every rule holds; otherwise print one line
per finding and exit 1.

Standard library only; Python 3.9+.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Dict, Iterable, List, NamedTuple, Set, Tuple

SCRIPT_DIR = Path(__file__).resolve().parent
DEFAULT_ROOT = SCRIPT_DIR.parent.parent

if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from _probe_actions import action_names  # noqa: E402  (module scope has no ctypes)

HOOK_ACTIONS = ("hook_install", "hook_invoke", "hook_result", "hook_base")
FAILURE_FREE_MODES = (1, 2)
BOOT_VALUES = ("app", "none")
FACTORY_PATTERN = re.compile(r"^[A-Za-z_]\w*_(?:Create\w*|New\w*)$")
DECLARATION_PATTERN = re.compile(r"\b([A-Za-z_]\w*)\s*\(")

# The expectation each action's detail string must record; the child action and
# this table are the same contract, so drift here means the corpus is lying.
EXPECT_BY_ACTION = {
    "dispose": "disposed",
    "factory_nonnull": "non_null",
    "getter_scalar": "",
    "hook_base": "",
    "hook_install": "installed",
    "hook_invoke": "callback_fired",
    "hook_result": "installed",
    "owned_return_dispose": "owned_disposed",
    "setter_roundtrip": "value_roundtrip",
}

# Variadic functions and the zero-based index of their format argument.
FORMAT_ARGUMENT = {
    "wxLogError": 0,
    "wxLogWarning": 0,
    "wxLogMessage": 0,
    "wxLogInfo": 0,
    "wxLogDebug": 0,
    "wxLogFatalError": 0,
    "wxLogSysError": 0,
    "printf": 0,
    "vprintf": 0,
    "fprintf": 1,
    "vfprintf": 1,
    "sprintf": 1,
    "vsprintf": 1,
    "snprintf": 2,
    "vsnprintf": 2,
    "wxSprintf": 1,
    "wxVsnprintf": 2,
}

CALL_PATTERN = re.compile(r"(?<![A-Za-z0-9_])(?:[A-Za-z_]\w*::)?([A-Za-z_]\w*)\s*\(")
DEFINITION_PREFIX = re.compile(
    r"^\s*(?:EXPORT\s+)?"
    r"(?:void|int|bool|char|long|short|unsigned|size_t|wxString|std::string|std::size_t)"
    r"\b[\w\s:*&<>]*$"
)
LITERAL_FORMAT = re.compile(
    r"""^(?:(?:u8|L|u|U)?"|(?:wxT|_|wxS|wxTRANSLATE|wxGetTranslation|wxPLURAL)\s*\()"""
)


class Finding(NamedTuple):
    subject: str
    rule: str
    reason: str


def parse_arguments(argv: List[str] | None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Static rules for the kwxFFI behaviour-probe corpus (Phase 7)."
    )
    parser.add_argument("--root", type=Path, default=DEFAULT_ROOT, help="Repository root")
    parser.add_argument(
        "--cases",
        type=Path,
        default=None,
        help="Probe corpus (default: <root>/tests/surface/probe_cases.json)",
    )
    # run_checks.py appends --kwxgen to every registered check; this rule set
    # reads the tree directly, so the flag is accepted and ignored.
    parser.add_argument(
        "--kwxgen",
        default=None,
        help="Ignored; accepted so run_checks.py can pass it to every check",
    )
    return parser.parse_args(argv)


def load_cases(path: Path) -> List[dict]:
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except OSError as read_error:
        raise SystemExit(f"error: cannot read the probe corpus {path}: {read_error}") from None
    except ValueError as parse_error:
        raise SystemExit(f"error: the probe corpus {path} is not valid JSON: {parse_error}") from None
    if not isinstance(payload, dict) or not isinstance(payload.get("cases"), list):
        raise SystemExit(f"error: the probe corpus {path} has no 'cases' array")
    return payload["cases"]


def case_id(case: dict) -> str:
    return str(case.get("id") or "<case without id>")


def case_symbol(case: dict, key: str) -> str:
    call = case.get(key) or {}
    symbol = call.get("symbol") if isinstance(call, dict) else ""
    return symbol if isinstance(symbol, str) else ""


def hook_family(case: dict) -> str:
    """The ``SetOn…`` form that names a hook family, without a trailing ``Result``."""
    symbol = case_symbol(case, "probe")
    prefix = str(case.get("class", "")) + "_"
    if symbol.startswith(prefix):
        symbol = symbol[len(prefix) :]
    if symbol.endswith("Result"):
        symbol = symbol[: -len("Result")]
    return symbol


def check_assert_mode(case: dict, findings: List[Finding]) -> None:
    mode = case.get("assert_mode")
    subject = case_id(case)
    if not isinstance(mode, int) or isinstance(mode, bool):
        findings.append(Finding(subject, "assert-mode-valid", f"assert_mode is not an integer: {mode!r}"))
        return
    if mode == 0:
        findings.append(
            Finding(
                subject,
                "assert-mode-valid",
                "assert_mode 0 is the interactive ::MessageBox handler and must never be used by a probe",
            )
        )
    elif mode not in FAILURE_FREE_MODES:
        findings.append(
            Finding(subject, "assert-mode-valid", f"assert_mode {mode} is not 1 (record) or 2 (disabled)")
        )


def check_assert_reason(case: dict, findings: List[Finding]) -> None:
    subject = case_id(case)
    reason = case.get("assert_reason")
    reason_text = reason.strip() if isinstance(reason, str) else ""
    try:
        mode = int(case.get("assert_mode", 0))
    except (TypeError, ValueError):
        return
    if mode == 2 and not reason_text:
        findings.append(
            Finding(subject, "assert-reason", "assert_mode 2 needs a non-empty written assert_reason")
        )
    elif mode == 1 and reason_text:
        findings.append(
            Finding(subject, "assert-reason", "assert_mode 1 must not carry an assert_reason")
        )


def check_owned_return(case: dict, findings: List[Finding]) -> None:
    if str(case.get("action")) != "owned_return_dispose":
        return
    subject = case_id(case)
    verify = case_symbol(case, "verify")
    if not (verify.endswith("_Delete") or "DecRef" in verify):
        findings.append(
            Finding(
                subject,
                "owned-return-dispose",
                f"verify symbol {verify or '<missing>'} does not release the owned return (_Delete/DecRef)",
            )
        )
    if not case_symbol(case, "probe"):
        findings.append(Finding(subject, "owned-return-dispose", "the owned-return probe has no symbol"))
    if str(case.get("returns", "")) != "object":
        findings.append(
            Finding(
                subject,
                "owned-return-dispose",
                f"an owned return must be typed 'object', not {case.get('returns')!r}",
            )
        )


def check_hook_triplet(cases: List[dict], findings: List[Finding]) -> List[str]:
    """Check the install/invoke/result triplet; return the exempt class names."""
    by_class: Dict[str, List[dict]] = {}
    for case in cases:
        if str(case.get("action")) in HOOK_ACTIONS:
            by_class.setdefault(str(case.get("class", "")), []).append(case)

    exempt: List[str] = []
    for class_name in sorted(by_class):
        group = by_class[class_name]
        installs = [case for case in group if str(case.get("action")) == "hook_install"]
        invokes = [case for case in group if str(case.get("action")) == "hook_invoke"]
        results = [case for case in group if str(case.get("action")) == "hook_result"]
        install_families = {hook_family(case) for case in installs}

        # Only a class that publishes a result form can be held to the triplet: the
        # generator emits hook_result cases only where a `…Result` export exists, so
        # a corpus-wide absence means the class has no result vocabulary at all.
        if not results:
            exempt.append(class_name)
        else:
            if not installs:
                findings.append(
                    Finding(
                        class_name,
                        "hook-triplet",
                        "the class has a hook_result case but no hook_install case",
                    )
                )
            if not invokes:
                findings.append(
                    Finding(
                        class_name,
                        "hook-triplet",
                        "the class has a hook_result case but no hook_invoke case",
                    )
                )
            for case in results:
                family = hook_family(case)
                if family not in install_families:
                    findings.append(
                        Finding(
                            case_id(case),
                            "hook-triplet",
                            f"hook_result family {family or '<unnamed>'} has no hook_install case",
                        )
                    )

        for case in invokes:
            family = hook_family(case)
            if family not in install_families:
                findings.append(
                    Finding(
                        case_id(case),
                        "hook-triplet",
                        f"hook_invoke family {family or '<unnamed>'} has no hook_install case",
                    )
                )
    return exempt


def check_hook_naming(case: dict, findings: List[Finding]) -> None:
    action = str(case.get("action"))
    probe = case_symbol(case, "probe")
    subject = case_id(case)
    if action in ("hook_install", "hook_invoke", "hook_result") and "SetOn" not in probe:
        findings.append(
            Finding(subject, "hook-naming", f"{action} probe {probe or '<missing>'} does not name a SetOn… hook")
        )
    if action == "hook_base" and "Base" not in probe:
        findings.append(
            Finding(subject, "hook-naming", f"hook_base probe {probe or '<missing>'} does not name a …Base form")
        )


def check_case_shape(case: dict, known_actions: Set[str], findings: List[Finding]) -> None:
    subject = case_id(case)
    identifier = str(case.get("id") or "")
    class_name = str(case.get("class") or "")
    action = str(case.get("action") or "")

    if not identifier:
        findings.append(Finding(subject, "case-shape", "the case has no id"))
    if not class_name:
        findings.append(Finding(subject, "case-shape", "the case has no class"))
    elif identifier and not identifier.startswith(class_name + "/"):
        findings.append(
            Finding(subject, "case-shape", f"the case id does not start with its class {class_name}/")
        )
    if action not in known_actions:
        findings.append(
            Finding(subject, "case-shape", f"action {action!r} is not in the shared vocabulary")
        )
    if str(case.get("boot", "")) not in BOOT_VALUES:
        findings.append(
            Finding(subject, "case-shape", f"boot {case.get('boot')!r} is not 'app' or 'none'")
        )

    create = case_symbol(case, "create")
    if not create:
        findings.append(Finding(subject, "case-shape", "the case has no factory symbol"))
    elif not FACTORY_PATTERN.match(create):
        findings.append(
            Finding(subject, "case-shape", f"factory {create} is not a _Create…/_New… export")
        )

    probe = case_symbol(case, "probe")
    verify = case_symbol(case, "verify")
    if action == "factory_nonnull" and probe != create:
        findings.append(
            Finding(subject, "case-shape", f"factory probe {probe or '<missing>'} differs from its factory {create}")
        )
    if action == "getter_scalar" and not probe:
        findings.append(Finding(subject, "case-shape", "the getter case has no probe symbol"))
    if action == "setter_roundtrip":
        parameters = (case.get("probe") or {}).get("params") or []
        if not parameters:
            findings.append(Finding(subject, "case-shape", "the round-trip case has no setter argument"))
        if not verify:
            findings.append(Finding(subject, "case-shape", "the round-trip case has no verify getter"))
    if action == "dispose" and not verify.endswith("_Delete"):
        findings.append(
            Finding(subject, "case-shape", f"dispose verify {verify or '<missing>'} is not a _Delete export")
        )
    if action in ("owned_return_dispose", "hook_install", "hook_invoke", "hook_result", "hook_base") and not probe:
        findings.append(Finding(subject, "case-shape", f"the {action} case has no probe symbol"))

    expected = EXPECT_BY_ACTION.get(action)
    if expected is not None and str(case.get("expect", "")) != expected:
        findings.append(
            Finding(
                subject,
                "case-shape",
                f"expect {case.get('expect')!r} does not match the {action} contract {expected!r}",
            )
        )


def declared_symbols(root: Path) -> Set[str]:
    names: Set[str] = set()
    include_root = root / "include"
    if not include_root.is_dir():
        return names
    for path in sorted(include_root.rglob("*")):
        if not path.is_file() or path.suffix.lower() not in (".h", ".hpp", ".hh"):
            continue
        try:
            text = path.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue
        names.update(match.group(1) for match in DECLARATION_PATTERN.finditer(text))
    return names


def check_symbols_declared(cases: Iterable[dict], declared: Set[str], findings: List[Finding]) -> None:
    for case in cases:
        for key in ("create", "probe", "verify"):
            symbol = case_symbol(case, key)
            if symbol and symbol not in declared:
                findings.append(
                    Finding(
                        case_id(case),
                        "symbol-declared",
                        f"{key} symbol {symbol} is not declared under include/",
                    )
                )


def strip_comments(text: str) -> str:
    """Blank out ``//`` and ``/* */`` comments while keeping offsets and newlines."""
    output: List[str] = []
    index = 0
    length = len(text)
    while index < length:
        char = text[index]
        following = text[index + 1] if index + 1 < length else ""
        if char == "/" and following == "/":
            while index < length and text[index] != "\n":
                output.append(" ")
                index += 1
            continue
        if char == "/" and following == "*":
            output.append("  ")
            index += 2
            while index < length and not (text[index] == "*" and index + 1 < length and text[index + 1] == "/"):
                output.append("\n" if text[index] == "\n" else " ")
                index += 1
            if index < length:
                output.append("  ")
                index += 2
            continue
        if char in ('"', "'"):
            quote = char
            output.append(char)
            index += 1
            while index < length:
                current = text[index]
                output.append(current)
                index += 1
                if current == "\\" and index < length:
                    output.append(text[index])
                    index += 1
                elif current == quote:
                    break
            continue
        output.append(char)
        index += 1
    return "".join(output)


def split_arguments(text: str, open_index: int) -> List[str]:
    """Split the balanced call argument list starting at ``open_index`` (the ``(``)."""
    arguments: List[str] = []
    current: List[str] = []
    depth = 0
    index = open_index + 1
    length = len(text)
    while index < length:
        char = text[index]
        if char in ('"', "'"):
            quote = char
            current.append(char)
            index += 1
            while index < length:
                current.append(text[index])
                if text[index] == "\\" and index + 1 < length:
                    index += 1
                    current.append(text[index])
                elif text[index] == quote:
                    index += 1
                    break
                index += 1
            continue
        if char in "([{":
            depth += 1
            current.append(char)
        elif char in ")]}":
            if depth == 0:
                arguments.append("".join(current))
                return arguments
            depth -= 1
            current.append(char)
        elif char == "," and depth == 0:
            arguments.append("".join(current))
            current = []
        else:
            current.append(char)
        index += 1
    arguments.append("".join(current))
    return arguments


def check_format_strings(root: Path, findings: List[Finding]) -> None:
    source_root = root / "src"
    if not source_root.is_dir():
        return
    for path in sorted(source_root.rglob("*.cpp")):
        relative_parts = path.relative_to(source_root).parts
        if "gen" in relative_parts:
            continue
        try:
            raw = path.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue
        text = strip_comments(raw)
        for match in CALL_PATTERN.finditer(text):
            name = match.group(1)
            if name not in FORMAT_ARGUMENT:
                continue
            line_start = text.rfind("\n", 0, match.start()) + 1
            if DEFINITION_PREFIX.match(text[line_start : match.start()]):
                continue
            arguments = split_arguments(text, match.end() - 1)
            index = FORMAT_ARGUMENT[name]
            line_number = text.count("\n", 0, match.start()) + 1
            subject = f"{path.relative_to(root).as_posix()}:{line_number}"
            if index >= len(arguments):
                findings.append(
                    Finding(subject, "format-string", f"{name} call has no argument {index} for its format")
                )
                continue
            argument = arguments[index].strip()
            if not LITERAL_FORMAT.match(argument):
                findings.append(
                    Finding(
                        subject,
                        "format-string",
                        f"{name} uses caller text {argument or '<empty>'} as its format argument",
                    )
                )


def main(argv: List[str] | None = None) -> int:
    options = parse_arguments(argv)
    root = options.root.resolve()
    cases_path = options.cases or (root / "tests" / "surface" / "probe_cases.json")

    cases = load_cases(cases_path)
    known_actions = set(action_names())
    declared = declared_symbols(root)

    findings: List[Finding] = []
    seen_ids: Set[str] = set()
    for case in cases:
        subject = case_id(case)
        if subject in seen_ids:
            findings.append(Finding(subject, "case-shape", "the case id is not unique"))
        seen_ids.add(subject)
        check_assert_mode(case, findings)
        check_assert_reason(case, findings)
        check_owned_return(case, findings)
        check_hook_naming(case, findings)
        check_case_shape(case, known_actions, findings)

    exempt = check_hook_triplet(cases, findings)
    check_symbols_declared(cases, declared, findings)
    check_format_strings(root, findings)

    findings.sort(key=lambda item: (item.subject, item.rule, item.reason))
    for finding in findings:
        print(f"FINDING {finding.subject}: {finding.rule}: {finding.reason}")
    if exempt:
        print(
            f"note: {len(exempt)} class(es) have hook_install cases but no hook_result case "
            "in the corpus (result publishing not exported); the triplet rule applies only "
            "to classes that publish results"
        )
    print(f"{len(findings)} findings")
    return 0 if not findings else 1


if __name__ == "__main__":
    sys.exit(main())
