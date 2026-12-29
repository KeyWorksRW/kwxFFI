# Issue #107 verification package

Issue: **#107 — lib: wxEvtHandler_Bind records and parked wxClosure handles are never released when the owning dialog/window is destroyed**

Reproducer: `python tests/issue_tests/verify_107/repro.py`

Exit codes: `0` fixed, `1` still broken, `77` skipped when neither a `kwxgen` executable nor a built shared library is found.

## What changed

| Item | Surface | Change |
| --- | --- | --- |
| `wxClosure` base class | `include/kwx_wrapper.h` | Changed `class wxClosure : public wxClientData` to `class wxClosure : public wxObject`, matching `TClassDefExtend(wxClosure, wxObject)` in `include/kwx_classes.h:1900`. `wxObject_Delete` on an unbound, unowned closure is now formally legal, as the header already claimed. Added a `bool m_owned` flag, a `bool owned = false` constructor parameter, and `SetOwned()`. |
| Bound records | `src/kwx_wrapper.cpp` | `wxCallback::~wxCallback()` now erases every `kwxBoundRecord` whose `callback == this` BEFORE calling `DecRef()`. wxWidgets deletes the callback in `~wxEvtHandler`, `DoUnbind` and `OnSinkDestroyed` (wxWidgets `event.cpp:1257`, `:1863`, `:2062`), so the record is released in every teardown path without a tracker node. `wxEvtHandler_UnbindClosure` no longer erases the record ahead of `Unbind()`; `~wxCallback` does it on success and a `kwxForgetBoundRecordsForCallback` call covers the `Unbind()`-returned-false case. |
| Owned closures | `include/kwx_wrapper.h`, `src/kwx_wrapper.cpp`, `include/kwx_classes.h` | New exports `wxClosure_CreateOwned`, `wxEvtHandler_BindOwned`, `wxEvtHandler_ConnectOwned`. An owned closure delivers the null-event notification first and then deletes itself inside `DecRef()` when its refcount reaches 0; it never reaches `KwxClosureRegistry`. The existing `wxClosure_Create`, `wxEvtHandler_Bind`, `wxEvtHandler_Connect` keep their exact signatures and park-and-revive semantics for unowned handles. The ordering contract (notify, then free) and the use-after-free rule for deleting a still-bound closure are documented on the `wxClosure` class comment. |
| Diagnostics | `include/kwx_constants.h`, `src/kwx_wrapper.cpp` | New free functions `kwxDebug_GetParkedClosureCount()` (over `KwxClosureRegistry`) and `kwxDebug_GetBoundRecordCount()` (over `s_bound_records`), so any binding can assert the acceptance criteria. Both are free functions (no `<prefix>_<Method>` spelling, so the class parser does not invent a `kwxDebug` class). |
| Fortran | `kwxgen/src/lang/lang_fortran.cpp` | `wx_connect` now emits `wxEvtHandler_ConnectOwned` and `wx_bind` emits `wxEvtHandler_BindOwned`; both symbols were added to the module's `event_interfaces` import set. The generated `wx_events.f90` no longer creates a closure that is only parked. |
| Julia | `kwxgen/src/lang/lang_julia.cpp` | `wx_connect!` now creates its closure with `wxClosure_CreateOwned` and installs it through `bind_owned` (the idiomatic `wxEvtHandler_BindOwned` wrapper), so a per-connection closure is freed after its null-event notification. |
| LuaJIT, lua_capi | `kwxgen/src/lang/lang_luajit.cpp`, `kwxgen/src/lang/lang_lua_capi.cpp` | `events.lua` `connect()` and `connect_shared()` create the closure with `wxClosure_CreateOwned` and call `wxEvtHandler_ConnectOwned`; the comments were updated to match. |
| Go | `kwxGO/src/go_events.cpp` | `kwxGO_Connect` creates the closure with `new wxClosure(go_trampoline, gc, true)` (owned), so the closure and its `GoClosure` wrapper are freed after the null-event notification instead of parked for the process lifetime. |
| C-side helpers | `src/kwx_extra.cpp`, `src/wx_process.cpp`, `src/kwx_treectrl.cpp` | `wxTimerEx::Connect`, `wxProcessEx::Connect` and `kwxTreeItemData`'s constructor/`SetClientClosure` now mark the connected closure owned and hold a reference (`IncRef`/`DecRef`) instead of assuming the caller will release it; `kwxTreeItemData` no longer raw-deletes a closure in its destructor and `wxTreeCtrl_SetItemClientClosure` builds the new item data before deleting the old one so re-setting the same closure is safe. |

## Verification performed

Build (owning tree, Debug), clean, 0 warnings:

```bat
cmake --build build --config Debug --target kwxFFI kwxFFI_shared
```

Code generator (Release), clean:

```bat
cmake --build build --config Release --target kwxgen
```

Cheap suite:

```bat
ctest --test-dir build/tests -C Release -L cheap --output-on-failure
```

All 13 tests pass (`parser_tests`, `sample_scan_tests`, `guard_lint`, `guard_parity`, `signature_parity`, `app_config`, `checker_self_test`, `c_includability`, `binding_coverage`, `surface_manifest`, `export_snapshot`, `deno_check`, `backstage_default_args`).

Symbol resolution against the built DLL:

```bat
python tests/checks/symbol_resolve.py --root . --library lib/shared/Debug/kwxFFI.dll --kwxgen bin/Release/kwxgen.exe
```

All 19,141 symbols resolved.

Reproducer:

```bat
python tests/issue_tests/verify_107/repro.py
```

All checks pass.

## Export surface

The exported surface changed on purpose (5 added symbols, no removed symbols, no existing signature altered). The baseline was refreshed with:

```bat
python tests/checks/export_snapshot.py --root . --kwxgen bin/Release/kwxgen.exe --update
```

New digest:

- `count 19141`
- `sha256 7b3b61f1fb3b4a0df6d2ecf8bbde3e20958f6ca6e56d3c107ab40d3ab45f9804`

## Pre-fix behaviour

The assertions target surface that does not exist in `HEAD` and defects present there, so they fail before the fix:

- `wxClosure` was derived from `wxClientData`, so the header's `TClassDefExtend(wxClosure, wxObject)` was a lie and `wxObject_Delete` on a closure was UB.
- no `wxClosure_CreateOwned`, `wxEvtHandler_BindOwned`, `wxEvtHandler_ConnectOwned`, `kwxDebug_GetParkedClosureCount` or `kwxDebug_GetBoundRecordCount` exports; the export manifest and the Fortran `wx_events.f90` lacked them.
- `~wxCallback` did not touch `s_bound_records`; `wxEvtHandler_UnbindClosure` erased the record before calling `Unbind`.
- `DecRef` always parked; no owned path existed.
- the runtime assertions (`kwxDebug_GetBoundRecordCount() == 0` after `wxEvtHandler_Delete`, `kwxDebug_GetParkedClosureCount() == 0` after owned bindings die) fail because the symbols are absent and, even if present on `HEAD`, would report leaked records/parked handles.

(This session could not run the unpatched binary because the workspace forbids `git stash`/checkout here; the pre-fix state is the `HEAD` side of the recorded diffs, which the assertions match one-for-one.)

## Notes and follow-ups

- `wxEvtHandler_GetClientClosure` / `wxEvtHandler_SetClientClosure` in `src/kwx_wrapper.cpp` were moved from the `wxClientData` slot (`GetClientObject`/`SetClientObject`) to the untyped client-data slot (`GetClientData`/`SetClientData`), because `wxClosure` no longer derives from `wxClientData`. Round-trip behaviour is unchanged (same pointer, non-owning, one slot). The slot is shared with `wxEvtHandler_GetClientData`, as before.
- Unowned closures remain parked until process exit by design (the rebindability contract relied on by the TypeScript popup sample). The per-connection emitters and helpers now use the owned path: Fortran `wx_connect`/`wx_bind`, Julia `wx_connect!`, LuaJIT `events.connect`/`connect_shared`, lua_capi `events.connect`/`connect_shared`, Go `kwxGO_Connect`, and the C-side `wxTimerEx`, `wxProcessEx` and `kwxTreeItemData` helpers. `wxListCtrl_SortItems2` was deliberately left unowned: it invokes a caller-owned closure synchronously and samples reuse one closure across repeated sorts, so deleting on a per-sort `DecRef` would break reuse. TypeScript `bindEvent` and the Rust `Closure::new` sample call sites live in consumer repositories and use the auto-emitted `createWxClosureOwned`/`BindOwned`/`create_owned`/`bind_owned` wrappers once those repositories regenerate `wx/`.
- `kwxClosureRefData::~kwxClosureRefData` (`wxObject_SetClientClosure` path) still calls `delete m_closure` with no refcount/parked check (issue comment ask 4). It is unchanged; a follow-up should either guard it or document the single internal use.
- Windows is the only platform buildable here. The new code is platform-independent; CI on Linux/macOS should confirm.
