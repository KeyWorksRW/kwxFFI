# kwxgen — kwxFFI Binding Generator

`kwxgen` parses the kwxFFI C header files and generates foreign-language bindings for wxWidgets.
It reads the `include/` headers and `src/kwx_defs.cpp` to build a complete model of the FFI
surface (~657 classes, ~7,966 methods, ~308 events, 99 key constants, ~1,411 defined constants),
then emits idiomatic bindings for each target language.

kwxgen lives in the `kwxgen/` subdirectory of kwxFFI. When a language port fetches kwxFFI (as a
submodule or checkout), kwxgen is included automatically. The generated files are written into
the *consumer* repo's source tree — kwxFFI itself is unchanged by `generate`.

---

## Caller Integration Guide

Each language port follows the same three-step pattern:

1. Obtain kwxFFI (submodule or clone)
2. Build `kwxgen` — pure C++23, zero external dependencies, builds in seconds
3. Run `kwxgen generate` — reads the kwxFFI headers, writes bindings into your repo

The sections below detail the exact steps for each language.

---

### Fortran ([kwxFortran](https://github.com/KeyWorksRW/kwxFortran))

**Prerequisites:** CMake 3.30+ and a C++23 compiler

**Step 1 — Build kwxgen and generate** (from CMakeLists.txt or a script):

```sh
cmake -S extern/kwxFFI/kwxgen -B build/kwxgen -G Ninja
cmake --build build/kwxgen

extern/kwxFFI/bin/Debug/kwxgen generate \
    --headers extern/kwxFFI/include \
    --defs    extern/kwxFFI/src/kwx_defs.cpp \
    --lang    fortran \
    --out     src/gen/
```

**Generated output** (`src/gen/`):

- `kwxffi_gen.f90` — the `kwxffi` module: every class method, free function, event, key
  and constant as an `ISO_C_BINDING` `interface` body. This is the single entry point for
  the raw C API; import the names you need with `only:`.
- `kwx_types.f90` — the generated type tree: one `type, extends(parent_t)` declaration
  per parsed class (rooted at `wxObject_t`) plus a `<class>_from_ptr` constructor.
- `wx_string.f90` — the string helper module (`to_wxstring`, `from_wxstring`,
  `from_cstring`).
- `wx_string_methods.f90` — the `wxString` class module. It is generated like every other
  class; the `_methods` suffix keeps it distinct from the `wx_string` helper module.
- `wx_events.f90` — event connection and accessor wrappers.
- one `<module>.f90` per class with at least one valid method, named from the class
  (`wxFrame` → `wx_frame.f90`, `wxTextCtrl` → `wx_text_ctrl.f90`). The module set follows
  the parsed model; no class list is hardcoded.

Compile and `use` normally:

```fortran
use kwxffi, only: wxOK, wxICON_INFORMATION, wxFrame_Create
use wx_frame
```

There is deliberately no separate constants module: constants, events and keys are part of
`kwxffi`, so `use kwxffi` is the only import needed for the raw API.

---

### Go ([kwxGO](https://github.com/KeyWorksRW/kwxGO))

**Prerequisites:** CMake 3.30+, a C++23 compiler.

```
add_custom_command(
    OUTPUT  ${CMAKE_SOURCE_DIR}/wx/events_gen.go
            ${CMAKE_SOURCE_DIR}/wx/keys_gen.go
            ${CMAKE_SOURCE_DIR}/wx/constants_gen.go
    COMMAND kwxgen generate
    DEPENDS kwxgen ${KWXFFI_HEADERS}
    COMMENT "Generating Go bindings"
)
```

**Generated output** (`wx/`): one `*_gen.go` file per class + `events_gen.go`,
`keys_gen.go`, `constants_gen.go`. Each file has the appropriate `// #include` cgo
directives.

**Verify bindings are current** (e.g. in CI):

```sh
kwxgen verify --headers extern/kwxFFI/include \
              --defs    extern/kwxFFI/src/kwx_defs.cpp \
              --lang    go --dir wx/
```

---

### Julia ([kwxJulia](https://github.com/KeyWorksRW/kwxJulia))

**Prerequisites:** CMake 3.30+ and a C++23 compiler.

**Step 1 — Build kwxgen:**

```sh
cmake -S extern/kwxFFI/kwxgen -B build/kwxgen -G Ninja
cmake --build build/kwxgen
```

**Step 2 — Generate bindings** (typically from `deps/build.jl` or a Makefile):

```sh
extern/kwxFFI/bin/Debug/kwxgen generate \
    --headers extern/kwxFFI/include \
    --defs    extern/kwxFFI/src/kwx_defs.cpp \
    --lang    julia \
    --out     src/gen/
```

**Generated output** (`--out`):

| File | Contents |
|---|---|
| `KwxFFI_gen.jl` | `module KwxFFI` with the raw `ccall` wrappers |
| `events_gen.jl`, `keys_gen.jl`, `constants_gen.jl` | event ids, key codes, constants |
| `classes_gen.jl`, `freefuncs_gen.jl` | raw class methods and free functions |
| `types_gen.jl` | abstract roots, `wxEvent`, `_wx_wrap` |
| `wxstring_gen.jl` | `wxString` lifecycle, `_wx_take_cstring`, `_wx_take_wxstring` |
| `wx_idiomatic_gen.jl` | includes `types_gen.jl` plus one wrapper file per class |

Include in this order from your module:

```julia
include("wx/KwxFFI_gen.jl")
include("wx/wxstring_gen.jl")
include("wx/wx_idiomatic_gen.jl")   # includes types_gen.jl
```

The generated `types_gen.jl` and `wxstring_gen.jl` replace the hand-written
`core/types.jl` and `core/strings.jl`; do not include both. `TString` parameters take an
`AbstractString` and are passed as a `Cstring` without allocating a `wxString`; only a
`TClass(wxString)` parameter needs the temporary, which the wrapper releases in a `finally`
block. `TString` returns are freed through the library's `wxCFree`, never `Libc.free`
(cross-CRT free corrupts the Windows heap).

Regenerate any time kwxFFI is updated; commit the generated files alongside hand-written code.

---

### LuaJIT ([kwxLuaJIT](https://github.com/KeyWorksRW/kwxLuaJIT))

**Prerequisites:** CMake 3.30+ and a C++23 compiler to build kwxgen

**Step 1 — Build kwxgen** (standalone, no CMake integration required for pure-Lua projects):

```sh
cmake -S extern/kwxFFI/kwxgen -B build/kwxgen -G Ninja
cmake --build build/kwxgen
```

**Step 2 — Generate bindings:**

```sh
extern/kwxFFI/bin/Debug/kwxgen generate \
    --headers extern/kwxFFI/include \
    --defs    extern/kwxFFI/src/kwx_defs.cpp \
    --lang    lua \
    --out     lua/wx/
```

**Generated output** (`lua/wx/`): `kwxffi.lua` — a single file with a consolidated
`ffi.cdef[[ ... ]]` block covering all declarations, plus one helper `.lua` per class
with idiomatic Lua wrappers. Load with:

```lua
local wx = require("wx.kwxffi")
```

---

### TypeScript ([kwxTypeScript](https://github.com/KeyWorksRW/kwxTypeScript))

**Prerequisites:** CMake 3.30+ and a C++23 compiler; the `kwx_ts` runtime from
kwxTypeScript.

**Step 1 — Build kwxgen:**

```sh
cmake -S extern/kwxFFI/kwxgen -B build/kwxgen -G Ninja
cmake --build build/kwxgen
```

**Step 2 — Generate bindings** (from a `Makefile` or your build script):

```sh
extern/kwxFFI/bin/Debug/kwxgen generate \
    --headers extern/kwxFFI/include \
    --defs    extern/kwxFFI/src/kwx_defs.cpp \
    --lang    typescript \
    --out     gen/
```

**Generated output** (`gen/`):

- `kwx_ffi_gen.ts` — `dlopen` call with all C symbol definitions (classes, free functions,
  events, keys, constants). Import `lib` from this module to call functions directly.
- `kwx_constants_gen.ts` — Eagerly-evaluated numeric exports for all events, keys, and constants.
  Integer-valued constants are read from a single lazily-filled C table; pointer-valued
  constants call their accessor eagerly.
- `kwx_constants_table_gen.cpp` — Generated C table (with `kwxConstants_IntCount` /
  `kwxConstants_IntTable` accessors) consumed by `kwx_constants_gen.ts`. Compile it into the
  kwxFFI shared library alongside the other `src/` files.
- `kwx_free_functions_gen.ts` — TypeScript wrappers for non-class C functions.
- `kwx_class_registry_gen.ts` — runtime registry of wrapper classes; each class module registers
  itself so a cyclic return site can construct the returned wrapper without a value import.
- `wx{Class}_gen.ts` — One file per class with a TypeScript class wrapping the FFI calls.
  Constructors are emitted as module-level `createWx{Class}()` functions rather than
  static `Create()` methods: TypeScript requires a derived static side to be assignable
  to every ancestor's static side, which cannot be satisfied once factory signatures
  differ across the hierarchy. Item-deletion methods that collide with the `Delete()`
  destructor are exposed as `DeleteItem()`.
  A member that hides an inherited member with a different parameter list is emitted as
  one overload set (each signature plus a dispatching implementation) so both call
  shapes keep working. A member that cannot share the inherited name — same parameters
  and a different return type — is exposed as `<Name>__<DeclaringClass>`; `generate`
  prints these renames as one block at the end of the run.
  A wrapper class is imported by value only when that cannot close a module cycle. When a
  method returns a wrapper whose `extends` chain leads back to the declaring class, the value
  import is dropped, but the return keeps its wrapper type: the file adds an erased
  `import type { wxType } from "./wxType_gen.ts"` annotation (no module edge is created) and
  constructs the result with `getClass<wxType>("wxType")` from `kwx_class_registry_gen.ts`.
  Every generated class module registers itself with that registry at the end of its own file,
  so no import cycle can form. The registry throws when the returned class module was never
  evaluated — import the `kwx_gen.ts` barrel (or that class module) first. `generate` reports
  the routed count as one `class registry: <n> cyclic return sites` line. The decision is
  still propagated down the inheritance chain, so a re-declared member keeps the ancestor's
  annotation instead of being renamed.
- `kwx_gen.ts` — Master barrel re-export of every generated module.

Run with:

```ts
import { lib } from "./gen/kwx_ffi_gen.ts";

// Or import the barrel for the full class-based API
import "./gen/kwx_gen.ts";

// Run with: kwx_ts your_script.ts
```

## Re-generating After kwxFFI Updates

When kwxFFI adds new classes or changes signatures:

```sh
# Rebuild kwxgen (in case the generator itself changed)
cmake --build build/kwxgen

# Regenerate
extern/kwxFFI/bin/Debug/kwxgen generate \
    --headers extern/kwxFFI/include \
    --defs    extern/kwxFFI/src/kwx_defs.cpp \
    --lang    <your-lang> \
    --out     <your-output-dir>/

# Commit the updated generated files
git add <your-output-dir>/
git commit -m "Regenerate bindings against kwxFFI <commit>"
```

Use `verify` first to see what changed before committing:

```sh
extern/kwxFFI/bin/Debug/kwxgen verify \
    --headers extern/kwxFFI/include \
    --defs    extern/kwxFFI/src/kwx_defs.cpp \
    --lang    <your-lang> \
    --dir     <your-output-dir>/
```

## Consumer regeneration

### One command: `.tts/regen-consumers.ps1`

`.tts/regen-consumers.ps1` (in the kwxFFI repository) is the single command that
regenerates and verifies all six consumer trees. Run `.tts/build-release.ps1` first —
the driver uses `C:\rwCode\bin\kwxgen.exe`, the copy that script installs:

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File .tts/regen-consumers.ps1
```

For each of `kwxFortran`, `kwxGO`, `kwxJulia`, `kwxLuaJIT`, `kwxRust` and
`kwxTypeScript`, in that order, it runs from that repository root:

```sh
kwxgen generate --profile full
kwxgen verify --dir <config out_path> --profile full
```

`kwxgen` loads `kwxgen.config.json` from the current directory, so the language,
`out_path`, `lib_name` and `exports` all come from that repository's own config — nothing
is hard-coded. The driver reads the same file back to check the declared `lang` against
its table (so a wrong repository is refused, not regenerated with the wrong profile) and
to pass the config's own `out_path` to `--dir`.

`kwxTypeScript` additionally passes `--deno-check --deno-config deno.jsonc` to `verify`.
Both calls pass `--profile full` explicitly, and the driver never runs `kwxgen exports`
(which rejects `--profile`). `verify` keeps its normal strictness; the driver only
sequences it.

The driver stops at the first failure and prints the failing repository, the command and
its exit code. A second run immediately after a successful one is a no-op: `generate`
writes through `ConditionalFileWriter`, so an unchanged file keeps its contents and mtime.

### Manual regeneration, one repository at a time

When you only need one consumer (or the driver is unavailable), run the steps below
from that consumer's checkout. `full` is the default profile, but pass `--profile full`
explicitly in a script so a future default change cannot silently shrink a consumer's
surface. The sibling repositories are `kwxFortran`, `kwxGO`, `kwxJulia`, `kwxLuaJIT`,
`kwxRust` and `kwxTypeScript`:

```sh
# 1. Build kwxgen
cmake -S extern/kwxFFI/kwxgen -B build/kwxgen -G Ninja
cmake --build build/kwxgen --config Release

# 2. Regenerate the bindings at full coverage
extern/kwxFFI/bin/Release/kwxgen generate \
    --headers extern/kwxFFI/include \
    --defs    extern/kwxFFI/src/kwx_defs.cpp \
    --lang    <lang> --profile full \
    --out     <gen-dir>

# 3. Verify the generated tree is current
extern/kwxFFI/bin/Release/kwxgen verify \
    --headers extern/kwxFFI/include \
    --defs    extern/kwxFFI/src/kwx_defs.cpp \
    --lang    <lang> --profile full \
    --dir     <gen-dir>

# 4. Rebuild the consumer bindings
<rebuild>
```

| Language | `<lang>` | `<gen-dir>` | `<rebuild>` |
|---|---|---|---|
| Fortran | `fortran` | `wx/` | `cmake --build build` |
| Go | `go` | `wx/` | `go build ./...` |
| Julia | `julia` | `wx/` | `julia --project -e 'using Pkg; Pkg.precompile()'` |
| LuaJIT | `lua` | `wx/` | `luajit -e "require('kwxffi_idiomatic_gen')"` |
| Rust | `rust` | `wx/` | `cargo check --manifest-path wx/Cargo.toml` |
| TypeScript | `typescript` | `wx/` | `deno check wx/kwx_gen.ts` |

The `<gen-dir>` column is the directory to pass when a checkout differs from its
config file's `out_path`. The config file is authoritative: read `out_path` in that
repository's `kwxgen.config.json` instead of assuming a value here, and note that every
consumer currently declares `./wx` (Fortran and LuaJIT spell it `./wx/`); the earlier
`src/gen/`, `lua/wx/` and `gen/` layouts are gone.

The Rust backend emits a complete crate (`Cargo.toml` plus `src/`), so its `--out`
points at the crate root. `verify` lists the stale files when the committed tree is not
current. Commit the regenerated tree together with the kwxFFI update.

`lua` is the id for the LuaJIT backend (it is the backend's `LanguageEmitter::Name()`),
so `--lang lua` is the form every other document uses. The descriptive `--lang luajit` is
still accepted and is normalised to `lua` before dispatch, so existing scripts keep working.

The per-repository commands above remain the contract for a single checkout. The six-tree
case is `.tts/regen-consumers.ps1`, which runs the same `generate`/`verify` pair from each
repository root in one pass and stops at the first failure.

---

## Current Coverage

Coverage follows the parsed headers, so it is a report, not a table in this file:

```sh
kwxgen coverage --headers include --defs src/kwx_defs.cpp --profile full
```

One row per backend shows `wrapped`, `consumer`, `skipped`, `methods`, `free`, `events`,
`keys` and `constants`. `--json <file>` writes a deterministic JSON report,
`--inventory <file>` writes one Markdown row per parsed class with a `yes`/`no` cell per
backend, and `--require-parity` exits non-zero when any backend lags the TypeScript
reference. The gate refuses a report that holds only the reference backend, so
`--lang typescript --require-parity` fails rather than comparing TypeScript with
itself and passing. The test suite runs that gate as `binding_coverage`, which also
asserts the refusal.

## Building

`kwxgen` is a standalone C++23 program with no wxWidgets dependency. It lives in the
`kwxgen/` subdirectory of kwxFFI:

```sh
# Build from the kwxgen directory
cmake -S kwxgen -B build/kwxgen -G Ninja
cmake --build build/kwxgen

# Or from the kwxFFI root (builds kwxFFI and kwxgen together)
cmake -S . -B build -G Ninja
cmake --build build --target kwxgen
```

The binary is output to `bin/<config>/kwxgen` (e.g., `bin/Debug/kwxgen`).

## Generator inputs

Every command that builds the model (`parse`, `generate`, `verify`, `coverage`,
`audit-samples`) reads the same inputs:

- `include/` — the headers reached from `include/kwx_classes.h` (its quoted include
  expansion), plus `include/kwx_events.h`, `include/kwx_keys.h` and
  `include/kwx_constants.h`.
- `src/kwx_defs.cpp` — the hand-written constant exports, plus its generated companion
  `gen/<stem>_gen.cpp` beside it (see `surface-gen` below).
- `src/kwx_hook_signatures.tsv` — the committed hook-signature corpus: one row per
  `SetOn*` hook recording its class, setter, typedef, source file, C result, C
  parameter list, and whether the FFI implementation reads that result
  (`c_result_used`). It is produced once by `tools/gen_hook_signatures.py` and never edited
  by hand; regenerate it after the typedef census changes:

  ```sh
  python tools/gen_hook_signatures.py
  ```

  `c_result_used` is `no` only when the implementation provably discards what a non-void
  callback returns (`m_on_fatal_exception_func(m_object);` with nothing reading it). Such
  a hook can be installed through a void thunk without changing behaviour, so a binding
  does not report it unsupported merely because the typedef spells `int`. A result the
  implementation *does* read still needs its `Set<Hook>Result` publisher. The tool
  records `yes` when it cannot resolve a call site, so an unknown hook is never silently
  accepted.

  The parser opens it beside `--defs` (`src/kwx_hook_signatures.tsv`), the same way it
  finds the `gen/<stem>_gen.cpp` companion, so it needs no extra command-line input. A
  missing file is an error naming the expected path.

## Commands

### `version` / `--version` — Report, or assert, the generator version

```
kwxgen --version
kwxgen version
kwxgen version --assert <file>
```

Without `--assert`, both forms print one line — `kwxgen <major>.<minor>.<patch>` (currently
`kwxgen 1.0.0`). With `--assert`, the command reads the pin file, takes its first non-blank,
non-`#` line and compares only its MAJOR component with the running generator. A mismatch, an
empty pin and an unreadable pin each exit 1 with one line naming the problem; an accepted pin is
silent and exits 0. Run it from a consumer's configure step so a stale tool fails before anything
is built.

| Option | Description |
|---|---|
| `--version` | Print the version line. Accepted as a global flag, without a subcommand. |
| `--assert <file>` | Compare the pin file's major component with the running generator; see the contract in `../docs/runtime_contract.md`. |

```sh
bin/Release/kwxgen.exe version
bin/Release/kwxgen.exe version --assert kwxgen.version
```

### `parse` — Parse headers to JSON

```
kwxgen parse --headers <dir> --defs <file> [--out <file>]
```

Parses all kwxFFI headers and emits a JSON model of the entire FFI surface. If `--out` is omitted or set to `-`, JSON is written to stdout.

| Option | Description |
|---|---|
| `--headers <dir>` | Path to the kwxFFI `include/` directory |
| `--defs <file>` | Path to `src/kwx_defs.cpp` |
| `--out <file>` | Output JSON file (default: stdout) |

### `generate` — Generate language bindings

```
kwxgen generate --headers <dir> --defs <file> --lang <lang> --out <dir> [--check] [--wx_surface <dir>]
kwxgen generate --headers <dir> --defs <file> --lang all --wx_surface <dir>
```

Parses the headers and generates binding source files for the specified language. This command
never writes the app/runtime tree — that is `generate-app`'s job.

| Option | Description |
|---|---|
| `--headers <dir>` | Path to the kwxFFI `include/` directory |
| `--defs <file>` | Path to `src/kwx_defs.cpp` |
| `--lang <lang>` | Target language (see `kwxgen langs`) |
| `--out <dir>` | Output directory for generated files |
| `--libname <name>` | Runtime shared-lib name embedded in bindings (default: `kwxFFI`) |
| `--profile <name>` | Surface profile: `full` or `gui` (default: `full` — see [Profiles](#profiles)) |
| `--rename-report <file>` | Write a JSON report of TypeScript member renames (TypeScript only) |
| `--check` | Regenerate into a sibling staging directory, byte-compare it with `--out`, print one `MISSING\|EXTRA\|DIFF <path>` line per difference, and exit non-zero on any difference. Never writes the target. `EXTRA` is reported only for a generated file of the API tree that this run no longer produces; a file carrying the app-surface banner is left to `generate-app`. |
| `--wx_surface <dir>` | Write `<dir>/<lang>_surface.json` (JSON schema 1), a machine-readable manifest of the constructors, methods, constants, events, keys and free functions this run emitted, plus the hand-written helper and app modules. The directory is created if missing and is independent of `--out`; it must not resolve inside `--out`. The manifest is recorded by the same code that writes the binding, so it cannot drift. With `--check`, a missing or different manifest reports `MISSING`/`DIFF` and nothing is written. |

Alongside the class/constant/event/key/free records, the manifest carries the layer a port needs
but that `files` deliberately omits:

- `owned`/`dispose` on each free-function item — the *wrapper's* ownership decision (`readAndDeleteWxString`,
  `Delete`, `:Delete()`, `Base.delete!`, `drop`, `wx_<class>_delete`), recorded even when the C declaration's
  `TClass` marker says the result is borrowed.
- `helpers` and `app` groups: the per-backend helper module and application lifecycle module, each with
  `file`, an `origin` discriminator (`helper`/`app`), optional `notes` naming the repo-side modules kwxgen
  does not own, and one item per function (`name`, `params`, `ret`, `line`, `summary`, optional
  `owned`/`dispose`). Rust has no `helpers` group and says so in its `app` note.
- `appFiles` — the app-surface files this run wrote (e.g. `src/kwxApp.ts`), which `files` excludes by design
  because the app-tree prune keys on that banner split.
- `counts.helpers` / `counts.app`.

Each backend declares its layer as a static table next to the emitted module text; `CheckLayerTable` refuses a
run whose table and text disagree in either direction, so a helper added without a table row fails the build
rather than leaving the manifest silently stale.

`--lang all` is accepted only together with `--wx_surface`: it runs each backend into a throwaway staging directory, writes that language's manifest and deletes the tree, so no binding tree is produced and `--out` must be absent. The per-language form is the contract; `all` is convenience for regenerating every manifest in one pass.

### `generate-app` — Generate the app/runtime surface

```
kwxgen generate-app --headers <dir> --defs <file> --lang <lang> [--out <dir>] [--check]
```

Emits this language's app/runtime files — the surface a backend describes with
`LanguageEmitter::GenerateApp` — independently of the API tree. `generate` never writes app
output and `generate-app` never writes the API tree. The default `GenerateApp` implementation
emits nothing, so for a backend that has not implemented one this command only prunes.

Files are staged into a sibling directory, written into the target through
`ConditionalFileWriter` (an unchanged file keeps its mtime), and then stale output is deleted by
banner: every emitted file carries `Code generated by kwxgen (app surface)` in its first 96
bytes, and a regular file below `--out` that carries that app-surface banner and was not produced
by this run is removed. A file carrying only the API banner (without the app-surface marker) is
never deleted, and a hand-written file in the same tree is left alone. App output may therefore
share a directory with the API tree.

| Option | Description |
|---|---|
| `--headers <dir>` | Path to the kwxFFI `include/` directory |
| `--defs <file>` | Path to `src/kwx_defs.cpp` |
| `--lang <lang>` | Target language (see `kwxgen langs`) |
| `--out <dir>` | App output directory; defaults to `app_out_path` in `kwxgen.config.json`, resolved relative to that file |
| `--profile <name>` | Surface profile: `full` or `gui` (default: the language default) |
| `--check` | Compare the regenerated app tree with `--out` byte-for-byte and exit non-zero on any difference; never writes. `EXTRA` is reported only for its own app-surface files, so `generate --check` and `generate-app --check` can both pass on one shared directory. |

```sh
bin/Release/kwxgen.exe generate-app --headers include --defs src/kwx_defs.cpp \
    --lang go --profile full --out .private/gate_go_app
```

#### App surface output

| `--lang` | App file | Consumer-owned file in the same tree |
|---|---|---|
| `cpp` | `include/kwxapp_host.h` and `src/kwxapp_host.cpp` | — (this backend writes the kwxFFI bridge, not a binding) |
| `fortran` | `wx_app.f90` | — |
| `go` | `app.go` | — |
| `julia` | `wx_app_gen.jl` | — |
| `lua` | `app.lua` (with `events.lua`) | `src/main.cpp` (host-provided main loop) |
| `rust` | `src/app_host.rs`, relative to the crate root (`--out`) | — (the generated crate has no build script; a sample's own `build.rs` owns the link directive) |
| `typescript` | `kwxApp.ts` | — |

`cpp` is the host backend: `generate --lang cpp` is rejected and the backend is not a consumer
language, so `kwxgen langs`, `--lang all`, `coverage --require-parity` and `--wx_surface` never
include it. It exists so the `kwxApp_*` bridge is generated once and compiled into kwxFFI instead of
being hand-written in every binding; `../docs/app_bootstrap.md` is its contract.

`lua` and `rust` report `emit_entry = false`: the entry point stays in the host file, so
`generate-app` names only the helper. The generated `lib.rs` declares `pub mod app_host;`
unconditionally, so a Rust crate must run `generate-app` before `cargo build`. The per-language
symbol names are frozen in `../docs/runtime_contract.md`.

### `verify` — Verify existing bindings

```
kwxgen verify --headers <dir> --defs <file> --lang <lang> --dir <dir>
              [--profile <name>] [--deno-check] [--deno <exe>] [--deno-config <file>]
```

Checks that generated bindings in `--dir` are up to date with the current headers.
Generate and verify must use the same profile, otherwise `verify` will report the excluded
classes as missing.
With `--deno-check`, it also generates into a temp directory and runs `deno check`
on the TypeScript barrel (`kwx_gen.ts`). Without `--deno-config`, kwxgen writes a
small compile-time `kwx/platform` shim and a temporary `deno.jsonc`; pass the
consumer repo's `deno.jsonc` to type-check against the real runtime instead.

### `check` — Type-check generated TypeScript

```
kwxgen check --headers <dir> --defs <file> [--deno <exe>] [--deno-config <file>]
```

Generates TypeScript bindings into a temp directory and runs `deno check` on
`kwx_gen.ts`. No consumer tree is modified. This is the fastest way to verify an
emitter change before regenerating the consumer repo.

```sh
extern/kwxFFI/bin/Debug/kwxgen check \
    --headers extern/kwxFFI/include \
    --defs    extern/kwxFFI/src/kwx_defs.cpp \
    --deno-config deno.jsonc
```

### `diff` — Show header changes

```
kwxgen diff --headers <dir> --manifest <file>
```

Compares the current headers against a saved manifest to show what has changed.

### `langs` — List available backends

```
kwxgen langs
```

Prints the list of available language backends.

### `profiles` — List profiles and per-language defaults

```
kwxgen profiles
```

Prints every profile name and the default profile for each language.

### `audit-samples` — sample-driven demand ledger

```
kwxgen audit-samples --headers <dir> --defs <file> --samples <dir> [--samples <dir> ...]
                     --out <dir> [--lang <lang>] [--only-sample <name>] [--require-zero]
                     [--wx-headers <dir>]
```

Scans the wxWidgets sample sources, resolves every `wx` class, method, constant, event and
key they name against the parsed model and against the selected backend's generated surface,
and writes `<out>/ledger.tsv` plus `<out>/summary.md`.

`ledger.tsv` columns are `sample | lang | kind | symbol | owner | detail`. `kind` is one of
`class | method | overload | ctor | default-ctor | constant | event | key | signature`;
`owner` is one of `c-surface | model | emitter | hook | language-native | non-portable`,
plus `uncertain` when a method call's receiver type could not be inferred. Only unresolved
symbols reach the ledger.

Method calls are attributed to the receiver's class when the receiver is a local with a
known wx type, and fall back to name-only membership otherwise. A per-language allowlist
classifies string operations that the target language already provides as `language-native`.
`include/gen/kwx_exclusions.tsv` is applied when it exists.

The command self-tests against `tests/issue_tests/audit_regressions.tsv` and fails when
fewer than 80 % of the recorded historical defects are rediscovered — a mismatch means the
audit is wrong, not the history.

| Option | Description |
|---|---|
| `--headers <dir>` | Path to the kwxFFI `include/` directory |
| `--defs <file>` | Path to `src/kwx_defs.cpp` |
| `--samples <dir>` | Sample source root; repeat the flag for several roots |
| `--out <dir>` | Directory for `ledger.tsv` and `summary.md` |
| `--lang <lang>` | Only audit one backend (default: all six) |
| `--only-sample <name>` | Only scan one sample directory |
| `--require-zero` | Exit non-zero when any actionable gap remains |
| `--wx-headers <dir>` | Explicit wxWidgets headers root (else `KWX_WX_HEADERS`, else `build/_deps/wxwidgets-src/include`) |

`--wx-headers` resolution is: the flag, then `KWX_WX_HEADERS`, then the FetchContent path.
When none of the three exists the command exits non-zero and names all three; it never
silently skips the header index.

### `member-inventory` — exact per-class completeness

```
kwxgen member-inventory --headers <dir> --defs <file> --wx-headers <dir>
                        [--classes demand|<file>] --out <file> [--require-covered]
```

Lists every public member declaration the wxWidgets headers carry for each requested class
— the class plus every wx base class, one row per declaration so overloads stay visible —
and says whether the model wraps it. This replaces the line-oriented member-density
heuristic with an exact count.

`<out>` columns are `class | member | kind | declared | wrapped_name | status | reason`.
`status` is `wrapped`, `excluded` (a row exists in `include/gen/kwx_exclusions.tsv`) or
`absent`. `reason` is the exclusion reason for an excluded row and a *suggested* exclusion
reason for an absent row; `--require-covered` accepts only ledger exclusions, never a
suggestion. The command also prints one `declared=… wrapped=… pct=…` line per class.

| Option | Description |
|---|---|
| `--headers <dir>` | Path to the kwxFFI `include/` directory |
| `--defs <file>` | Path to `src/kwx_defs.cpp` |
| `--wx-headers <dir>` | Explicit wxWidgets headers root (else `KWX_WX_HEADERS`, else `build/_deps/wxwidgets-src/include`) |
| `--classes demand` | Use the classes named by `.private/demand/ledger.tsv` (default) |
| `--classes <file>` | One class name per line (`#` comments allowed) |
| `--out <file>` | Inventory TSV path |
| `--require-covered` | Exit non-zero when any public member is neither wrapped nor excluded |

### `surface-gen` — declaration + EXPORT scaffold generator

```
kwxgen surface-gen --headers <dir> --defs <file> --wx-headers <dir>
                   --classes <file> --annotations <file>
                   --decl-out <dir> --impl-out <dir> [--check]
```

Emits the C surface from the wxWidgets headers instead of by hand. For every class in the
`--classes` file it writes one block — `TClassDef`/`TClassDefExtend` plus the declarations
of that class's own public members — and the matching `EXPORT` bodies:

| Output | Contents |
|---|---|
| `<decl-out>/kwx_gen_classes.h` | one class block per class, included from `include/kwx_classes.h` |
| `<decl-out>/kwx_defs_gen.h` | `WXFFI_EXPORT` declarations for the integer constants, included from `include/kwx_constants.h` |
| `<impl-out>/kwx_gen_classes.cpp` | the `EXPORT` bodies, registered in `files_list.cmake` |
| `<impl-out>/kwx_defs_gen.cpp` | the constant `EXPORT` bodies, registered in `files_list.cmake` |

`kwx_defs_gen.cpp` is also the companion the model parser reads: `ParseDefs` opens
`gen/<stem>_gen.cpp` beside `--defs`, so `parse`, `coverage`, `generate` and `audit-samples`
see the generated constants without a second command-line option. The constants are every
file-scope and class-scoped wx enumerator that exists unconditionally on every platform
(`expwxNAME` for a global value, `expwxCLASS_VALUE` for a nested one), plus the object-like
macros listed in `src/kwx_constant_macros.txt`. A macro defined in a configuration branch is
exported with one body and `#if defined(NAME)` around the returned value, so the symbol is
identical on every build. A value the headers declare only inside a conditional
(`wxUSE_*`, `__WXMAC__`, an extended-RTTI header) is not emitted; when a sample demands it,
`include/gen/kwx_exclusions.tsv` records it with a plan §3 reason and a note. Hand-written
exports (`src/kwx_defs.cpp`, `include/kwx_constants.h`) always win: the generator skips a
name they already declare.

Output is deterministic and LF-only and is written through `ConditionalFileWriter`, so a
run that changes nothing rewrites nothing. `--check` regenerates in memory and exits
non-zero when the committed tree differs, so a header edit or a stale generated file fails
CI instead of shipping. Every generated file also records an **input digest** — the tool
identity, the `--classes` list, the annotation file, `include/gen/kwx_exclusions.tsv`,
`src/kwx_constant_macros.txt` and every wxWidgets header the shared index reads — so
`--check` fails after any of those change, even when the emitted text would be identical.

A class must never be declared twice: the parser merges two blocks silently and the C++
compiler then rejects the conflicting declarations. `surface-gen` therefore refuses to write
into the public include tree while the model still declares a requested class, and prints
`shadow: <class> …` when the output directory is outside that tree (the review-only pilot
mode). Moving a class to the generated file therefore requires removing its hand-written
block in the same change and appending the class to `src/kwx_surface_classes.txt`.

The annotation file (`src/kwx_surface_annotations.tsv`) is the only place for a
non-mechanical decision. Columns are `class`, `member`, `directive`, `value`, `note`;
`member` may be `*` (every member) or `Name#N` (the Nth overload). Directives:
`ownership` (`owned`/`borrowed`), `nullable`, `default-ctor`, `overload-suffix`, `hook`,
`skip` (plan §3 reason vocabulary), `string-shape` (`TClass`/`TString`), `receiver`
(`self`/`static`), `base-fallback`. Everything else follows conservative defaults:
class-valued parameters are borrowed and non-null **unless the header gives the parameter a
default construction of its own type** (`const wxBitmapBundle& icon = wxBitmapBundle{}`),
in which case the body tests the pointer and substitutes that same default, so a binding may
pass NULL for an argument the C++ caller may omit; a class-type return is borrowed unless
annotated `owned` (a by-value return must allocate, so it is emitted `TClassOwned` and the
upgrade is reported); a `wxString*` return is a borrowed `wxString` the binding copies; a
`char*` return is `TString`, a `::wxStrdup` copy freed with `wxCFree`.

The command prints a `needs-annotation` report with one row per member that has no
annotation, `class`, `members=`, `emitted=`, `unrepresentable=` counters per class, and a
final `pilot coverage` percentage: members emitted from defaults alone divided by the
members the shared index reports. A member whose signature needs a construct the T
vocabulary cannot express (a template type, a nested value type, a variadic list) is
skipped and listed with its reason rather than emitted as a guess.

Overload naming: the first overload keeps `Method`; later overloads append a suffix, from
the annotation, from the generator's table (`wxDC_FromDIP` / `wxDC_FromDIPSize`,
`wxFile_Create` / `wxFile_CreateOnDisk`), or as the overload ordinal. A constructor with
all-default parameters is `CreateDefault`; a member named `Create` that collides with the
constructor export takes the `OnExisting` suffix.

| Option | Description |
|---|---|
| `--headers <dir>` | Path to the kwxFFI `include/` directory |
| `--defs <file>` | Path to `src/kwx_defs.cpp` |
| `--wx-headers <dir>` | Explicit wxWidgets headers root (else `KWX_WX_HEADERS`, else `build/_deps/wxwidgets-src/include`) |
| `--classes <file>` | One class name per line (`#` comments allowed); `src/kwx_surface_classes.txt` is the committed set |
| `--annotations <file>` | The annotation TSV (`src/kwx_surface_annotations.tsv`) |
| `--decl-out <dir>` | Directory for `kwx_gen_classes.h` and `kwx_defs_gen.h` |
| `--impl-out <dir>` | Directory for `kwx_gen_classes.cpp` and `kwx_defs_gen.cpp` |
| `--check` | Verify the tree and exit non-zero when it is stale; never writes |

Regenerate and verify from the repository root:

```sh
bin/Release/kwxgen.exe surface-gen --headers include --defs src/kwx_defs.cpp \
    --wx-headers build/_deps/wxwidgets-src/include \
    --classes src/kwx_surface_classes.txt \
    --annotations src/kwx_surface_annotations.tsv \
    --decl-out include/gen --impl-out src/gen

bin/Release/kwxgen.exe surface-gen ... --check
```

### `sample-gate` — per-language sample compile gate

```
kwxgen sample-gate --headers <dir> --defs <file> --lang <lang> --samples <dir> ...
                   --out <dir> [--compile] [--toolchain <exe>] [--only-sample <name>[,<name>...]]
                   [--compiler-lines <n>]
```

Scans the wxWidgets sample sources, derives the demand each sample places on the bindings
(the classes it constructs and the members it calls through a known receiver type), emits
one reference source per sample in the selected language into `<out>/<lang>/`, and — with
`--compile` — type-checks that reference against freshly generated bindings.

The reference mentions every demanded member with its wrapper's exact arity, so the target
compiler (or type checker) is the judge: `deno check` reports `TS2339` naming the member,
`gfortran` reports `Symbol '<wx_class>_<member>' ... not found in module`, `cargo check`
reports `cannot find function ... in module crate::sys`. Missing symbols are also reported
by the command itself as `MISSING <sample> <lang> <kind> <symbol> at <file>:<line>: <reason>`,
which names the file, line and symbol whether or not the toolchain ever ran.

| Flag | Meaning |
|---|---|
| `--lang <lang>` | `typescript`, `rust`, `go`, `julia`, `lua` or `fortran` |
| `--samples <dir>` | Sample corpus root, repeatable |
| `--out <dir>` | Output root; `<out>/<lang>/` receives the generated bindings and the references |
| `--compile` | Run the adapter's toolchain over the reference |
| `--toolchain <exe>` | Override the executable the adapter would resolve |
| `--only-sample <name>[,<name>...]` | Restrict the run to one or more samples |
| `--compiler-lines <n>` | Diagnostic lines printed per failing sample (default 25, clamped to 1-200) |

The adapter for each language is `tests/sample_gate/<lang>.json`: the toolchain probe, the
compile flags, the module layout and the environment names to clear for the child. A
toolchain that is missing (or, for Go, a cgo build that exceeds the adapter's
`compile_budget_seconds`) produces `SKIP(<toolchain>: <reason>)` and exit 77 — never a
silent pass.

Diagnostics are bounded so a red run never floods the console: each failing sample prints at
most `--compiler-lines` lines (default 25, clamped to 1-200) and the whole run prints at most
1,000 lines. The complete toolchain output of a failed build is still preserved in
`<out>/compiler_logs/<lang>_<label>.log` (CRLF normalised to LF), so the bounded console is
never the only record. Reusing an `--out` directory does not accumulate references: before
generating, every `sample_gate_*` file in `<out>/<lang>/` is removed, so a second run with a
smaller `--only-sample` selection leaves only the references it emitted. The Go adapter's
build package is `<out>/go_package/`.

Scope of the gate in Phase 3: *instance* member calls on a known receiver, class presence and
class factories are blocking. Static calls (`wxString::Format`), calls on an uninferable
receiver, free functions and constant/event/key tokens are recorded in the reference as
`NOTE` lines and reported as advisory — their target-language spelling is owned by
`audit-samples` and by the constants/events phase. A member name that neither the model nor
the wx headers declare on the receiver is `uncertain`, not missing, matching the audit's
classification.

The command is deterministic (LF, stable ordering) and the reference text does not embed
the output directory, so two runs into separate directories are byte-identical.

```sh
bin/Release/kwxgen.exe sample-gate --headers include --defs src/kwx_defs.cpp \
    --lang typescript --samples C:/rwCode/wxSamples/src --only-sample minimal \
    --out .private/gate_typescript --compile
```

### `mixin-report` — mixin-table drift report

```
kwxgen mixin-report --headers <dir> --defs <file> --wx-headers <dir> [--out <file>]
```

Measures how far the hand-maintained `BuildMixinMap` table in `kwxgen/src/class_parser.cpp`
has drifted from what the wxWidgets headers say. The table stays hand-maintained: the header
index is a text index, so it keeps one block per class name across the `wx/msw` and
`wx/generic` variants, collapses a template base list to the template name, and cannot see
platform-conditional inheritance. The command is evidence, never a gate.

It prints, sorted:

| Line | Meaning |
|---|---|
| `MIXIN-CANDIDATE <consumer>\t<mixin>\t<header>:<line>` | A declarative mixin the headers reach from `<consumer>` but the model does not link |
| `MIXIN-PHANTOM <class>` | A `mixin_map` name that resolves to no parsed class |
| `MIXIN-SUMMARY mixins=<n> links=<m> candidates=<k>` | Number of mixin classes, table links, and candidates |

`--out` also writes the same text to a file. The exit code is 0 whatever the candidate
count: review a candidate, decide whether it needs a `BuildMixinMap` link, then update
`tests/checks/mixin_report.py`'s `EXPECTED_CANDIDATES` and `.private/plan_state.md`.

| Option | Description |
|---|---|
| `--headers <dir>` | Path to the kwxFFI `include/` directory |
| `--defs <file>` | Path to `src/kwx_defs.cpp` |
| `--wx-headers <dir>` | Explicit wxWidgets headers root (else `KWX_WX_HEADERS`, else `build/_deps/wxwidgets-src/include`) |
| `--out <file>` | Also write the report to this file (default: stdout only) |

### `probe-gen` — behaviour-probe corpus

```
kwxgen probe-gen --out <file> [--headers <dir>] [--defs <file>]
```

Emits `tests/surface/probe_cases.json`, the corpus `tests/checks/surface_fidelity.py`
executes. Every case is derived from the parsed model and names one call the C surface
exports; nothing in the file is hand-written. `--headers` and `--defs` default to `include`
and `src/kwx_defs.cpp`, so the documented command runs from the repository root.

The pass enumerates these families (`tests/checks/_probe_actions.py` is the shared
vocabulary; the child process and the driver resolve a case's `action` through it, so the
two cannot drift):

| Action | What it calls |
|---|---|
| `factory_nonnull` | the class factory (`TClass`/`TClassOwned`/`void*` return); the instance must be non-null |
| `getter_scalar` | a receiver-only `Get*`/`Is*` call returning a plain scalar |
| `setter_roundtrip` | `Set<Name>(value)` then `Get<Name>()`; the value must survive |
| `dispose` | `<Class>_Delete(instance)` on a freshly created instance |
| `owned_return_dispose` | an owned (`TClassOwned`) return: non-null and deleted exactly once |
| `hook_install` | `<Class>_SetOn<Hook>(instance, callback)` |
| `hook_result` | `<Class>_SetOn<Hook>Result(instance, value)` |
| `hook_base` | the `<Hook>Base` fallback on the hooked receiver |
| `hook_invoke` | the hooked virtual, reached through its own wrapper, must call back |

Each case carries `id`, `class`, `action`, `assert_mode` (1 by default), `assert_reason`
(empty unless `assert_mode` is 2), `create` (the factory the action needs), `probe` (the
call under test), `verify` (an optional second call), `returns` and `expect`. The record is
uniform, so a reader never has to distinguish "absent" from "empty". Argument slots are
plain kinds (`int`, `uint`, `long`, `ulong`, `short`, `int64`, `uint8`, `size`, `double`,
`float`, `ptr`, `string`); `TRect`/`TPoint`/`TSize` parameters are expanded to their integer
slots, so no struct is ever described by hand.

Cases the model cannot express are omitted, never invented:

* a window-derived class needs a parent window and a running `wxApp`, neither of which the
  model describes, so it contributes no case;
* a factory whose parameters include a `TClass`/`TClassOwned` value needs an object the
  corpus cannot supply, so that constructor is skipped;
* a hook case needs the matching `SetOn…` setter in the model, and its invoke/base cases
  need a wrapper the model can point at.

Output is deterministic and LF-only and is written through `ConditionalFileWriter`, so a run
that changes nothing rewrites nothing. The file is generated — never edit it by hand; change
the generator and rerun.

| Option | Description |
|---|---|
| `--out <file>` | Path of the generated corpus (`tests/surface/probe_cases.json`) |
| `--headers <dir>` | Path to the kwxFFI `include/` directory (default: `include`) |
| `--defs <file>` | Path to `src/kwx_defs.cpp` (default: `src/kwx_defs.cpp`) |

```sh
bin/Release/kwxgen.exe probe-gen --out tests/surface/probe_cases.json
```

## Profiles

A profile selects how much of the kwxFFI surface a language binding exposes.

| Profile | Description |
|---|---|
| `full` | Every parsed class, free function, event, key and constant. |
| `gui` | Drops base-utility classes (regex, XML, threads/sync, sockets/HTTP/FTP, URL/URI, streams/compression, process spawn, config parsing, date/time, variants, text/temp files) because the runtime's standard library already provides that functionality. Any class still referenced by a retained signature is kept, so the generated code continues to compile. |

Default profile per language:

| Language | Default profile |
|---|---|
| `fortran` | `full` |
| `go` | `full` |
| `julia` | `full` |
| `lua` | `full` |
| `rust` | `full` |
| `typescript` | `full` |

`full` is the default for every backend: each one exposes every class with at least one
valid method plus a wrapper type for every zero-method direct `wxEvent` subclass. `gui` is
never a default — pass `--profile gui` to opt down to the base-utility-filtered surface.

The `exports` command always emits the complete surface and rejects `--profile`.

### Profile categories

Every class in the parsed model belongs to exactly one category. The authoritative,
regenerated list is the coverage inventory:

```sh
kwxgen coverage --headers include --defs src/kwx_defs.cpp \
    --inventory .private/coverage_expansion_inventory.md
```

It writes one Markdown row per parsed class:
`class | methods | gui | fortran | go | julia | lua | rust | typescript`.

| Category | In `gui`? | Meaning |
|---|---|---|
| `gui` | yes | Wrapped and exposed in every profile. |
| `base-utility` | no | The Go/Julia standard library already provides this functionality (date/time, filesystem paths, streams and compression, XML, threads/sync, process spawn, sockets/HTTP/FTP, URL/URI, regex, memory buffers, command-line parsing, dynamic libraries, variants, text/temp files, tokenizers, containers). Listed in `GuiExcludedClasses()` in `kwxgen/src/profile.cpp`. |
| `msw-excluded` | no | MSW-only and never wrapped (`wxAutomationObject`, `wxActiveXContainer`). |
| `legacy` | no | Deprecated base class, never wrapped (`wxNodeBase`, `wxVariantData`, `wxObjectRefData`). |

`wxFileName`, `wxDir`, `wxDirTraverser`, `wxStandardPaths`, `wxConfigBase`,
`wxFileConfig`, `wxLocale`, `wxUILocale`, `wxNumberFormatter` and `wxTranslations` stay
in `gui` by an explicit scope decision, even though a runtime could substitute its own
implementation.

MSW-only classes that survive through the alias pattern in
`include/kwx_msw_aliases.h` (`wxTaskBarButton`, `wxRegConfig`, `wxRegKey`,
`wxDDEClient`, `wxDDEServer`, `wxAuiMSWToolBarArt`, `wxWebViewIE`, `wxWebViewEdge`)
stay in `gui`.

### Explicitly not wrapped: `wxDialUpManager`

`wxDialUpManager` is obsolete and is **not included** in kwxFFI. There is no declaration for
it in `include/` and no wrapper in `src/`, so no binding is generated for any language and it
is absent from every profile, including `full`. Its companion `wxDialUpEvent` was dropped
with it. Both are declared in `wx/dialup.h` only when `wxUSE_DIALUP_MANAGER` is enabled (it is
not on macOS), so wrapping them would break the macOS build.

### Rule: a new class must be classified

Adding a class to `include/` without classifying it is a defect: `--profile gui` would
still wrap a base-utility class the runtime already provides. To add a class:

1. Run `kwxgen parse --headers include --defs src/kwx_defs.cpp --out <model.json>`.
2. Regenerate the inventory with
   `kwxgen coverage --headers include --defs src/kwx_defs.cpp --inventory .private/coverage_expansion_inventory.md`.
3. If the class is `base-utility`, add its exact name to `GuiExcludedClasses()` in
   `kwxgen/src/profile.cpp`, keeping the list sorted.
4. Confirm `kwxgen generate --lang go --profile gui --out <temp>` omits it while the
   default `full` profile includes it.

A `base-utility` class that a retained signature still references (as an ancestor,
mixin, parameter type or return type) is added back automatically, so the generated
bindings continue to compile. That is why `wxDateTime`, `wxVariant`, `wxArray`,
`wxArrayString`, `wxList`, `wxStreamBase`, `wxInputStream` and `wxOutputStream` appear
in `gui` output even though they are `base-utility`.
