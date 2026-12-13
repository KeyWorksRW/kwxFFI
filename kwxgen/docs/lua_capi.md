# The `lua_capi` backend

`kwxgen generate --lang lua_capi --out <tree>` emits a portable Lua binding tree: the same
Lua surface the `lua` (LuaJIT) backend emits, built against **typed stubs** instead of
`ffi.cdef`/`ffi.C`. Nothing in the emitted tree parses a C declaration or builds a call site at
run time, so it loads on unmodified upstream Lua 5.1–5.5 with no LuaJIT.

The `lua` backend and its `wx/` output tree are untouched. `lua_capi` is a separate language id
with its own output directory; folding it onto `lua` would overwrite the LuaJIT baseline that
`verify --lang lua` compares against.

## Output layout

```
<out>/
  kwx_stubs.tsv                     signature manifest, one row per exported C symbol
  kwx-stubs/Cargo.toml              crate the host links
  kwx-stubs/src/lib.rs              one kwx_stub_<export> forwarder per export
  kwxffi_gen.lua                    entry point; returns the typed-stub table
  kwxffi_classes_gen.lua            class-method prototype index (symbol -> C prototype)
  kwxffi_freefuncs_gen.lua          free-function prototype index
  kwxffi_events_gen.lua             EVT_* accessor table (lazy, cached)
  kwxffi_keys_gen.lua               K_* accessor table (lazy, cached)
  kwxffi_constants_gen.lua          constant accessor table (lazy, cached)
  kwxffi_helpers_gen.lua            wxs / wxs_free / wxs_to_str / borrow_wxs / ptr / ...
  kwxffi_idiomatic_gen.lua          master module over every class module
  kwxffi_freefuncs_idiomatic_gen.lua free-function wrappers
  <class>_gen.lua                   one module per wrapped class (1050 today)

<out> (via generate-app --lang lua_capi):
  app.lua                           wx.App wrapper over the kwxApp_* bridge
  events.lua                       event bridge over the host trampoline primitives
```

`<class>_gen.lua`, `events.lua`, `app.lua` and `kwxffi_helpers_gen.lua` carry the app-surface or
generated banner exactly as the other backends do, so `--check` and the stale-file prune work.

## The stub table

`require("kwx_stubs")` is the host's table of the 19k+ exports. Each entry is a Lua-callable
function implementing one kwxFFI export. `kwxffi_gen.lua` returns that same table after proving it
is complete: it walks `__symbol_count()` / `__symbol_name(i)` and raises, naming the first missing
symbol, if the host table disagrees with `kwx_stubs.tsv`.

The crate `kwx-stubs/src/lib.rs` is generated from the same rows. Each stub is

```rust
#[link_name = "<export>"]
pub fn real_<export>(...) -> ...;          // the real kwxFFI symbol

#[no_mangle]
pub extern "C" fn kwx_stub_<export>(...) -> ... { unsafe { real_<export>(...) } }
```

The `kwx_stub_` prefix keeps the stubs from colliding with kwxFFI when both are linked into one
binary; the host publishes them under their unprefixed names.

## The call convention (D3.3)

`intptr_t` for every handle. A `TClass`/`TSelf`/`TClassRef` return and any object-handle
parameter cross the stub boundary as `intptr_t`, which arrives in Lua as a **plain number**. That
is what keeps the ~1,038 `tonumber(ptr) == 0` guards meaningful: `tonumber` of a handle is its
value, including `0`. A genuinely `void*`-returning export keeps `void*`, and its null value
arrives as Lua `nil`, which the first half of the same guard (`ptr == nil or tonumber(ptr) == 0`)
already catches.

Therefore:

* a null pointer is `nil`;
* an integer/handle is a Lua number;
* **never** test `type(value) == "cdata"` — a number or `nil` never answers that, so it is always
  false. Recognise a wrapper (a table) with `type(value) == "table"`; pass handles and `nil`
  through unchanged.

`kwx_stubs.tsv` records both spellings per symbol: the stub types a Lua module sees, and the real
C types the forwarding declaration spells. They differ only for a handle.

## Host primitives the runtime modules use

Beyond one entry per export, the host table provides:

| entry | purpose |
|---|---|
| `__string(ptr)` | read a NUL-terminated UTF-8 C string |
| `__callback(fn, arity)` | anchor a Lua closure behind an arity-matched C trampoline; returns its address |
| `__release(address)` | release a trampoline created by `__callback` |
| `__box_int(value)` | anchor an 8-byte cell holding `value`; returns its address (the shared-closure data word) |
| `__unbox_int(address)` | read that cell back |
| `__box_free(address)` | release the cell |
| `__symbol_count()`, `__symbol_name(i)` | enumerate the exported set, so the entry point can prove completeness |

`events.lua` uses `__callback`/`__release`/`__box_int`/`__unbox_int`/`__box_free`; the helpers use
`__string`.

## Symbol-set contract

The stub surface is built from `CollectExportSymbols()`, the same source the `.def`/`.map`/`.exp`
files come from. Any symbol it names with no recorded signature is emitted with a fallback
`int (void)` prototype **and reported as an error**, so the surface can shrink only with a
diagnostic — never silently.

## Verification

```
kwxgen generate --headers include --defs src/kwx_defs.cpp --lang lua_capi --out <tree>
kwxgen generate-app --headers include --defs src/kwx_defs.cpp --lang lua_capi --out <tree>
kwxgen verify --headers include --defs src/kwx_defs.cpp --lang lua --dir <kwxLuaJIT>/wx
```

The last command must report exactly the differences it reported before this backend existed: the
`lua` output is byte-identical to the pre-existing baseline.
