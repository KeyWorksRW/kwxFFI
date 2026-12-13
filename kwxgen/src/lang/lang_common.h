/////////////////////////////////////////////////////////////////////////////
// Purpose:   Common inline utilities shared across all kwxgen language emitters
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

// Common inline utilities shared across all kwxgen language emitters.
// Include this header in lang_*.cpp files only.

#include "../diagnostics.h"
#include "../file_writer.h"
#include "../model.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <filesystem>
#include <ostream>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <unordered_set>
#include <vector>

constexpr std::string_view WX_PREFIX { "wx" };
constexpr std::string_view KWX_PREFIX { "kwx" };

// Historical stock-cursor names that current wxWidgets no longer declares.
//
// wxWidgets 3.3 removed wxCURSOR_HOURGLASS from the wxStockCursor enumerator; up to 3.2 it was
// `#define wxCURSOR_HOURGLASS wxCURSOR_WATCH` behind WXWIN_COMPATIBILITY_3_0, and the samples
// reach the same cursor through `*wxHOURGLASS_CURSOR`.  A ported sample that still names the old
// constant must keep getting a usable value, so a backend that emits a constant table binds the
// historical name to the accessor of the constant that carries the value today.
//
// An entry here is an emit-time alias only: it must never become a new kwxFFI export, or the
// C++ layer would stop compiling against wxWidgets 3.3 and `coverage --require-parity` would
// report a constant with no FFI source.
struct StockCursorAlias
{
    std::string_view name;    // constant name a ported sample writes
    std::string_view target;  // constant whose accessor supplies the value
};

inline constexpr StockCursorAlias STOCK_CURSOR_ALIASES[] = {
    { "CURSOR_HOURGLASS", "CURSOR_WATCH" },
};

// A scoped wxWidgets enum whose value the C surface accepts as a plain integer but exports no
// accessor for, so a ported sample otherwise has to hard-code the number.
//
// Membership rule: the value is fixed by wxWidgets (an `enum class` the FFI wrapper casts to
// int), no `exp...()` accessor exists for it, and a port needs to name it.  An entry here is an
// emit-time constant only: it must never become a new kwxFFI export, or the C++ layer would stop
// compiling and `coverage --require-parity` would report a constant with no FFI source.  A
// backend that emits a constant table binds every entry it has no accessor for.
//
// The name is the enumerator's own spelling with its enum name as the prefix, because these
// types reuse enumerator spellings (`Invalid`, `Edit`) that other enums also use.  The leading
// `wx` is dropped like every other constant a binding exposes (`wxPG_AUTO_SORT` -> `PG_AUTO_SORT`).
struct EnumConstant
{
    std::string_view name;  // binding identifier a port writes
    long long value;
};

inline constexpr EnumConstant ENUM_CONSTANTS[] = {
    // wxPGPropertyValuesFlags (wx/propgrid/propgriddefs.h:137) — the `flags` argument of the
    // wxPropertyGridInterface setters (HideProperty, Sort, SetPropertyColour, GetPropertyValues)
    // and the deprecated `wxPG_*` compatibility spelling minus its `wx` prefix.
    { "PGPropertyValuesFlags_DontRecurse", 0x00000000LL },
    { "PGPropertyValuesFlags_KeepStructure", 0x00000010LL },
    { "PGPropertyValuesFlags_Recurse", 0x00000020LL },
    { "PGPropertyValuesFlags_IncAttributes", 0x00000040LL },
    { "PGPropertyValuesFlags_RecurseStarts", 0x00000080LL },
    { "PGPropertyValuesFlags_Force", 0x00000100LL },
    { "PGPropertyValuesFlags_SortTopLevelOnly", 0x00000200LL },
    // wxPGKeyboardAction (wx/propgrid/propgrid.h:442) — AddActionTrigger/ClearActionTriggers.
    { "PGKeyboardAction_Invalid", 0 },
    { "PGKeyboardAction_NextProperty", 1 },
    { "PGKeyboardAction_PrevProperty", 2 },
    { "PGKeyboardAction_ExpandProperty", 3 },
    { "PGKeyboardAction_CollapseProperty", 4 },
    { "PGKeyboardAction_CancelEdit", 5 },
    { "PGKeyboardAction_Edit", 6 },
    { "PGKeyboardAction_PressButton", 7 },
    // wxStockPreferencesPage::Kind — documented on wxStockPreferencesPage_Create's `kind`
    // parameter ("0 = General, 1 = Advanced", include/kwx_hook_exports.h) and compared against
    // the enumerators in src/kwx_hooks.cpp, so the values are fixed by wxWidgets.
    { "Kind_General", 0 },
    { "Kind_Advanced", 1 },
};

// The enum constants this run must declare: every table entry whose accessor the parsed surface
// does not already provide, so a real export always wins and no name is declared twice.
[[nodiscard]] inline std::vector<EnumConstant> CollectEnumConstants(const ParsedFFI& parsed_ffi)
{
    std::vector<EnumConstant> constants;
    for (const EnumConstant& entry: ENUM_CONSTANTS)
    {
        const bool has_accessor =
            std::ranges::any_of(parsed_ffi.constants,
                                [&entry](const ConstantDecl& constant)
                                {
                                    return constant.constant_name == entry.name;
                                });
        if (!has_accessor)
        {
            constants.push_back(entry);
        }
    }
    return constants;
}

// Create `dir` and any missing parents.  Reports an error diagnostic and returns false when the
// directory cannot be created: every emitter writes its whole tree into a directory it must
// own, so a failed create leaves an incomplete tree and the run must fail.  Uses the
// error_code overload because the throwing one aborts the process instead.
[[nodiscard]] inline bool EnsureDirectory(const std::filesystem::path& dir)
{
    std::error_code dir_error;
    std::filesystem::create_directories(dir, dir_error);
    if (dir_error)
    {
        ReportDiagnostic(DiagnosticSeverity::error,
                         "cannot create directory " + dir.string() + ": " + dir_error.message());
        return false;
    }
    return true;
}

// Returns true if a FunctionDecl is well-formed (no comment artifacts, non-empty method name).
[[nodiscard]] inline bool IsValidFunction(const FunctionDecl& func)
{
    if (func.return_type.contains("//") || func.return_type.contains("/*") ||
        func.return_type.contains("*/"))
    {
        return false;
    }
    if (func.method_name.contains("//") || func.method_name.contains("/*"))
    {
        return false;
    }
    if (func.method_name.empty())
    {
        return false;
    }
    for (const auto& param: func.params)
    {
        if (param.raw_type.contains("//") || param.raw_type.contains("/*"))
        {
            return false;
        }
    }
    return true;
}

// Build the C exported function name: "wxButton_Create", or just method_name for free
// functions (class_name is empty).  Prefer the verbatim c_func_name captured by the parser
// when available (handles shortened prefixes like BitmapDataObject_Create).
inline std::string CFuncName(const FunctionDecl& func)
{
    if (!func.c_func_name.empty())
    {
        return func.c_func_name;
    }
    if (func.class_name.empty())
    {
        return func.method_name;
    }
    return func.class_name + "_" + func.method_name;
}

// True when a TString return hands back a buffer the callee does NOT own, so a binding must
// read it and must never free it.  These accessors either return one of their own arguments
// (wxFgets hands back `buffer`) or a pointer into memory owned by another object
// (kwxUtf8Buffer_Data views the std::string the caller created with kwxUtf8Buffer_Create;
// wxInputSinkEvent_LastInput views the event's internal buffer, wxInputSinkEvent::LastInput =
// m_buffer.get()).  Passing any of them to wxCFree corrupts the heap.
//
// Extend this list -- and only this list -- when another accessor returns a borrowed buffer.
//
// Two predicates, two contracts:
//   IsBareCStringReturn      -- owned bare C string: read, then wxCFree
//   IsBorrowedCStringReturn  -- borrowed bare C string: read only, never free
[[nodiscard]] inline bool IsBorrowedCStringReturn(const FunctionDecl& func)
{
    static constexpr std::string_view BORROWED_CSTRING_RETURNS[] = { "wxFgets",
                                                                     "kwxUtf8Buffer_Data",
                                                                     "wxInputSinkEvent_LastInput" };
    // Free functions parsed from the constants header leave c_func_name empty, so the symbol
    // has to come from CFuncName rather than read straight out of c_func_name.
    const std::string c_name = CFuncName(func);
    for (const std::string_view name: BORROWED_CSTRING_RETURNS)
    {
        if (c_name == name)
        {
            return true;
        }
    }
    return false;
}

// A bare TString/TStringVoid return is a NUL-terminated UTF-8 C string that the C wrapper
// strdup()s: the caller owns it and releases it with wxCFree (include/kwx_constants.h). It is
// never a wxString* handle. A TClass/TClassRef/TSelf/TClassOwned return is an opaque object
// pointer instead, including TClass(wxString).
//
// This predicate is OWNED ONLY: a borrowed return (IsBorrowedCStringReturn) is excluded,
// because freeing it corrupts the heap.  Every backend must classify a string return through
// these two predicates instead of re-deriving the conditions.
[[nodiscard]] inline bool IsBareCStringReturn(const FunctionDecl& func)
{
    if (func.return_type != "TString" && func.return_type != "TStringVoid")
    {
        return false;
    }
    return func.return_macro != "TClass" && func.return_macro != "TClassRef" &&
           func.return_macro != "TSelf" && func.return_macro != "TClassOwned" &&
           !IsBorrowedCStringReturn(func);
}

// A TClass(wxString) return always hands back a heap-allocated copy: every string
// accessor on the C surface is hand-written as `return new wxString(...)`, and the
// go/rust/julia/fortran/lua emitters free that pointer unconditionally. TypeScript
// must classify it the same way instead of treating the TClass marker as "borrowed".
//
// TClassOwned(wxString) reaches the emitters as TClass + returns_owned (class_parser.cpp),
// so it is already owned; TClassRef and TSelf are genuinely borrowed and stay out of this
// predicate.
[[nodiscard]] inline bool IsOwnedWxStringReturn(const FunctionDecl& func)
{
    return func.return_macro == "TClass" && func.return_arg == "wxString";
}

// A parameter the C declaration spells `TClass(wxString)` / `TClassOwned(wxString)` and
// that is not a pointer-to-pointer is an INPUT string: the idiomatic wrapper of every
// backend converts the host's native string to a temporary it owns for the duration of the
// call.  A trailing `*` (an array/out slot such as `TClass(wxString) *items`) is never
// converted; string arrays are declared with the TArrayString / TArrayStringOut macros.
//
// A `TClassOut(wxString)` parameter is explicitly excluded: the callee writes into the
// caller's wxString, so converting a host string into a throw-away temporary would discard
// the result (the wxSecretStore_Load username defect).  Use IsWxStringOutParam for it.
[[nodiscard]] inline bool IsWxStringInputParam(const Param& param)
{
    if ((param.macro_name != "TClass" && param.macro_name != "TClassOwned") ||
        param.macro_arg != "wxString")
    {
        return false;
    }
    if (param.is_class_out)
    {
        return false;
    }
    return param.raw_type.empty() || param.raw_type.back() != '*';
}

// True for a `TClassOut(tp)` parameter, already normalized to macro_name "TClass" by the
// parser.  The caller allocates and owns the object and reads it back after the call, so a
// backend must pass the object handle straight through and never build or free a temporary.
[[nodiscard]] inline bool IsClassOutParam(const Param& param)
{
    return param.is_class_out;
}

// True for a `TClassOut(wxString)` parameter.  This is the readable frame the callee fills;
// the wrapper treats it as a wxString handle the caller allocated (so it is read with the
// borrowed-string helpers and is never freed by generated code).
[[nodiscard]] inline bool IsWxStringOutParam(const Param& param)
{
    return param.is_class_out && param.macro_arg == "wxString";
}

// A class-valued parameter that legally accepts a null pointer.
//
// The C surface hands every class across as a raw pointer and does not validate it (see
// kwx-ffi-runtime-abi: no null checks).  A parameter is nevertheless nullable when the
// underlying wxWidgets member gives null a meaning: wxSearchCtrl::SetMenu(nullptr) removes the
// search-menu button, and wxString::BeforeFirst's `rest` out-pointer defaults to nullptr.  A
// binding that spells every class-valued parameter as a non-null reference cannot express such
// a call at all, so a port invents a stand-in object and the behaviour changes (the reported
// case: an empty wxMenu attached instead of a null one keeps the search arrow visible).
//
// An entry here is the ONLY thing that makes a parameter optional in a generated binding.  A
// parameter without an entry stays a non-null reference, so the generated API does not get
// weaker for the genuinely non-null majority.  Go, Julia, Lua and TypeScript already spell a
// null argument with their native pointer/nil/nothing; rust is the backend that needs the
// mapping, so it is currently the only consumer (lang_rust.cpp, ConvertParamToSafe).
struct NullableClassParam
{
    std::string_view c_function;  // exported C symbol (CFuncName)
    std::string_view param_name;  // parameter name as declared
};

inline constexpr NullableClassParam NULLABLE_CLASS_PARAMS[] = {
    { "wxSearchCtrl_SetMenu", "menu" },  // nullptr removes the search menu
    { "wxTipWindow_New", "rectBound" },  // optional screen rectangle that dismisses the window
    { "wxString_StartsWith", "rest" },   // optional out-parameter
    { "wxString_EndsWith", "rest" },     // optional out-parameter
    { "wxString_BeforeFirst", "rest" },  // optional out-parameter
    { "wxString_BeforeLast", "rest" },   // optional out-parameter
};

// True when `param` of `func` may legally be a null pointer.  Only a TClass/TClassRef
// parameter is a candidate; a TSelf receiver is never null.  A nullable wxString parameter is
// surfaced by the same rule (rust spells it Option<&str>), because an empty string is not the
// same argument as a null one.
[[nodiscard]] inline bool IsNullableClassParam(const FunctionDecl& func, const Param& param)
{
    if (param.macro_name != "TClass" && param.macro_name != "TClassRef")
    {
        return false;
    }
    const std::string c_name = CFuncName(func);
    for (const NullableClassParam& entry: NULLABLE_CLASS_PARAMS)
    {
        if (c_name == entry.c_function && param.param_name == entry.param_name)
        {
            return true;
        }
    }
    return false;
}

// A single scalar passed through a pointer, declared in kwx_types.h with one of the
// scalar-pointer macros (TIntOut, TLongOut, TDoubleOut, ...).  `c_type` is the pointee type;
// each backend maps it to its own scalar type.  `is_in_out` is true when the callee reads the
// incoming value before overwriting it — that distinction must survive into the binding,
// because Fortran declares OUT and INOUT differently.
struct ScalarPointerInfo
{
    std::string c_type;      // "int", "long", "double", "TBool", "unsigned", "unsigned long"
    bool is_in_out = false;  // true for T*InOut macros
};

// Recognise the scalar-pointer macros. Returns false for every other parameter shape.
[[nodiscard]] inline bool LookupScalarPointer(const Param& param, ScalarPointerInfo& info)
{
    struct Entry
    {
        std::string_view name;
        std::string_view c_type;
        bool is_in_out;
    };
    static constexpr Entry ENTRIES[] = {
        { "TIntOut", "int", false },        { "TLongOut", "long", false },
        { "TDoubleOut", "double", false },  { "TBoolOut", "TBool", false },
        { "TUIntOut", "unsigned", false },  { "TIntInOut", "int", true },
        { "TDoubleInOut", "double", true }, { "TULongInOut", "unsigned long", true },
        { "TSizeTOut", "size_t", false },   { "TInt64Out", "int64_t", false },
    };
    for (const Entry& entry: ENTRIES)
    {
        if (param.raw_type == entry.name || param.macro_name == entry.name)
        {
            info.c_type = entry.c_type;
            info.is_in_out = entry.is_in_out;
            return true;
        }
    }
    return false;
}

// Recognise the descriptive pointer macros (TBytesIn, TIntArrayOut, TCookie, ...). They are
// object-like macros, so the parser records the spelling in Param::raw_type and leaves
// Param::macro_name empty. Every backend maps them to a pointer of some kind.
[[nodiscard]] inline bool IsTypedPointerMacro(const std::string& raw_type)
{
    static constexpr std::string_view TYPED_POINTER_MACROS[] = {
        "TBytesIn",     "TBytesOut",       "TByteOut", "TCharOut", "TIntArrayIn",
        "TIntArrayOut", "TDoubleArrayOut", "TIntIn",   "TBoolIn",  "TCookie"
    };
    for (const std::string_view name: TYPED_POINTER_MACROS)
    {
        if (raw_type == name)
        {
            return true;
        }
    }
    return false;
}

// Write the standard "do not edit" header comment to a generated file.
//   commentPrefix  — the single-line comment leader for the target language ("//", "#", "--")
//   extraNewline   — emit a second blank line after the header (Go/Rust/Julia style)
inline void WriteGeneratedHeader(std::ostream& output, std::string_view comment_prefix = "//",
                                 bool extra_newline = true)
{
    output << comment_prefix << " Code generated by kwxgen. DO NOT EDIT.\n";
    if (extra_newline)
    {
        output << "\n";
    }
}

// Write the standard "do not edit" header for app/runtime output.  The banner carries the
// app-surface marker, which is how --check and the app-tree prune tell app output from the API
// tree when both live in one directory (Go's wx/, Rust's wx/src/).
inline void WriteGeneratedAppHeader(std::ostream& output, std::string_view comment_prefix = "//",
                                    bool extra_newline = true)
{
    output << comment_prefix << " " << APP_SURFACE_BANNER_MARKER << ". DO NOT EDIT.\n";
    if (extra_newline)
    {
        output << "\n";
    }
}

// Lowercase an entire string: "TextCtrl" → "textctrl".
inline std::string ToLower(const std::string& text)
{
    std::string result;
    result.reserve(text.size());
    for (const char char_val: text)
    {
        result += static_cast<char>(std::tolower(static_cast<unsigned char>(char_val)));
    }
    return result;
}

// Convert CamelCase to snake_case: "SetDefault" → "set_default".
// Handles acronyms correctly: "GetHTML" → "get_html".
inline std::string ToSnakeCase(const std::string& name)
{
    std::string result;
    for (std::size_t i = 0; i < name.size(); ++i)
    {
        const char curr_char = name[i];
        if (std::isupper(static_cast<unsigned char>(curr_char)))
        {
            if (i > 0)
            {
                const char prev = name[i - 1];
                const bool prev_lower = std::islower(static_cast<unsigned char>(prev)) != 0;
                const bool next_lower = (i + 1 < name.size()) &&
                                        std::islower(static_cast<unsigned char>(name[i + 1])) != 0;
                if (prev_lower || (std::isupper(static_cast<unsigned char>(prev)) && next_lower))
                {
                    result += '_';
                }
            }
            result += static_cast<char>(std::tolower(static_cast<unsigned char>(curr_char)));
        }
        else
        {
            result += curr_char;
        }
    }
    return result;
}

// Class-selection policy shared by every language backend.
//
// True when a class is an event class that owns no methods of its own. Such a class still
// needs a wrapper because ports receive an untyped event pointer and must downcast it to call
// the inherited wxEvent accessors (wxPaintEvent is the common case). Every parsed class is
// wrapped now (ShouldWrapClass below), so this predicate is no longer the wrapper gate; it is
// kept as the written statement of why the event case was the first one that had to exist.
[[nodiscard]] inline bool IsZeroMethodEventClass(const std::string& class_name,
                                                 const ParsedFFI& ffi)
{
    const std::unordered_map<std::string, std::string>::const_iterator iter =
        ffi.parent_map.find(class_name);
    return iter != ffi.parent_map.end() && iter->second == "wxEvent";
}

// A class gets a wrapper type in every backend, including a class that has no wrappable method.
// Such a class is still named by the samples -- as a parameter type, a base, or a handle a
// parent returns -- and a port cannot express that name without a type record, so the Phase 5
// exit gate ("no demanded class missing in any backend") requires the record even when the
// class contributes no methods. Only a class with a model block reaches ffi.classes, so the
// parsed class set is exactly the wrapped class set; keeping the decision here means a class
// is wrapped everywhere or nowhere, and no backend can drift from the rule unnoticed.
[[nodiscard]] constexpr bool ShouldWrapClass([[maybe_unused]] const ClassInfo& cls,
                                             [[maybe_unused]] const ParsedFFI& ffi)
{
    return true;
}

// The set of class names that get a generated wrapper file.
[[nodiscard]] inline std::unordered_set<std::string> CollectWrappedClasses(const ParsedFFI& ffi)
{
    std::unordered_set<std::string> wrapped_classes;
    for (const auto& cls: ffi.classes)
    {
        if (ShouldWrapClass(cls, ffi))
        {
            wrapped_classes.insert(cls.name);
        }
    }
    return wrapped_classes;
}

// The wxClientData family: an object a port creates, attaches to a container item, a menu
// entry or an event, and reads its value back from later.
//
// A backend that maps every TClass(X) to a bare pointer loses the wrapper for exactly this
// family: the caller can create a wxStringClientData but cannot attach it, cannot read the
// value back, and cannot tell who owns it after the handoff.  Backends that have the
// void*-only form map these classes to their wrapper type instead.  The untyped client-data
// slot (SetClientData, AppendWithClientData) stays a raw pointer: it is an app-owned value the
// control never deletes, which is why it cannot carry object lifetime.
//
// Membership is explicit rather than "everything deriving from wxClientData": wxTreeItemData
// derives from it too, but carries only an opaque void* the port cannot give a value to, so
// typing it would narrow a signature without giving the caller anything.
//
// Ownership contract the wrappers rely on: after a client-data object is attached, the control
// owns it.  A wrapper returned by GetClientObject/GetClientObject is therefore borrowed -- its
// Delete() must be a no-op -- and the object the port created must not be freed by the port
// once the container, menu or event has taken it.
[[nodiscard]] inline bool IsClientDataObjectClass(const std::string& class_name)
{
    static const std::unordered_set<std::string> CLIENT_DATA_OBJECT_CLASSES = {
        "wxClientData",
        "wxStringClientData",
    };
    return CLIENT_DATA_OBJECT_CLASSES.contains(class_name);
}

// Receiver classification shared by every language backend.
//
// True if a non-constructor method's first parameter is TClass(ClassName) matching the
// function's own class — acts as the implicit "self" receiver for mixin methods.
// NOTE: this heuristic exists only for mixin methods, which are declared against the mixin
// class with a TClass(mixin) receiver instead of TSelf.  The parser sets has_self for
// genuine receivers, so a real method's first parameter is never mistaken for the receiver.
// A TClass(OwnClass) parameter is also the shape of an own-class *argument* (e.g.
// wxLog_SetActiveTarget), so callers must additionally consult UsesExplicitReceiver.
// Do NOT widen this predicate without that guarantee.
[[nodiscard]] inline bool IsPseudoSelf(const FunctionDecl& func)
{
    if (func.is_constructor || func.has_self || func.class_name.empty() || func.params.empty())
    {
        return false;
    }
    const Param& first = func.params[0];
    return first.macro_name == "TClass" && first.macro_arg == func.class_name;
}

// True if a class passes its object through an explicit TClass(OwnClass) first parameter
// instead of TSelf for most of its methods (mixin/value-object shape: wxTextEntry,
// wxItemContainer, wxDataViewItemArray).  For those the parameter is a receiver, not an
// argument.
[[nodiscard]] inline bool UsesExplicitReceiver(const ClassInfo& cls)
{
    size_t receiver_count = 0;
    size_t method_count = 0;
    for (const auto& method: cls.methods)
    {
        if (!IsValidFunction(method) || method.is_constructor || method.is_destructor)
        {
            continue;
        }
        if (method.has_self)
        {
            return false;  // the class names its receiver with TSelf
        }
        ++method_count;
        if (IsPseudoSelf(method))
        {
            ++receiver_count;
        }
    }
    return receiver_count > 0 && (receiver_count * 2U) > method_count;
}

// True for a function declared inside a TClassDef block that has no receiver at all: no
// TSelf, no TClass(own class) pseudo-self, and no receiver-named first parameter.  Such a
// function is static in wxWidgets and must be emitted at module scope, not as an instance
// method that forwards the object pointer.
//
// member_of_class: the caller already knows the declaration came from the owning class's
// method list, even though the parser could not derive a class prefix for it (a block such as
// `TClassDefExtend(wxArtProvider, wxObject) TBool PopProvider();` leaves class_name empty).
// Without the flag such a function looks like a free function and was emitted as an instance
// method, passing an object pointer the C wrapper never declared.  Callers that only see a
// bare FunctionDecl keep the default and the original behaviour.  The flag also lets a caller
// classify a Delete method with this same receiver rule, since destructors are emitted
// separately rather than as regular methods.  Constructor factories are the exception the flag
// does not override: a real constructor is skipped from the method loop, but the hand-written
// `_Ctor` factories (wxGridCellAttr_Ctor()) are named "Ctor" yet still receiverless, so under
// member_of_class they follow the same static rule instead of being forced into instance shape.
[[nodiscard]] inline bool IsStaticClassFunction(const FunctionDecl& func,
                                                const ClassInfo& owning_class,
                                                bool member_of_class = false)
{
    if (func.class_name.empty() && !member_of_class)
    {
        return false;
    }
    if (func.is_constructor || (func.is_destructor && !member_of_class) ||
        (func.method_name == "Ctor" && !member_of_class))
    {
        return false;
    }
    if (func.has_self)
    {
        return false;
    }
    // IsPseudoSelf also matches a TClass(own class) *argument* (wxLog_SetActiveTarget takes
    // the new target, wxArtProvider_PushBack the provider), so it only denotes a receiver in
    // a class that declares no TSelf receiver at all.
    if (IsPseudoSelf(func) && UsesExplicitReceiver(owning_class))
    {
        return false;
    }
    // Hand-written wrappers (wxStyledTextCtrl and friends) pass the object pointer as an
    // explicit first parameter; those blocks keep their instance-method shape.
    if (!func.params.empty())
    {
        const Param& first = func.params[0];
        if (first.macro_name.empty() && first.raw_type == "void*" &&
            (first.param_name == "pObject" || first.param_name == "self"))
        {
            return false;
        }
    }
    return true;
}

// The name of the hook-carrying `kwx<Base>` helper a plain base module's
// `<Base>_SetOn<Hook>` export actually operates on, or an empty string when that export
// really is the base class's own method.
//
// The FFI headers spell a hook setter twice: once on the helper subclass that overrides the
// virtual (`kwxTimer_SetOnNotify(kwxTimer*, ...)`) and once on the plain base so the
// portability matrix can resolve an override row to `<Base>_SetOn<Hook>`
// (`wxTimer_SetOnNotify(wxTimer*, ...)`).  The base spelling is implemented as a downcast to
// the helper and writes the helper's own members, so it is only valid on an object the
// helper's factory built.  When the base class also has an allocating factory of its own, the
// module hands out exactly the plain object the setter must not be called on: the write runs
// past the end of that allocation (STATUS_HEAP_CORRUPTION) and, for wxTimer, also trips
// `timercmn.cpp: Notify(): wxTimer::Notify() should be overridden`.  A backend must therefore
// not publish that setter as a working method on the plain base module; it belongs to the
// helper module, whose Create() allocates the subclass.
[[nodiscard]] inline std::string HookHelperClassNameFor(const ParsedFFI& ffi, const ClassInfo& cls,
                                                        const FunctionDecl& func)
{
    if (func.is_constructor || func.is_destructor || !func.method_name.starts_with("SetOn"))
    {
        return {};
    }
    if (cls.name.starts_with(KWX_PREFIX))
    {
        return {};  // already the hook-carrying class, so its setter is valid
    }
    // member_of_class so a TSelf-less receiver (void* pObject / void* self) still counts.
    if (IsStaticClassFunction(func, cls, /*member_of_class=*/true))
    {
        return {};
    }
    bool has_plain_factory = false;
    for (const auto& ctor: cls.methods)
    {
        if (IsValidFunction(ctor) && ctor.is_constructor && !ctor.has_self)
        {
            has_plain_factory = true;
            break;
        }
    }
    if (!has_plain_factory)
    {
        // No plain instance can be created through this module, so every handle the script can
        // hold already came from a helper-aware factory and the alias is safe to publish.
        return {};
    }
    // The helper drops the base's "wx" prefix and takes "kwx" instead: wxTimer -> kwxTimer.
    const std::string base_suffix =
        cls.name.starts_with(WX_PREFIX) ? cls.name.substr(WX_PREFIX.size()) : cls.name;
    const std::string helper_name = std::string(KWX_PREFIX) + base_suffix;
    for (const auto& helper: ffi.classes)
    {
        if (helper.name != helper_name)
        {
            continue;
        }
        const std::unordered_map<std::string, std::string>::const_iterator parent =
            ffi.parent_map.find(helper.name);
        if (parent == ffi.parent_map.end() || parent->second != cls.name)
        {
            continue;  // the names pair up but the model does not say it derives from cls
        }
        for (const auto& helper_func: helper.methods)
        {
            if (IsValidFunction(helper_func) && helper_func.method_name == func.method_name)
            {
                return helper_name;  // the helper really carries this setter
            }
        }
    }
    return {};
}
