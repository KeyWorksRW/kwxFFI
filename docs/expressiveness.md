# Expressiveness decisions

Every member of every demanded wxWidgets class has to be expressed through a C ABI. Some C++
constructs have a direct C shape, some need a convention, and some cannot cross at all. This page
is the decision record for that mapping: **one row per construct class, the shape chosen, and a
concrete export in this tree as the precedent**. Later waves of Phase 6, `kwxgen surface-gen`
annotations, and the Phase 7 fidelity rules all read this page instead of re-deciding.

The vocabulary is the plan's (`docs/new_final_plan.md` §4.3, §6.0, §6.3). A shape described here is
binding for new wrappers; if a construct genuinely needs a different shape, add a row here first and
say why. Anything not listed here and not expressible with the existing T-macros is a gap, not a
non-goal — see `docs/non_goals.md` § "What this list does not excuse".

## The table

| construct | chosen shape | precedent in this tree |
|---|---|---|
| C++ default arguments | `X_CreateDefault()` for a defaulted constructor; for a method, the defaulted parameter becomes an **explicit** parameter (never a nullable parameter, never a silently dropped behaviour) | `wxString_CreateDefault`, `wxString_Trim(self, from_right)` |
| overload sets | one export per **distinct C signature**, suffixed from the fixed table below; overloads that collapse to the same C signature share one export | `wxString_Append` / `_AppendStr` / `_AppendStrLen` / `_AppendChar` |
| templates | a concrete `kwx…` helper, or a free function instantiated for the one specialisation the samples need | `wxMakeFloatingPointValidator`, `kwxCustomBackgroundWindow` |
| `wxVector<T>` / `wxArrayInt` returns | `Count()` + `At(i)` pair, or a copy into a wrapped `wxArrayString` / `wxArrayInt` | `wxDataViewCtrl_GetSortingColumnCount` + `_GetSortingColumnAt` |
| `wxAny` / `wxVariant` | typed get/set pair per used type, plus a `GetAsString` fallback | `wxVariant_GetString`; `wxAny` gets the same pair in this wave |
| nested types (`wxDateTime::Tm`, `wxImage::HSVValue`) | standalone value class with field accessors, or a scalar component form | `wxImage_HSVtoRGB`, `wxImage_RGBtoHSV` |
| iterators / `wxStringTokenizer` | index-driven accessors (`Count`/`At`, `HasMoreTokens`/`GetNextToken`); iterators never cross | `wxStringTokenizer_CountTokens`, `_GetNextToken` |
| callbacks with >3 args | the uniform `…WithData` hook form (`void (*)(void* data, void* arg1, void* arg2)`) | `DragWithDataFunc`, `kwxAuiSerializer_SetOnBeforeSave` |
| operators | named equivalents: `IsSameAs`, `Cmp`, `Append`, `At`, `IsOk`, `IsEqual` | `wxObject_IsSameAs`, `wxString_Cmp`, `wxSecretValue_IsEqual` |
| `wxString` return by value | `TString` = `dup`'ed UTF-8 `char*`, released with `wxCFree` (never `wxString_Delete`) | `wxString_Upper`, `wxString_ToUTF8` |
| `wxString` parameter | `TClass(wxString)` = borrowed, non-null; `char*` parameter is `TString` = UTF-8 | `wxString_Append`, `wxString_AppendStr` |
| `wxString` (or any object) **written back** by the callee | `TClassOut(tp)` = the caller allocates and owns the object and reads it after the call; the binding passes the caller's handle through, never a converted temporary and never freeing it. This is the object form of `TStringOut`/`TIntOut` | `wxSecretStore_Load(self, service, username, password)` (username out), `wxSecretStore_IsOkWithError(self, error_message)`, `wxSecretValue_WipeString(str)` |
| any other class-typed parameter (`T`, `const T&`, `T*`) | `TClass(tp)` = borrowed `void*` handle, whichever spelling the header uses; `wxPoint`/`wxSize`/`wxRect`/`wxRealPoint` are the exception and expand into scalars | `wxAcceleratorTable_GetEntry` (`const wxKeyEvent&`), `wxWindow_SetOwnFont` (`const wxFont&`), `wxAuiNotebook_GetTabCtrlFromPoint` (`TPoint`) |
| a method that allocates and returns a new object | `TClassOwned(tp)` (except constructors, which are owned by definition) | `wxString_Clone` |
| out-parameter | `T…Out` macro named for the pointee (`TIntOut`, `TLongOut`, `TDoubleOut`, `TInt64Out`); the function returns `TBool` success. To return a wxWidgets **object** the caller allocates and the callee fills, use `TClassOut(tp)` (see the written-back row above) | `wxString_ToLong`, `wxString_ToInt` |
| a raw byte payload the caller must receive, and its size | `size_t X_CopyData(self, TBytesOut)` — a null buffer returns the size so the caller can allocate, then the same call fills it; the constructor direction is `X_CreateFromData(size_t, TBytesIn)`. Never expose a bare `const void*` getter, which has no size and cannot cross | `wxSecretValue_CopyData`, `wxSecretValue_CreateFromData`, `wxImage_ConvertToByteString` |
| nullable out-parameter the C++ signature defaults to `nullptr` | the `TClass(tp)` parameter is documented nullable and tested for null in the body | `wxString_BeforeFirst(self, ch, rest)` |
| fluent `wxString&` return from an in-place mutator | `void`; the receiver is mutated in place | `wxString_Trim`, `wxString_MakeUpper`, `wxString_Remove` |
| a single character (`wxUniChar`, `char`, `unsigned char`, `wchar_t`) | `int` carrying a Unicode code point | `wxString_FindChar`, `wxString_SetChar` |
| a C++ enum argument (`stripType`, `caseCompare`) | `int`, with the accepted values documented at the export | `wxString_Strip(self, where)`, `wxString_IsSameAs(self, str, compare_with_case)` |
| `std::string` / `std::wstring` / `string_view` in a signature | nothing crosses; the value is `utf8_string()` or the language's own string | `wxString_ToStdString` (ledger: `non-portable`) |
| the `std::string`-compatibility layer of a wx class | nothing new is exported; the wx-named member is the export and the alias is `language-native` | `wxString::append` → `wxString_Append` (ledger: `language-native`) |
| variadic / `va_list` formatting (`Printf`, `Format`, `PrintfV`, `FormatV`) | the caller formats; `Format` is classified `language-native` for every language and the variadic forms are `non-portable` | `audit_samples.cpp` `NATIVE_METHODS` |
| platform-only class | unguarded declaration + `using` alias, guarded body | `wxRegKey`, `wxTaskBarButton`, `wxWebViewIE` |

## Overload suffix table

A second (and later) export of the same member name gets one of these suffixes, chosen by the
**parameter that distinguishes it**. Same table as the annotation key `overload-suffix` in
`src/kwx_surface_annotations.tsv`.

| suffix | meaning |
|---|---|
| `Str` | the `const char*` form, next to a `wxString`/object form |
| `Len` | the explicit-length form of an argument the C++ signature defaults |
| `Char` | the `(character, bool)` form, next to string forms |
| `Range` | the two-endpoint `(first, last)` form |
| `Copy` | the copy / from-object form of a constructor |
| `Sub` | the positional `(pos, len)` form of a constructor |
| `Repeat` | the `(count, character)` form |
| `Ex` | the fully-parameterised form when the plain name is the common case |
| ordinal (`2`, `3`, …) | last resort when no distinguishing word applies; the surface generator's default |

Existing precedents keep their names (`wxRegKey_Create2`, `wxDC_FromDIP` / `_FromDIPSize`,
`wxFile_Create` / `_CreateOnDisk`); the table above is the preferred form for new work.

## Decisions in detail

### 1. Every export is one C signature, not one C++ declaration

§3 asks for one suffixed export per overload that differs in *parameter types*. Two C++ declarations
that map to the same C signature do not need two exports: `wxString::Find(char)`,
`Find(unsigned char)` and `Find(wxUniChar)` are all an `int` at the ABI, so `wxString_FindChar` covers
all three. Conversely, `Find(const wxString&)`, `Find(const char*)` and `Find(char, bool)` are three
different calls for a port, so `Find`, `FindStr` and `FindChar` exist.

`kwxgen member-inventory` applies the same rule: it groups declarations by C signature shape and
requires one export per shape. A declaration whose *parameter list* contains a type that has no C
shape (below) is reported `excluded` / `non-portable`. Because a wider shape rule lets a declaration
the inventory previously judged unpairable compete for an export that already had an owner, the
command pairs in two passes: the pre-widening rule runs first and claims every export it can, and
the widened class-handle rule only re-runs declarations the first pass left unpairable.

### 2. What has no C shape

A parameter of any of these types cannot cross, and the declaration that uses it is `non-portable`:

`std::…`, any iterator type (`const_iterator`, `iterator`, `reverse_iterator`), `wxUniCharRef`,
`wxCStrData`, `wxScopedCharBuffer`, `wxScopedWCharBuffer`, `wxWritableCharBuffer`,
`wxWritableWCharBuffer`, `wxMBConv`, `wchar_t*`, `wxChar*`, `wxStringCharType`, `wxFormatString`,
`va_list`, `operator`, `template`, `T&&`, `...`, and a `= delete`/`= default`-deleted overload.

A class-typed parameter is **not** on that list. `T`, `const T&` and `T*` all cross as a borrowed
`TClass(tp)` handle, because the surface generator maps every class it knows to that one spelling
(`surface_gen.cpp`, `MapParameter`). The four geometry aggregates are the exception: `wxPoint`,
`wxRealPoint`, `wxSize` and `wxRect` expand into scalar pairs (`TPoint(x, y)`), so a
`const wxPoint&` parameter has a multi-scalar C shape rather than a handle.

A *return* type is different: a wrapper can always copy the result into a C form. `wxString` becomes
`TString` (dup'ed), `wxScopedCharBuffer` becomes `TString`, `wxUniChar` becomes `int`, an
`wxString&` becomes `void` (in-place mutation) or a borrowed `TClass(wxString)` when the caller
genuinely needs the object back.

### 3. Character values are code points

`wxUniChar`, `char`, `unsigned char` and `wchar_t` are all passed as `int` and converted with
`wxUniChar(static_cast<unsigned int>(value))`. That is lossless for the full Unicode range and means
one C signature covers the four C++ overloads. A wrapper that passes the value through unchanged (for
example `wxString_SetChar`) must not narrow it to `char`.

### 4. Strings are UTF-8, always

- A `wxString` value handed *out* of the library is `dup`'ed UTF-8 bytes (`wxStrdup(text.utf8_str())`),
  terminated with NUL, and released with `wxCFree`.
- A `char*` handed *in* is UTF-8. A wrapper that means "UTF-8" calls `wxString::FromUTF8`; the
  locale-interpreting constructors (`wxString_Create`) stay for compatibility but new code uses the
  UTF-8 entry points.
- `wxString_GetString(self, buffer)` stays as the size-query form (returns the byte count and writes
  into a caller buffer); it is not a `TString` return because the caller owns the storage.

### 5. In-place mutators return `void`

`Append`, `Prepend`, `Trim`, `Pad`, `MakeUpper`, `MakeLower`, `MakeCapitalized`, `Replace`, `Remove`,
`RemoveLast`, `Truncate` all return `wxString&` in C++ purely for chaining. Returning a borrowed
`TClass(wxString)` from the wrapper would make six language wrappers create a second view of the same
object; returning `void` makes the mutation unambiguous. Chaining is not a capability a port loses: it
writes two statements.

### 6. Defaulted parameters become explicit parameters

§6.0 forbids "a nullable parameter standing in for a default". Two legal forms:

- a constructor gets `X_CreateDefault()` plus the annotated variants (`wxString_CreateDefault`,
  `wxString_CreateFromChar`);
- a method keeps the parameter and documents the C++ default (`wxString_Trim(self, from_right)`).
  Where the default is the only value the C++ signature ever means — the numeric base of `ToLong`,
  fixed at 10 — the parameter is dropped and the doc comment states it, matching the existing
  `wxString_ToLong`.

### 7. Names that only re-spell an exported member are `language-native`

wxString implements the `std::string` interface (`append`, `assign`, `at`, `find`, `length`,
`substr`, `replace`, `insert`, `compare`, `starts_with`, `ends_with`, the buffer accessors). A port
uses its own string type for those, and the *wx* spelling of the same operation is exported. The
ledger records each alias with the member a port should call instead; the note is part of the row.

### 8. `Format` and its variadic family do not cross

`Printf`, `PrintfV`, `Format` and `FormatV` take a format string and a variadic argument list; a C
ABI cannot check that the two agree, and the non-goals page already establishes the rule "the caller
formats; the wrapper never treats the argument as a format string" for the `wxLog*` family. Each
language has first-class formatting (template strings, `fmt.Sprintf`, `format!`, string
interpolation, `string.format`, internal `WRITE`), so `Format` is classified `language-native` in
`kwxgen/src/audit_samples.cpp` and the `va_list` forms are `non-portable`.

### 9. A callee-written object is `TClassOut`, never `TClass`

`TClass(tp)` states that the *caller* supplies an object the callee only reads. A parameter the
callee writes back was therefore indistinguishable from a borrowed input, and every binding that
owns string lifetime got it wrong: it converted the host string into a temporary, passed that, and
freed it, so the written value was discarded. The observed defects were
`wxSecretStore_Load`'s `username` output (a Go `string` argument that built and freed a throw-away
`wxString`), `wxSecretStore_IsOkWithError`'s `error_message` (the diagnostic text could never be
read), and `wxSecretValue_WipeString` (it wiped the temporary instead of the caller's buffer).

`TClassOut(tp)` is that shape. It expands to `TClass(tp)`, so the C ABI and the export set are
unchanged, and the parser records it as `is_class_out` on the parameter. A binding must then:

- pass the caller's object through untouched — never convert a host value into a temporary;
- read the object back after the call with the *borrowed* string helpers (`WxStringToGo` in Go,
  `borrow_wxs` in Lua, `readWxString` in TypeScript, `borrow_string` in Rust, `from_wxstring` in
  Fortran);
- never free it — the caller owns it and releases it with its own `Free()`/`Delete()`.

Which backends expose a usable caller-owned `wxString` handle differs, and that is the whole
reason the macro exists: Go (`NewWxString`/`*WxString`), Lua (`_H.wxs`), Julia (`wxString`),
Fortran (`wxstring_t`) and Rust (`String`) all have one, so `WipeString` really wipes there;
TypeScript passes a raw `Pointer`, so a `TClassOut(wxString)` argument is spelled `Pointer` and the
caller supplies an existing `wxString` rather than a JS string.

Do not use `TClassOut` for a `TClass(tp)*` slot: that spelling already means "address of a handle
the callee replaces", and the binding adopts the new handle. `TClassOut` is one object, mutated in
place.

## What this page is not

It is not a list of missing work. A row here is a *shape*, and the shape still has to be implemented
for every demanded class. It is also not static: a later wave that needs a shape this page does not
describe adds a row here in the same change that adds the export, so the decision and the precedent
land together.
