#!/usr/bin/env python3
"""Declaration/definition parameter-shape parity for kwxFFI.

``guard_parity`` answers "is this symbol guarded on both sides?". This checker
answers the orthogonal question the guard checkers cannot see: **does the
``EXPORT`` definition take the same argument sequence as the header
declaration the binding generator reads?**

The generator emits the *declared* parameter list into every language binding.
The caller therefore pushes arguments according to the declaration, while
``extern "C"`` resolves them by position into the definition. When the two
disagree, arguments land in the wrong slots or are dropped entirely, and the
failure shows up as a fault inside wxWidgets rather than as a link error. The
defect class is real: ``wxSashLayoutWindow_Create`` was declared with
``(parent, id, x, y, w, h, style)`` and defined as ``(parent, id, style)``, and
``wxRibbonToolBar_AddTool`` / ``wxRibbonButtonBar_AddButton`` swapped
``help_string``/``kind`` against the bitmaps.

Each parameter is reduced to a single character describing its ABI slot:
``S`` for a scalar and ``P`` for anything pointer-like (including the
``TClass``/``TSelf``/``TString`` macros and function-pointer typedefs). The
multi-parameter macros from ``include/kwx_types.h`` expand to their full slot
sequence, so ``TRect(x, y, w, h)`` counts as four scalars and
``TArrayString(n, p)`` as a scalar followed by a pointer.

- ``signature-mismatch`` -- a symbol has declarations and definitions, but no
  declared shape matches any defined shape. Every caller is misaligned.
- ``definition-not-declared`` -- a definition's shape is not among the
  declared shapes for that symbol, so a caller compiled against the header
  shifts its arguments.
- ``declaration-not-defined`` -- note only. A declared shape with no matching
  definition usually means the symbol is emitted by a macro or lives in another
  translation unit; ``guard_parity`` already reports the missing definitions.

Exit codes: 0 = no error-level findings, 1 = at least one error.
Python standard library only; Python 3.9+.
"""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from _guardscan import detect_declaration, iter_declarations

EXPORT_RE = re.compile(r"^\s*EXPORT\s+")
SCALAR = "S"
POINTER = "P"

# Macros that expand to several parameters. The value is the slot sequence, not
# just the count, because a pointer/scalar mix (TArrayString) shifts differently
# from a run of scalars (TRect).
MULTI_SLOTS = {
    "TPoint": "SS",
    "TPointOut": "PP",
    "TVector": "SS",
    "TVectorOut": "PP",
    "TSize": "SS",
    "TSizeOut": "PP",
    "TRect": "SSSS",
    "TRectOut": "PPPP",
    "TColorRGB": "SSS",
    "TArrayString": "SP",
    "TArrayInt": "SP",
    "TArrayIntPtr": "SP",
    "TArrayObject": "SP",
    "TPointOutVoid": "PP",
    "TVectorOutVoid": "PP",
    "TSizeOutVoid": "PP",
    "TRectOutVoid": "PPPP",
    "TByteString": "PS",
    "TByteStringLazy": "PS",
    "TPointLong": "SS",
    "TPointOutLong": "PP",
    "TVectorLong": "SS",
    "TVectorOutLong": "PP",
    "TSizeLong": "SS",
    "TSizeOutLong": "PP",
    "TRectLong": "SSSS",
    "TRectOutLong": "PPPP",
    "TPointDouble": "SS",
    "TPointOutDouble": "PP",
    "TVectorDouble": "SS",
    "TVectorOutDouble": "PP",
    "TSizeDouble": "SS",
    "TSizeOutDouble": "PP",
    "TRectDouble": "SSSS",
    "TRectOutDouble": "PPPP",
}

# Pointer-typed macros spelled without parentheses, plus the closure typedef.
PTR_MACROS = {
    "ClosureFun",
    "TByteData",
    "TByteStringLazyOut",
    "TByteStringOut",
    "TBytesIn",
    "TBytesOut",
    "TByteOut",
    "TCharOut",
    "TClassOwned",
    "TClassRef",
    "TClass",
    "TClosureFun",
    "TCookie",
    "TDoubleArrayOut",
    "TDoubleInOut",
    "TDoubleOut",
    "TInt64Out",
    "TIntArrayIn",
    "TIntArrayOut",
    "TIntIn",
    "TIntInOut",
    "TIntOut",
    "TLazyString",
    "TLongOut",
    "TSelf",
    "TSizeTOut",
    "TString",
    "TStringOut",
    "TStringOutVoid",
    "TStringVoid",
    "TULongInOut",
    "TUIntOut",
}
PTR_MACROS.update(
    {
        "TBoolIn",
        "TBoolOut",
        "TArrayIntOut",
        "TArrayIntOutVoid",
        "TArrayIntPtrOut",
        "TArrayIntPtrOutVoid",
        "TArrayObjectOut",
        "TArrayObjectOutVoid",
        "TArrayStringOut",
        "TArrayStringOutVoid",
    }
)

# A helper signature name that is a callback typedef rather than a type: the
# hook headers spell them `FileDialogCustomControlsFunc`, `wxAccessibleGetNameFunc`
# and so on. Every one of them is a function pointer, so the name is enough.
CALLBACK_TYPEDEF_RE = re.compile(r"(?:Func|Function|Callback|Handler)$")


@dataclass(frozen=True)
class Finding:
    severity: str
    category: str
    symbol: str
    declared: str
    defined: str
    location: str


def split_params(text: str) -> list[str]:
    """Split a parameter list on top-level commas."""
    parts: list[str] = []
    depth = 0
    current = ""
    for char in text:
        if char in "([":
            depth += 1
        elif char in ")]":
            depth -= 1
        if char == "," and depth == 0:
            parts.append(current.strip())
            current = ""
            continue
        current += char
    if current.strip():
        parts.append(current.strip())
    return parts


def slot_for(param: str) -> str:
    """Return the ABI slot sequence one declared parameter occupies."""
    text = param.split("=")[0].strip()
    if not text or text == "void":
        return ""
    macro = re.match(r"^([A-Za-z_]\w*)\s*\(", text)
    if macro:
        return MULTI_SLOTS.get(macro.group(1), POINTER)
    first_word = text.split()[0]
    if first_word in PTR_MACROS or CALLBACK_TYPEDEF_RE.search(first_word):
        return POINTER
    if "*" in text or "&" in text:
        return POINTER
    return SCALAR


def parameter_text(joined: str, symbol: str) -> str | None:
    """Return the text inside the parentheses that follow ``symbol``."""
    anchor = re.search(r"\b" + re.escape(symbol) + r"\s*\(", joined)
    if anchor is None:
        return None
    open_index = joined.find("(", anchor.start())
    depth = 0
    for index in range(open_index, len(joined)):
        if joined[index] == "(":
            depth += 1
        elif joined[index] == ")":
            depth -= 1
            if depth == 0:
                return joined[open_index + 1:index]
    return None


def export_symbol(joined: str) -> str | None:
    """Return the function name of an ``EXPORT`` definition line."""
    match = EXPORT_RE.match(joined)
    if match is None:
        return None
    rest = joined[match.end():]
    open_index = rest.find("(")
    head = rest if open_index == -1 else rest[:open_index]
    identifiers = re.findall(r"[A-Za-z_]\w*", head)
    return identifiers[-1] if identifiers else None


def collect(
    paths, root: Path, want_export: bool
) -> dict[str, list[tuple[str, str]]]:
    """Map each symbol to its ``(location, slot sequence)`` records."""
    result: dict[str, list[tuple[str, str]]] = {}
    for path in sorted(paths):
        for number, line, _state in iter_declarations(path):
            if want_export:
                symbol = export_symbol(line)
                if symbol is None:
                    continue
            else:
                detected = detect_declaration(line)
                if detected is None or detected[0] != "function":
                    continue
                symbol = detected[1]
            text = parameter_text(line, symbol)
            if text is None:
                continue
            shape = "".join(slot_for(param) for param in split_params(text))
            location = f"{path.relative_to(root).as_posix()}:{number}"
            result.setdefault(symbol, []).append((location, shape))
    return result


def compare(
    symbol: str,
    declarations: list[tuple[str, str]],
    definitions: list[tuple[str, str]],
) -> list[Finding]:
    """Return the findings for one symbol that has both a declaration and a definition."""
    declared = {shape for _location, shape in declarations}
    defined = {shape for _location, shape in definitions}
    location = definitions[0][0]

    if not declared & defined:
        return [
            Finding(
                "error",
                "signature-mismatch",
                symbol,
                " | ".join(sorted(declared)),
                " | ".join(sorted(defined)),
                location,
            )
        ]

    findings: list[Finding] = []
    undeclared = defined - declared
    if undeclared:
        findings.append(
            Finding(
                "error",
                "definition-not-declared",
                symbol,
                " | ".join(sorted(declared)),
                " | ".join(sorted(undeclared)),
                location,
            )
        )
    undefined = declared - defined
    if undefined:
        findings.append(
            Finding(
                "note",
                "declaration-not-defined",
                symbol,
                " | ".join(sorted(undefined)),
                " | ".join(sorted(defined)),
                declarations[0][0],
            )
        )
    return findings


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Compare declared and defined parameter shapes."
    )
    parser.add_argument(
        "--root",
        type=Path,
        default=SCRIPT_DIR.parent.parent,
        help="Repository root (default: the parent of the tests directory)",
    )
    options = parser.parse_args(argv)

    root = options.root.resolve()
    if not (root / "include").is_dir() or not (root / "src").is_dir():
        print(f"error: no include/ or src/ directory under {root}", file=sys.stderr)
        return 1

    declarations = collect((root / "include").glob("*.h"), root, want_export=False)
    definitions = collect((root / "src").glob("*.cpp"), root, want_export=True)

    findings: list[Finding] = []
    shared = sorted(set(declarations) & set(definitions))
    for symbol in shared:
        findings.extend(compare(symbol, declarations[symbol], definitions[symbol]))

    errors = sum(1 for finding in findings if finding.severity == "error")

    widths = {
        "severity": len("severity"),
        "symbol": len("symbol"),
        "declared": len("declared"),
        "defined": len("defined"),
        "location": len("file:line"),
    }
    for finding in findings:
        widths["severity"] = max(widths["severity"], len(finding.severity))
        widths["symbol"] = max(widths["symbol"], len(finding.symbol))
        widths["declared"] = max(widths["declared"], len(finding.declared))
        widths["defined"] = max(widths["defined"], len(finding.defined))
        widths["location"] = max(widths["location"], len(finding.location))

    print(
        f"{'severity'.ljust(widths['severity'])}  "
        f"{'symbol'.ljust(widths['symbol'])}  "
        f"{'declared'.ljust(widths['declared'])}  "
        f"{'defined'.ljust(widths['defined'])}  "
        f"{'file:line'.ljust(widths['location'])}  status"
    )
    for finding in findings:
        print(
            f"{finding.severity.ljust(widths['severity'])}  "
            f"{finding.symbol.ljust(widths['symbol'])}  "
            f"{finding.declared.ljust(widths['declared'])}  "
            f"{finding.defined.ljust(widths['defined'])}  "
            f"{finding.location.ljust(widths['location'])}  {finding.category}"
        )

    notes = len(findings) - errors
    print(
        f"\nchecked {len(shared)} symbol(s) declared and defined in both "
        f"include/ ({len(declarations)} declaration(s)) and src/ "
        f"({len(definitions)} definition(s))"
    )
    print(f"{errors} error(s), {notes} note(s)")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
