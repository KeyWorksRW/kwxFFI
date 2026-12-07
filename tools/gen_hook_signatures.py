#!/usr/bin/env python3
"""Derive ``src/kwx_hook_signatures.tsv`` from the FFI sources.

Every exported ``<Class>_SetOn<Hook>`` declaration installs one C callback, and
the real parameter list of that callback is spelled by a function-pointer
typedef (or ``using`` alias) somewhere in ``include/`` or ``src/``.  The setter
that stores the pointer casts ``pFunction`` to that typedef, so the typedef is
the single source of truth for the hook's C shape.

This tool never transcribes a signature by hand.  It joins three automatic
facts:

1. the typedef/alias table (``typedef R (*Name)(P...);`` and
   ``using Name = R (*)(P...);``) from ``include/**/*.h`` and ``src/**/*.cpp``;
2. the storage setter table -- each ``void SetOn<X>(void* pFunction ...)``
   member body and the typedef its ``pFunction`` cast names;
3. the exported declarations -- each ``<Class>_SetOn<X>(..., void* pFunction
   ...)`` prototype in ``include/**/*.h``, resolved to the storage setter its
   implementation in ``src/**/*.cpp`` delegates to;
4. the call sites of the stored callback -- whether the helper consumes the
typedef's return value or discards it.

A row is keyed by the *exported* class and hook name, because that is what a
consumer binds against (``kwxTimer_SetOnNotify`` and ``wxTimer_SetOnNotify``
are two rows even though both storage setters are ``kwxTimer::SetOnNotify``).

The ``c_result_used`` column records whether the FFI implementation uses the
value a non-void callback returns.  A callback whose return value is discarded
(``m_on_fatal_exception_func(m_object);`` with nothing reading it) can be
installed through a void thunk without changing behaviour, so a binding need
not report it unsupported merely because the typedef spells ``int``.  A
callback whose value *is* read (``return m_on_run_func(m_object);``) still
needs a result publisher, and kwxgen keeps reporting it unsupported when there
is none.  When this tool cannot resolve the call site it records ``yes`` -- the
conservative answer, so an unknown hook is never silently accepted.

Anything that cannot be resolved is printed to stderr and omitted; the drift
gate (``tests/checks/hook_signature_coverage.py``) turns an omission into a
failure.  Never edit the emitted TSV by hand -- regenerate it.

Usage:
    python tools/gen_hook_signatures.py [--root <repo>] [--out <file>] [--check]

``--check`` compares the tree against the committed TSV and exits 1 on any
difference instead of writing it.

Python standard library only; Python 3.9+.
"""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

TOOL_VERSION = "2"

# A hook parameter crosses the FFI as a scalar or a pointer to a scalar/wx
# object.  A spelling outside this table is recorded but marked unsupported by
# the kwxgen parser, so the runtime never installs a thunk it cannot marshal.
SCALAR_BASES = frozenset(
    {
        "void",
        "int",
        "unsigned",
        "long",
        "size_t",
        "std::size_t",
        "int64_t",
        "uint64_t",
        "intptr_t",
        "uintptr_t",
        "double",
        "float",
        "char",
        "bool",
        "wxString",
    }
)

TYPEDEF_RE = re.compile(
    r"typedef\s+([A-Za-z_][\w:\s\*]*?)\s*,?\s*\(\s*\*\s*([A-Za-z_]\w*)\s*\)\s*\(([^;]*?)\)\s*;",
    re.DOTALL,
)
USING_RE = re.compile(
    r"using\s+([A-Za-z_]\w*)\s*=\s*([A-Za-z_][\w:\s\*]*?)\s*,?\s*\(\s*\*\s*\)\s*\(([^;]*?)\)\s*;",
    re.DOTALL,
)
# A member setter that installs a callback.  The parameter may be spelled `void*` (the
# exported setter form) or a function-pointer typedef name (a typed setter), and either
# way the stored typedef is whatever the body casts/assigns it to.
SETTER_HEAD_RE = re.compile(
    r"\bvoid\s+(SetOn[A-Z]\w*)\s*\(\s*([A-Za-z_][\w:]*\s*\*?)\s*pFunction\s*[,)]"
)
CAST_RE = re.compile(
    r"(?:\(\s*([A-Za-z_]\w*)\s*\)|(?:reinterpret_cast|std::bit_cast|static_cast)\s*<\s*"
    r"([A-Za-z_]\w*)\s*>\s*\(?)\s*pFunction\b"
)
# `m_func = pFunction;` typed assignment -- the member's declared typedef is the shape.
ASSIGN_RE = re.compile(r"([A-Za-z_]\w*)\s*=\s*pFunction\s*;")
# A member declaration inside a class body: `TypeName member_name;` (no initializer).
MEMBER_DECL_RE = re.compile(r"\b([A-Za-z_]\w*)\s+([A-Za-z_]\w*)\s*(?:=\s*[^;]*)?;")
CLASS_RE = re.compile(r"\bclass\s+([A-Za-z_]\w*)\s*(?::[^{;]*)?\{")
EXPORT_RE = re.compile(r"\bvoid\s+([A-Za-z_]\w*)_(SetOn[A-Z]\w*)\s*\(([^;{]*?)\)\s*;", re.DOTALL)
EXPORT_BODY_RE = re.compile(r"\bEXPORT\s+void\s+([A-Za-z_]\w*)_(SetOn[A-Z]\w*)\s*\(")
DELEGATE_RE = re.compile(r"(?:->|\.)\s*(SetOn[A-Z]\w*)\s*\(")
RECEIVER_CAST_RE = re.compile(
    r"(?:static_cast|dynamic_cast|reinterpret_cast)\s*<\s*([A-Za-z_]\w*)\s*\*?\s*>"
)


@dataclass
class FunctionType:
    result: str
    params: list[str]
    file: str
    line: int


@dataclass
class StorageSetter:
    class_name: str
    setter: str
    typedef_name: str
    file: str
    line: int
    # The member the setter stores `pFunction` into, so its call sites can be classified.
    member: str = ""


@dataclass
class ExportHook:
    class_name: str
    setter: str
    file: str
    line: int
    first_param: str


@dataclass
class Corpus:
    rows: list[tuple[str, str, str, str, str, str, str]] = field(default_factory=list)
    # A hook whose typedef or setter could not be resolved: the row is dropped, and the gate
    # turns the omission into a failure.
    omissions: list[str] = field(default_factory=list)
    # A hook whose shape is known but whose parameter cannot cross the FFI: the row is kept and
    # kwxgen marks it unsupported, so this is reported and never fatal.
    warnings: list[str] = field(default_factory=list)


def split_params(text: str) -> list[str]:
    """Split a C parameter list on top-level commas."""
    text = " ".join(text.split())
    if not text or text == "void":
        return []
    params: list[str] = []
    depth = 0
    current = ""
    for char in text:
        if char in "(<[":
            depth += 1
        elif char in ")>]":
            depth -= 1
        if char == "," and depth == 0:
            params.append(current.strip())
            current = ""
            continue
        current += char
    if current.strip():
        params.append(current.strip())
    return params


def normalize_param(text: str) -> str:
    """Return the space-free C spelling of one parameter (name removed)."""
    tokens = " ".join(text.split()).split(" ")
    if len(tokens) >= 2 and re.fullmatch(r"[A-Za-z_]\w*", tokens[-1]):
        last = tokens[-1]
        if last not in SCALAR_BASES and not last.endswith("*"):
            tokens = tokens[:-1]
    spelling = "".join(tokens)
    # `void *` -> `void*`, `const void*` stays readable.
    spelling = spelling.replace("*", "*")
    return spelling


def is_supported(param: str) -> bool:
    base = param.rstrip("*")
    if base.startswith("const"):
        base = base[len("const") :]
    if base in SCALAR_BASES:
        return True
    return base.startswith("wx") or base.startswith("kwx")


def normalize_result(text: str) -> str:
    """Return the space-free C spelling of a typedef's result type.

    The FFI's own macro aliases are expanded so a consumer sees the real C type:
    ``TBool``/``TBoolInt`` are ``int`` and ``TString`` is ``char*`` in
    ``include/kwx_types.h``.
    """
    spelling = "".join(" ".join(text.split()).split(" "))
    aliases = {
        "TBool": "int",
        "TBoolInt": "int",
        "TString": "char*",
    }
    return aliases.get(spelling, spelling)


def iter_source_files(root: Path) -> list[Path]:
    files: list[Path] = []
    for pattern in ("include/**/*.h", "src/**/*.cpp"):
        files.extend(sorted(root.glob(pattern)))
    return files


def line_of(text: str, offset: int) -> int:
    return text.count("\n", 0, offset) + 1


def collect_function_types(files: list[Path], root: Path) -> dict[str, FunctionType]:
    table: dict[str, FunctionType] = {}
    for path in files:
        text = path.read_text(encoding="utf-8", errors="replace")
        relative = path.relative_to(root).as_posix()
        for pattern in (TYPEDEF_RE, USING_RE):
            for match in pattern.finditer(text):
                if pattern is TYPEDEF_RE:
                    result, name, params = match.group(1), match.group(2), match.group(3)
                    start = match.start()
                else:
                    name, result, params = match.group(1), match.group(2), match.group(3)
                    start = match.start()
                result = " ".join(result.split())
                normalized = [normalize_param(param) for param in split_params(params)]
                table[name] = FunctionType(
                    result=normalize_result(result),
                    params=normalized,
                    file=relative,
                    line=line_of(text, start),
                )
    return table


def brace_body(text: str, open_index: int) -> tuple[str, int]:
    """Return the text between the brace at open_index and its match, plus the end index.

    Braces that appear inside a string, a character literal, or a comment do not
    count, or a comment such as ``// {`` would unbalance the scan.
    """
    depth = 0
    index = open_index
    length = len(text)
    while index < length:
        char = text[index]
        if char == "/" and index + 1 < length:
            if text[index + 1] == "/":
                newline = text.find("\n", index)
                index = length if newline == -1 else newline
                continue
            if text[index + 1] == "*":
                close = text.find("*/", index + 2)
                index = length if close == -1 else close + 2
                continue
        if char == '"':
            index += 1
            while index < length and text[index] != '"':
                if text[index] == "\\":
                    index += 1
                index += 1
            index += 1
            continue
        if char == "'":
            index += 1
            while index < length and text[index] != "'":
                if text[index] == "\\":
                    index += 1
                index += 1
            index += 1
            continue
        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return text[open_index + 1 : index], index
        index += 1
    return text[open_index + 1 :], length


def collect_storage_setters(
    files: list[Path], root: Path
) -> tuple[list[StorageSetter], dict[str, set[str]]]:
    setters: list[StorageSetter] = []
    by_name: dict[str, set[str]] = {}
    for path in files:
        text = path.read_text(encoding="utf-8", errors="replace")
        relative = path.relative_to(root).as_posix()
        for class_match in CLASS_RE.finditer(text):
            class_name = class_match.group(1)
            open_brace = text.find("{", class_match.start())
            body, _ = brace_body(text, open_brace)
            member_types = {
                member.group(2): member.group(1)
                for member in MEMBER_DECL_RE.finditer(body)
            }
            for head in SETTER_HEAD_RE.finditer(body):
                setter_name = head.group(1)
                parameter_type = " ".join(head.group(2).split())
                tail = body[head.start() :]
                brace = tail.find("{")
                if brace == -1:
                    continue
                method_body, _ = brace_body(tail, brace)

                typedef_name = ""
                member_name = ""
                if parameter_type not in ("void*", "void *", "void"):
                    typedef_name = parameter_type.rstrip(" *")
                cast = CAST_RE.search(method_body)
                if cast is not None:
                    if not typedef_name:
                        typedef_name = cast.group(1) or cast.group(2)
                    # `m_x_func = (Typedef) pFunction;` -- the assigned target is the member
                    # whose call sites decide whether the result is consumed.
                    assigned = re.search(
                        r"([A-Za-z_]\w*)\s*=\s*\(?\s*$", method_body[: cast.start()]
                    )
                    if assigned is not None:
                        member_name = assigned.group(1)
                if not typedef_name or not member_name:
                    assignment = ASSIGN_RE.search(method_body)
                    if assignment is not None:
                        if not member_name:
                            member_name = assignment.group(1)
                        if not typedef_name:
                            typedef_name = member_types.get(member_name, "")
                if not typedef_name:
                    continue
                setters.append(
                    StorageSetter(
                        class_name=class_name,
                        setter=setter_name,
                        typedef_name=typedef_name,
                        file=relative,
                        line=line_of(text, class_match.start()) + body[: head.start()].count("\n"),
                        member=member_name,
                    )
                )
                by_name.setdefault(setter_name, set()).add(typedef_name)
    return setters, by_name


def collect_exports(files: list[Path], root: Path) -> list[ExportHook]:
    exports: list[ExportHook] = []
    seen: set[tuple[str, str]] = set()
    for path in files:
        if not path.name.endswith(".h"):
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        relative = path.relative_to(root).as_posix()
        for match in EXPORT_RE.finditer(text):
            class_name, setter, params = match.group(1), match.group(2), match.group(3)
            if "void*" not in " ".join(params.split()):
                continue
            if "pFunction" not in params:
                continue
            first_param_match = re.search(r"([A-Za-z_]\w*)\s*\)?\s*,", params)
            first_param = first_param_match.group(1) if first_param_match else "pObject"
            key = (class_name, setter)
            if key in seen:
                continue
            seen.add(key)
            exports.append(
                ExportHook(
                    class_name=class_name,
                    setter=setter,
                    file=relative,
                    line=line_of(text, match.start()),
                    first_param=first_param,
                )
            )
    return exports


def statement_extent(body: str, position: int) -> str:
    """Return the C statement text that contains `position`, normalized to one line."""
    start = position
    while start > 0 and body[start - 1] not in ";{}":
        start -= 1
    depth = 0
    end = position
    length = len(body)
    while end < length:
        character = body[end]
        if character == "(":
            depth += 1
        elif character == ")":
            depth -= 1
        elif character == ";" and depth == 0:
            end += 1
            break
        elif character == "{" and depth == 0:
            break
        end += 1
    return " ".join(body[start:end].split())


# A statement whose only content is the call -- `m_x_func(a, b);` -- discards the result.
# The statement must *begin* with the member, so `return (T*) m_x_func(...);` and
# `if (m_x_func(...))` are not mistaken for a discarded call.
def is_bare_call(statement: str, member: str) -> bool:
    return re.fullmatch(re.escape(member) + r"\s*\([^;]*\)\s*;", statement) is not None


def member_is_used(member: str, bodies: list[str]) -> bool:
    """True when the implementation reads the value the callback returns.

    Only two uses consume the value: a call whose result feeds something other than a
    discarded statement (``return m_x_func(...);``, ``if (m_x_func(...) != 0)``, an
    initializer), and passing the member itself to another function that calls it
    (``CallStringFunc(m_get_name_func, ...)``).  A bare-statement call
    (``m_on_fatal_exception_func(m_object);``) and a null/truthiness guard
    (``if (!m_x_func)``) do not.  When no call site is found at all the answer is
    ``True`` -- an unknown hook must never be accepted as discardable.
    """
    call_pattern = re.compile(r"\b" + re.escape(member) + r"\s*\(")
    argument_pattern = re.compile(r"[(,]\s*" + re.escape(member) + r"\s*[,)]")
    found_call = False
    for body in bodies:
        for match in call_pattern.finditer(body):
            found_call = True
            if not is_bare_call(statement_extent(body, match.start()), member):
                return True
        if argument_pattern.search(body) is not None:
            return True
    return not found_call


def collect_implementation_bodies(root: Path) -> dict[tuple[str, str], str]:
    bodies: dict[tuple[str, str], str] = {}
    for path in sorted(root.glob("src/**/*.cpp")):
        text = path.read_text(encoding="utf-8", errors="replace")
        for match in EXPORT_BODY_RE.finditer(text):
            open_paren = text.find("(", match.start())
            depth = 0
            index = open_paren
            while index < len(text):
                if text[index] == "(":
                    depth += 1
                elif text[index] == ")":
                    depth -= 1
                    if depth == 0:
                        break
                index += 1
            open_brace = text.find("{", index)
            if open_brace == -1:
                continue
            body, _ = brace_body(text, open_brace)
            bodies[(match.group(1), match.group(2))] = body
    return bodies


def resolve_setter(
    export: ExportHook,
    bodies: dict[tuple[str, str], str],
    storage: dict[tuple[str, str], StorageSetter],
    by_name: dict[str, set[str]],
) -> tuple[StorageSetter | None, str]:
    """Return (storage_setter, source_file) for one exported hook, or (None, '').

    The storage setter names the typedef *and* the member it stores the pointer into, so
    its call sites can be classified.
    """
    body = bodies.get((export.class_name, export.setter))
    storage_setter = export.setter
    receiver = export.class_name
    if body is not None:
        delegate = DELEGATE_RE.search(body)
        if delegate is not None:
            storage_setter = delegate.group(1)
            # The receiver is whatever the call is made through: a static_cast in front of
            # `self->` names the concrete helper, while a bare `self->` means the export's
            # own class already is that helper.
            prefix = body[: delegate.start()]
            cast = None
            for candidate in RECEIVER_CAST_RE.finditer(prefix):
                cast = candidate
            if cast is not None:
                receiver = cast.group(1)

    found = storage.get((receiver, storage_setter))
    if found is None:
        found = storage.get((export.class_name, storage_setter))
    if found is None and not export.class_name.startswith("kwx"):
        # A `<Base>_SetOn` export usually delegates to the `kwx<Base>` helper class.
        base_name = export.class_name[2:] if export.class_name.startswith("wx") else export.class_name
        found = storage.get(("kwx" + base_name, storage_setter))
    if found is not None:
        return found, found.file

    candidates = by_name.get(storage_setter, set())
    if len(candidates) == 1:
        # No setter body was matched, so only the typedef is known: no member, and the
        # result is conservatively treated as consumed.
        return StorageSetter(export.class_name, storage_setter, next(iter(candidates)), "", 0), ""

    return None, ""


def class_scopes(files: list[Path]) -> dict[str, list[str]]:
    """Map each class name to the bodies whose code can call its members.

    A member's use is classified inside its own helper class: the class body from the
    header plus every out-of-line `<Class>::` definition.  Scoping by class matters because
    two helpers can reuse a member name (``m_notify_func`` on ``kwxTimer`` and on
    ``kwxNativeWindow``) with different uses.
    """
    scopes: dict[str, list[str]] = {}
    for path in files:
        text = path.read_text(encoding="utf-8", errors="replace")
        for class_match in CLASS_RE.finditer(text):
            open_brace = text.find("{", class_match.start())
            if open_brace == -1:
                continue
            body, _ = brace_body(text, open_brace)
            scopes.setdefault(class_match.group(1), []).append(body)
        for match in re.finditer(r"\b([A-Za-z_]\w*)\s*::\s*[~A-Za-z_]", text):
            open_paren = text.find("(", match.end())
            if open_paren == -1:
                continue
            depth = 0
            index = open_paren
            while index < len(text):
                if text[index] == "(":
                    depth += 1
                elif text[index] == ")":
                    depth -= 1
                    if depth == 0:
                        break
                index += 1
            open_brace = text.find("{", index)
            if open_brace == -1:
                continue
            body, _ = brace_body(text, open_brace)
            scopes.setdefault(match.group(1), []).append(body)
    return scopes


def build_corpus(root: Path) -> Corpus:
    files = iter_source_files(root)
    function_types = collect_function_types(files, root)
    storage_setters, by_name = collect_storage_setters(files, root)
    exports = collect_exports(files, root)
    bodies = collect_implementation_bodies(root)
    scopes = class_scopes(files)

    storage = {(item.class_name, item.setter): item for item in storage_setters}
    corpus = Corpus()

    for export in exports:
        setter_info, source_file = resolve_setter(export, bodies, storage, by_name)
        if setter_info is None:
            corpus.omissions.append(
                f"{export.file}:{export.line}: {export.class_name}_{export.setter}: "
                "no discoverable cast to a function-pointer typedef"
            )
            continue
        typedef_name = setter_info.typedef_name
        function_type = function_types.get(typedef_name)
        if function_type is None:
            corpus.omissions.append(
                f"{export.file}:{export.line}: {export.class_name}_{export.setter}: "
                f"casts to '{typedef_name}', which no typedef/alias declares"
            )
            continue
        if not source_file:
            source_file = function_type.file
        for param in function_type.params:
            if not is_supported(param):
                corpus.warnings.append(
                    f"{export.file}:{export.line}: {export.class_name}_{export.setter}: "
                    f"typedef '{typedef_name}' has parameter '{param}' outside the crossing "
                    "set; kwxgen marks the hook unsupported"
                )
        # A void result has no value to consume; anything else is classified by whether the
        # implementation reads what the callback returns.  An unresolvable member stays
        # `yes` so an unknown hook is never silently accepted.
        result_used = "yes"
        if function_type.result != "void" and setter_info.member:
            own_bodies = scopes.get(setter_info.class_name, [])
            if not member_is_used(setter_info.member, own_bodies):
                result_used = "no"
        corpus.rows.append(
            (
                export.class_name,
                export.setter,
                typedef_name,
                source_file,
                function_type.result,
                ",".join(function_type.params),
                result_used,
            )
        )

    corpus.rows.sort(key=lambda row: (row[0], row[1]))
    return corpus


def format_corpus(corpus: Corpus) -> str:
    distinct: set[tuple[str, tuple[str, ...]]] = set()
    for row in corpus.rows:
        params = tuple(row[5].split(",")) if row[5] else ()
        distinct.add((row[4], params))
    discarded = sum(1 for row in corpus.rows if row[6] == "no")

    lines = [
        "# kwx_hook_signatures.tsv -- generated by tools/gen_hook_signatures.py "
        f"(tool version {TOOL_VERSION})",
        "# Never edit by hand. Regenerate with:",
        "#     python tools/gen_hook_signatures.py",
        "#",
        "# class\tsetter\ttypedef\tsource_file\tc_result\tc_params\tc_result_used",
        "#",
        "# c_result_used is `yes` when the FFI implementation reads the value a non-void",
        "# callback returns, and `no` when it discards it. A discarded result can be",
        "# installed through a void thunk without changing behaviour, so a binding does not",
        "# report such a hook unsupported merely because the typedef says `int`.",
        f"# hooks: {len(corpus.rows)}",
        f"# distinct (shape, result) pairs: {len(distinct)}",
        f"# non-void results discarded by the implementation: {discarded}",
        "class\tsetter\ttypedef\tsource_file\tc_result\tc_params\tc_result_used",
    ]
    for row in corpus.rows:
        lines.append("\t".join(row))
    return "\n".join(lines) + "\n"


def parse_arguments(argv: list[str] | None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Derive the hook-signature corpus from the FFI sources."
    )
    parser.add_argument(
        "--root",
        type=Path,
        default=Path(__file__).resolve().parent.parent,
        help="Repository root (default: the parent of this script's directory)",
    )
    parser.add_argument(
        "--out",
        type=Path,
        default=None,
        help="Output file (default: <root>/src/kwx_hook_signatures.tsv)",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="Compare the tree with the committed corpus instead of writing it",
    )
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    options = parse_arguments(argv)
    root = options.root.resolve()
    out_path = options.out or (root / "src" / "kwx_hook_signatures.tsv")

    corpus = build_corpus(root)
    document = format_corpus(corpus)

    for omission in corpus.omissions:
        print(f"omitted: {omission}", file=sys.stderr)
    for warning in corpus.warnings:
        print(f"warning: {warning}", file=sys.stderr)
    print(
        f"derived {len(corpus.rows)} hook signatures "
        f"({len(corpus.omissions)} omitted, {len(corpus.warnings)} unsupported)",
        file=sys.stderr,
    )

    if options.check:
        committed = out_path.read_text(encoding="utf-8") if out_path.is_file() else ""
        if committed != document:
            print(f"error: {out_path} is stale; regenerate it", file=sys.stderr)
            return 1
        return 1 if corpus.omissions else 0

    out_path.write_text(document, encoding="utf-8", newline="\n")
    print(f"wrote {out_path}", file=sys.stderr)
    return 1 if corpus.omissions else 0


if __name__ == "__main__":
    sys.exit(main())
