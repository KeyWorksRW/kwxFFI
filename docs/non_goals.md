# Non-portable constructs

kwxFFI exposes wxWidgets through a C ABI, and a C ABI cannot carry every C++ idiom. This
document lists the idioms that deliberately never cross that boundary, with the portable
construct a port should use instead, so that reading a wxWidgets sample and finding no
equivalent call is not a mystery. The list is not advisory: every row of
`include/gen/kwx_exclusions.tsv` whose reason word is `non-portable` must be described here,
and `tests/checks/exclusion_policy.py` enforces that correspondence. A construct described on
this page is not a missing binding; filing it as a gap is a false report.

## C++ exceptions

**The idiom.** `try` / `catch` / `throw`, and the wxWidgets compatibility spellings
`wxTRY` / `wxCATCH` / `wxTHROW`.

**Why it cannot cross.** A throw unwinds the C++ stack through frames that a foreign caller
owns, and the foreign frame has no handler and no defined way to observe the throw; the
unwinding also assumes every intervening frame is a C++ frame. wxWidgets may additionally be
compiled with exceptions disabled, in which case the macros are empty and the same source
behaves differently.

**Portable replacement.** The `TBool` result a wrapper returns for an operation that can fail,
plus the `…WithStatus` companion where a status exists — for example
`kwxMSAA_GetNameWithStatus` returns the string and writes the outcome through a `TIntOut`, so
the caller sees the failure as data rather than as an unwind. Samples whose subject *is*
exception handling (`except`) are out of scope.

## Templates as user-visible types

**The idiom.** `wxFloatingPointValidator<T>`, `wxNativePixelData`,
`wxCustomBackgroundWindow<W>`, `wxDataViewRowModel<T>`, `wxScrolled<W>`.

**Why it cannot cross.** A template has no linkage-visible type: each specialisation is a
separate type with its own layout and its own mangled name, and C has no way to name "the same
template applied to a different argument". A `void*` to one specialisation is not a `void*` to
another.

**Portable replacement.** A concrete `kwx…` helper, or a free-function layer instantiated for
the one specialisation the samples need. Both precedents are already in the surface:
`wxMakeFloatingPointValidatorWithPrecision` returns a handle whose state is read and written
through `wxFloatingPointValidator_SetPrecision`, `_SetFactor`, `_SetStyle`, `_SetMin`,
`_GetMin`, `_SetMax`, `_GetMax` and `_SetRange`; `kwxCustomBackgroundWindow` is the concrete
form of `wxCustomBackgroundWindow<wxScrolledWindow>`, with `_Create`, `_CreateDefault`,
`_SetBackgroundBitmap` and `_ClearBackgroundBitmap`.

## Multiple inheritance

**The idiom.** Classes that reach their functionality by inheriting a second, orthogonal base
— the mix-in pattern behind `wxItemContainer`, `wxTextEntry`, `wxComboPopup` and
`wxPropertyGridInterface`.

**Why it cannot cross.** Converting a pointer from a derived object to a secondary base is a
`static_cast` that adds a base offset; a C caller holds one opaque pointer per object and no
vtable, so it cannot perform that adjustment and cannot tell two bases apart.

**Portable replacement.** The mixin table maintained in `kwxgen/src/class_parser.cpp`
(`mixin_table`, applied by `BuildMixinMap()`). A mixin's members are attached to its concrete
consumers and reached through `UsesExplicitReceiver` classes, where the receiver is an explicit
first argument instead of an inherited identity. A base that is not in that table is not
reachable, and no amount of pointer arithmetic makes it so.

## Operator overloads

**The idiom.** `operator+`, `operator==`, `operator!=`, `operator[]`, `operator<<`,
`operator+=`, `operator bool`.

**Why it cannot cross.** An overloaded operator is a function named by a compiler-internal
encoding and invoked through a C++ expression; C has neither the name nor the expression
grammar. What looks like "just `==`" is actually "whichever overload the argument types
select".

**Portable replacement.** Named equivalents, which is the naming the wrappers use:
`wxObject_IsSameAs` for identity comparison, with `Cmp`-style comparison, `Append`-style
mutation, `At`-style indexing (`wxDataViewCtrl_GetSortingColumnAt`) and `IsOk`-style validity
tests elsewhere in the surface.

## STL containers and iterators in signatures

**The idiom.** `wxVector<T>` returned by value, `wxArrayString` / `wxArrayInt` returned by
value, and iterator pairs passed in or out.

**Why it cannot cross.** A returned container transfers ownership of a type whose layout,
growth policy and destructor belong to the C++ implementation; the C caller can neither
allocate nor destroy it, and an iterator is a pointer into a buffer it does not own.

**Portable replacement.** A `Count` plus `At` pair — `wxDataViewCtrl_GetSortingColumnCount`
with `wxDataViewCtrl_GetSortingColumnAt` replaces a returned `wxVector<wxDataViewColumn*>` —
or a copy into a wrapped `wxArrayString` / `wxArrayInt`, which the surface owns and mutates
through its own accessors. A token stream is reached through index-driven accessors on
`wxStringTokenizer`: `wxStringTokenizer_CountTokens`, `_HasMoreTokens`, `_GetNextToken`,
`_GetPosition`.

`wxVariantList` — what `wxVariant::GetList()` returns for a list variant — is a `wxList` of
`wxVariant` pointers, and the `wxList` node type is C++-only. A list variant is read through
`wxVariant_GetCount` and `wxVariant_Item` (a copy of one element, owned by the caller), and
built with `wxVariant_Append` / `_Insert` / `_ClearList` / `_NullList`.

### The `std::string`-compatibility layer of `wxString`

`wxString` implements the `std::string` interface — `append`, `assign`, `at`, `begin`/`end`,
`capacity`, `c_str`, `clear`, `compare`, `data`, `empty`, `ends_with`, `erase`, `find`,
`find_first_of`, `find_first_not_of`, `find_last_of`, `find_last_not_of`, `insert`, `length`,
`max_size`, `mb_str`, `replace`, `reserve`, `resize`, `rfind`, `shrink_to_fit`, `size`,
`starts_with`, `substr`, `swap`, `utf8_length`, `utf8_str`, and the iterator accessors. A port
never needs those spellings: its own string type provides them, and the wx-named member of the
same operation is exported. Each row in `include/gen/kwx_exclusions.tsv` names the export to
call, so this is a mapping, not an omission. The rows whose *signature* uses a C++-only type
(iterators, `std::string`, `wxScopedCharBuffer`, `wxWX2MBbuf`, `wchar_t*`) carry the
`non-portable` reason for the same reason as the containers above.

What did cross: the wx API itself — `Append`, `Prepend`, `Find`, `Replace`, `Mid`, `Left`,
`Right`, `Trim`, `Pad`, `Upper`, `Lower`, `StartsWith`, `EndsWith`, `BeforeFirst`, `AfterLast`,
the `To*` conversions and the factories. `docs/expressiveness.md` §7 records the decision.

## Operators, sentinels and variadic formatting on `wxString`

`operator const char*`, `operator wxCStrData`, `operator std::string`, the `npos` sentinel and
the `va_list` forms `FormatV` / `PrintfV` are in the same ledger for the reasons above:
an operator has no C name, `npos` is a C++ constant with no meaning to a caller that has its
own length convention, and a variadic argument list cannot be checked against its format. A
port converts with `wxString_ToUTF8` / `wxString_GetString` and formats with its own language
(`docs/expressiveness.md` §8).

## `wxDECLARE_*`, `wxIMPLEMENT_*` and event-table machinery

**The idiom.** `wxDECLARE_EVENT`, `wxDEFINE_EVENT`, `wxBEGIN_EVENT_TABLE` /
`wxEND_EVENT_TABLE`, the `EVT_*` entry macros, `wxDECLARE_DYNAMIC_CLASS`,
`wxIMPLEMENT_DYNAMIC_CLASS`, `wxDECLARE_ABSTRACT_CLASS`.

**Why it cannot cross.** These are preprocessor pairs that expand into declarations, static
tables and definitions the C surface never sees; an event table in particular is a
compile-time array populated between two macros, and there is no runtime object for a binding
to call.

**Portable replacement.** `wxEvtHandler_Bind` and `wxEvtHandler_Unbind` (with
`wxEvtHandler_UnbindClosure` when one handler out of several must go), plus the `SetOn*` hook
families for protected virtuals. An event id range is a pair of parameters of
`wxEvtHandler_Bind(first, last, type, closure)`, not a separate macro: there is no
`wxEVT_SCROLLWIN`, only the eight `wxEVT_SCROLLWIN_*` ids exposed as `exp_wxEVT_SCROLLWIN_TOP`
through `exp_wxEVT_SCROLLWIN_THUMBRELEASE`, and `wxEVT_MOUSE_EVENTS` is a macro over thirteen
event ids rather than an exportable event type.

## `wxUSE_*` build-configuration macros

**The idiom.** `wxUSE_CAIRO`, `wxUSE_GRAPHICS_CONTEXT`, `wxUSE_STL` and the rest of the
`wxUSE_*` family used inside application code.

**Why it cannot cross.** Each one describes how *this* wxWidgets build was compiled, not a
value that exists at run time. There is no ABI for it: the same declaration would have to mean
different things in a library and its consumer, and an FFI binding cannot re-run the
configuration step.

**Portable replacement.** A runtime null or behaviour test where one exists. The canonical
case is `wxGraphicsRenderer::GetCairoRenderer()`: a NULL renderer *is* the port of
`#if wxUSE_CAIRO`, because the build that lacks Cairo simply has no renderer to return.

## Compiled-in resources

**The idiom.** `wxICON(name)`, `wxBITMAP(name)`, `#include "name.xpm"`, and `.rc` or `.ico`
assets compiled by the platform's resource compiler.

**Why it cannot cross.** `wxICON` and `wxBITMAP` resolve to a symbol produced by the resource
compiler or the linker for that one executable; a foreign toolchain has neither, and an
included `.xpm` is a generated C array literal rather than a value.

**Portable replacement.** The string forms. `wxIcon_CreateFromXPMString` accepts the raw text
of a `.xpm` file or the already-stripped lines of a C array literal, and `wxBitmapBundle`
carries multi-size images built from data. Converting an `.xpm` to an `.svg` in a port is the
signature of a missing wrapper, not of a missing asset.

## Lambdas and `std::function`

**The idiom.** Lambdas and `std::function` used as callbacks or as constructor arguments.

**Why it cannot cross.** A lambda is a compiler-generated closure type whose capture layout is
invisible and unstable, and `std::function` adds type erasure on top of it; neither has a
calling convention a foreign caller can produce or invoke.

**Portable replacement.** The `SetOn*` hook family on the `kwx…` helper for the class —
`kwxAuiSerializer_SetOnBeforeSave` is one of its members — or
`wxClosure_Create` together with `wxEvtHandler_CallAfter` when the point is a deferred call
rather than an override.

## Assertions and fatal-error macros

**The idiom.** `wxASSERT`, `wxASSERT_MSG`, `wxFAIL_MSG`, `wxCHECK`, `wxCHECK_RET`,
`wxCHECK_MSG`.

**Why it cannot cross.** They are macros: in a debug build they call the assert handler and
abort the process, and in a release build they vanish. A foreign caller can neither catch the
abort nor rely on the check having been compiled in.

**Portable replacement.** The wrapper's `TBool` return and the guards it performs internally.
A check whose outcome the port must observe is a returned status — a `TBool`, or an `int`
written through `TIntOut` — never a process abort.

## `wxLog*` used as a macro

**The idiom.** `wxLogError(...)`, `wxLogWarning(...)` and their siblings called with a printf
format string and variadic arguments.

**Why it cannot cross.** In C++ these are variadic macros that format at the call site; a C
ABI has no variadic-argument pass-through that preserves the format/argument agreement, and a
mismatched format is undefined behaviour in the callee.

**Portable replacement.** The exported function of the same name — `LogError`, `LogWarning`,
`LogMessage`, `LogInfo`, `LogVerbose`, `LogFatalError` — which takes pre-formatted text as an
argument. The caller formats; the wrapper never treats the argument as a format string.

## RTTI and class-hierarchy plumbing

**The idiom.** `wxDynamicCast`, `DECLARE_CLASS`, construction driven by `GetClassInfo`, and
walking `wxClassInfo` chains.

**Why it cannot cross.** A dynamic cast needs the compiler's `type_info` and the target class's
`wxClassInfo` static member; from a `void*` there is no runtime identity to compare, and a
downcast to a type the surface does not declare has no meaningful answer.

**Portable replacement.** Use the concrete class the sample needs, or `GetClassInfo` where it
is bound (`wxObject_GetClassInfo`). A cast the C API cannot express is expressed as the
concrete type chosen at the call site: the sample's dynamic cast becomes a decision the port
author makes once, statically.

Three of `wxObject`'s public members are in the ledger with the `internal` reason because they
are that plumbing rather than a value: `ms_classInfo` (the static `wxClassInfo` instance, public
only for source compatibility), `GetRefData()` (the `wxObjectRefData` reference-count bookkeeping
object) and `UnRef()` (the decrement side of it, already performed when the wrapper releases the
object with `…_Delete`). `wxVariant_GetType` / `_IsType` / `_GetDataViewIconText` are the
value-level tests a port needs instead.  The same three rows appear for every class in the
surface that inherits them and is measured by `member-inventory`: `wxVariant`, `wxConfig`,
`wxConfigBase`, `wxStringTokenizer`, `wxXmlDocument`, `wxImage`, `wxSystemOptions` and the
`wxStreamBase` hierarchy (`wxStreamBase`, `wxInputStream`, `wxOutputStream`,
`wxFileInputStream`, `wxFileOutputStream`, `wxMemoryInputStream`, `wxMemoryOutputStream`).

## C++-only value types with no ABI

**The idiom.** Nested value structs used as parameters or return values (`wxDateTime::Tm`,
`wxImage::HSVValue`, `wxGridBlocks`), C++ references used as out-parameters (`const T&`), and
rvalue references (`T&&`).

**Why it cannot cross.** A nested struct has no linkage-level name of its own — it is reached
through its enclosing class — a reference is an aliasing rule rather than a value, and `T&&`
is a binding category with no representation in C.

**Portable replacement.** A standalone value class with field accessors, or a scalar component
form: `wxImage_HSVtoRGB` and `wxImage_RGBtoHSV` take and return the individual components that
`wxImage::HSVValue` / `wxImage::RGBValue` would have carried. Where the result is simply
several scalars, a raw out-buffer is the form — `TDoubleOut`, `TIntOut`, and the `TPointOut(x,
y)` multi-scalar form.

### `wxDateTime::Tm` and `wxDateTime::GetTmNow`

`wxDateTime::Tm` is the broken-down date/time struct returned by `GetTm()`. The surface uses the
scalar component form for it: `wxDateTime_GetYear`, `_GetMonth`, `_GetDay`, `_GetHour`,
`_GetMinute`, `_GetSecond`, `_GetMillisecond`, `_GetDayOfYear` and `_GetWeekDayTZ` each read one
field of the same broken-down value (each takes the `wxDateTime::TimeZone` as an `int`, as
`GetDay(const TimeZone&)` and its siblings do). `wxDateTime::GetTmNow()` is the one member that
does not cross: it returns a pointer into a thread-local `struct tm` whose field layout is fixed
by the C runtime the library was linked against, so the pointee is not a value the caller can
read portably. `wxDateTime_Now` writes the same instant into a `wxDateTime` the caller owns, and
the component accessors above read it.

## Platform-specific code

`#ifdef __WXMSW__`, `__WXGTK__` and `__WXOSX__` blocks have no direct equivalent. The C
surface is one declaration set that must describe the same ABI on every supported platform, so
a preprocessor condition inside a declaration would mean a different header per platform and a
binding that no longer matches the library it links.

A class that exists on only one platform is therefore declared unguarded and given a `using`
alias, with the body compiled only where the class exists: `wxRegKey`, `wxTaskBarButton` and
`wxWebViewIE` are declared in that form, aliased in `include/kwx_msw_aliases.h` and given
guarded bodies under `src/`. The binding is identical everywhere; only the call's success at
run time varies.

Where a class is genuinely absent on a supported platform, that is a different fact and the
ledger reason is `platform-absent`, not `non-portable`.
`wxPostScriptPrinter` is declared only under `wxUSE_POSTSCRIPT` (`wx/generic/printps.h:16`),
which is 0 in the MSW build; its members carry `platform-absent`, and a port uses `wxPrinter`
on Windows.


## A foreign thread body: `wxThread::Entry()`

**The idiom.** Deriving from `wxThread` and answering `Entry()`, so the derived class's body runs
on a secondary OS thread — the `thread` sample's three workers are exactly this.

**Why it cannot cross.** `Entry()` is a protected pure virtual, so a foreign caller can neither
override nor call it. The surface's answer is `kwxThread` (`include/kwx_helper_thread.h`), which
stores a foreign object pointer plus an `kwxThreadEntryFunc` callback and answers `Entry()` from
it; `wxThread_Create(pObject, entryFunc, flags)` builds one, and `SetOnTestDestroy` / `SetOnExit`
install the two other virtual hooks. The C side is complete.

**Why there is no `SetOnEntry` hook.** The entry body is a *constructor* argument, not a setter, and
`wxThread_Hooks` lists only `SetOnExit` and `SetOnTestDestroy` for that reason. `SetOnEntry` is not
a missing export; it is a second way to install the same `void*`.

It is not *unsafe* to add one, and claiming that would overstate the case: a setter called before
`Run()` would work under exactly the contract `SetOnTestDestroy` and `SetOnExit` already have, and a
call after `Run()` would race `Entry()` on the same member (an unsynchronised read and write, so the
body is skipped when `Entry()` wins) — the same class of hazard the two existing setters carry. The
objection is not safety. It is that the setter adds no capability: the pointer it stores is the one
the factory already takes, and neither is usable until a runtime can invoke it off the thread that
owns its interpreter.

There is one concrete reason not to emit it: a wrong publisher. `Entry()` returns the callback's
`void*` directly as the exit code (`src/wx_thread_extra.cpp:60-67`) instead of reading
`m_hook_result`; only `TestDestroy()` consults that slot (`:69-86`). But `wxThread_SetHookResult`
*is* exported, so `FindHookPublisher` (`kwxgen/src/lang/lang_typescript.cpp:4426-4459`) would
resolve the generic fallback and emit `publishes: "SetHookResult"` — telling a consumer to publish
an exit code the C++ never reads. A joinable `Wait()` would still return `nullptr` whatever was
published, and a generated declaration that is correct while its observable behaviour is wrong is
worse than an honest `unsupported`.

The constructor argument is also the shape a value-carrying backend already uses: the Go emitter's
`NewThread(entry, flags)` fills that slot directly (`kwxgen/src/lang/lang_go.cpp:7421-7441`) rather
than growing a setter. A consumer that finds no `SetOnEntry` in `wxThread_Hooks` passes its pointer
to the factory instead — once its runtime can invoke it off the thread that owns its interpreter.

**Two clarifications about the existing hooks.** `wxThread_Hooks` (`wx/kwx_hook_signatures_gen.ts:739-742`)
emits `SetOnExit` with `result: "void"` and `SetOnTestDestroy` as `kwx_hook_int__voidptr` with
`result: "void"`; both carry `publishes: "SetHookResult"`. The `int` in the `TestDestroy` typedef is
never returned to C — `SetHookResult` publishes it — which is why `kwxThread::TestDestroy()`
(`src/wx_thread_extra.cpp:69-86`) reads the slot after the callback runs. `Entry()` has no such slot
and returns the callback result directly, so the same mechanism is not available to it.

`SetOnExit`'s declared publisher is in fact unused: `kwxThread::OnExit()` (`:88-94`) ignores
`m_hook_result` entirely, and the TypeScript emitter still emits `publishes` for it because
`needs_value` only requires a publisher when the C result is non-void and read
(`kwxgen/src/lang/lang_typescript.cpp:4551`). So `publishes` is informational, not a guarantee —
worth knowing before reading it as one.

**Where the limit actually is.** `Entry()` runs on the OS thread wxWidgets created, so a port can
use `kwxThread` only if its runtime can execute a callback on a thread that does not own its
interpreter. A single-interpreter runtime — one `JSContext`, one global state, callbacks that
must run synchronously on the GUI thread — cannot: a thread body that calls into it is a data
race on shared state, not a degraded-but-working path. That is a property of the runtime, not a
missing export, and it holds for every consumer whose bindings are declared that way.

**The Go trampoline.** The C callback is a function pointer, which cgo cannot form from a Go
closure, so the Go backend emits the bridge instead of the consumer hand-writing one: the
`wxThread` class file carries `//export kwxGoDispatchThreadEntry` plus the C pointer accessor
`kwxGoThreadEntryPointer()`, exactly as the `kwxListCtrl` and `kwxTextCompleterSimple` families
do. The generated constructor is `NewThread(entry ThreadEntry, flags int) *Thread`, where
`ThreadEntry` is `func(thread *Thread) unsafe.Pointer` and its result is the exit code; the
opaque object pointer `wxThread_Create()` stores is a token the dispatcher resolves back to the
body (a `uintptr` token rather than a `cgo.Handle`, because the dispatcher and `Delete()` race and
`cgo.Handle.Value()` panics on an already-deleted handle). Go is a runtime that *can* host this (a
cgo callback may enter the Go scheduler from a foreign thread), so the `thread` sample is portable
to it once the consumer port uses this constructor. `wxThread_SetName()` is exported for the same
reason: it is protected in wxWidgets because it must run on the thread being named, and the export
keeps that contract rather than bypassing it (`wxThread_SetNameForCurrent` remains the spelling for
a body that has no `wxThread*`).

**Portable replacement.** None for the thread body itself. `wxThread`
(`Start` / `Run` / `Pause` / `Resume` / `Wait` / `Delete` / `SetPriority` / `GetPriority` /
`TestDestroy`), `wxSemaphore`, `wxMutex`, `wxCriticalSection`, `wxCondition`, `wxThreadEvent`,
`wxQueueEvent` and `wxMutexGui_Enter` / `_Leave` are all bound and all usable from a runtime that
*does* support a worker: the sample's join, pause/resume, `wxThreadEvent` progress and
`wxQueueEvent` hand-off have first-class ports. `wxThread::Create()` is a separate, deliberate
omission with its own ledger row (`wxThread` / `Create` / `non-portable`), for the reason given
under "Abstract bases and `Create`-named static factories": C has no overloads, so an instance
factory named `Create` cannot be exported beside the `wxThread_Create` constructor. It does not
block a port: `Run()` creates the thread itself when `Create()` was not called, and a priority
set before `Run()` is applied when the thread is created (`wxThreadInternal::SetPriority` stores
it while the handle is null, and `wxThreadInternal::Create` applies it), so
`create → SetPriority → Run` reproduces `Create() → SetPriority() → Run()` exactly.
The reverse order loses nothing at the OS level — `wxThreadInternal::SetPriority` also converts the value
and calls `::SetThreadPriority` on the live handle (`:595-614`), so a later call still reaches the running
thread — and the order matters only for what the entry body observes when it starts: the sample's first
`GetPriority()` log line (`thread.cpp:938`) reports the default unless the priority was set before
`Run()`. `SetName()` is protected and reachable through the exported `wxThread_SetName()`, which
keeps wxWidgets's own `this == This()` check rather than bypassing it; `wxThread_SetNameForCurrent`
remains the equivalent for a body that has no `wxThread*` (an `std::thread`, for instance).

A sample whose **subject is** concurrency on a secondary thread is therefore out of scope for a
single-interpreter port by construction. That does not make `thread` a language-independent
non-goal the way the samples below are: a port whose runtime can execute a callback on a foreign
thread can port it, and its `wxThread`, `wxSemaphore`, `wxQueueEvent` and `wxThreadEvent` calls
are already bound. Record the decision in the consumer, not here — the C surface is complete and
this page exists so that "no `Entry()` override exists" is not filed as a wrapper gap.

## Samples that are out of scope by construction

- `except` — its subject is exception handling across the boundary.
- `mfc` — its subject is MFC document/view plumbing and class hierarchy, which is
  hierarchy-driven construction the C ABI does not model.
- `oleauto` — its subject is Windows COM automation, a platform-only mechanism with no
  cross-platform meaning.
- `dll` — its subject is loading a module that exports native C++ classes and instantiating
  them across the module boundary, which needs a stable C++ ABI that does not exist.
- `nativdlg` — its subject is a dialog layout compiled by the platform resource compiler.
- `opengl` — its subject is the platform's native GL context and pixel-format setup, a
  platform-only mechanism rather than a class the surface can carry.

## Calling-convention and compiler-attribute macros

**The idiom.** `wxCALLBACK`, `wxSTDCALL` and `wxFALLTHROUGH`.

**Why it cannot cross.** They are tokens the compiler substitutes into a declaration or a
statement: `__stdcall`, `__attribute__((stdcall))`, `[[fallthrough]]` or nothing at all.
A calling convention is part of the function type on one platform and absent on another,
and a fallthrough marker is a statement attribute with no value.

**Portable replacement.** None is needed: the exported C functions already use the
convention wxWidgets chose for the build, and a port has no fallthrough statements to
annotate. The ledger rows are in `include/gen/kwx_exclusions.tsv`.

## Macro-machinery and build-configuration selectors

**The idiom.** `wxDISABLE_DEBUG_SUPPORT`, `wxFORCE_LINK_MODULE`, `wxGCC_WARNING_SUPPRESS`,
`wxGCC_WARNING_RESTORE`, `wxDROP_ICON`, `wxEVENT_HANDLER_CAST`,
`wxPG_IMPLEMENT_PROPERTY_CLASS`, `wxMETAFILE_IS_ENH`, `wxFONT_SIZE_COMPATIBILITY`,
`wxEMPTY_PARAMETER_VALUE`, `wxGTK`, `wxMSW` and `wxOSX`.

**Why it cannot cross.** Each is a function-like macro, a `#pragma` wrapper, a linker
directive, a statement that sets up wxWidgets start-up, a compiled-in resource, a cast of a
member-function pointer, generated-code machinery, or a name that exists only so another
`#if` can test whether it is defined. `wxGTK`/`wxMSW`/`wxOSX` identify the toolkit and are
defined by the build, not by a header, so there is no value to export.

**Portable replacement.** The feature is present in the library or it is not: a port calls
the exported function (`wxCursor_Create*`/`wxBitmapBundle` instead of `wxDROP_ICON`), uses
`Bind` instead of the event-table cast, and selects a compiled-in resource by loading data
at run time. A build-configuration question (`#if wxMETAFILE_IS_ENH`) is answered once, by
the library's exported behaviour, not by a constant a port can test.

## Literal-suffix, byte-swap and aggregate-initializer macros

**The idiom.** `wxULL`, `wxINT32_SWAP_ALWAYS`, `wxINT32_SWAP_ON_BE`,
`wxINT32_SWAP_ON_LE` and `wxCMD_LINE_DESC_END`.

**Why it cannot cross.** `wxULL` pastes `ull` onto a literal; the `wxINT32_SWAP_*` macros
are arithmetic operations on an argument; `wxCMD_LINE_DESC_END` is a brace initializer for a
`wxCmdLineEntryDesc` array terminator. None is a value a C function can return.

**Portable replacement.** A port writes an ordinary 64-bit literal, performs any byte swap
in its own code, and terminates a command-line descriptor array by calling the
`wxCmdLineEntryDesc` wrappers that build the elements; the terminator is a record shape
with no payload, not a constant.

## Translation macros

**The idiom.** `wxTRANSLATE`, `wxPLURAL`, `wxGETTEXT_IN_CONTEXT` and
`wxGETTEXT_IN_CONTEXT_PLURAL`.

**Why it cannot cross.** They are function-like wrappers (`wxPluralWrapper(...)`, the
two/three-argument `wxGetTranslation` overloads) or, in the no-translation build, an
identity macro. `wxTRANSLATE(str)` is also used purely as a marker telling extractors that
a literal is translatable, so it has no value of its own.

**Portable replacement.** The surface exports the underlying calls directly:
`wxGetTranslation`, `wxGetTranslationInContext`, and `wxGetTranslationPlural` (declared in
`include/kwx_constants.h`). A port calls the one whose argument list matches the sample's
macro use.

## Extended-RTTI build configuration

**The idiom.** `wxT_STRING`, `wxT_OBJECT`, `wxT_CUSTOM`, `wxPROP_DEPRECATED`,
`wxPROP_OBJECT_GRAPH`, `wxPROP_ENUM_STORE_LONG` and `wxPROP_DONT_STREAM`.

**Why it cannot cross.** They are `wxTypeKind` and `wxPropertyInfoFlags` enumerators, and
both enums live inside `#if wxUSE_EXTENDED_RTTI` (`wx/xtitypes.h`, `wx/xtiprop.h`). This
build sets `wxUSE_EXTENDED_RTTI` to 0 in `wx/msw/setup.h`, so neither the enumerators nor
the `wxTypeInfo`/`wxPropertyInfo` classes they describe exist in the linked library. This
is the `platform-absent` reason, not `non-portable`: the symbols are absent from this
configuration.

**Portable replacement.** The `xti` sample's subject is the extended-RTTI build itself; it
requires a wxWidgets configured with `wxUSE_EXTENDED_RTTI=1`, and no value can be exported
from a build that has no such enum. Ports of the ordinary samples never see these names.
`wxAny::GetTypeInfo()` (excluded with the same reason) is declared inside
`#if wxUSE_EXTENDED_RTTI` in `wx/any.h`; `wxAny_GetType` returns the `wxAnyValueType` pointer a
port compares through `wxAny_HasSameType`.

## Win32 notification structures declared by a sample

**The idiom.** `wxNMBCDROPDOWN` is not a wxWidgets symbol at all: the `widgets` sample
declares its own `struct wxNMBCDROPDOWN { NMHDR hdr; RECT rcButton; }` because old MinGW
headers omit the platform's structure.

**Why it cannot cross.** It is a native Win32 notification record, and it is sample-local.

**Portable replacement.** A port that needs the notification uses the platform's own
definition (or declares the same record) — it is a struct layout, not a constant the
library can export.

## Classes attributed through `CLASS_ATTRIBUTIONS`

`kwxgen/src/audit_samples.cpp` holds one row per demanded class that has no block of its own.
The audit reports such a class-row as `non-portable` instead of a C-surface gap. These are the
rows, and each row is the same decision described above:

| class | type | handle a port uses instead |
|---|---|---|
| `wxFloatingPointValidator<T>` | template | `wxMakeFloatingPointValidator`, `wxMakeFloatingPointValidatorWithPrecision`, `wxFloatingPointValidator_*` |
| `wxIntegerValidator<T>` | template | bound as the unsigned instantiation: `wxIntegerValidator_Create(min, max, style)` and the `wxIntegerValidator_*` exports |
| `wxSharedPtr<T>` | template | none: the samples only store it in a C++ member or name it as a callback parameter type |
| `wxObjectDataPtr<T>` | template | none: only a C++ member |
| `wxScrolled<W>` | template | `wxScrolledWindow` (the concrete `wxScrolled<wxWindow>` form) |
| `wxCustomBackgroundWindow<W>` | template | `kwxCustomBackgroundWindow` |
| `wxDocParentFrameAny<F>` | template | `wxDocParentFrame` |
| `wxDocChildFrameAny<C, P>` | template | `wxDocChildFrame` |
| `wxPropertyInfo`, `wxPropertyAccessor`, `wxHandlerInfo`, `wxTypeInfo`, `wxClassTypeInfo`, `wxCustomTypeInfo`, `wxEventSourceTypeInfo`, `wxDynamicClassInfo`, `wxDynamicObject`, `wxObjectWriter`, `wxObjectWriterCallback`, `wxObjectWriterFunctor`, `wxObjectReaderCallback`, `wxObjectRuntimeReaderCallback`, `wxObjectXmlReader`, `wxObjectXmlWriter`, `wxStringToAnyHashMap` | extended RTTI (`wxUSE_EXTENDED_RTTI` is 0 in this build) | none: the symbols do not exist in the linked library; see the extended-RTTI section above |

The classes that do have a block but cannot have generated bodies — `wxAppWithMFC` (MFC header),
`wxGLCanvasUnix` (unix-only), `wxWebViewEdge` (`wxUSE_WEBVIEW_EDGE` is 0), the generic MDI
family and `wxTimePickerCtrlGeneric` (no definition in the MSW libraries) — keep their
declaration and are skipped per member in `src/kwx_surface_annotations.tsv`.

## Abstract bases and `Create`-named static factories

**The idiom.** Constructing an abstract class, and a *static* factory whose name begins with
`Create`.

**Why it cannot cross.** `wxConfigBase` declares every accessor pure virtual, so neither its
constructor nor its destructor is callable from C: there is no object to construct, and the
class exists only as the interface a concrete config (`wxConfig`, i.e. `wxRegConfig` on MSW)
implements. `wxConfigBase_Get` / `_Create` hand back the process config, `wxConfig_Create`
builds a concrete one, and `wxConfigBase_Delete` is the release path.

`wxFileName::CreateTempFileName` and `::CreateTempDirName` are static functions whose result is
a `wxString`, not a `wxFileName`. The C surface, the model and all six emitters treat every
`X_Create*` export as a constructor of `X`, so exporting them under that name would declare a
constructor that returns the wrong type in Go, Julia, Fortran, Rust, Lua and TypeScript.

**Portable replacement.** `wxFileName_AssignTempFileName` and `wxFileName_AssignTempDirName`
create the temporary file or directory and assign its path to the object, which is the same
operation without the name collision; `wxFileName_GetTempFileName` produces a unique name
without creating anything. A port that only needs a scratch file uses the temp-file API of its
own language.

`wxStandardPaths` is a process-wide singleton (`wxStandardPaths_Get`) built on the private
`wxStandardPathsBase` implementation base; the base destructor is `internal` for that reason —
no port ever destroys the singleton.

## Abstract stream bases, value-struct fields and `Create`-named instance methods

**The idiom.** Constructing a stream base, reading the fields of a value struct returned by
value, and calling a *member function* whose name begins with `Create`.

**Why it cannot cross.** `wxStreamBase` is abstract (its `OnSysRead`/`OnSysTell`/`Sync`/`Close`
hooks are supplied by the concrete streams), so `wxStreamBase()`, `wxInputStream()`,
`wxOutputStream()` and their destructors are C++ object construction with no object to build;
instances come from `wxFileInputStream_Create`, `wxFileOutputStream_Create`,
`wxMemoryInputStream_Create` and `wxMemoryOutputStream_Create`. The base-class constructor rows
(`wxObject`, `wxStreamBase`, `wxInputStream`, `wxOutputStream`) are `internal` for the same
reason.

`wxFile::Create`, `wxTextFile::Create` and `wxImage::Create` are instance methods, but the C
surface, the model and all six emitters treat every `X_Create*` export as a constructor of `X`.
Their exports therefore live in the constructor namespace (`wxFile_CreateOnDisk`,
`wxTextFile_CreateOnDisk` / `_CreateOnDiskNamed`, `wxImage_CreateSized` / `_CreateFromData` /
`_CreateFromByteString` / `_CreateFromXPMData`); call the `…OnDisk` spellings on an object from
the real factory. `wxSound` has the same shape and is exported the same way: the file and
Windows-resource form is `wxSound_Create(fileName, isResource)` and the in-memory WAV form —
the `Create(size, const void*)` overload a sample uses to play a compiled-in sound — is
`wxSound_CreateFromData(size, data)`.
`wxLocale::CreateLanguagesDB()` is a build-time helper that regenerates the
compiled-in language database header for the wxWidgets source tree and has no runtime effect;
`wxLocale_DestroyLanguagesDB()` releases that database and *is* exported.

**Value structs returned by value.** `wxLocaleIdent`, `wxLocaleNumberFormatting`,
`wxLocaleCurrencyInfo` and `wxLinuxDistributionInfo` are plain structs handed back by value, not
wrapped classes. Each member that returns one crosses as scalar component accessors, the same
decomposition the `wxFileName` / `wxXmlDoctype` rules use: `wxUILocale_GetLocaleIdName` and
`_GetLocaleIdTag` for the identifier, the `_GetNumberFormatting*` and `_GetCurrencyInfo*` family
for the number/currency formats (with the `grouping` vector as a `Count`/`At` pair), and the six
`wxPlatformInfo_GetLinuxDistributionInfo*` accessors. Fields of `wxLogRecordInfo` are
`language-native` for the same reason: the struct has no accessor of its own that a port would
call, and each field has an exported `wxLogRecordInfo_Get*` reader.

`wxImage::GetHandlers()` returns the process-wide `wxList` of registered `wxImageHandler`
pointers; a `wxList` is the iterator container excluded above, and the registry is process-global
configuration. Images are loaded by file or by buffer with `wxImage_CreateFromFile` and
`wxImage_CreateFromDataEncoded`. `wxLogStderr::Output()` is public only through the *protected*
`wxMessageOutputStderr` base and is therefore `internal`; `wxLog_LogText` is the log write path.
`wxSystemOptions` is a container for static functions with no instance state, so its constructor
is `language-native` and a port calls the module-level exports.

## Base-widget plumbing: RTTI, event handlers, native message handlers and constraint layout

**The idiom.** The window/control base classes (`wxWindow`, `wxControl`, `wxSizer`, `wxSizerItem`,
`wxDialog`, `wxScrolledWindow`, `wxSplitterWindow` and the `wxStatic*` controls, and the
frame/menu/status-bar/toolbar/book-control family `wxTopLevelWindow`, `wxFrame`, `wxMenu`,
`wxMenuBar`, `wxMenuItem`, `wxStatusBar`, `wxToolBar`, `wxToolBarToolBase`, `wxBookCtrlBase` and
the six book controls) expose, next to their
application API, the plumbing their own implementation and the wxWidgets event loop call:
the `wxObject` RTTI/refcount members, the `wxEvtHandler` event-queue members, the MSW window-message
handlers, the protected `Do*`/`WX*` native hooks, and the legacy `wxLayoutConstraints` layout engine.

**Why it cannot cross.** These are not operations an application performs; they are the callbacks
and bookkeeping that wxWidgets performs *on* an object. `ms_classInfo`, `GetRefData`, `UnRef` and
`GetWindowChildren` reach into object layout a foreign caller does not own; `ClearEventHashTable`,
`DeletePendingEvents`, `GetFirstDynamicEntry` and `GetNextDynamicEntry` walk the static/dynamic
event tables that `Bind` replaces; the `Handle*`/`MSW*`/`WX*` family is the MSW window procedure and
the DPI/cursor wiring behind it; and the `wxLayoutConstraints` member set only reads or updates a
legacy layout object that sizers replace. Making one of them callable would let a port break the
invariants wxWidgets depends on, and each already has an exported application-level equivalent:
`Bind` and the exported event helpers for the handlers, `wxWindow_GetChildren` for the child list,
`wxWindow_SetBackgroundColour` / `_SetForegroundColour` for the colours, `wxSizer_*` for layout, and
`wxObject_GetClassInfo` for RTTI.

The ledger carries these rows per class with reason `internal`, because the inventory measures the
whole inherited declaration set of each class (`member-inventory` rows
`wxWindow`/`wxControl`/`wxStaticText`/`wxStaticLine`/`wxStaticBitmap` plus the per-class overrides).

**Sizers, flags and templates.** `wxSizer` is abstract (`CalcMin` and `RecalcSizes` are pure
virtual), so its constructor is `internal`; concrete sizers come from `wxBoxSizer_Create`,
`wxGridSizer_Create`, `wxFlexGridSizer_Create` and `wxWrapSizer_Create`. It also inherits
`wxClientDataContainer`, whose constructor is `internal` while the data itself is read and written
with `wxSizer_GetClientData` / `_GetClientObject`. `wxScrolled<W>` is a class template (see
"Templates as user-visible types" above), so every `wxScrolled` member is `non-portable`; the
concrete `wxScrolledWindow` (= `wxScrolled<wxPanel>`) instantiation carries the exports.

**Names the model cannot export under their own spelling.** `wxWindow::CreateAccessible` and
`wxDialog::CreateButtonSizer` / `_CreateSeparatedButtonSizer` / `_CreateStdDialogButtonSizer` /
`_CreateTextSizer` begin with `Create`, and kwxgen classifies every `Create`-named export as a
constructor of the declaring class (the rule documented under "Abstract bases and `Create`-named
static factories"). They are `language-native`: the accessible is read and installed with
`wxWindow_GetOrCreateAccessible` / `_SetAccessible` (and `wxWindow_CreateAccessible` still exists
as the constructor-namespace export), and the dialog button/text sizers are built from
`wxStdDialogButtonSizer_Create`, `wxSizer_AddWindow` and the exported `wxID_*` constants.

**Build- and platform-conditional members.** `wxWindow::MakeDPIFromScaleFactor` exists only under
`wxHAS_DPI_INDEPENDENT_PIXELS` (not on MSW; use `wxWindow_FromDIP` / `_GetDPIScaleFactor`),
`wxWindow::SetHelpTextForId` exists only in a `wxUSE_HELP=0` build (use `wxWindow_SetHelpText`),
`wxWindow::GetHWND` is MSW-only (use `wxWindow_GetHandle`), and `HasToolTips`, `IsMouseInWindow`,
`IsOfStandardClass`, `IsSizeDeferred` and `GenerateMouseLeave` are MSW-only tests of the native
window procedure. These carry `platform-absent` or `internal` rows; the portable behaviour is an
exported member named in each row's note.

**The frame/menu/status-bar/toolbar/book-control families (W1 batch 2).** The same plumbing rows
repeat on `wxTopLevelWindow`, `wxFrame`, `wxMenuBar`, `wxStatusBar`, `wxToolBar`, `wxBookCtrlBase`
and `wxNotebook`, which inherit the whole `wxWindow`/`wxEvtHandler` declaration set. `wxMenu` and
`wxMenuItem` add their own native-menu members. The rows that are *not* plumbing are the ones
worth naming here:

- **Native menu handles.** `wxMenu::GetHMenu` and `wxMenuBar::GetHMenu` are exported (a `void*`
  that is the HMENU on MSW and null elsewhere), the same treatment as `wxWindow_GetHandle`.
  `wxMenu::MSWDetachHMENU`, `MSWGetRadioGroupRange`, `wxFrame::MSWGetActiveMenu`,
  `wxFrame::GetToolTipCtrl`, `wxMenuItem::GetMSWId` and `wxMenuItem::SetupBitmaps` are `internal`:
  they move or reinterpret a native handle behind wxWidgets' back, and the portable read is
  `wxMenuItem_GetId` / `wxWindow_GetToolTip`.
- **`wxStatusBar::GetField`.** It returns a `const wxStatusBarPane&`, a value class with no wrapper,
  so it is `non-portable`; the pane's style, width and text are exported as
  `wxStatusBar_GetStatusStyle`, `_GetStatusWidth` and `_GetStatusText`.
- **`wxMenuItem::GetExtraAccels`.** wx 3.3 documents it "Implementation only" and it returns a
  `wxVector<wxAcceleratorEntry>`; it is `internal`, and accelerators are set through the item label
  and read with `wxMenuItem_GetAccel`. `ClearExtraAccels` (no arguments, plain `void`) is exported.
- **`GetMenuInfos` / `GetPageInfos`.** Both exist only in a `wxUSE_EXTENDED_RTTI` build, which
  `setup.h` disables, so they are `platform-absent`; the menus/pages are enumerated with
  `wxMenuBar_GetMenuCount`/`_GetMenu` and `wxNotebook_GetPageCount`/`_GetPage`.
- **`Create`-named members.** `wxMenu::CreateAccelTable` and `wxToolBar::CreateSeparator` begin with
  `Create`, so kwxgen would classify their exports as constructors; they are `language-native`.
  A separator tool comes from `wxToolBar_AddSeparator` / `_InsertSeparator`, and an accelerator
  table from `wxAcceleratorEntry` values. `wxMenuBar::Create()` (the MSW HMENU helper) is
  `internal` for the same reason plus its native scope; `wxMenuBar_Create` is the constructor.
- **`wxAcceleratorTable::Add` / `Remove`.** Both are declared only in the *generic* implementation
  (wx/generic/accel.h:27-28), which wxUniversal and wxGTK use. The MSW class (wx/msw/accel.h:19-48)
  owns an `HACCEL` built once from a constructor array and has no `Add`, so the two rows are
  `platform-absent`, not unbound. A table is therefore built in one call from the entries:
  `wxAcceleratorTable_Create(count, entries)` copies each `wxAcceleratorEntry` the pointer array
  names, so a port constructs `count` entries, packs their pointers, and passes both. That manual
  packing is the ABI's shape, not a missing convenience: the C++ constructor takes the entries by
  value, and an array of C++ objects cannot cross without the wrapper's copy.
  To *prove* such a table in a test, do not post `WM_KEYDOWN` messages — a message-level driver
  cannot synthesize the Ctrl state that `wxAcceleratorEntry::MatchesEvent` compares. Drive the
  key through `wxUIActionSimulator_KeyDown` / `_KeyUp` (or `_Char`) on a `wxUIActionSimulator`,
  which synthesizes real input on MSW; `wxMOD_CONTROL` has the value of `wxACCEL_CTRL` (2), so the
  same constant selects the modifier for both.
- **`wxNavigationEnabled<W>`.** `SetFocusIgnoringChildren()` lives in that template base, which the
  model does not link, and only the four `wxCompositeBookCtrlBase` book controls inherit it; each
  of `wxChoicebook`, `wxListbook`, `wxTreebook` and `wxSimplebook` therefore has its own
  `SetFocusIgnoringChildren` export (`wxBookCtrlBase` itself does not have the method).

Two parent-chain corrections belong to this batch: `wxMenuBar` is a `wxWindow`
(`wxMenuBarBase : public wxWindow`, wx/menu.h:454) and `wxStatusBar` is a `wxControl`
(`wxStatusBarBase : public wxControl`, wx/statusbr.h:118), while the model declared both against
`wxEvtHandler`/`wxWindow`. With the real parents, the inherited `wxWindow`/`wxControl` API resolves
through the existing exports instead of producing exclusion rows for public members. The correction
exposed one latent defect: `wxMenuBar_Enable` was declared `int` and defined `void`, so it now
returns `TBool` and yields the `wxWindow::Enable()` result. `TBool` is `int`, so the C ABI is
unchanged.

**The button and text-entry control families (W2 batch 1).** The same plumbing rows repeat on
`wxAnyButtonBase`, `wxAnyButton`, `wxButton`, `wxBitmapButton`, `wxToggleButton`,
`wxBitmapToggleButton`, `wxTextEntryBase`, `wxTextEntry`, `wxTextCtrl`, `wxSearchCtrl` and
`wxHyperlinkCtrl`. The rows that are *not* plumbing, and one parent correction, are worth naming:

- **`wxAnyButtonBase` was missing from the model.** The five concrete buttons were therefore
  declared against `wxControl`, which hid the per-state bitmap accessors and the label-state tests
  they inherit. The base is now declared (`wxAnyButtonBase : public wxControl`, wx/anybutton.h:51)
  and the classes carry the real chain: `wxAnyButton : wxAnyButtonBase` (wx/msw/anybutton.h:17),
  `wxButtonBase : wxAnyButton` (wx/button.h:25), `wxToggleButtonBase : wxAnyButton`
  (wx/tglbtn.h:29). The `wxBitmapBundle` setters and the `wxBitmap` overloads of
  `SetBitmapSelected` / `SetBitmapHover` take a value type with no C shape and stay
  `non-portable`.
- **The `wxTextEntryBase` / `wxTextEntry` mixins.** `BuildMixinMap` attaches `wxTextEntry` to
  `wxTextCtrl`, `wxSearchCtrl` and the combo controls, so the mixin exports serve every consumer
  rather than being duplicated per class. What remains on those two classes is the protected
  `DoAutoCompleteFileNames` / `DoSetToolTipText` / `WXGetTextEntry` overrides, the `wxTextEntryBase`
  base constructor, and the two notification helpers wx 3.3 documents "implementation only"
  (`SendTextUpdatedEvent`, `SendTextUpdatedEventIfAllowed`), all `internal`.
- **`wxTextCtrl`'s MSW rich-edit members.** `IsRich`, `GetRichVersion`, `IsInkEdit`,
  `ShowNativeCaret` and `HideNativeCaret` are declared only in `wx/msw/textctrl.h`; they are
  exported with a guarded body and a portable fallback, so a port asks the same question on every
  platform. `GetProofCheckOptions` returns the private-constructor `wxTextProofOptions` value
  class, so it crosses in the component form of docs/expressiveness.md: a bit mask from
  `wxTextCtrl_GetProofCheckOptions` (1 = spelling, 2 = grammar) plus
  `wxTextCtrl_GetProofCheckLanguage`. `EnableProofCheck` takes that value type as a *parameter*,
  which has no C shape, so it stays `non-portable`.
- **`MSWCreateContextMenu` and `SendEvent`.** The first is the protected MSW context-menu builder
  (`internal`); the second is public in `wx/hyperlink.h` only because the GTK+ callbacks call it
  (documented "not part of the public API") and is `internal` — a port handles `wxEVT_HYPERLINK`.

**The item controls and the list/header/tree controls (W2 batch 2).** The same plumbing rows repeat
on `wxItemContainerImmutable`, `wxItemContainer`, `wxControlWithItems`, `wxChoice`, `wxComboBox`,
`wxListBox`, `wxCheckBox`, `wxRadioBox`, `wxRadioButton`, `wxHeaderCtrl`, `wxListCtrl` and
`wxTreeCtrl`. The rows that are *not* plumbing are the ones worth naming here:

- **The item-container interfaces.** `wxItemContainerImmutable` is the string/selection half of the
  item-container mixin (`wx/ctrlsub.h:33`) and is now a mixin in the model too, consumed by
  `wxRadioBox`, which reaches it through `wxRadioBoxBase` rather than through its single model
  parent (`wxControl`). `wxControlWithItems` is the abstract base of `wxChoice` and `wxListBox`
  (`wx/ctrlsub.h:439`) and is a `wxItemContainer` consumer through
  `wxWindowWithItems<wxControl, wxItemContainer>`. Their constructors (and the interface
  destructor) are `internal`: they are public only for the C++ hierarchy, and the concrete control
  owns the object it creates. The method surface itself is exported through the two mixins, so no
  consumer duplicates it.
- **`Create`-named members.** `wxCheckBox::CreateAccessible` and
  `wxRadioButton::CreateAccessible` are `language-native`, the same rule as
  `wxWindow::CreateAccessible` above. `wxListBox::CreateLboxItem` is too: it is the owner-drawn item
  factory of a C++ subclass, and an existing item is read with `wxListBox_GetItem`.
- **Template bases the model does not link.** `EnableSystemTheme` / `IsSystemThemeDisabled` come
  from `wxSystemThemedControl<wxControl>` (`wx/systhemectrl.h:64`), so `wxListCtrl` and `wxTreeCtrl`
  each get one export pair, the same treatment `SetFocusIgnoringChildren` received. `TakeOwnership`
  and `Get/SetQuickBestSize` reach `wxTreeCtrl` only through `wxWithImages` / `wxTreeCtrlBase`, so
  `wxTreeCtrl` carries its own exports, the `wxBookCtrlBase_TakeOwnership` precedent.
- **Implementation-only members.** `wxComboBox::SendTextUpdatedEvent`,
  `SendTextUpdatedEventIfAllowed` and `WXGetTextEntry`, `wxHeaderCtrl` / `wxRadioBox`
  `DoSetToolTipText`, `wxRadioBox::SendNotificationEvent`, `wxListBox::MSWShouldPropagatePrintChild`
  and `wxListCtrl::MSWGetItemColumnAttr` are `internal`:
  they are the platform implementation's own callbacks, and the application-level equivalents are
  `Bind` (`wxEVT_TEXT`, `wxEVT_RADIOBOX`), `wxWindow_SetToolTip` and the item colour/font accessors.
- **Virtual-list item callbacks.** `OnGetItemText`, `OnGetItemAttr`, `OnGetItemIsChecked` and
  `OnGetItemColumnImage` are protected virtuals of `wxListCtrlBase` that only a virtual
  (`wxLC_VIRTUAL`) control calls. They cannot be overridden from a foreign language, so
  `kwxListCtrl` forwards them to the `…WithData` callback ABI with a result publisher, and the
  `wxListCtrl_OnGetItem*` exports are the base fallback a callback chains to. The tree equivalent
  already existed: `kwxTreeControl` plus `wxTreeCtrl_Create(void* pObject, void* compareFunc, …)`
  forwards `OnCompareItems`. The check-box and radio-button toggles need no helper — they are
  `wxEVT_CHECKBOX` / `wxEVT_RADIOBUTTON` / `wxEVT_RADIOBOX` events for `Bind` — and header sorting
  is the `wxEVT_HEADER_CLICK` event plus `wxHeaderCtrlSimple_ShowSortIndicator`.

### The range, picker, calendar and progress-dialog families (W2 batch 3)

- **Inherited window plumbing, again.** `wxSlider`, `wxSpinButton`, `wxSpinCtrl`, `wxGauge`,
  `wxCalendarCtrl`, `wxCollapsiblePane`, `wxInfoBar`, `wxActivityIndicator`, `wxAnimationCtrl` and
  `wxTipWindow` each inherit the whole `wxWindow` / `wxEvtHandler` / `wxObject` declaration set, so
  the largest block of this batch's rows (670 of 737, ~70 per class) is that plumbing: the RTTI
  trio, the event-queue members, the layout-constraint family, `Handle*` / `MSW*` / `WX*`
  handlers, `SetupColours`, and the protected `Do*` overrides. The reading and writing members a
  port uses are the `wxWindow` exports.
- **Native child windows and window procedures (`non-portable`).** `wxSlider::GetEditValue`,
  `GetStaticMin` and `GetStaticMax` return the `WXHWND` of the label windows that the
  `wxSL_VALUE_LABEL` / `wxSL_MIN_MAX_LABELS` styles create; a port reads the numbers with
  `wxSlider_GetValue` / `GetMin` / `GetMax`. `wxSpinCtrl::GetBuddyWndProc` returns the buddy text
  control's window procedure. `GetWindowChildren` (`const wxWindowList&`) is `non-portable`
  everywhere else in this surface; enumerate the children with `wxWindow_GetChildren`.
  `wxGenericProgressDialog::GetLayoutAdapter` and `wxProgressDialog::GetLayoutAdapter` return the
  process-wide `wxDialogLayoutAdapter`, a C++-only layout object the model does not wrap.
- **Platform-conditional members (`platform-absent`).** `GetHWND` (MSW-only; `wxWindow_GetHandle`),
  `MakeDPIFromScaleFactor` (declared only under `wxHAS_DPI_INDEPENDENT_PIXELS`; `FromDIP`) and
  `SetHelpTextForId` (declared only in a `wxUSE_HELP=0` build, where it is an empty compatibility
  stub; `SetHelpText`) are the W1 batch-1 rows, reused by member name. `wxDatePickerCtrl::GetCalendar`
  exists only on `wxGenericDatePickerCtrl` (`wx/generic/datectrl.h:64`), which this MSW build does
  not use; the date is read with `wxDatePickerCtrl_GetValue`.
- **`Create`-named members (`language-native`).** `CreateAccessible` follows the `wxWindow` rule.
  `wxAnimationCtrl::CreateAnimation` and `CreateCompatibleAnimation` build a `wxAnimation` bound to
  the control's own decoder; the animation the control holds is read with
  `wxAnimationCtrl_GetAnimation`. The four `wxDialog` `Create*Sizer` statics —
  `CreateButtonSizer`, `CreateSeparatedButtonSizer`, `CreateStdDialogButtonSizer`,
  `CreateTextSizer` — reappear on both progress dialogs; build the same sizer from
  `wxStdDialogButtonSizer` and `wxBoxSizer` instead.
- **Bases the model does not link.** `wxSpinCtrlDouble::GetSpinButton` and its
  `SetFocusIgnoringChildren` come from `wxSpinCtrlBase` / `wxNavigationEnabled<W>`, and the picker
  family's `SetFocusIgnoringChildren` from `wxNavigationEnabled<W>` reached through `wxPickerBase`;
  each is exported per class, the `wxBookCtrlBase_TakeOwnership` treatment. `wxAnimationCtrl`
  likewise carries the `wxGenericAnimationCtrl` API (`IsUsingWindowBackgroundColour`,
  `SetUseWindowBackgroundColour`, the looped `Play` as `PlayEx`, `GetBackingStore`).
- **`wxProgressDialog` is modelled on `wxDialog`.** The MSW class derives from
  `wxGenericProgressDialog` (`wx/msw/progdlg.h:20`), but the model keeps `wxDialog` as the parent
  and the batch exports the overridden accessors on both progress dialogs, so a receiver resolves
  on its own chain whichever of the two it is typed as. `Update`, `Pulse` and `Resume` cross as the
  existing `…_Update` / `_Pulse` / `_Resume` exports, with the `bool* skip` parameter as an in/out
  `int*`.
- **`wxFontInfo` is a plain value class** and needs no ledger row: every chained setter crosses as
  a `void` in-place mutator and every reader as a scalar accessor (`GetEncoding`, `GetFamily`,
  `GetStyle`, `GetWeight`, …).

### The grid family (W3 round 1)

- **Cell workers are reference counted, so their constructor rows are plumbing.** `wxGridCellWorker`,
  `wxGridCellRenderer`, `wxGridCellStringRenderer`, `wxGridCellEditor` and `wxGridCellTextEditor`
  have protected destructors: an editor or renderer is created by a concrete `<Class>_Ctor` /
  `_Create` factory with refcount 1 and released with `DecRef`. The inherited constructor
  declarations are recorded `internal`; the behaviour — `SetParameters`, `IncRef`, `DecRef`,
  `GetRefCount`, the client-data pair, and on the editor `GetWindow`, `GetCellAttr`,
  `AcceptsTextInput`, `GetValue` and `Clone` — is exported on the base classes.
- **Internal subwindow and iterator returns (`non-portable`).** `wxGrid::GetOrCreateCellAttrPtr`
  returns `wxGridCellAttrPtr`, an `wxObjectDataPtr` with no C shape; use
  `wxGrid_GetOrCreateCellAttr` and release with `wxGridCellAttr_DecRef`. The row and corner header
  renderers (`wxGridCellAttrProvider::GetRowHeaderRenderer`, `GetCornerRenderer`) return references
  to `wxGridRowHeaderRenderer` / `wxGridCornerHeaderRenderer`, classes the model does not link and
  that add nothing to `wxGridHeaderLabelsRenderer`; the provider's built-in renderers are used. The
  `wxGridBlocks` iterator pair (`begin`/`end`) is the §6.0 iterator rule — the selected blocks cross
  through the indexable `wxGridBlockCoordsArray` (`wxGrid_GetSelectedRowBlocks` /
  `GetSelectedColBlocks`). `wxGridTableBase::GetValueAsCustom` is an untyped `void*` whose meaning is
  defined by the table's own type name; a port uses `GetValue`/`SetValue` or the typed
  `GetValueAsLong`/`GetValueAsBool` pair.
- **Event propagation and RTTI plumbing (`internal`).** `ms_classInfo`, `m_callbackUserData`,
  `GetRefData`, `UnRef`, `GetEventCategory`, `DidntHonourProcessOnlyIn`, `SetWillBeProcessedAgain`,
  `ShouldPropagate`, `WasProcessed`, `WillBeProcessedAgain`, `GetPropagatedFrom` and
  `GetEventUserData` on `wxGridEvent`, `wxGridSizeEvent`, `wxGridRangeSelectEvent` and
  `wxGridEditorCreatedEvent` are maintained by wxWidgets' dispatch loop, exactly as on the 52 event
  and value classes recorded before them. The payload accessors are wrapped, and the
  `wxKeyboardState` modifier flags are exported per class (the template-base treatment).
- **`CreateAccessible` (`language-native`)** follows the `wxWindow` rule: read and install the
  accessible with `wxWindow_GetOrCreateAccessible` / `wxWindow_SetAccessible`.
- **Hooks.** A port's cell renderer is `kwxGridCellRendererHook` (Draw, GetBestSize, and a `Clone`
  that preserves the callbacks), its activatable editor `kwxGridCellActivatableEditorHook`
  (TryActivate, DoActivate, Clone), its column header `kwxGridColumnHeaderRendererHook` and its
  attribute provider `kwxGridCellAttrProviderHook` (`GetAttr` with a base fallback named
  `GetBaseAttr`, and `GetColumnHeaderRenderer`). The table is either `wxGridStringTable_Create` or
  `kwxGridTable`, which forwards the row/column/value/label/typed-value virtuals. The concrete
  editors, renderers and the cell attribute need no hook: they are constructed by their factories.

### The dataview family (W3 round 2)

- **Multiple inheritance is exported, not excluded.** `wxDataViewCtrl` also derives from
  `wxScrollHelper` (`wx/generic/dataview.h:184`), so `CalcScrolledPosition`, `SetScrollRate`,
  `GetScaleX`/`SetScale`, `SetScrollbars`, the autoscroll switches and `GetTargetWindow`/
  `GetTargetRect` are exported on `wxDataViewCtrl` itself and resolve on every control derived from
  it. `wxDataViewTreeCtrl` also derives from `wxWithImages`, so `GetImageCount`, `HasImages` and
  `TakeOwnership` are exported on the tree control. No mixin-table change was needed.
- **`wxVector` returns (`non-portable`).** `wxDataViewCtrl::GetSortingColumns()` returns
  `wxVector<wxDataViewColumn*>`, the §6.0 container rule; read it with
  `wxDataViewCtrl_GetSortingColumnCount` / `_GetSortingColumnAt`. The same rows exist on
  `wxDataViewListCtrl` and `wxDataViewTreeCtrl`, which inherit the override.
- **Internal width notifiers (`internal`).** `wxDataViewColumn::WXUpdateWidth` and `WXOnResize` are
  documented as wxWidgets-internal (`wx/generic/dataview.h:134-147`); a port calls `SetWidth`. The
  abstract `wxDataViewColumnBase` / `wxHeaderColumn` destructors are `internal` too: the control
  owns and deletes the columns it appended.
- **Implementation storage (`internal`).** `wxDataViewListStore::m_cols` / `m_data` and
  `wxDataViewTreeStore::m_root` / `GetRoot()` are the stores' private storage and the internal
  `wxDataViewTreeStoreNode` tree type. A port uses the store's own accessors
  (`GetItem`, `GetNthChild`, `GetChildCount`, `GetValueByRow`, …). `wxDataViewItem::m_pItem` is the
  opaque id behind `wxDataViewItem_GetID` / `_Unset`.
- **Event propagation and RTTI plumbing (`internal`).** `wxDataViewEvent` carries the same twelve
  `ms_classInfo` / `m_callbackUserData` / `GetRefData` / `UnRef` / `GetEventCategory` /
  propagation-bookkeeping rows as the grid events. The payload accessors (item, column, value,
  model, cache hint, drag/drop) and `Clone` are wrapped.
- **`CreateAccessible` (`language-native`)** on the three controls follows the `wxWindow` rule:
  read and install the accessible with `wxWindow_GetOrCreateAccessible` / `wxWindow_SetAccessible`.
  The protected `DoSetExpanderColumn` / `DoSetIndent` / `DoSetToolTipText` overrides are `internal`;
  a port uses `SetExpanderColumn`, `SetIndent` and `wxWindow_SetToolTip`.
- **Hooks.** The family's virtuals are already forwarded by the 6.2 helpers in
  `include/kwx_helper_hooks.h`: `kwxDataViewModel` (GetValue, SetValue, GetParent, IsContainer,
  GetChildren, HasValue, IsEnabled, GetAttr, HasContainerColumns, Compare, HasDefaultCompare,
  Resort), `kwxDataViewCustomRenderer` (Render, GetSize, SetValue, GetValue, ActivateCell,
  Activate, LeftClick, StartDrag, CreateEditorCtrl/GetValueFromEditorCtrl, Validate,
  HasEditorCtrl, GetAccessibleDescription), `kwxDataViewVirtualListModel` /
  `kwxDataViewIndexListModel` (GetValueByRow, SetValueByRow, GetRow, GetCount, GetAttrByRow,
  IsEnabledByRow, Compare, HasDefaultCompare) and `kwxDataViewListStore` (HasValue,
  IsEnabledByRow, GetAttrByRow). This round repaired one base-fallback defect: an unhooked
  `kwxDataViewRowModel::GetCount()` now reports the `initialSize` the model was constructed with
  (the concrete list model's own count) instead of 0. A hookable list store comes from
  `wxDataViewListStore_Create()` or from `wxDataViewListCtrl_GetStore()`, because
  `wxDataViewListCtrl_Create()` installs the scripted store as the control's model; the
  `wxDataViewListStore_SetOn*` / `Set*Result` exports ignore a receiver of any other type instead
  of downcasting it. The renderer and column need no extra hook factory:
  `wxDataViewColumn_CreateWithRenderer` takes a scripted renderer and owns it.

## Class- and name-scoped wildcard exclusions (Phase 6 R2)

Three categories are recorded as wildcard rows in `include/gen/kwx_exclusions.tsv` — a class-level
`class	*` row for a platform implementation class, and `*	member` rows for plumbing that is the
same on every class that inherits it. Each still excludes only declarations that cannot cross; a
real export always wins, so no wrapped member is masked.

- **`platform-absent` — unix/universal platform implementations.** `wxGLCanvasUnix`
  (`wx/unix/glcanvas.h:50`) exists only in a Unix build, and the generic MDI family
  (`wxGenericMDIParentFrame`, `wxGenericMDIChildFrame`, `wxGenericMDIClientWindow`,
  `wx/generic/mdig.h:41/135/217`) is included only for `__WXUNIVERSAL__` /
  `wxUSE_GENERIC_MDI_AS_NATIVE` (`wx/mdi.h:366-380`). A port uses the native `wxGLCanvas`
  (`wx/msw/glcanvas.h:46`) and `wxMDIParentFrame` / `wxMDIChildFrame` / `wxMDIClientWindow`
  (`wx/msw/mdi.h`) instead; the EGL/GLX statics on `wxGLCanvasUnix` have no supported-platform
  equivalent and the `opengl` sample is out of scope (see "Samples that are out of scope").
- **`internal` — `wxObject` RTTI/refcount and `wxEvent` propagation bookkeeping.** `ms_classInfo`,
  `GetRefData`, `UnRef`, `GetEventCategory`, `GetEventUserData`, `GetPropagatedFrom`,
  `SetWillBeProcessedAgain`, `WasProcessed`, `WillBeProcessedAgain`, `ShouldPropagate`,
  `DidntHonourProcessOnlyIn` and `m_callbackUserData` are the object-identity and event-dispatch
  state wxWidgets maintains on the caller's behalf (`wx/object.h:371-392`, `wx/event.h:1004-1110`).
  A port reads RTTI with `wxObject_GetClassInfo`, receives events already classified and
  propagated through `Bind`, keeps per-handler state in its closure, and releases ownership with
  `…_Delete` / `DecRef` instead of `UnRef`.
- **`non-portable` — covariant `Clone`.** `Clone` is a virtual factory whose return type narrows in
  every override (`wx/event.h:1016` and the `wxEvent` / `wxRichTextObject` / `wxGridCell*`
  overrides); a C ABI has no covariant return type. A port constructs the concrete object it needs
  or sends its own event through `Bind` instead of cloning one. The classes where `Clone` is a plain
  public factory keep their exported `…_Clone`.

## Residual c-surface demand rows (Phase 6 R4)

The sample corpus names a handful of class members whose only portable form is a different
call than the C++ spelling. They are in `include/gen/kwx_exclusions.tsv`; this section names
what a port uses instead.

- **Implementation-pointer factories.** `wxBitmapBundle::FromImpl` takes a caller's
  `wxBitmapBundleImpl*`, and `wxMenuItemBase::New` is the internal factory behind
  `wxMenu::Append`. A port builds a bundle with `wxBitmapBundle_CreateFromData`,
  `_CreateFromSVGBase64`, `_FromSVGFile` or `_FromBitmaps`, and builds a menu item with
  `wxMenuItem_Create` plus `wxMenu_AppendItem`. Both are `non-portable` because the
  `*Impl` interface and the C++ constructor pointer have no C shape.
- **Extended-RTTI reflection members.** `wxDynamicClassInfo::AddProperty` and
  `GetCreateParamName`, `wxPropertyAccessor::Has*` / `Get*Name`,
  `wxPropertyInfo::Get*`, `wxHandlerInfo::Get*`, `wxTypeInfo::Get*`,
  `wxDynamicObject::GetSuperClassInstance`/`SetProperty`, `wxObjectWriter::WriteObject`,
  `wxObjectRuntimeReaderCallback::GetObject`, `wxClassInfo::CreateObject`/`IsDynamic` are the
  runtime reflection layer (the `xti` sample's subject). The classes built on
  `wxUSE_EXTENDED_RTTI` do not exist in this configuration, and the two `wxClassInfo` members
  are RTTI/factory plumbing even where the class does exist. A port uses the concrete class
  and its `_Create` factory, `wxObject_IsKindOf` for a runtime test, and
  `wxPGProperty_SetValue`/`GetValue` for property state.
- **Internal MSW virtuals and a sample-local name collision (Phase 6 R5b).**
  `wxWindowMSW::LoadNativeDialog` and `wxWindowMSW::MSWOnNotify` are the native
  dialog-template loader and control-notification dispatcher; a port builds its dialogs
  from the layout API and the wxWidgets control classes consume the notifications. Both
  are `internal`. `wxUILocaleImpl::Use` is a header-only `internal` virtual; the sample
  occurrence is `myOGLShaders::Use` (`opengl/pyramid/oglstuff.cpp:677`), a sample-local
  method whose name collides with that declaration, not wxWidgets demand.
- **Template validator state.** `wxFloatingPointValidatorBase::SetFactor` belongs to the
  `wxFloatingPointValidator<T>` template; the state is written through the exported
  `wxFloatingPointValidator_SetFactor` free function that takes the validator handle.
- **Platform variants.** `wxGLCanvasUnix`, `wxWebViewEdge` and its private `wxWebViewEdgeImpl`
  do not exist in this build (the `opengl` sample is a documented non-goal, and
  `wxUSE_WEBVIEW_EDGE` is 0). A port uses the native `wxGLCanvas` and the exported `wxWebView`
  API, and configures the platform's WebView2 runtime directly.

## Residual audit symbols (Phase 6 R6)

This section names the last symbols `kwxgen audit-samples` could not classify; each is already
in `include/gen/kwx_exclusions.tsv` with the reason given here.

- **Protected virtuals used as base calls (`internal`).** `wxTextCtrl::DoGetBestSize`,
  `wxConnection::DoAdvise` / `DoExecute` / `DoPoke`, `wxPopupTransientWindow::OnDismiss`,
  `wxHtmlListBox::GetSelectedTextColour`, `wxOwnerDrawnComboBox::OnDrawBackground` and
  `wxFrame::TryBefore` are protected hooks (`wx/textctrl.h`, `wx/ipcbase.h:208-212`,
  `wx/popupwin.h:112`, `wx/htmllbox.h:103`, `wx/odcombo.h:380`, `wx/event.h:4198`). The
  sample's base-qualified call is the hook family's base fallback: `kwxConnection_SetOn*`,
  `wxPopupTransientWindow_SetOnOnDismiss`, `kwxHtmlListBox`, `kwxOwnerDrawnComboBox_SetOnDrawBackground`
  and `kwxFrame_SetOnTryBefore` install the port's implementation and fall back to the C++ base
  when none is installed. `DoGetBestSize` is reached through `wxWindow_GetBestSize`.
- **`wxList` node operations (`non-portable`).** `GetLast`, `DeleteNode` and `DeleteObject`
  return or consume a `wxList` compatibility iterator over a C++ node list (the
  `wxMenuItemList` in `menu/menu.cpp:775`, the worker lists in `sockets/baseclient.cpp:449` and
  `sashtest/sashtest.cpp:354`). A port uses the owning class's `Count`/`Item` or removal API,
  as the container rule above requires.
- **`std::ofstream::close` (`non-portable`).** `typetest/typetest.cpp:155` closes a C++ standard
  stream; `wxFile::Close` is the exported wx spelling.
- **CEF helper-process API (`non-portable`).** `CefScopedLibraryLoader::LoadInHelper`
  (`webview/cef_process_helper.cpp:53`) belongs to CEF, not wxWidgets; the helper process is
  platform integration a port supplies itself.
- **Nested `wxImage` value types (`non-portable`).** `wxImage::HSVValue` and `wxImage::RGBValue`
  are nested structs with no linkage-level name (see "C++-only value types with no ABI" above).
  The chosen shape is already exported: `wxImage_HSVtoRGB` and `wxImage_RGBtoHSV` take and
  return the individual components, which is exactly what `drawing/drawing.cpp:1387` and
  `image/canvas.cpp:119` read.
- **MFC and extended-RTTI samples.** The seven `mfc` members (`CreateFrame`, `DoModal`,
  `SetBkMode`, `SetTextAlign`, `SetTextColor`, `TextOut`, `UpdateWindow`) and the ten
  `wxClassInfo` / `wxXmlObjectReader` reflection members are `non-portable` / `platform-absent`
  for the reasons in "Samples that are out of scope" and "Extended-RTTI build configuration".

## What this list does not excuse

This page covers idioms only. A symbol missing from the surface, a wrong return type, wrong
ownership, a missing constant, event or key, or a missing hook is a real gap — `non-portable`
is never an acceptable reason for any of those, and a ledger row that claims it is a defect in
the ledger.

Only six reason words are legal in the exclusion ledger: `language-native`, `non-portable`,
`internal`, `deprecated-dead`, `platform-absent`, and `wrapped`. The last is unused in
practice: the absence of a row is how "wrapped" is expressed.

## Phase 6 residual R8b: GDI, graphics, DC and validator constructs

- **Native-handle and ref-data accessors (`internal`).** `GetHandle`, `GetGDIImageData`,
  `GetBitmapData`, `GetIconData`, `GetResourceHandle`, `GetHRGN`, `GetHGDIOBJ`-equivalents,
  `GetHPALETTE`, `GetHIMAGELIST`, `GetHFONT`, `GetHCURSOR`, `GetHDC`, `GetTempHDC`,
  `AcquireHDC`, `GetImpl`, `MSWUpdateAlpha`, `MSWBlendMaskWithAlpha`, `ResetHBITMAP`,
  `RealizeResource`, `IsFree`, `FreeResource` all expose a Windows handle, a platform
  reference-data block or resource lifetime. A port treats the wrapper object as opaque and
  uses the exported getters/setters; for example `wxBitmap_GetScaledSize` replaces
  `GetGDIImageData()->m_width/height`.
- **Handler-list references (`non-portable`).** `wxBitmap::GetHandlers`, `wxIcon::GetHandlers`
  and `wxCursor::GetHandlers` return `wxGDIImageHandlerList&` (wx/msw/gdiimage.h:94). The
  registration API is exported per image type (`wxBitmap_AddHandler`,
  `wxBitmap_FindHandlerByName/Extension/Type`, `wxBitmap_RemoveHandler`).
- **MSW DIB conversion (`non-portable`).** `wxBitmap::ConvertToDIB` (wx/msw/bitmap.h:140) has
  no portable counterpart; `wxBitmap_ConvertToImage` plus the `wxImage` pixel accessors give
  the same bytes.
- **Static colour helpers over raw byte triples (`non-portable`).** `wxColour::ChangeLightness`,
  `MakeGrey` and `MakeMono` (wx/colour.h:159-165) write through `unsigned char*` in/out
  triples. The instance `wxColour_ChangeLightness` returns the new colour;
  `wxImage_ConvertToGreyscale` / `wxImage_ConvertToMono` are the portable conversions.
- **Value types with no model class (`non-portable`).** `wxFontMetrics` (`GetFontMetrics`),
  `wxNativeFontInfo` (`GetNativeFontInfo`), `wxNativeEncodingInfo` (`EncodingInfo`) and
  `wxRect2DDouble` (`GetClipBox`) have no C shape; the alternatives are
  `GetCharHeight`/`GetCharWidth`, `GetNativeFontInfoDesc`, `GetEncoding`, and the
  four-out-parameter `GetClipBox` overload.
- **Dash arrays (`non-portable`).** `wxDash* GetDash()` on `wxPen`, `wxPenInfo` and
  `wxGraphicsPenInfo` returns a raw `int` array. `GetDashCount` is exported; the array form is
  the documented `wxPen_SetDashes`/`GetDashes` copy pair.
- **Reference returns into a value class (`non-portable`).** `wxMemoryDC::GetSelectedBitmap`,
  `wxGraphicsPenInfo::GetMatrix` and `wxGraphicsPenInfo::GetStops` return references to data
  the wrapper does not own. A port keeps the `wxBitmap` it selected and rebuilds a matrix or a
  gradient-stop list from the exported copy constructors.
- **Pure virtuals with no base definition (`non-portable`, plan section 6.2 hook candidates).**
  `wxGraphicsContext::GetTransform` and `wxGraphicsRenderer::CreateMeasuringContext` cannot be
  called through the base; a concrete context's matrix is copied with
  `wxGraphicsMatrix_CreateCopy`.
- **Numeric validator templates (`non-portable`).** `wxIntegerValidator<T>` and
  `wxFloatingPointValidator<T>` (wx/valnum.h:359,504) are templates with no C class. Floating
  point validation is exported as `wxMakeFloatingPointValidator` plus the
  `wxFloatingPointValidator_GetMin/GetMax/SetMin/SetMax` accessors; integer input is exported
  as `wxIntegerValidator`, the concrete `wxIntegerValidator<unsigned long>` wrapper
  (`wxIntegerValidator_Create(min, max, style)` plus `SetRange`/`SetValue`/`GetValue`).
- **`wxImageList::Destroy` (`non-portable`).** It frees the native list but leaves the object
  allocated; `wxImageList_Delete` is the disposal a port calls.
- **`Create*` member functions whose name collides with the constructor namespace
  (`language-native`).** `wxBitmap::Create`, `CreateScaled`, `CreateWithDIPSize`,
  `CreateWithLogicalSize`, `wxImageList::Create`, `wxPalette::Create`,
  `wxGraphicsContext::CreatePath` and `wxGraphicsRenderer::CreatePath` each have an exported
  factory under the same name (`wxBitmap_CreateEmpty`, `wxBitmap_CreateScaled`,
  `wxBitmap_CreateWithDIPSize`, `wxBitmap_CreateWithLogicalSize`, `wxImageList_Create`,
  `wxPalette_CreateRGB`, `wxGraphicsContext_CreatePath`, `wxGraphicsRenderer_CreatePath`).
  `class_parser.cpp` classifies every `Create...` export as a constructor, so the member
  declaration cannot pair with it; the ledger row is `language-native` and names the factory.
