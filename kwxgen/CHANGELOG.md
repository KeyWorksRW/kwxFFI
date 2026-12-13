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

## Unreleased — a C `long` is ABI-width, not always 64 bits

The typescript backend spelled every `long`/`unsigned long` as `i64`/`u64`. That conflated
64-bit *pointers* (true on every supported platform) with 64-bit *`long`*, which is only true
on LP64: on Win64 `long` is 32 bits, so a thunk declared `std::int64_t` read all of RAX while
the callee defined only EAX. `wxGetNumberFromUser()` therefore handed a cancelled dialog back
as `4294967295n` instead of `-1n`, and every `=== -1n` guard never matched — the raw value
reached `wxStatusBar::SetFieldsCount` and tripped wx's "too many fields" assert.

The two ABI-width types now emit the new native spellings `c_long`/`c_ulong`, which
kwxTypeScript declares as C `long`/`unsigned long` and widens to a bigint at exactly
`sizeof(long)`. `time_t` stays `i64` and `wxUIntPtr`/`uintptr_t`/`size_t` stay `usize`.

This changes the result spelling of 91 functions and the parameter spelling of 420
parameters in the TypeScript corpus (the JavaScript type stays `bigint`, so no call site
changes). Consumers must regenerate their `wx/` tree and rebuild; `kwxgen/src/kwxgen_version.h`
stays `1.0.0` because the generated symbol set is unchanged.

Reported by kwxTypeScript (statbar sample).

## Unreleased — a header default is what a NULL class pointer means

`surface-gen` now treats a class-valued parameter whose header declaration carries a
default construction of its own type (`const wxBitmapBundle& icon = wxBitmapBundle{}`,
`const wxString& text = wxString()`) as omittable: the parameter still crosses as
`TClass(...)`, but the body tests it and substitutes that same default instead of
dereferencing unconditionally. Before this, a binding had to manufacture an empty object
to call a member the C++ caller may call with nothing, and passing NULL crashed.

Only `T{}`/`T()` defaults are covered. Any other default (`= wxID_ANY`,
`= wxDefaultPosition`, a string literal) is left strict, because substituting `T()`
would silently select a *different* value than the header's default. A `nullable`
annotation still exists for a NULL that means something else entirely.

Affected exports (`src/gen/kwx_gen_classes.cpp`) — fourteen bodies across twelve members:
`wxBackstage_AddButton`, `wxBackstageButton_Create`/`_CreateOnExisting`,
`wxBackstageCallout_Create`/`_CreateOnExisting`, `wxBackstageItemList_AddItem`,
`wxNotificationMessageBase_AddAction`, `wxPenInfo_CreateDefault`,
`wxPowerResourceBlocker_Create`, `wxSVGAccessibleGroup_Create`,
`wxThumbBarButton_Create`/`_CreateOnExisting`, `wxWebCredentials_CreateDefault` and
`wxWebSession_New`. Signatures and export names are unchanged, so no consumer needs a
regeneration beyond the new bodies. `tests/expected/symbols.sha256` moved from 19,100 to
19,135 for the exports the other changes in this tree added, not for these bodies (which
add and remove nothing).

Reported by kwxLua: `wxBackstage:AddButton(id, label)` crashed natively on a nil icon.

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

## Unreleased — a free item can name its own file, so a Go class static is not `raw`

Additive within `schema: 1`; no emitted binding bytes change. `--wx_surface` now records an optional
per-item `file` on a `free` item, written only when the declaration is not in the group's own file. Go
binds every class static as a package-level function inside `<class>_gen.go` (`SecretValue_Wipe`,
`SecretStore_GetDefault`), so `go_surface.json` free items grow from 334 to 1,323 and each carries the
file its line belongs to; every other backend's manifest is byte-identical. `key_wx_surface` renders the
item's own file in `@<file>:<line>`, which is what lets those functions resolve as first-class wrappers
instead of `raw` C symbols. `tests/checks/surface_manifest.py` gains a `static-free-functions` rule
asserting the three reported names resolve that way.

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
