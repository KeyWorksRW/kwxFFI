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

## 1.0.0 — the generated app surface

The first *app-policy* release: `generate-app` now emits each backend's application layer, so one
regeneration can change six published APIs at once — which is why a consumer pins the major.
Every entry below is additive (a new generated file) unless it carries a **breaking** marker.

### fortran

`generate-app` emits the complete `wx_app.f90` module (including `wx_set_top_window`), replacing
the copy that used to be hand-written in `../kwxFortran/src/wx_app.f90`.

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
