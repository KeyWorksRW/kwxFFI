# kwxgen changelog

kwxgen's own version is separate from the version of the bindings it generates: it tracks the
*policy* of the generator, so a consumer repository pins the kwxgen **major** version it was
regenerated against. The pin is a one-line `kwxgen.version` file (blank lines and `#` comments
are ignored) asserted at configure time:

```
kwxgen version --assert kwxgen.version
```

`--assert` compares only the MAJOR component, so a pin of `1.0.0` accepts any `1.x.y` release and
rejects `2.0.0` with `kwxgen major mismatch: pinned 2.0.0, running 1.0.0`. `kwxgen --version`
(or `kwxgen version`) prints the running version.

## Unreleased — the `cpp` host backend publishes the application bridge

Additive to the generator contract, so `kwxgen/src/kwxgen_version.h` stays `1.0.0`: the new
backend adds a generated file set, and no existing backend's emitted bytes change.

### `cpp` host backend

`kwxgen generate-app --lang cpp` emits `include/kwxapp_host.h` and `src/kwxapp_host.cpp` — the C
application bridge (`kwxApp_Initialize`, `kwxApp_MainLoop`, `kwxApp_Shutdown`, the property getters,
the event helpers, the idle timer and the post-dispatch hook). kwxFFI compiles these into its own
library, so a process has exactly one definition of each `kwxApp_*` symbol no matter how many
bindings it links. The backend is **not** a consumer language: `generate --lang cpp` is rejected,
`IsConsumerBackend()` is `false`, and it is excluded from `--lang all`, `langs`,
`coverage --require-parity` and `--wx_surface`. `kwxFFI/kwxgen.config.json` declares
`"lang": "cpp"` with `app_out_path: "."`, so bare `generate-app --check` is this repository's gate
for the bridge.

- `coverage` now ignores a `lang` supplied by `kwxgen.config.json`; only a command-line `--lang`
  selects a backend. A repo-level `"lang"` (e.g. `cpp` in kwxFFI, `typescript` in a consumer repo)
  no longer rejects the parity gate or narrows it to a single backend compared with itself.
- `coverage --require-parity` refuses a report that contains only the TypeScript reference
  backend. The gate skips the reference when it compares, so such a run checked nothing and
  still exited 0. It now fails with `parity check has nothing to compare`. Ignoring the
  config-file `lang` removed the way that state was reached, but the gate no longer depends on
  its caller to avoid it. `tests/checks/binding_coverage.py` asserts the refusal alongside the
  real parity run, so a reintroduced vacuous gate fails CI.

### Post-dispatch hook

The bridge gains `kwxApp_SetPostDispatchHook(callback, data)` and
`kwxApp_ClearPostDispatchHook()`. The callback runs after every `Dispatch()` and after every
`ProcessPendingEvents()` drain, so a runtime whose own jobs must interleave with wxWidgets events
(the QuickJS host's job pump) registers it once at startup. It is never called while no GUI
application exists, so a console run is unaffected.

### Export set

The bridge's 37 symbols are appended to the export list from `CppHostBridgeSymbols()`, so the
emitted header/source and `kwxffi_exports.def` / `.map` / `.exp` cannot drift apart. A new
`kwxApp_*` symbol must be added to that list or it is missing from the export digest.

### lua — app modules move into `wx/`

`generate-app` now writes `wx/app.lua` and `wx/events.lua` (the repository's `app_out_path`), and
the surface manifest records `wx/app.lua`. The hand copies in `lua/wx/` are gone; the LuaJIT
bytecode table and `lua/wx/init.lua` point at the generated modules.

### rust — the `cc` build dependency is gone

`wx/Cargo.toml` no longer declares `[build-dependencies] cc = "1"`. The generated crate has no build
script: the link directives stay in each sample's own `build.rs`, outside the generated tree.

### Per-consumer breakages

These are the cutover edits each sibling repository must take — a checkout that regenerates without
them fails to build:

- **kwxLuaJIT** — `src/kwxApp.{h,cpp}` deleted, `lua/wx/{app,events}.lua` deleted; run
  `generate-app` before the bytecode step or `require "wx.app"` resolves to nothing.
- **kwxFortran** — `src/kwxApp.cpp` and the hand-written `src`-tree app module are both deleted;
  `wx/wx_app.f90` is now `generate-app` output. `file_list.cmake` globs `wx/*.f90`, so a stale
  `wx/wx_app.f90` is caught by `generate-app --check`, not by the compiler.
- **kwxRust** — `src/kwxApp.cpp` deleted and the `cc` build-dependency removed from
  `wx/Cargo.toml`; no build script compiles a C++ bridge any more.
- **kwxFFI** — the `CApp` sample tree is deleted; `docs/app_bootstrap.md` now carries the
  bootstrap contract (sequence, console path, subsystem rules, string ownership, the 100 ms idle
  floor and the `kwxApp_` prefix overlap).

## Unreleased — the surface manifest describes the hand-written layer

Additive within `schema: 1`; no emitted binding bytes change. `--wx_surface` now records:

- `owned`/`dispose` on every free-function item that the caller must release, taken from the backend's
  own predicate (`IsOwningWrappedReturn` in TypeScript, `IsOwnedWrappedReturn` in Go, and so on) rather
  than from the C declaration's `TClass`/`TClassOwned` marker.
- a `helpers` group for each backend's helper module and an `app` group for its application lifecycle
  module, each with `file`, `origin`, optional `notes`, and one item per function including the doc
  `summary`; both groups are omitted when a backend has no such layer (`rust` has no helper module).
- `appFiles`, the app-surface files a run wrote (`files` still excludes them), and `counts.helpers` /
  `counts.app`.

`CheckLayerTable` verifies each backend's static layer table against the emitted text and fails the run
when a declaration has no table row or a row's anchor is absent. `tests/checks/surface_manifest.py` is
the acceptance suite.

## 1.0.0 — the generated app surface

The first *app-policy* release: `generate-app` now emits each backend's application layer, so one
regeneration can change six published APIs at once — which is why a consumer pins the major.
Every entry below is additive (a new generated file) unless it carries a **breaking** marker.

### fortran

`generate-app` emits the complete `wx/wx_app.f90` module (including `wx_set_top_window`), replacing
the hand-written copy that used to live in the Fortran repository's `src/` tree (now deleted).

### go

**breaking** — `SafeYield` is no longer hand-written; it is generated from `wxSafeYield` and
therefore takes `(window unsafe.Pointer, only_if_needed bool)` instead of `(win unsafe.Pointer)`.
`Bell`, `Yield` and `InitAllImageHandlers` are now generated free functions with unchanged
signatures.

Additive: `wx/app.go` (`Run`, `SetTopWindow`) and the `wxPoint`/`wxSize`/`wxRect` value types in
`wx/types.go`.

### julia

`generate-app` emits `wx_app_gen.jl` — the module lifecycle and entry point; the `wx_connect!`
event helpers it owns go to `wx_events_gen.jl`.

### lua

`generate-app` emits `app.lua` — the generated application host for the LuaJIT backend.

### rust

**breaking** — the app host is emitted as `src/app_host.rs` (not `app.rs`, which is the generated
`wxApp` class), and the generated `lib.rs` declares `pub mod app_host;`, so `generate-app` must
run before `cargo build`.

### typescript

`generate-app` emits `kwxApp.ts` — the runtime's application lifecycle layer, byte-identical to
the formerly hand-maintained `src/kwxApp.ts` after the generation banner.
