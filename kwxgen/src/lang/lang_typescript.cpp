/////////////////////////////////////////////////////////////////////////////
// Purpose:   TypeScript FFI binding generator
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////
// CR: [12-04-2026]

// Generated file structure:
//   kwx_ffi_gen.ts          — dlopen with every C symbol (classes + free functions +
//                             events/keys/constants).  Import `lib` from this module to call
//                             functions directly via lib.symbols.SomeFunc(...).
//   kwx_constants_gen.ts    — Numeric exports for all events, keys, and general constants;
//                             integer values come from one lazily-filled C table.
//   kwx_constants_table_gen.cpp — Generated C side of that table.
//   kwx_free_functions_gen.ts — TypeScript wrappers for non-class C functions.
//   kwx_class_registry_gen.ts — Runtime registry of the generated wrapper classes; every
//                             class module registers itself so a cyclic return site can
//                             construct the wrapper without a value import.
//   wx{Class}_gen.ts        — One file per class with a TypeScript class that wraps the FFI.
//   kwx_gen.ts              — Master barrel re-export of every generated module.

#include "lang_typescript.h"

#include "../file_writer.h"
#include "lang_common.h"
#include "typescript_type_map.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <print>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace fs = std::filesystem;

// -------------------------------------------------------------------------
// Local helpers
// -------------------------------------------------------------------------

// Return the TypeScript filename for a class: "wxButton" → "wxButton_gen.ts"
[[nodiscard]] static std::string TsClassFileName(const std::string& class_name)
{
    return class_name + "_gen.ts";
}

// Return the TypeScript import path for a class file (kwx_ts resolves .ts automatically).
[[nodiscard]] static std::string TsClassImportPath(const std::string& class_name)
{
    return "./" + class_name + "_gen.ts";
}

// Escape a value for embedding in a TypeScript double-quoted string literal.
[[nodiscard]] static std::string EscapeTsString(std::string_view text)
{
    std::string out;
    out.reserve(text.size());
    for (const char character: text)
    {
        switch (character)
        {
            case '\\':
                out += "\\\\";
                break;
            case '"':
                out += "\\\"";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                out += character;
                break;
        }
    }
    return out;
}

// True if a destructor names the receiver (TSelf, or TClass of its own class) and has no
// item-index/other params.
[[nodiscard]] static bool IsTrueDestructor(const FunctionDecl& func)
{
    if (!func.is_destructor || func.params.empty())
    {
        return false;
    }
    for (const auto& param: func.params)
    {
        if (param.macro_name == "TSelf")
        {
            continue;
        }
        // A destructor may be declared against the class itself (TClass(OwnClass))
        // instead of TSelf; both denote the receiver.
        if (param.macro_name == "TClass" && param.macro_arg == func.class_name)
        {
            continue;
        }
        return false;
    }
    return true;
}

// A C++ method that hides a same-named base method with an incompatible signature
// cannot keep that name on the TypeScript side.  Rename only the TS wrapper; the
// exported C symbol and its ABI stay unchanged.
// Entries are sorted by class, then method.  Every class that redeclares a renamed
// ancestor method needs its own entry: a derived member adopts the name the ancestor
// *exposes*, not the original method name, so a missing entry renames it again.
struct TsMemberRename
{
    std::string_view class_name;
    std::string_view method_name;
    std::string_view ts_name;
};

static constexpr std::array<TsMemberRename, 30> TS_MEMBER_RENAMES = { {
    { "wxBitmapComboBox", "Append", "AppendWithBitmap" },
    { "wxBitmapComboBox", "Insert", "InsertWithBitmap" },
    { "wxBookCtrlBase", "HitTest", "HitTestPage" },
    { "wxCalendarCtrl", "HitTest", "HitTestDate" },
    { "wxChoicebook", "HitTest", "HitTestPage" },
    { "wxComboBox", "GetClientData", "GetItemClientData" },
    { "wxComboBox", "SetClientData", "SetItemClientData" },
    { "wxGridBagSizer", "AddSizer", "AddSizerAt" },
    { "wxGridBagSizer", "AddSpacer", "AddSpacerAt" },
    { "wxGridBagSizer", "AddWindow", "AddWindowAt" },
    { "wxListBox", "GetClientData", "GetItemClientData" },
    { "wxListBox", "SetClientData", "SetItemClientData" },
    { "wxListCtrl", "HitTest", "HitTestItem" },
    { "wxListbook", "HitTest", "HitTestPage" },
    { "wxNotebook", "HitTest", "HitTestPage" },
    { "wxProcessEx", "Connect", "SetClosure" },
    { "wxProgressDialog", "Update", "UpdateProgress" },
    { "wxRichTextCtrl", "HitTest", "HitTestPosition" },
    { "wxRichTextCtrl", "PageDown", "PageDownBy" },
    { "wxRichTextCtrl", "PageUp", "PageUpBy" },
    { "wxScrolledWindow", "GetVirtualSize", "GetVirtualSizeXY" },
    { "wxSimpleHtmlListBox", "GetClientData", "GetItemClientData" },
    { "wxSimpleHtmlListBox", "SetClientData", "SetItemClientData" },
    { "wxTextCtrl", "HitTest", "HitTestPosition" },
    { "wxTimerEx", "Connect", "SetClosure" },
    { "wxTipWindow", "Close", "CloseTip" },
    { "wxToolbook", "HitTest", "HitTestPage" },
    { "wxTreeCtrl", "GetParent", "GetItemParent" },
    { "wxTreeCtrl", "HitTest", "HitTestItem" },
    { "wxTreebook", "HitTest", "HitTestPage" },
} };

// Return the TypeScript member name for a method.  Item-level Delete methods
// collide with the Delete() destructor emitted for every owned class, so they are
// exposed as DeleteItem() while still calling the original C symbol.
[[nodiscard]] static std::string TsMethodName(const std::string& class_name,
                                              const FunctionDecl& func)
{
    if (func.method_name == "Delete" && !IsTrueDestructor(func))
    {
        return "DeleteItem";
    }
    for (const auto& rename: TS_MEMBER_RENAMES)
    {
        if (rename.class_name == class_name && rename.method_name == func.method_name)
        {
            return std::string(rename.ts_name);
        }
    }
    return TsEscapeName(func.method_name);
}

// True for methods that build an object and are therefore emitted as module-level
// factories.  The grid-cell classes historically used "Ctor" instead of "Create".
[[nodiscard]] static bool IsFactoryMethod(const FunctionDecl& func)
{
    return (func.is_constructor || func.method_name == "Ctor") && !func.has_self;
}

// Return the module-level factory name for a constructor, e.g. wxButton + CreateLoad
// → createWxButtonLoad.  Static factories cannot stay on the class because a derived
// static side must be assignable to every ancestor's static side (TS2417).
[[nodiscard]] static std::string TsFactoryName(const std::string& class_name,
                                               const FunctionDecl& func)
{
    std::string suffix;
    if (func.method_name == "Ctor")
    {
        suffix.clear();
    }
    else if (func.method_name.starts_with("Create"))
    {
        suffix = func.method_name.substr(std::string_view("Create").size());
    }
    else
    {
        suffix = func.method_name;
    }

    std::string factory_name = "create";
    if (!class_name.empty())
    {
        factory_name += static_cast<char>(std::toupper(static_cast<unsigned char>(class_name[0])));
        factory_name += class_name.substr(1);
    }
    factory_name += suffix;

    // kwx_helpers_gen.ts already exports createWxString(string).  The wxString_Create
    // factory takes a buffer pointer instead, so give it a non-conflicting name.
    if (factory_name == "createWxString")
    {
        return "createWxStringFromBuffer";
    }
    return factory_name;
}

// True if an FFI return type is an integer type safe to read through an int-returning
// C accessor.  Anything else (including pointers) must NOT be declared with an `int`
// prototype — such constants are skipped with a diagnostic instead.
[[nodiscard]] static bool IsIntegerConstType(std::string_view return_type)
{
    static constexpr std::array<std::string_view, 9> INTEGER_TYPES = {
        "int",   "unsigned",       "unsigned int", "long", "unsigned long",
        "short", "unsigned short", "size_t",       "bool",
    };
    return std::ranges::find(INTEGER_TYPES, return_type) != INTEGER_TYPES.end();
}

// One row of the shared integer-constant table.  ts_name is the exported TypeScript
// identifier; c_name is the C accessor symbol (e.g. "exp_wxEVT_ACTIVATE").
struct ConstTableEntry
{
    std::string ts_name;
    std::string c_name;
    std::string c_type;  // C return type of the accessor (for the generated prototype)
};

// Build the integer-valued constant table in the exact order used to assign TS array
// indices.  Both the TypeScript emitter and the C-table emitter call this so their
// orderings cannot drift.  Events are de-duplicated by name (first wins after sort),
// keys are included in full, and constants are restricted to non-pointer return types.
[[nodiscard]] static std::vector<ConstTableEntry> BuildIntConstantTable(const ParsedFFI& ffi)
{
    // GenerateConstants and GenerateConstantsTableC both need the table; cache it for the
    // current model so the build (and its diagnostics) runs once per generate.
    static const ParsedFFI* cached_ffi = nullptr;
    static std::vector<ConstTableEntry> cached_entries;
    if (cached_ffi == &ffi)
    {
        return cached_entries;
    }

    std::vector<ConstTableEntry> entries;

    std::vector<EventDecl> sorted_events = ffi.events;
    std::ranges::stable_sort(sorted_events, {}, &EventDecl::event_name);
    std::string last_event;
    for (const auto& event: sorted_events)
    {
        if (event.event_name == last_event)
        {
            continue;
        }
        last_event = event.event_name;
        entries.push_back({ event.event_name, event.export_name, "int" });
    }

    std::vector<KeyDecl> sorted_keys = ffi.keys;
    std::ranges::stable_sort(sorted_keys, {}, &KeyDecl::key_name);
    std::set<std::string> seen_keys;
    for (const auto& key: sorted_keys)
    {
        if (!seen_keys.insert(key.key_name).second)
        {
            continue;  // duplicate name
        }
        entries.push_back({ key.key_name, key.export_name, "int" });
    }

    std::vector<ConstantDecl> sorted_consts = ffi.constants;
    std::ranges::stable_sort(sorted_consts, {}, &ConstantDecl::constant_name);
    std::set<std::string> seen_consts;
    for (const auto& cnst: sorted_consts)
    {
        if (!seen_consts.insert(cnst.constant_name).second)
        {
            continue;  // duplicate name
        }
        if (cnst.return_type.contains('*'))
        {
            continue;  // pointer-valued: exported directly, never in the int table
        }
        if (!IsIntegerConstType(cnst.return_type))
        {
            ReportDiagnostic(DiagnosticSeverity::warning, "constant " + cnst.constant_name +
                                                              " has unsupported return type " +
                                                              cnst.return_type + " — omitted");
            continue;
        }
        // The table is read back through new Int32Array(...), so a value outside int32 would
        // wrap on store.  Drop it rather than export a truncated number.
        static constexpr long long INT_TABLE_MIN = -2147483647LL - 1;
        static constexpr long long INT_TABLE_MAX = 2147483647LL;
        const std::unordered_map<std::string, long long>::const_iterator const_value =
            ffi.constant_values.find(cnst.constant_name);
        if (const_value != ffi.constant_values.end() &&
            (const_value->second < INT_TABLE_MIN || const_value->second > INT_TABLE_MAX))
        {
            ReportDiagnostic(DiagnosticSeverity::warning, "constant " + cnst.constant_name +
                                                              " value is outside the int32 range "
                                                              "— omitted");
            continue;
        }
        entries.push_back({ cnst.constant_name, cnst.export_name, cnst.return_type });
    }

    cached_ffi = &ffi;
    cached_entries = entries;
    return entries;
}

// Find the nearest wrapped ancestor of class_name by walking the parent_map chain.
// Returns empty string if no wrapped parent exists (class becomes a root class).
[[nodiscard]] static std::string
    FindTsWrappedParent(const std::string& class_name, const ParsedFFI& ffi,
                        const std::unordered_set<std::string>& wrapped_classes)
{
    std::unordered_map<std::string, std::string>::const_iterator iter =
        ffi.parent_map.find(class_name);
    std::set<std::string> visited;
    visited.insert(class_name);  // seed the walk so a self-parent or cycle is caught
    while (iter != ffi.parent_map.end())
    {
        const std::string& parent = iter->second;
        if (parent == class_name || visited.contains(parent))
        {
            break;  // cycle guard
        }
        visited.insert(parent);
        if (wrapped_classes.contains(parent))
        {
            return parent;
        }
        iter = ffi.parent_map.find(parent);
    }
    return {};
}

// Wraps a single kwx Param into information needed for the idiomatic TS method signature.
// Each returned entry is one visible TypeScript parameter (or a hidden self receiver).
struct WrapParam
{
    std::string name;       // TypeScript parameter name (empty when is_self is true)
    std::string ts_type;    // TypeScript type annotation (e.g., "number", "boolean")
    std::string ffi_expr;   // Expression to pass to the FFI call (e.g., "flag ? 1 : 0")
    bool is_self = false;   // True → not visible in TS signature; ffi_expr is "this._ptr"
    std::string temp_name;  // Non-empty → the wxString temporary local for this parameter
};

[[nodiscard]] static std::vector<WrapParam> BuildWrapParams(const Param& param)
{
    std::vector<WrapParam> result;

    // TSelf → hidden receiver, pass this._ptr to the C call
    if (param.macro_name == "TSelf")
    {
        result.push_back({ "", "", "this._ptr", true });
        return result;
    }

    // TBool/TBoolInt → accept boolean in TS, convert to 1/0 for the C call
    if (param.macro_name == "TBool" || param.raw_type == "TBool" || param.raw_type == "TBoolInt")
    {
        const std::string pname =
            TsEscapeName(param.param_name.empty() ? "flag" : param.param_name);
        result.push_back({ pname, "boolean", pname + " ? 1 : 0", false });
        return result;
    }

    // TClass(wxString)/TClassOwned(wxString) input → accept a JS string or an existing
    // wxString pointer.  The emitting site turns the union into a scoped temporary named
    // from temp_name (WxStringTempName); ffi_expr stays the visible name only because the
    // raw name is never a valid argument for this kind (FfiArgumentKind::wxstring builds
    // the argument expression instead).
    if (IsWxStringInputParam(param))
    {
        const std::string pname =
            TsEscapeName(param.param_name.empty() ? "text" : param.param_name);
        WrapParam wrap_param;
        wrap_param.name = pname;
        wrap_param.ts_type = "string | Pointer";
        wrap_param.ffi_expr = pname;
        wrap_param.temp_name = "__s";  // prefix; the emitter appends the visible index
        result.push_back(wrap_param);
        return result;
    }

    // All other types: pass through the FFI type mapping
    const std::vector<TsFFIParam> ffi_params = ExpandParamToTsFFI(param);
    for (const auto& fpar: ffi_params)
    {
        // A parameter named after a reserved word (`arguments` in wxTaskBarJumpListItem's
        // SetArguments) is a syntax error in a class body, which is always strict mode.
        const std::string escaped_name = TsEscapeName(fpar.name.empty() ? "value" : fpar.name);
        result.push_back({ escaped_name, TsRuntimeType(fpar.native_type), escaped_name, false });
    }
    return result;
}

// The class a factory wrapper constructs.  return_arg holds the actual returned class
// (e.g. TClass(wxButton) → "wxButton"); fall back to the enclosing class when the name
// does not denote a generated class (it would otherwise be an unresolved identifier).
[[nodiscard]] static std::string
    EffectiveFactoryClass(const FunctionDecl& func, const std::string& class_name,
                          const std::unordered_set<std::string>& wrapped_classes)
{
    if (!func.return_arg.empty() && wrapped_classes.contains(func.return_arg))
    {
        return func.return_arg;
    }
    return class_name;
}

// True when a non-factory method returns TClass(SomeClass) and SomeClass is a generated
// wrapper class.  Such a return is wrapped into a non-owning wrapper instance instead of
// being handed back as a raw pointer.
[[nodiscard]] static bool
    IsWrappedClassReturn(const FunctionDecl& func,
                         const std::unordered_set<std::string>& wrapped_classes)
{
    return func.return_macro == "TClass" && !func.return_arg.empty() &&
           wrapped_classes.contains(func.return_arg);
}

// The owning decision for a wrapped-class return, shared by WrapReturnType and
// EmitWrapReturn.  TClass(wxString) is a heap copy even though the declaration carries the
// borrowed TClass marker (IsOwnedWxStringReturn), so the wrapper must be constructed owning
// and its Delete()/[Symbol.dispose] must actually release the string.  This never changes a
// generated signature: owning and borrowed annotate the same `ReturnedClass | null`, and a
// free function's raw Pointer shape is decided separately by func.returns_owned alone.
[[nodiscard]] static bool IsOwningWrappedReturn(const FunctionDecl& func)
{
    return func.returns_owned || IsOwnedWxStringReturn(func);
}

// Wrapper class returns that must stay a raw Pointer in one owner's generated code, keyed
// by the owning class.  Importing such a class by value would close an ECMAScript module
// cycle that crosses an `extends` clause: the parent's class binding is still in its
// temporal dead zone when the importing module evaluates, so the module graph throws a
// ReferenceError.
static std::unordered_map<std::string, std::unordered_set<std::string>> s_denied_wrapped_returns;

// Wrapped-class returns routed through the runtime class registry at runtime, keyed by
// (declaring class, returned class).  Reported afterwards as a single summary line.
static std::set<std::pair<std::string, std::string>> s_registry_return_sites;

// Per-file: wrapped classes whose return must be built through kwx_class_registry_gen.ts,
// and whether this file therefore needs to import getClass().  Reset at the top of
// EmitClassFile() and consumed when that file's import block is written.
static std::set<std::string> s_registry_return_types;
static bool s_uses_class_registry = false;

// Per-file: wrapped classes named by a *re-emitted inherited* overload.  A class that
// re-declares an inherited member under a different C signature repeats the ancestor's
// signatures as overrides, and those declarations name the ancestor's return type.  No
// declaration of the class's own names it, so the import block has to learn it from here.
static std::set<std::string> s_inherited_return_types;

[[nodiscard]] static bool IsDeniedWrappedReturn(const std::string& owner,
                                                const std::string& returned)
{
    const std::unordered_map<std::string, std::unordered_set<std::string>>::const_iterator found =
        s_denied_wrapped_returns.find(owner);
    return found != s_denied_wrapped_returns.end() && found->second.contains(returned);
}

// Return the TypeScript return type annotation for a method in the class wrapper layer.
// class_name is the enclosing class (used when return is TClass/TSelf → ClassName | null).
[[nodiscard]] static std::string
    WrapReturnType(const FunctionDecl& func, const std::string& class_name,
                   const std::unordered_set<std::string>& wrapped_classes)
{
    if (func.return_type == "void" || func.return_type.empty())
    {
        return "void";
    }
    if (func.return_macro == "TClass" || func.return_macro == "TSelf" ||
        func.return_macro == "TClassRef")
    {
        // Constructor: return the wrapped class in a null-check.  A free function has no
        // enclosing class, so it never takes the factory path.
        if (IsFactoryMethod(func) && !class_name.empty())
        {
            return EffectiveFactoryClass(func, class_name, wrapped_classes) + " | null";
        }
        // Non-factory TClass(SomeClass) returns a wrapper.  Whether that wrapper owns the
        // pointer is decided in EmitWrapReturn (IsOwningWrappedReturn) and does not affect
        // this annotation: owning and borrowed are both `ReturnedClass | null`.
        // TSelf/TClassRef keep the raw Pointer contract.
        // A free or static function has no enclosing class, so an unowned TClass return
        // stays a raw Pointer; only TClassOwned opts a free function into a wrapper.  This
        // term must stay func.returns_owned -- substituting the owning decision here would
        // change the signature of every free function returning TClass(wxString).
        // A wrapper whose value import would close a module cycle stays typed, but it is
        // constructed through the runtime class registry instead of by value import, so
        // the generated module graph never gains that edge and cannot throw a TDZ
        // ReferenceError.
        if (IsWrappedClassReturn(func, wrapped_classes) &&
            (!class_name.empty() || func.returns_owned))
        {
            if (IsDeniedWrappedReturn(class_name, func.return_arg))
            {
                s_registry_return_types.insert(func.return_arg);
                s_uses_class_registry = true;
            }
            return func.return_arg + " | null";
        }
        return "Pointer";
    }
    if (func.return_type == "TBool" || func.return_type == "TBoolInt")
    {
        return "boolean";
    }
    if (func.return_type == "TString" || func.return_type == "TStringOut" ||
        func.return_type == "TStringVoid")
    {
        return "Pointer";
    }
    if (func.return_type == "void*" || func.return_type.find('*') != std::string::npos)
    {
        return "Pointer";
    }
    // Every scalar the FFI layer declares as a 64-bit or ABI-width integer
    // (i64/u64/usize/c_long/c_ulong) must be annotated bigint, or the return statement
    // (EmitWrapReturn) and the emitted symbol both disagree with the signature.
    if (TsReturnTypeIsBigInt(func.return_type))
    {
        return "bigint";
    }

    // All remaining numeric types (int, unsigned, double, float, TArrayLen,
    // TByteStringLen, TChar, TUInt8, etc.) map to a JavaScript number.
    return "number";
}

// Emit the return statement for a method wrapper, applying any needed conversions.
// call_expr is the raw lib.symbols.Func(...) expression (without trailing semicolon).
static void EmitWrapReturn(std::ostream& output, const FunctionDecl& func,
                           const std::string& class_name, const std::string& call_expr,
                           const std::unordered_set<std::string>& wrapped_classes,
                           std::string_view indent = "    ")
{
    const bool is_void = func.return_type.empty() || func.return_type == "void";
    const bool is_ctor = !class_name.empty() && IsFactoryMethod(func) &&
                         (func.return_macro == "TClass" || func.return_macro == "TSelf" ||
                          func.return_macro == "TClassRef");
    const bool is_bool = func.return_type == "TBool" || func.return_type == "TBoolInt";
    // Same predicate WrapReturnType uses, so the assertion and the annotation cannot drift.
    const bool is_bigint = TsReturnTypeIsBigInt(func.return_type);

    if (is_void)
    {
        output << indent << call_expr << ";\n";
        return;
    }

    if (is_ctor)
    {
        output << indent << "const rawPtr = " << call_expr << ";\n";
        output << indent << "if (rawPtr === null) return null;\n";
        // A TClassRef factory hands back a borrowed pointer (this file's raw Pointer contract
        // for TSelf/TClassRef), so the wrapper must not free it in Delete().
        output << indent << "return new "
               << EffectiveFactoryClass(func, class_name, wrapped_classes) << "(rawPtr"
               << (func.return_macro == "TClassRef" ? ", true" : "") << ");\n";
        return;
    }

    // TString-family returns keep the raw Pointer contract; the trailing marker records
    // whether the buffer is caller-owned (free with wxCFree) or borrowed (do not free).
    if (func.return_type == "TString" || func.return_type == "TStringOut" ||
        func.return_type == "TStringVoid")
    {
        output << indent << "return " << call_expr << ";  // "
               << (IsBorrowedCStringReturn(func) ?
                       "borrowed buffer: valid only for this call; do not free" :
                       (IsBareCStringReturn(func) ? "caller-owned buffer: free with wxCFree" :
                                                    "wxString-backed buffer: do not free"))
               << "\n";
        return;
    }

    // Non-factory TClass(SomeClass) result: the header marks a caller-owned result
    // with TClassOwned, and a TClass(wxString) result is always a copy the callee handed
    // over (IsOwnedWxStringReturn), so only genuinely borrowed pointers get the non-owning
    // wrapper.  A free or static function (class_name empty) wraps only when the
    // declaration is TClassOwned; otherwise its raw Pointer contract is unchanged.
    // WrapReturnType applied the same decision, so the emitted annotation and this body
    // cannot disagree.  A denied return is constructed through the runtime class registry:
    // the class is looked up by name so the file needs only a type-only import.
    if (IsWrappedClassReturn(func, wrapped_classes) && (!class_name.empty() || func.returns_owned))
    {
        output << indent << "const rawPtr = " << call_expr << ";\n";
        output << indent << "if (rawPtr === null) return null;\n";
        const std::string_view borrowed_suffix = IsOwningWrappedReturn(func) ? "" : ", true";
        if (IsDeniedWrappedReturn(class_name, func.return_arg))
        {
            s_registry_return_types.insert(func.return_arg);
            s_uses_class_registry = true;
            output << indent << "const WrapperClass = getClass<" << func.return_arg << ">(\""
                   << func.return_arg << "\");\n";
            output << indent << "return new WrapperClass(rawPtr" << borrowed_suffix << ");\n";
        }
        else
        {
            output << indent << "return new " << func.return_arg << "(rawPtr" << borrowed_suffix
                   << ");\n";
        }
        return;
    }

    if (is_bool)
    {
        output << indent << "return (" << call_expr << " as number) !== 0;\n";
        return;
    }

    if (is_bigint)
    {
        output << indent << "return " << call_expr << " as bigint;\n";
        return;
    }

    output << indent << "return " << call_expr << ";\n";
}

// Value-import edges between generated class modules: importer → imported.
using TsModuleEdges = std::unordered_map<std::string, std::unordered_set<std::string>>;

// True when `target` is reachable from `origin` by following value-import edges.
[[nodiscard]] static bool TsEdgesReach(const TsModuleEdges& edges, const std::string& origin,
                                       const std::string& target)
{
    if (origin == target)
    {
        return true;
    }

    std::vector<std::string> pending { origin };
    std::unordered_set<std::string> visited { origin };
    while (!pending.empty())
    {
        const std::string current = pending.back();
        pending.pop_back();

        const TsModuleEdges::const_iterator found = edges.find(current);
        if (found == edges.end())
        {
            continue;
        }
        for (const std::string& next: found->second)
        {
            if (next == target)
            {
                return true;
            }
            if (visited.insert(next).second)
            {
                pending.push_back(next);
            }
        }
    }
    return false;
}

// True when a path from `origin` to `target` exists that traverses at least one `extends`
// edge.  Only such a path is fatal: a class binding referenced from an `extends` clause is
// evaluated eagerly, so a cycle through it leaves that binding in its temporal dead zone.
// A cycle made only of return-type imports is harmless — those references sit inside method
// bodies and are resolved on the first call.
[[nodiscard]] static bool TsEdgesReachThroughExtends(const TsModuleEdges& edges,
                                                     const TsModuleEdges& extends_edges,
                                                     const std::string& origin,
                                                     const std::string& target)
{
    // Breadth-first over (class, crossed-an-extends-clause) states.
    std::vector<std::pair<std::string, bool>> pending { { origin, false } };
    std::set<std::pair<std::string, bool>> visited { { origin, false } };
    while (!pending.empty())
    {
        const auto [current, crossed] = pending.back();
        pending.pop_back();
        if (crossed && current == target)
        {
            return true;
        }

        const TsModuleEdges::const_iterator found = edges.find(current);
        if (found == edges.end())
        {
            continue;
        }
        const TsModuleEdges::const_iterator extends_found = extends_edges.find(current);
        for (const std::string& next: found->second)
        {
            const bool is_extends =
                extends_found != extends_edges.end() && extends_found->second.contains(next);
            if (visited.emplace(next, crossed || is_extends).second)
            {
                pending.emplace_back(next, crossed || is_extends);
            }
        }
    }
    return false;
}

// Record the value-import edge that `importer`'s file creates for a wrapper-returning
// method, or deny that return when the edge would close a module cycle that crosses an
// `extends` clause.  A denied return emits a raw Pointer instead, which needs no import.
static void ReserveWrappedReturnEdge(TsModuleEdges& edges, const TsModuleEdges& extends_edges,
                                     const std::string& importer, const std::string& owner,
                                     const FunctionDecl& func,
                                     const std::unordered_set<std::string>& wrapped_classes)
{
    if (!IsWrappedClassReturn(func, wrapped_classes))
    {
        return;
    }

    const std::string& returned = func.return_arg;
    if (returned == importer)
    {
        return;  // the file defines the class it constructs, so there is no import edge
    }
    if (IsDeniedWrappedReturn(owner, returned))
    {
        return;
    }
    if (TsEdgesReachThroughExtends(edges, extends_edges, returned, importer))
    {
        s_denied_wrapped_returns[owner].insert(returned);
        s_registry_return_sites.emplace(owner, returned);
        return;
    }
    edges[importer].insert(returned);
}

// Decide which wrapped-class returns must stay a raw Pointer.  A generated class file that
// imports another wrapper class by value joins the ECMAScript module graph.  When such an
// import closes a cycle that also crosses an `extends` clause, the base class binding is
// still in its temporal dead zone as the derived module evaluates, and the graph throws a
// ReferenceError before any wrapper can be used.  Denying the return keeps the typed
// wrapper everywhere else.
static void ComputeDeniedWrappedReturns(const ParsedFFI& ffi)
{
    s_denied_wrapped_returns.clear();
    s_registry_return_sites.clear();

    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi);

    std::unordered_map<std::string, const ClassInfo*> class_index;
    class_index.reserve(ffi.classes.size());
    for (const auto& cls: ffi.classes)
    {
        class_index.emplace(cls.name, &cls);
    }

    // Seed the graph with the edges that cannot be downgraded: the `extends` import and
    // the class a factory constructs.
    TsModuleEdges edges;
    TsModuleEdges extends_edges;
    for (const auto& cls: ffi.classes)
    {
        if (!wrapped_classes.contains(cls.name))
        {
            continue;
        }
        const std::string parent_name = FindTsWrappedParent(cls.name, ffi, wrapped_classes);
        if (!parent_name.empty() && parent_name != cls.name)
        {
            edges[cls.name].insert(parent_name);
            extends_edges[cls.name].insert(parent_name);
        }

        std::set<std::string> emitted_factory_names;
        for (const auto& func: cls.methods)
        {
            if (!IsValidFunction(func) || !IsFactoryMethod(func))
            {
                continue;
            }
            if (!emitted_factory_names.insert(TsFactoryName(cls.name, func)).second)
            {
                continue;
            }
            const std::string created_class =
                EffectiveFactoryClass(func, cls.name, wrapped_classes);
            if (created_class != cls.name && created_class != parent_name)
            {
                edges[cls.name].insert(created_class);
            }
        }
    }

    // Then walk every wrapper-returning method in emission order.  A mixin method is
    // re-emitted in each consumer's file, so its edge is consumer → returned class while
    // the annotation stays keyed by the mixin that declares it.
    for (const auto& cls: ffi.classes)
    {
        if (!wrapped_classes.contains(cls.name))
        {
            continue;
        }

        std::set<std::string> emitted_instance_names;
        for (const auto& func: cls.methods)
        {
            if (!IsValidFunction(func) || IsFactoryMethod(func) || IsTrueDestructor(func) ||
                IsStaticClassFunction(func, cls))
            {
                continue;
            }
            if (!emitted_instance_names.insert(TsMethodName(cls.name, func)).second)
            {
                continue;
            }
            ReserveWrappedReturnEdge(edges, extends_edges, cls.name, cls.name, func,
                                     wrapped_classes);
        }

        const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
            ffi.mixin_map.find(cls.name);
        if (mixin_iter == ffi.mixin_map.end())
        {
            continue;
        }
        for (const std::string& mixin_name: mixin_iter->second)
        {
            const std::unordered_map<std::string, const ClassInfo*>::const_iterator mixin_found =
                class_index.find(mixin_name);
            if (mixin_found == class_index.end())
            {
                continue;
            }
            for (const auto& func: mixin_found->second->methods)
            {
                if (!IsValidFunction(func) || IsFactoryMethod(func) || IsTrueDestructor(func) ||
                    IsStaticClassFunction(func, *mixin_found->second))
                {
                    continue;
                }
                ReserveWrappedReturnEdge(edges, extends_edges, cls.name, mixin_name, func,
                                         wrapped_classes);
            }
        }
    }

    std::println(stderr, "  class registry:          {} cyclic return sites",
                 s_registry_return_sites.size());

    // A derived class can re-declare an inherited member, and its annotation has to match
    // the ancestor's override contract.  Deny the same returns down the inheritance chain,
    // nearest parent first, which also keeps an inherited member's wrapper class out of
    // every descendant file.  Denying more returns is always safe: it only widens the raw
    // Pointer surface.
    const auto wrapped_depth = [&ffi, &wrapped_classes](const std::string& class_name)
    {
        size_t depth = 0;
        std::set<std::string> visited;
        std::string current = class_name;
        while (visited.insert(current).second)
        {
            const std::string parent_name = FindTsWrappedParent(current, ffi, wrapped_classes);
            if (parent_name.empty())
            {
                break;
            }
            ++depth;
            current = parent_name;
        }
        return depth;
    };

    std::vector<std::pair<size_t, std::string>> by_depth;
    by_depth.reserve(wrapped_classes.size());
    for (const auto& cls: ffi.classes)
    {
        if (wrapped_classes.contains(cls.name))
        {
            by_depth.emplace_back(wrapped_depth(cls.name), cls.name);
        }
    }
    std::ranges::sort(by_depth);

    for (const auto& entry: by_depth)
    {
        const std::string parent_name = FindTsWrappedParent(entry.second, ffi, wrapped_classes);
        if (parent_name.empty())
        {
            continue;
        }
        const std::unordered_map<std::string, std::unordered_set<std::string>>::const_iterator
            inherited = s_denied_wrapped_returns.find(parent_name);
        if (inherited == s_denied_wrapped_returns.end())
        {
            continue;
        }
        // Copy: inserting into s_denied_wrapped_returns can rehash and invalidate `inherited`.
        const std::unordered_set<std::string> inherited_returns = inherited->second;
        for (const std::string& returned: inherited_returns)
        {
            s_denied_wrapped_returns[entry.second].insert(returned);
        }
    }

    // Guard: the greedy pass never adds an edge that closes a fatal cycle, but the seeded
    // `extends` and factory edges are not negotiable.  Report a cycle they still form so a
    // header change cannot silently reintroduce the TDZ crash.
    for (const auto& entry: extends_edges)
    {
        for (const std::string& parent_name: entry.second)
        {
            if (TsEdgesReach(edges, parent_name, entry.first))
            {
                ReportDiagnostic(DiagnosticSeverity::error,
                                 "TypeScript module cycle through " + entry.first + " extends " +
                                     parent_name + " — the generated corpus will not load");
            }
        }
    }
}

// True if GenerateFreeFunctions emits a file at all: either true free functions exist, or a
// class-block static has to be emitted at module scope.
[[nodiscard]] static bool HasModuleLevelFunctions(const ParsedFFI& ffi)
{
    if (!ffi.free_functions.empty())
    {
        return true;
    }
    for (const auto& cls: ffi.classes)
    {
        for (const auto& func: cls.methods)
        {
            if (IsValidFunction(func) && IsStaticClassFunction(func, cls))
            {
                return true;
            }
        }
    }
    return false;
}

// The visible TypeScript signature of one member: parameter types in order, then the
// return type.
struct AncestorMemberInfo
{
    std::vector<std::string> param_types;
    std::string return_type;
    std::string origin_name;        // declared name before any ancestor-side rename
    std::vector<WrapParam> params;  // visible parameters, in order
};

// Member names exposed by the TypeScript ancestors of a class.  Each name maps to the
// complete set of overload signatures a consumer inherits under that name.
struct AncestorMembers
{
    std::unordered_set<std::string> instance_names;
    std::unordered_map<std::string, std::vector<AncestorMemberInfo>> signatures;
    bool has_ptr = false;
    bool has_delete = false;
};

// How one C-call argument is produced from an implementation parameter.
enum class FfiArgumentKind
{
    self,
    boolean,
    wxstring,
    plain,
};

struct FfiArgument
{
    FfiArgumentKind kind = FfiArgumentKind::plain;
    std::string ts_type;    // visible type; empty for the hidden receiver
    std::string temp_name;  // wxstring only: the __sN local holding the converted temporary
};

// The local holding one wxString temporary, numbered from zero in creation order so a
// two-argument method reads __s0/__s1.  Block scope makes the names reusable across the
// exclusive branches of an overload set.
[[nodiscard]] static std::string WxStringTempName(const size_t temp_index)
{
    return "__s" + std::to_string(temp_index);
}

// Classify one visible parameter as a C-call argument.  temp_index is how many wxString
// temporaries the emitted body has created so far; a wxString input takes the next name
// (__s0, __s1, …), so the numbering is dense and starts at zero per body.
[[nodiscard]] static FfiArgument MakeFfiArgument(const WrapParam& wrap_param,
                                                 const size_t temp_index)
{
    FfiArgument argument;
    argument.ts_type = wrap_param.ts_type;
    if (wrap_param.is_self)
    {
        argument.kind = FfiArgumentKind::self;
        return argument;
    }
    if (!wrap_param.temp_name.empty())
    {
        argument.kind = FfiArgumentKind::wxstring;
        argument.temp_name = WxStringTempName(temp_index);
        return argument;
    }
    if (wrap_param.ts_type == "boolean")
    {
        argument.kind = FfiArgumentKind::boolean;
    }
    return argument;
}

// One overload emitted for a member: its visible parameters, the C-call arguments, and
// where its body comes from.
struct EmittedOverload
{
    std::vector<WrapParam> params;           // visible signature parameters
    std::vector<FfiArgument> ffi_arguments;  // one entry per C-call argument
    std::string return_type;
    bool from_ancestor = false;
    const FunctionDecl* func = nullptr;  // non-null when from_ancestor is false
};

// True when `derived` can legally override `base` as the only visible signature: it adds
// no required parameters and has an identical return type.
[[nodiscard]] static bool IsAssignableOverride(const AncestorMemberInfo& derived,
                                               const AncestorMemberInfo& base)
{
    if (derived.param_types.size() > base.param_types.size())
    {
        return false;
    }
    for (size_t idx = 0; idx < derived.param_types.size(); ++idx)
    {
        if (derived.param_types[idx] != base.param_types[idx])
        {
            return false;
        }
    }
    return derived.return_type == base.return_type;
}

[[nodiscard]] static bool HasSameParameters(const AncestorMemberInfo& lhs,
                                            const AncestorMemberInfo& rhs)
{
    return lhs.param_types == rhs.param_types;
}

[[nodiscard]] static bool IsSameSignature(const AncestorMemberInfo& lhs,
                                          const AncestorMemberInfo& rhs)
{
    return HasSameParameters(lhs, rhs) && lhs.return_type == rhs.return_type;
}

// True for the TypeScript primitives whose runtime type is visible through `typeof`.
[[nodiscard]] static bool HasTypeGuard(std::string_view ts_type)
{
    return ts_type == "number" || ts_type == "bigint" || ts_type == "boolean" ||
           ts_type == "string";
}

[[nodiscard]] static std::string TypeGuardExpression(const std::string& ts_type,
                                                     const std::string& expr)
{
    return "typeof " + expr + " === \"" + ts_type + "\"";
}

// True when two signatures can be told apart at run time: either they take a different
// number of arguments, or a `typeof` check on a primitive parameter separates them.
[[nodiscard]] static bool SameArityDistinguishable(const AncestorMemberInfo& lhs,
                                                   const AncestorMemberInfo& rhs)
{
    if (lhs.param_types.size() != rhs.param_types.size())
    {
        return true;
    }
    for (size_t idx = 0; idx < lhs.param_types.size(); ++idx)
    {
        if (lhs.param_types[idx] != rhs.param_types[idx] &&
            (HasTypeGuard(lhs.param_types[idx]) || HasTypeGuard(rhs.param_types[idx])))
        {
            return true;
        }
    }
    return lhs.param_types == rhs.param_types;
}

// True when `overloads` can be emitted as one TypeScript overload set without a TS2394
// conflict and without an ambiguous runtime dispatch.
[[nodiscard]] static bool CanMergeOverloads(const std::vector<AncestorMemberInfo>& overloads)
{
    for (size_t left = 0; left < overloads.size(); ++left)
    {
        for (size_t right = left + 1; right < overloads.size(); ++right)
        {
            const AncestorMemberInfo& lhs = overloads[left];
            const AncestorMemberInfo& rhs = overloads[right];
            if (HasSameParameters(lhs, rhs) && lhs.return_type != rhs.return_type)
            {
                return false;  // identical signature, different return type
            }
            if (!SameArityDistinguishable(lhs, rhs))
            {
                return false;  // same arity, types indistinguishable at run time
            }
        }
    }
    return true;
}

[[nodiscard]] static std::vector<AncestorMemberInfo>
    CombineOverloads(const std::vector<AncestorMemberInfo>& own_overloads,
                     const std::vector<AncestorMemberInfo>& inherited)
{
    std::vector<AncestorMemberInfo> combined = own_overloads;
    for (const auto& overload: inherited)
    {
        bool present = false;
        for (const auto& existing: combined)
        {
            // C++ cannot overload on return type: a derived declaration repeating an
            // inherited parameter list hides the base one, so the nearest entry wins even
            // when the return types differ (a covariant override).
            if (HasSameParameters(existing, overload))
            {
                present = true;
                break;
            }
        }
        if (!present)
        {
            combined.push_back(overload);
        }
    }
    return combined;
}

// Owner-qualified fallback for a member that cannot share the plain name: the declaring
// class is part of the name, so the suffix survives parameter-map changes.
[[nodiscard]] static std::string
    OwnerQualifiedName(const std::string& name, const std::string& owner,
                       const std::set<std::string>& taken,
                       const std::unordered_set<std::string>& ancestor_names)
{
    const std::string base_name = name + "__" + owner;
    std::string candidate = base_name;
    for (size_t suffix = 2; taken.contains(candidate) || ancestor_names.contains(candidate);
         ++suffix)
    {
        candidate = base_name + "v" + std::to_string(suffix);
    }
    return candidate;
}

// How a member is exposed on the TypeScript side of a class.
struct MemberNameResolution
{
    std::string name;             // identifier to emit
    bool use_override = false;    // an ancestor exposes the same member name
    bool adopted_rename = false;  // took over an ancestor's renamed member
    bool renamed = false;         // fresh owner-qualified name; cannot share the plain name
    std::vector<AncestorMemberInfo> inherited_overloads;  // re-emitted under `name`
};

// Resolve the name under which a member group is emitted.  A member that cannot share the
// plain name with an inherited signature either adopts an ancestor's owner-qualified
// rename (which keeps the override intact) or gets a fresh one.
[[nodiscard]] static MemberNameResolution
    ResolveMemberName(const std::string& declared_name, const std::string& owner_class,
                      const std::vector<AncestorMemberInfo>& own_overloads,
                      const AncestorMembers& inherited, const std::set<std::string>& taken)
{
    MemberNameResolution resolution;
    resolution.name = declared_name;

    const std::unordered_map<std::string, std::vector<AncestorMemberInfo>>::const_iterator
        base_iter = inherited.signatures.find(declared_name);
    if (base_iter == inherited.signatures.end())
    {
        return resolution;  // no inherited member of that name
    }

    const std::vector<AncestorMemberInfo> combined =
        CombineOverloads(own_overloads, base_iter->second);
    if (CanMergeOverloads(combined))
    {
        if (base_iter->second.size() == 1 && own_overloads.size() == 1 &&
            IsAssignableOverride(own_overloads[0], base_iter->second[0]))
        {
            resolution.use_override = true;
            return resolution;
        }
        resolution.use_override = true;
        for (const auto& overload: base_iter->second)
        {
            bool already_own = false;
            for (const auto& own_entry: own_overloads)
            {
                // The own declaration overrides any inherited member with the same
                // parameter list; re-emitting the base signature would repeat it.
                if (HasSameParameters(own_entry, overload))
                {
                    already_own = true;
                    break;
                }
            }
            if (!already_own)
            {
                resolution.inherited_overloads.push_back(overload);
            }
        }
        return resolution;
    }

    // The plain name cannot carry every signature.  Prefer an ancestor's existing
    // owner-qualified rename of the same member over inventing a new one.
    for (const auto& entry: inherited.signatures)
    {
        if (entry.first == declared_name)
        {
            continue;
        }
        bool same_origin = true;
        for (const auto& overload: entry.second)
        {
            if (overload.origin_name != declared_name)
            {
                same_origin = false;
                break;
            }
        }
        if (!same_origin)
        {
            continue;
        }
        const std::vector<AncestorMemberInfo> adopted =
            CombineOverloads(own_overloads, entry.second);
        if (!CanMergeOverloads(adopted))
        {
            continue;
        }
        if (!resolution.adopted_rename || entry.first < resolution.name)
        {
            resolution.name = entry.first;
            resolution.adopted_rename = true;
            resolution.use_override = true;
            resolution.inherited_overloads.clear();
            for (const auto& overload: entry.second)
            {
                bool already_own = false;
                for (const auto& own_entry: own_overloads)
                {
                    if (HasSameParameters(own_entry, overload))
                    {
                        already_own = true;
                        break;
                    }
                }
                if (!already_own)
                {
                    resolution.inherited_overloads.push_back(overload);
                }
            }
        }
    }
    if (resolution.adopted_rename)
    {
        return resolution;
    }

    resolution.name =
        OwnerQualifiedName(declared_name, owner_class, taken, inherited.instance_names);
    resolution.renamed = true;
    return resolution;
}

// Compute the member signature exactly as EmitInstanceMethod emits it.
// (TSelf, or a TClass(ClassName) pseudo-self first parameter) are not visible parameters.
[[nodiscard]] static AncestorMemberInfo
    BuildAncestorMemberInfo(const FunctionDecl& func, const std::string& owner,
                            const std::unordered_set<std::string>& wrapped_classes)
{
    AncestorMemberInfo info;
    // Map the return exactly as the owning method does: an inherited stub whose annotation
    // disagrees with the base class breaks TypeScript's override compatibility (TS2416).
    // This is a signature probe, not an emission site: WrapReturnType records per-file import
    // needs as a side effect, so restore them afterwards or a probe for an ancestor (or a
    // descriptor) would add imports this file never uses (TS6133).
    const std::set<std::string> saved_registry_types = s_registry_return_types;
    const bool saved_uses_registry = s_uses_class_registry;
    info.return_type = WrapReturnType(func, owner, wrapped_classes);
    s_registry_return_types = saved_registry_types;
    s_uses_class_registry = saved_uses_registry;

    const bool pseudo_self = IsPseudoSelf(func);
    for (size_t pidx = 0; pidx < func.params.size(); ++pidx)
    {
        if (pseudo_self && pidx == 0)
        {
            continue;  // TClass(ClassName) first parameter acts as the receiver
        }
        const std::vector<WrapParam> params = BuildWrapParams(func.params[pidx]);
        for (const auto& wpar: params)
        {
            if (!wpar.is_self)
            {
                info.param_types.push_back(wpar.ts_type);
                info.params.push_back(wpar);
            }
        }
    }
    return info;
}

[[nodiscard]] static AncestorMembers
    CollectAncestorMembers(const std::string& class_name, const ParsedFFI& ffi,
                           const std::unordered_set<std::string>& wrapped_classes,
                           const std::unordered_map<std::string, const ClassInfo*>& class_index)
{
    // Walk the parent chain nearest-first and keep every wrapped ancestor in order.
    std::vector<const ClassInfo*> ancestor_chain;
    std::set<std::string> visited;
    visited.insert(class_name);  // seed the walk so a self-parent or cycle is caught
    std::unordered_map<std::string, std::string>::const_iterator iter =
        ffi.parent_map.find(class_name);
    while (iter != ffi.parent_map.end())
    {
        const std::string& parent = iter->second;
        if (!visited.insert(parent).second)
        {
            break;  // cycle guard
        }
        if (wrapped_classes.contains(parent))
        {
            const std::unordered_map<std::string, const ClassInfo*>::const_iterator found =
                class_index.find(parent);
            if (found != class_index.end())
            {
                ancestor_chain.push_back(found->second);
            }
        }
        iter = ffi.parent_map.find(parent);
    }

    // Resolve from the farthest ancestor down: each ancestor's own rename decision depends
    // on what it inherits, so nearer ancestors must see the already-resolved names.
    AncestorMembers members;
    for (std::vector<const ClassInfo*>::const_reverse_iterator chain_iter = ancestor_chain.rbegin();
         chain_iter != ancestor_chain.rend(); ++chain_iter)
    {
        const ClassInfo& parent_class = **chain_iter;
        AncestorMembers resolved;
        std::set<std::string> emitted;
        bool declares_delete = false;

        // Collect this ancestor's own members first, then the mixin members it re-emits.
        std::vector<std::pair<std::string, AncestorMemberInfo>> candidates;
        for (const auto& func: parent_class.methods)
        {
            if (!IsValidFunction(func))
            {
                continue;
            }
            if (IsFactoryMethod(func))
            {
                continue;  // factories are module-level, not inherited statics
            }
            if (IsStaticClassFunction(func, parent_class))
            {
                continue;  // a static is not an inherited instance member
            }
            if (IsTrueDestructor(func))
            {
                declares_delete = true;
                continue;
            }
            AncestorMemberInfo info =
                BuildAncestorMemberInfo(func, parent_class.name, wrapped_classes);
            info.origin_name = TsMethodName(parent_class.name, func);
            candidates.emplace_back(info.origin_name, std::move(info));
        }

        // A wrapped ancestor re-emits its own mixin members on the TypeScript side, so a
        // consumer inherits them too — under the same names the ancestor exposes them.
        const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
            ffi.mixin_map.find(parent_class.name);
        if (mixin_iter != ffi.mixin_map.end())
        {
            for (const std::string& mixin_name: mixin_iter->second)
            {
                const std::unordered_map<std::string, const ClassInfo*>::const_iterator
                    mixin_found = class_index.find(mixin_name);
                const ClassInfo* const mixin_class =
                    mixin_found != class_index.end() ? mixin_found->second : nullptr;
                if (!mixin_class)
                {
                    continue;
                }
                for (const auto& func: mixin_class->methods)
                {
                    if (!IsValidFunction(func) || IsFactoryMethod(func) || IsTrueDestructor(func) ||
                        IsStaticClassFunction(func, *mixin_class))
                    {
                        continue;
                    }
                    const std::string member_name = TsMethodName(mixin_name, func);
                    if (members.instance_names.contains(member_name))
                    {
                        continue;  // farther ancestor already exposes this name
                    }
                    bool already_listed = false;
                    for (const auto& candidate: candidates)
                    {
                        if (candidate.first == member_name)
                        {
                            already_listed = true;
                            break;
                        }
                    }
                    if (already_listed)
                    {
                        continue;  // this ancestor already exposes (or re-emits) the name
                    }
                    AncestorMemberInfo info =
                        BuildAncestorMemberInfo(func, mixin_name, wrapped_classes);
                    info.origin_name = member_name;
                    candidates.emplace_back(member_name, std::move(info));
                }
            }
        }

        // Methods that share an exposed name are overloads of one member; resolve them as
        // a group so the whole set is visible to descendants.
        std::vector<std::string> group_order;
        std::unordered_map<std::string, std::vector<AncestorMemberInfo>> groups;
        for (auto& candidate: candidates)
        {
            if (!groups.contains(candidate.first))
            {
                group_order.push_back(candidate.first);
            }
            groups[candidate.first].push_back(std::move(candidate.second));
        }

        for (const std::string& declared_name: group_order)
        {
            std::vector<AncestorMemberInfo> own_overloads;
            for (const auto& info: groups[declared_name])
            {
                bool duplicate = false;
                for (const auto& existing: own_overloads)
                {
                    if (IsSameSignature(existing, info))
                    {
                        duplicate = true;
                        break;
                    }
                }
                if (!duplicate)
                {
                    own_overloads.push_back(info);
                }
            }
            if (own_overloads.empty())
            {
                continue;
            }
            if (!CanMergeOverloads(own_overloads))
            {
                // EmitClassFile drops these same-class duplicates; keep the first only.
                own_overloads.resize(1);
            }

            const MemberNameResolution resolution = ResolveMemberName(
                declared_name, parent_class.name, own_overloads, members, emitted);
            resolved.instance_names.insert(resolution.name);
            resolved.signatures.insert_or_assign(
                resolution.name, CombineOverloads(own_overloads, resolution.inherited_overloads));
            emitted.insert(resolution.name);
        }

        // The nearer ancestor shadows same-named members of the farther ones.
        for (const auto& name: resolved.instance_names)
        {
            members.instance_names.insert(name);
        }
        for (const auto& entry: resolved.signatures)
        {
            members.signatures.insert_or_assign(entry.first, entry.second);
        }
        members.has_ptr = true;
        members.has_delete = members.has_delete || declares_delete;
    }
    return members;
}

struct RenameRecord
{
    std::string class_name;
    std::string member_name;
    std::string exposed_as;
    std::string reason;
};

static std::vector<RenameRecord> s_rename_records;
static std::string s_rename_report_path;

static void RecordRename(const RenameRecord& record)
{
    s_rename_records.push_back(record);
}

static void WriteRenameReport()
{
    std::ofstream report(s_rename_report_path, std::ios::binary | std::ios::trunc);
    if (!report.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::warning,
                         "could not write rename report to " + s_rename_report_path);
        return;
    }
    report << "{\n  \"count\": " << s_rename_records.size() << ",\n  \"renames\": [\n";
    for (size_t idx = 0; idx < s_rename_records.size(); ++idx)
    {
        const RenameRecord& record = s_rename_records[idx];
        report << "    { \"class\": \"" << EscapeTsString(record.class_name) << "\", \"member\": \""
               << EscapeTsString(record.member_name) << "\", \"exposed_as\": \""
               << EscapeTsString(record.exposed_as) << "\", \"reason\": \""
               << EscapeTsString(record.reason) << "\" }";
        if (idx + 1 < s_rename_records.size())
        {
            report << ",";
        }
        report << "\n";
    }
    report << "  ]\n}\n";
}

// Set the destination for the machine-readable rename report.  An empty path disables it.
void SetTypeScriptRenameReportPath(const std::string& path)
{
    s_rename_report_path = path;
}

// The early-return guard for a member that deletes an item; the value must match the
// declared return type.
static void EmitDisposedGuard(std::ostream& output, const std::string& return_type)
{
    if (return_type == "void")
    {
        output << "    if (this._disposed) return;\n";
    }
    else if (return_type == "boolean")
    {
        output << "    if (this._disposed) return false;\n";
    }
    else if (return_type == "number")
    {
        output << "    if (this._disposed) return 0;\n";
    }
    else if (return_type == "bigint")
    {
        output << "    if (this._disposed) return 0n;\n";
    }
    else
    {
        output << "    if (this._disposed) return null;\n";
    }
}

[[nodiscard]] static std::string CastArgument(const std::string& impl_name,
                                              const std::string& impl_type, bool impl_optional,
                                              const std::string& target_type)
{
    if (impl_type == target_type && !impl_optional)
    {
        return impl_name;
    }
    if (target_type.contains('|'))
    {
        return impl_name + " as (" + target_type + ")";
    }
    return impl_name + " as " + target_type;
}

[[nodiscard]] static std::string BuildFfiArgumentExpr(const FfiArgument& argument,
                                                      const std::string& impl_name,
                                                      const std::string& impl_type,
                                                      bool impl_optional)
{
    switch (argument.kind)
    {
        case FfiArgumentKind::self:
            return "this._ptr";
        case FfiArgumentKind::boolean:
            return impl_name + " ? 1 : 0";
        case FfiArgumentKind::wxstring:
            // The converted temporary owns the pointer; the caller's raw pointer is the
            // fallback.  Never routed through CastArgument: casting the union type would
            // hand the runtime a JS string, which it marshals to a char*.
            return argument.temp_name + " ? " + argument.temp_name + ".ptr : (" + impl_name +
                   " as Pointer)";
        case FfiArgumentKind::plain:
            return CastArgument(impl_name, impl_type, impl_optional, argument.ts_type);
    }
    return impl_name;
}

// One emitted C call: the expression plus the wxString temporaries it borrows.
struct EmittedCall
{
    std::string expr;                       // lib.symbols.Foo(a, __s0, …)
    std::vector<std::string> declarations;  // let __sN: … | null = null; — outside the try
    std::vector<std::string> prologue;      // if (typeof x === "string") __sN = …; — inside the try
    std::vector<std::string> cleanup;       // __sN?.Delete(); — last created released first
};

// The single place that turns classified arguments into the C-call text and collects its
// temporaries.  Every wrapper shape (single method, merged branch, module-scope function)
// goes through here, so the argument expression and the prologue/cleanup cannot drift.
[[nodiscard]] static EmittedCall BuildCallExpression(const std::string& c_func_name,
                                                     const std::vector<FfiArgument>& ffi_arguments,
                                                     const std::vector<std::string>& impl_names,
                                                     const std::vector<std::string>& impl_types,
                                                     const std::vector<bool>& impl_optional)
{
    EmittedCall call;
    call.expr = "lib.symbols." + c_func_name + "(";
    size_t visible_index = 0;
    bool call_first = true;
    for (const FfiArgument& argument: ffi_arguments)
    {
        if (!call_first)
        {
            call.expr += ", ";
        }
        call_first = false;
        if (argument.kind == FfiArgumentKind::self)
        {
            call.expr += "this._ptr";
            continue;
        }
        const std::string& impl_name = impl_names[visible_index];
        call.expr += BuildFfiArgumentExpr(argument, impl_name, impl_types[visible_index],
                                          impl_optional[visible_index]);
        if (argument.kind == FfiArgumentKind::wxstring)
        {
            // The temporaries are declared null outside the try and assigned only inside it:
            // a throw from a later createWxString() must not leak an earlier temporary.
            call.declarations.push_back("let " + argument.temp_name +
                                        ": ReturnType<typeof createWxString> | null = null;");
            call.prologue.push_back("if (typeof " + impl_name + " === \"string\") " +
                                    argument.temp_name + " = createWxString(" + impl_name + ");");
            // Released in reverse creation order (LIFO).
            call.cleanup.insert(call.cleanup.begin(), argument.temp_name + "?.Delete();");
        }
        ++visible_index;
    }
    call.expr += ")";
    return call;
}

// The same call for a module-scope function, whose visible parameters are the C-call
// arguments in order (no receiver, no implementation-name remapping).
[[nodiscard]] static EmittedCall BuildWrapParamCall(const std::string& c_func_name,
                                                    const std::vector<WrapParam>& wrap_params)
{
    std::vector<FfiArgument> ffi_arguments;
    std::vector<std::string> impl_names;
    std::vector<std::string> impl_types;
    std::vector<bool> impl_optional;
    size_t temp_count = 0;
    for (const WrapParam& wrap_param: wrap_params)
    {
        const FfiArgument argument = MakeFfiArgument(wrap_param, temp_count);
        if (argument.kind == FfiArgumentKind::wxstring)
        {
            ++temp_count;
        }
        ffi_arguments.push_back(argument);
        if (wrap_param.is_self)
        {
            continue;
        }
        impl_names.push_back(wrap_param.name);
        impl_types.push_back(wrap_param.ts_type);
        impl_optional.push_back(false);
    }
    return BuildCallExpression(c_func_name, ffi_arguments, impl_names, impl_types, impl_optional);
}

// Emit a wrapper body: the call, with every wxString temporary it borrows released on every
// exit path.  createWxString throws when the factory returns null, so straight-line cleanup
// would leak the temporaries created before the failing one.  With no temporary the body is
// byte-identical to the straight-line body emitted before this helper existed.  The caller
// emits the disposed guard first, so an early return never allocates a temporary.
static void EmitCallBody(std::ostream& output, const FunctionDecl& func,
                         const std::string& method_owner, const EmittedCall& call,
                         const std::unordered_set<std::string>& wrapped_classes,
                         std::string_view indent)
{
    if (call.prologue.empty())
    {
        EmitWrapReturn(output, func, method_owner, call.expr, wrapped_classes, indent);
        return;
    }

    const std::string inner_indent = std::string(indent) + "  ";
    for (const std::string& line: call.declarations)
    {
        output << indent << line << "\n";
    }
    output << indent << "try {\n";
    for (const std::string& line: call.prologue)
    {
        output << inner_indent << line << "\n";
    }
    EmitWrapReturn(output, func, method_owner, call.expr, wrapped_classes, inner_indent);
    output << indent << "} finally {\n";
    for (const std::string& line: call.cleanup)
    {
        output << inner_indent << line << "\n";
    }
    output << indent << "}\n";
}

static void EmitSingleOverload(std::ostream& output, const std::string& declared_name,
                               const MemberNameResolution& resolution,
                               const EmittedOverload& overload, const std::string& method_owner,
                               const std::unordered_set<std::string>& wrapped_classes)
{
    output << "  " << (resolution.use_override ? "override " : "") << resolution.name << "(";
    bool first = true;
    for (const auto& wpar: overload.params)
    {
        if (!first)
        {
            output << ", ";
        }
        output << wpar.name << ": " << wpar.ts_type;
        first = false;
    }
    output << "): " << overload.return_type << " {\n";

    if (declared_name == "DeleteItem")
    {
        EmitDisposedGuard(output, overload.return_type);
    }

    std::vector<std::string> impl_names;
    std::vector<std::string> impl_types;
    for (const WrapParam& wpar: overload.params)
    {
        impl_names.push_back(wpar.name);
        impl_types.push_back(wpar.ts_type);
    }
    const std::vector<bool> impl_optional(overload.params.size(), false);

    const EmittedCall call = BuildCallExpression(CFuncName(*overload.func), overload.ffi_arguments,
                                                 impl_names, impl_types, impl_optional);
    EmitCallBody(output, *overload.func, method_owner, call, wrapped_classes, "    ");
    output << "  }\n\n";
}

static void EmitMergedBranch(std::ostream& output, const EmittedOverload& overload,
                             const std::string& declared_name, const std::string& method_name,
                             const std::vector<std::string>& impl_names,
                             const std::vector<std::string>& impl_types,
                             const std::vector<bool>& impl_optional,
                             const std::string& method_owner,
                             const std::unordered_set<std::string>& wrapped_classes)
{
    if (overload.from_ancestor)
    {
        std::string call = "super." + method_name + "(";
        for (size_t idx = 0; idx < overload.params.size(); ++idx)
        {
            if (idx > 0)
            {
                call += ", ";
            }
            call += CastArgument(impl_names[idx], impl_types[idx], impl_optional[idx],
                                 overload.params[idx].ts_type);
        }
        call += ")";
        if (overload.return_type == "void")
        {
            output << "      " << call << ";\n";
        }
        else
        {
            output << "      return " << call << ";\n";
        }
        return;
    }

    if (declared_name == "DeleteItem")
    {
        EmitDisposedGuard(output, overload.return_type);
    }

    const EmittedCall call = BuildCallExpression(CFuncName(*overload.func), overload.ffi_arguments,
                                                 impl_names, impl_types, impl_optional);
    EmitCallBody(output, *overload.func, method_owner, call, wrapped_classes, "      ");
}

// True when this overload must run before an unguarded same-arity overload because it has
// a `typeof` check that separates it from a peer.
[[nodiscard]] static bool IsGuardedOverload(size_t self_index,
                                            const std::vector<EmittedOverload>& overloads)
{
    const EmittedOverload& self = overloads[self_index];
    for (size_t other_index = 0; other_index < overloads.size(); ++other_index)
    {
        if (other_index == self_index)
        {
            continue;
        }
        const EmittedOverload& other = overloads[other_index];
        if (self.params.size() != other.params.size())
        {
            continue;
        }
        for (size_t pidx = 0; pidx < self.params.size(); ++pidx)
        {
            if (self.params[pidx].ts_type != other.params[pidx].ts_type &&
                HasTypeGuard(self.params[pidx].ts_type))
            {
                return true;
            }
        }
    }
    return false;
}

[[nodiscard]] static std::vector<size_t>
    BuildDispatchOrder(const std::vector<EmittedOverload>& overloads)
{
    std::vector<size_t> arities;
    for (const auto& overload: overloads)
    {
        if (std::ranges::find(arities, overload.params.size()) == arities.end())
        {
            arities.push_back(overload.params.size());
        }
    }

    std::vector<size_t> order;
    for (const size_t arity: arities)
    {
        for (size_t idx = 0; idx < overloads.size(); ++idx)
        {
            if (overloads[idx].params.size() == arity && IsGuardedOverload(idx, overloads))
            {
                order.push_back(idx);
            }
        }
        for (size_t idx = 0; idx < overloads.size(); ++idx)
        {
            if (overloads[idx].params.size() == arity && !IsGuardedOverload(idx, overloads))
            {
                order.push_back(idx);
            }
        }
    }
    return order;
}
// Split a TypeScript type on its ` | ` separators.  The merged implementation signature
// unions the per-overload parameter types, so a member another overload already contributed
// (`Pointer` in `string | Pointer`) must not be repeated.
[[nodiscard]] static std::vector<std::string> SplitUnionMembers(const std::string& ts_type)
{
    static constexpr std::string_view UNION_SEPARATOR { " | " };
    std::vector<std::string> members;
    std::string_view rest { ts_type };
    while (true)
    {
        const size_t split_at = rest.find(UNION_SEPARATOR);
        if (split_at == std::string_view::npos)
        {
            members.emplace_back(rest);
            return members;
        }
        members.emplace_back(rest.substr(0, split_at));
        rest.remove_prefix(split_at + UNION_SEPARATOR.size());
    }
}

[[nodiscard]] static std::string
    BuildDispatchCondition(size_t self_index, const std::vector<EmittedOverload>& overloads,
                           const std::vector<std::string>& impl_names)
{
    const EmittedOverload& self = overloads[self_index];
    std::string condition = "arguments.length === " + std::to_string(self.params.size());
    for (size_t pidx = 0; pidx < self.params.size(); ++pidx)
    {
        if (!HasTypeGuard(self.params[pidx].ts_type))
        {
            continue;
        }
        bool differs = false;
        for (size_t other_index = 0; other_index < overloads.size(); ++other_index)
        {
            if (other_index == self_index)
            {
                continue;
            }
            const EmittedOverload& other = overloads[other_index];
            if (other.params.size() != self.params.size())
            {
                continue;
            }
            if (other.params[pidx].ts_type != self.params[pidx].ts_type)
            {
                differs = true;
                break;
            }
        }
        if (differs)
        {
            condition += " && " + TypeGuardExpression(self.params[pidx].ts_type, impl_names[pidx]);
        }
    }
    return condition;
}

static void EmitOverloadSet(std::ostream& output, const std::string& declared_name,
                            const MemberNameResolution& resolution,
                            const std::vector<EmittedOverload>& overloads,
                            const std::string& method_owner,
                            const std::unordered_set<std::string>& wrapped_classes)
{
    // Declarations: the class's own signature first, then every inherited signature that
    // must stay visible under the same name.
    for (const auto& overload: overloads)
    {
        // An inherited declaration's return type has to be imported by the caller's import
        // block: the class has no declaration of its own that names it.
        {
            const std::string& returned = overload.return_type;
            static constexpr std::string_view NULLABLE_SUFFIX = " | null";
            std::string core = returned;
            if (core.ends_with(NULLABLE_SUFFIX))
            {
                core.resize(core.size() - NULLABLE_SUFFIX.size());
            }
            if (wrapped_classes.contains(core))
            {
                s_inherited_return_types.insert(std::move(core));
            }
        }
        output << "  override " << resolution.name << "(";
        bool first = true;
        for (const auto& wpar: overload.params)
        {
            if (!first)
            {
                output << ", ";
            }
            output << wpar.name << ": " << wpar.ts_type;
            first = false;
        }
        output << "): " << overload.return_type << ";\n";
    }

    // Implementation signature: the union of all parameter types, with optional
    // parameters where an overload is shorter.  Deduped per union member, keeping the order
    // of first appearance.
    size_t arity = 0;
    for (const auto& overload: overloads)
    {
        arity = std::max(arity, overload.params.size());
    }

    std::vector<std::string> impl_names(arity);
    std::vector<std::string> impl_types(arity);
    std::vector<bool> impl_optional(arity, false);
    for (size_t idx = 0; idx < arity; ++idx)
    {
        std::vector<std::string> types;
        for (const auto& overload: overloads)
        {
            if (idx < overload.params.size())
            {
                const WrapParam& wpar = overload.params[idx];
                for (const std::string& member: SplitUnionMembers(wpar.ts_type))
                {
                    if (std::ranges::find(types, member) == types.end())
                    {
                        types.push_back(member);
                    }
                }
                if (impl_names[idx].empty())
                {
                    impl_names[idx] = wpar.name;
                }
            }
            else
            {
                impl_optional[idx] = true;
            }
        }
        if (impl_names[idx].empty())
        {
            impl_names[idx] = "arg" + std::to_string(idx);
        }
        for (size_t type_index = 0; type_index < types.size(); ++type_index)
        {
            if (type_index > 0)
            {
                impl_types[idx] += " | ";
            }
            impl_types[idx] += types[type_index];
        }
    }

    // Implementation parameter names must be unique even when overloads use the same
    // name at different positions.
    std::set<std::string> used_names;
    for (size_t idx = 0; idx < arity; ++idx)
    {
        std::string candidate = impl_names[idx];
        if (used_names.contains(candidate))
        {
            size_t suffix = 2;
            std::string unique_name = candidate + std::to_string(suffix);
            while (used_names.contains(unique_name))
            {
                ++suffix;
                unique_name = candidate + std::to_string(suffix);
            }
            candidate = unique_name;
        }
        used_names.insert(candidate);
        impl_names[idx] = candidate;
    }

    std::vector<std::string> return_types;
    for (const auto& overload: overloads)
    {
        if (std::ranges::find(return_types, overload.return_type) == return_types.end())
        {
            return_types.push_back(overload.return_type);
        }
    }
    std::string impl_return;
    for (size_t type_index = 0; type_index < return_types.size(); ++type_index)
    {
        if (type_index > 0)
        {
            impl_return += " | ";
        }
        impl_return += return_types[type_index];
    }

    output << "  override " << resolution.name << "(";
    for (size_t idx = 0; idx < arity; ++idx)
    {
        if (idx > 0)
        {
            output << ", ";
        }
        output << impl_names[idx];
        if (impl_optional[idx])
        {
            output << "?";
        }
        output << ": " << impl_types[idx];
    }
    output << "): " << impl_return << " {\n";

    const std::vector<size_t> dispatch_order = BuildDispatchOrder(overloads);
    for (size_t order_index = 0; order_index < dispatch_order.size(); ++order_index)
    {
        const size_t overload_index = dispatch_order[order_index];
        const bool is_last = order_index + 1 == dispatch_order.size();
        if (order_index == 0)
        {
            output << "    if (" << BuildDispatchCondition(overload_index, overloads, impl_names)
                   << ") {\n";
        }
        else if (is_last)
        {
            output << "    else if ("
                   << BuildDispatchCondition(overload_index, overloads, impl_names) << ") {\n";
        }
        else
        {
            output << "    else if ("
                   << BuildDispatchCondition(overload_index, overloads, impl_names) << ") {\n";
        }
        EmitMergedBranch(output, overloads[overload_index], declared_name, resolution.name,
                         impl_names, impl_types, impl_optional, method_owner, wrapped_classes);
        output << "    }\n";
    }
    output << "    else {\n";
    output << "      throw new TypeError(\"No matching overload for " << declared_name << "\");\n";
    output << "    }\n";
    output << "  }\n\n";
}

// Emit a single instance-method wrapper.  method_owner is the class the method is
// declared against (used for member renames); the receiver is always this._ptr.
// Returns the emitted TypeScript member name, which differs from TsMethodName() when the
// member hides an ancestor signature it cannot override.
static std::string EmitInstanceMethod(std::ostream& output, const AncestorMembers& ancestors,
                                      const std::string& method_owner, const FunctionDecl& func,
                                      const std::set<std::string>& taken,
                                      const std::unordered_set<std::string>& wrapped_classes,
                                      SurfaceRecorder* recorder = nullptr,
                                      const std::string& emitted_class = {})
{
    const bool pseudo_self = IsPseudoSelf(func);
    const std::string original_name = TsMethodName(method_owner, func);

    EmittedOverload own_overload;
    own_overload.return_type = WrapReturnType(func, method_owner, wrapped_classes);
    own_overload.func = &func;

    size_t temp_count = 0;
    for (size_t pidx = 0; pidx < func.params.size(); ++pidx)
    {
        const Param& param = func.params[pidx];
        if (pseudo_self && pidx == 0)
        {
            own_overload.ffi_arguments.push_back({ FfiArgumentKind::self, "" });
            continue;
        }
        const std::vector<WrapParam> params = BuildWrapParams(param);
        for (const auto& wpar: params)
        {
            if (wpar.is_self)
            {
                own_overload.ffi_arguments.push_back({ FfiArgumentKind::self, "" });
                continue;
            }
            const FfiArgument argument = MakeFfiArgument(wpar, temp_count);
            if (argument.kind == FfiArgumentKind::wxstring)
            {
                ++temp_count;
            }
            own_overload.ffi_arguments.push_back(argument);
            own_overload.params.push_back(wpar);
        }
    }

    AncestorMemberInfo own_info = BuildAncestorMemberInfo(func, method_owner, wrapped_classes);
    own_info.origin_name = original_name;
    const std::vector<AncestorMemberInfo> own_overloads { own_info };
    const MemberNameResolution resolution =
        ResolveMemberName(original_name, method_owner, own_overloads, ancestors, taken);

    if (resolution.renamed)
    {
        RecordRename({ method_owner, func.method_name, resolution.name, "incompatible overload" });
    }
    else if (resolution.adopted_rename)
    {
        RecordRename({ method_owner, func.method_name, resolution.name, "inherited rename" });
    }

    std::vector<EmittedOverload> overloads;
    overloads.push_back(std::move(own_overload));
    for (const auto& inherited: resolution.inherited_overloads)
    {
        // A re-emitted inherited overload names the ancestor's return class, which no
        // declaration of this class names.  Record it explicitly: WrapReturnType ran during
        // ancestor evaluation with the per-file import globals saved and restored, so its
        // side effect is intentionally discarded there.
        if (inherited.return_type.ends_with(" | null"))
        {
            s_inherited_return_types.insert(
                inherited.return_type.substr(0, inherited.return_type.size() - 7));
        }
        EmittedOverload inherited_overload;
        inherited_overload.params = inherited.params;
        inherited_overload.return_type = inherited.return_type;
        inherited_overload.from_ancestor = true;
        overloads.push_back(std::move(inherited_overload));
    }

    if (overloads.size() == 1)
    {
        EmitSingleOverload(output, original_name, resolution, overloads[0], method_owner,
                           wrapped_classes);
    }
    else
    {
        EmitOverloadSet(output, original_name, resolution, overloads, method_owner,
                        wrapped_classes);
    }

    if (recorder != nullptr)
    {
        SurfaceMethod record;
        record.name = resolution.name;
        if (func.method_name != resolution.name)
        {
            record.cpp = func.method_name;
        }
        for (const WrapParam& wpar: overloads[0].params)
        {
            record.params.push_back(wpar.name + ": " + wpar.ts_type);
        }
        record.ret = overloads[0].return_type;
        record.anchor = resolution.name + "(";
        record.owned = func.returns_owned;
        if (record.ret.find("| null") != std::string::npos)
        {
            record.failure = "nil";
        }
        if (!emitted_class.empty() && method_owner != emitted_class)
        {
            record.from = method_owner;
        }
        recorder->AddMethod(emitted_class.empty() ? method_owner : emitted_class,
                            std::move(record));
    }
    return resolution.name;
}

// Emit the dlopen symbol entry for a single function.
static void EmitSymbolDef(std::ostream& output, const FunctionDecl& func)
{
    const std::string func_name = CFuncName(func);
    const std::string result_str = TsFFIReturnType(func.return_type, func.return_macro, func_name);

    // Build the parameters array
    std::vector<TsFFIParam> params;
    for (const auto& param: func.params)
    {
        const std::vector<TsFFIParam> expanded = ExpandParamToTsFFI(param, func_name);
        params.insert(params.end(), expanded.begin(), expanded.end());
    }

    output << "  " << func_name << ": {\n";
    output << "    parameters: [";
    for (size_t idx = 0; idx < params.size(); ++idx)
    {
        if (idx > 0)
        {
            output << ", ";
        }
        output << params[idx].native_type;
    }
    output << "],\n";
    output << "    result: " << result_str << ",\n";
    output << "  },\n";
}

// -------------------------------------------------------------------------
// TypeScriptEmitter public interface
// -------------------------------------------------------------------------

// The generation sequence without the progress summary and without the rename report, so
// VerifyUiDescriptor can rebuild the tree from the model the descriptor was built from.  It
// emits exactly what Generate() emits; generate it into a scratch directory only.
void TypeScriptEmitter::GenerateInto(const ParsedFFI& ffi, const fs::path& out_dir)
{
    // Must run before any class file is emitted: the return-type and return-body emitters both
    // consult the deny set, and they have to agree.
    ComputeDeniedWrappedReturns(ffi);

    if (!EnsureDirectory(out_dir))
    {
        return;
    }

    GenerateFfi(ffi, out_dir);
    GenerateConstants(ffi, out_dir, nullptr);
    GenerateConstantsTableC(ffi, out_dir);
    GenerateHelpers(ffi, out_dir, nullptr);
    GenerateHookSignatures(ffi, out_dir, nullptr);
    GenerateFreeFunctions(ffi, out_dir, nullptr);
    GenerateClassRegistry(out_dir);
    GenerateClassFiles(ffi, out_dir, nullptr);
    GenerateIndex(ffi, out_dir);
}

void TypeScriptEmitter::Generate(const ParsedFFI& ffi, const fs::path& out_dir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    s_rename_records.clear();
    // Must run before any class file is emitted: the return-type and return-body emitters
    // both consult the deny set, and they have to agree.
    ComputeDeniedWrappedReturns(ffi);

    if (!EnsureDirectory(out_dir))
    {
        return;
    }

    GenerateFfi(ffi, out_dir);
    GenerateConstants(ffi, out_dir, surface_recorder());
    GenerateConstantsTableC(ffi, out_dir);
    GenerateHelpers(ffi, out_dir, surface_recorder());
    GenerateHookSignatures(ffi, out_dir, surface_recorder());
    GenerateFreeFunctions(ffi, out_dir, surface_recorder());
    GenerateClassRegistry(out_dir);
    GenerateClassFiles(ffi, out_dir, surface_recorder());
    GenerateIndex(ffi, out_dir);

    if (surface_recorder() != nullptr)
    {
        RecordSurfaceAppLayer();
    }

    std::ranges::sort(s_rename_records,
                      [](const RenameRecord& lhs, const RenameRecord& rhs)
                      {
                          if (lhs.class_name != rhs.class_name)
                          {
                              return lhs.class_name < rhs.class_name;
                          }
                          return lhs.member_name < rhs.member_name;
                      });
    if (!s_rename_records.empty())
    {
        std::println(stderr, "  member renames:          {}", s_rename_records.size());
        for (const auto& record: s_rename_records)
        {
            std::println(stderr, "    {}.{} -> {} ({})", record.class_name, record.member_name,
                         record.exposed_as, record.reason);
        }
    }
    if (!s_rename_report_path.empty())
    {
        WriteRenameReport();
        std::println(stderr, "  rename report:           {}", s_rename_report_path);
    }

    std::println(stderr, "TypeScript: generated TypeScript FFI bindings in {}", out_dir.string());
}

// -------------------------------------------------------------------------
// App output — independently selectable from the API tree
// -------------------------------------------------------------------------

void TypeScriptEmitter::GenerateApp([[maybe_unused]] const ParsedFFI& parsed_ffi,
                                    const fs::path& app_dir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    if (!EnsureDirectory(app_dir))
    {
        return;
    }

    GenerateAppFile(app_dir);

    std::println(stderr, "TypeScript app: checked kwxApp.ts in {}", app_dir.string());
}

// -------------------------------------------------------------------------
// kwxApp.ts — the runtime's application lifecycle layer
// -------------------------------------------------------------------------

// The one declaration prefix both hand-written modules use; CheckLayerTable extracts each
// candidate declaration by dropping this prefix from the trimmed line.
static constexpr std::array<std::string_view, 1> kLayerPrefixes = { "export function " };

// kwxApp is the runtime's app layer rather than generated API: its dlopen("kwxFFI", {...})
// symbol table names the hand-written kwxApp_* C entry points that are linked into the
// runtime library itself, so that table is deliberately part of the emitted text.  The body
// below is byte-identical to the formerly hand-maintained src/kwxApp.ts after the
// generation banner, so the two can be diffed directly.
static constexpr std::string_view kTypeScriptAppRuntime =
    R"TS(// kwxApp TypeScript FFI bindings — hand-written application lifecycle layer.
//
// kwxApp is NOT part of the standard kwxFFI headers — it's the application bridge that
// kwxFFI emits with `generate-app --lang cpp` (include/kwxapp_host.h) and links into the
// same library.
//
// The symbol names below live in the same statically linked surface as the
// generated corpus, so dlopen() treats the library name as informational.

import { dlopen, pointerOf, readCString, Pointer } from "kwx/platform";

const appLib = dlopen("kwxFFI", {
  // --- Application Lifecycle ---
  kwxApp_Initialize:       { parameters: ["i32", "pointer"], result: "i32" },
  kwxApp_MainLoop:         { parameters: [], result: "i32" },
  kwxApp_ExitMainLoop:     { parameters: [], result: "void" },
  kwxApp_Shutdown:         { parameters: [], result: "void" },
  kwxApp_IsTerminating:    { parameters: [], result: "i32" },

  // --- Application Properties ---
  kwxApp_GetAppName:       { parameters: [], result: "pointer" },
  kwxApp_SetAppName:       { parameters: ["pointer"], result: "void" },
  kwxApp_GetVendorName:    { parameters: [], result: "pointer" },
  kwxApp_SetVendorName:    { parameters: ["pointer"], result: "void" },
  kwxApp_GetTopWindow:     { parameters: [], result: "pointer" },
  kwxApp_SetTopWindow:     { parameters: ["pointer"], result: "void" },
  kwxApp_SetExitOnFrameDelete: { parameters: ["i32"], result: "void" },
  kwxApp_GetExitOnFrameDelete: { parameters: [], result: "i32" },

  // --- System Information ---
  kwxApp_GetDisplaySize:   { parameters: ["pointer", "pointer"], result: "void" },
  kwxApp_GetMousePosition: { parameters: ["pointer", "pointer"], result: "void" },
  kwxApp_GetOsVersion:     { parameters: ["pointer", "pointer"], result: "i32" },
  kwxApp_GetOsDescription: { parameters: [], result: "pointer" },
  kwxApp_GetUserId:        { parameters: [], result: "pointer" },
  kwxApp_GetUserName:      { parameters: [], result: "pointer" },

  // --- Event Processing ---
  kwxApp_Pending:          { parameters: [], result: "i32" },
  kwxApp_Dispatch:         { parameters: [], result: "void" },
  kwxApp_Yield:            { parameters: [], result: "i32" },
  kwxApp_SafeYield:        { parameters: ["pointer"], result: "i32" },

  // --- Idle Timer ---
  kwxApp_SetIdleCallback:  { parameters: ["i32", "pointer", "pointer"], result: "void" },
  kwxApp_GetIdleInterval:  { parameters: [], result: "i32" },

  // --- Utilities ---
  kwxApp_InitAllImageHandlers: { parameters: [], result: "void" },
  kwxApp_EnableTooltips:   { parameters: ["i32"], result: "void" },
  kwxApp_SetTooltipDelay:  { parameters: ["i32"], result: "void" },
  kwxApp_Bell:             { parameters: [], result: "void" },
  kwxApp_Sleep:            { parameters: ["i32"], result: "void" },
  kwxApp_MilliSleep:       { parameters: ["i32"], result: "void" },
  kwxApp_FindWindowById:   { parameters: ["i32", "pointer"], result: "pointer" },
  kwxApp_FindWindowByLabel:{ parameters: ["pointer", "pointer"], result: "pointer" },
  kwxApp_FindWindowByName: { parameters: ["pointer", "pointer"], result: "pointer" },
  kwxApp_FreeString:       { parameters: ["pointer"], result: "void" },
} as const);

const $ = appLib.symbols;

// --- Public API ---

/** Initialize wxWidgets. Call once before any other wx functions. */
export function initialize(argc = 0, argv: Pointer = null): boolean {
  return $.kwxApp_Initialize(argc, argv) !== 0;
}

/** Run the main event loop. Blocks until the application exits. */
export function run(): number {
  return $.kwxApp_MainLoop();
}

/** Exit the main event loop. Call from an event handler to quit. */
export function exitMainLoop(): void {
  $.kwxApp_ExitMainLoop();
}

/** Shutdown wxWidgets and clean up. Optional — called automatically on exit. */
export function shutdown(): void {
  $.kwxApp_Shutdown();
}

/** Returns true if the application is terminating. */
export function isTerminating(): boolean {
  return $.kwxApp_IsTerminating() !== 0;
}

// --- Application Properties ---

export function getAppName(): string {
  const ptr = $.kwxApp_GetAppName();
  return ptr ? readCString(ptr) : "";
}

// The native kwxApp_SetAppName must copy the name into wxApp state; the TextEncoder
// buffer is valid only for the duration of this call.
export function setAppName(name: string): void {
  const buf = new TextEncoder().encode(name + "\0");
  $.kwxApp_SetAppName(pointerOf(buf));
}

export function getVendorName(): string {
  const ptr = $.kwxApp_GetVendorName();
  return ptr ? readCString(ptr) : "";
}

// The native kwxApp_SetVendorName must copy the name into wxApp state; the TextEncoder
// buffer is valid only for the duration of this call.
export function setVendorName(name: string): void {
  const buf = new TextEncoder().encode(name + "\0");
  $.kwxApp_SetVendorName(pointerOf(buf));
}

export function getTopWindow(): Pointer {
  return $.kwxApp_GetTopWindow();
}

export function setTopWindow(window: Pointer): void {
  $.kwxApp_SetTopWindow(window);
}

export function setExitOnFrameDelete(flag: boolean): void {
  $.kwxApp_SetExitOnFrameDelete(flag ? 1 : 0);
}

// --- System Information ---

export function getDisplaySize(): { width: number; height: number } {
  const wBuf = new Int32Array(1);
  const hBuf = new Int32Array(1);
  $.kwxApp_GetDisplaySize(pointerOf(wBuf), pointerOf(hBuf));
  return { width: wBuf[0], height: hBuf[0] };
}

// --- Utilities ---

export function initAllImageHandlers(): void {
  $.kwxApp_InitAllImageHandlers();
}

export function bell(): void {
  $.kwxApp_Bell();
}
)TS";

// One row per function kTypeScriptAppRuntime declares.  The anchor is the exact leading text
// of the declaration in the emitted module: CheckLayerTable claims declarations with it and
// EndFile resolves the same text to a 1-based line, so the table cannot drift from the text.
static const std::array<LayerFunctionSpec, 15> kAppLayer = { {
    { .name = "initialize",
      .params = { "argc = 0", "argv: Pointer = null" },
      .ret = "boolean",
      .summary = "Initialize wxWidgets. Call once before any other wx functions.",
      .anchor = "export function initialize(" },
    { .name = "run",
      .params = {},
      .ret = "number",
      .summary = "Run the main event loop. Blocks until the application exits.",
      .anchor = "export function run(" },
    { .name = "exitMainLoop",
      .params = {},
      .ret = "void",
      .summary = "Exit the main event loop. Call from an event handler to quit.",
      .anchor = "export function exitMainLoop(" },
    { .name = "shutdown",
      .params = {},
      .ret = "void",
      .summary = "Shutdown wxWidgets and clean up. Optional — called automatically on exit.",
      .anchor = "export function shutdown(" },
    { .name = "isTerminating",
      .params = {},
      .ret = "boolean",
      .summary = "Returns true if the application is terminating.",
      .anchor = "export function isTerminating(" },
    { .name = "getAppName",
      .params = {},
      .ret = "string",
      .summary = {},
      .anchor = "export function getAppName(" },
    { .name = "setAppName",
      .params = { "name: string" },
      .ret = "void",
      .summary = {},
      .anchor = "export function setAppName(" },
    { .name = "getVendorName",
      .params = {},
      .ret = "string",
      .summary = {},
      .anchor = "export function getVendorName(" },
    { .name = "setVendorName",
      .params = { "name: string" },
      .ret = "void",
      .summary = {},
      .anchor = "export function setVendorName(" },
    { .name = "getTopWindow",
      .params = {},
      .ret = "Pointer",
      .summary = {},
      .anchor = "export function getTopWindow(" },
    { .name = "setTopWindow",
      .params = { "window: Pointer" },
      .ret = "void",
      .summary = {},
      .anchor = "export function setTopWindow(" },
    { .name = "setExitOnFrameDelete",
      .params = { "flag: boolean" },
      .ret = "void",
      .summary = {},
      .anchor = "export function setExitOnFrameDelete(" },
    { .name = "getDisplaySize",
      .params = {},
      .ret = "{ width: number; height: number }",
      .summary = {},
      .anchor = "export function getDisplaySize(" },
    { .name = "initAllImageHandlers",
      .params = {},
      .ret = "void",
      .summary = {},
      .anchor = "export function initAllImageHandlers(" },
    { .name = "bell",
      .params = {},
      .ret = "void",
      .summary = {},
      .anchor = "export function bell(" },
} };

void TypeScriptEmitter::GenerateAppFile(const fs::path& app_dir)
{
    const fs::path path = app_dir / "kwxApp.ts";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer);
    writer << kTypeScriptAppRuntime;
}

void TypeScriptEmitter::RecordSurfaceAppLayer() const
{
    SurfaceRecorder* const recorder = surface_recorder();
    if (recorder == nullptr)
    {
        return;
    }

    std::ostringstream buffer;
    WriteGeneratedAppHeader(buffer);
    buffer << kTypeScriptAppRuntime;
    const std::string text = buffer.str();

    recorder->BeginFile("src/kwxApp.ts");
    recorder->SetAppGroup("src/kwxApp.ts",
                          { "App output, not a class surface: `generate` writes the API tree, "
                            "`generate-app` writes this lifecycle module." });
    std::ignore = CheckLayerTable(kAppLayer, text, kLayerPrefixes, "src/kwxApp.ts");
    for (const LayerFunctionSpec& row: kAppLayer)
    {
        recorder->AddApp(SurfaceLayerItem { .name = std::string(row.name),
                                            .params = row.params,
                                            .ret = row.ret,
                                            .summary = row.summary,
                                            .anchor = std::string(row.anchor),
                                            .owned = row.owned,
                                            .dispose = row.dispose });
    }
    recorder->EndFile(text);
    recorder->AddAppFile("src/kwxApp.ts");
}

VerifyResult TypeScriptEmitter::Verify(const ParsedFFI& /* ffi */, const fs::path& /* out_dir */)
{
    VerifyResult result;
    result.success = false;
    result.messages.emplace_back("TypeScript verify: use 'kwxgen verify' command instead");
    return result;
}

// -------------------------------------------------------------------------
// Coverage report
// -------------------------------------------------------------------------

// Count the members EmitClassFile would emit for this class and record the ones it would
// collapse into an already-emitted member.  The key mirrors the emission decision: a
// destructor becomes Delete(), a factory becomes a module-level factory function, a static
// member becomes a module-level function, and every other method is an instance member.
static void
    CountTsClassMethods(const ClassInfo& cls, const ParsedFFI& ffi,
                        const std::unordered_map<std::string, const ClassInfo*>& class_index,
                        CoverageInfo& report)
{
    std::set<std::string> emitted_names;
    // Resolve names exactly as EmitClassFile does: a rename that avoids an ancestor signature
    // changes the emitted member name, and a wrapped ancestor already exposes some mixin
    // members, so the counters must follow that resolution rather than the pre-rename name.
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi);
    const AncestorMembers ancestors =
        CollectAncestorMembers(cls.name, ffi, wrapped_classes, class_index);
    std::set<std::string> taken_instance_names;
    size_t wrapped_count = 0;
    size_t collapsed_count = 0;

    for (const auto& func: cls.methods)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }

        std::string member_key;
        if (IsTrueDestructor(func))
        {
            member_key = "Delete";
        }
        else if (IsFactoryMethod(func))
        {
            member_key = TsFactoryName(cls.name, func);
        }
        else if (IsStaticClassFunction(func, cls))
        {
            member_key = TsEscapeName(func.method_name);
        }
        else
        {
            const std::string declared_name = TsMethodName(cls.name, func);
            AncestorMemberInfo own_info = BuildAncestorMemberInfo(func, cls.name, wrapped_classes);
            own_info.origin_name = declared_name;
            const std::vector<AncestorMemberInfo> own_overloads { own_info };
            const MemberNameResolution resolution = ResolveMemberName(
                declared_name, cls.name, own_overloads, ancestors, taken_instance_names);
            member_key = resolution.name;
            taken_instance_names.insert(resolution.name);
        }

        if (emitted_names.insert(member_key).second)
        {
            ++wrapped_count;
        }
        else
        {
            ++collapsed_count;
        }
    }

    // A consumer re-emits its mixins' members, so they belong to the consumer's method count.
    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        ffi.mixin_map.find(cls.name);
    if (mixin_iter != ffi.mixin_map.end())
    {
        for (const std::string& mixin_name: mixin_iter->second)
        {
            const std::unordered_map<std::string, const ClassInfo*>::const_iterator mixin_found =
                class_index.find(mixin_name);
            if (mixin_found == class_index.end())
            {
                continue;
            }
            for (const auto& func: mixin_found->second->methods)
            {
                if (!IsValidFunction(func) || IsFactoryMethod(func) || IsTrueDestructor(func) ||
                    IsStaticClassFunction(func, *mixin_found->second))
                {
                    continue;
                }
                const std::string mixin_member_name = TsMethodName(mixin_name, func);
                if (ancestors.instance_names.contains(mixin_member_name))
                {
                    // A wrapped ancestor already exposes this member; EmitClassFile skips it.
                    continue;
                }
                AncestorMemberInfo mixin_info =
                    BuildAncestorMemberInfo(func, mixin_name, wrapped_classes);
                mixin_info.origin_name = mixin_member_name;
                const std::vector<AncestorMemberInfo> mixin_overloads { mixin_info };
                const MemberNameResolution mixin_resolution =
                    ResolveMemberName(mixin_member_name, mixin_name, mixin_overloads, ancestors,
                                      taken_instance_names);
                if (emitted_names.insert(mixin_resolution.name).second)
                {
                    taken_instance_names.insert(mixin_resolution.name);
                    ++wrapped_count;
                }
                else
                {
                    ++collapsed_count;
                }
            }
        }
    }

    report.method_counts_by_class[cls.name] = wrapped_count;
    if (collapsed_count != 0)
    {
        report.deduplicated_method_counts_by_class[cls.name] = collapsed_count;
        report.deduplicated_method_count += collapsed_count;
    }
}

CoverageInfo TypeScriptEmitter::Coverage(const ParsedFFI& ffi) const
{
    CoverageInfo report;
    report.free_function_count = ffi.free_functions.size();
    report.event_count = ffi.events.size();
    report.key_count = ffi.keys.size();
    report.constant_count = ffi.constants.size();

    std::unordered_map<std::string, const ClassInfo*> class_index;
    class_index.reserve(ffi.classes.size());
    for (const auto& cls: ffi.classes)
    {
        class_index.emplace(cls.name, &cls);
    }

    for (const auto& cls: ffi.classes)
    {
        if (!ShouldWrapClass(cls, ffi))
        {
            report.skipped_classes.push_back(cls.name);
            continue;
        }
        report.wrapped_classes.push_back(cls.name);
        CountTsClassMethods(cls, ffi, class_index, report);
    }

    std::ranges::sort(report.wrapped_classes);
    std::ranges::sort(report.skipped_classes);
    return report;
}

// -------------------------------------------------------------------------
// UI descriptor support (emit-ui / check-ui)
// -------------------------------------------------------------------------

// The wrapper classes expose their native pointer through a property getter that EmitClassFile
// writes from template text, so the accessor has no model declaration to derive its name from.
constexpr std::string_view kTsPointerAccessor = "ptr";

// The handler value Bind() takes: a native function pointer wrapped in a wxClosure
// (createWxClosure(fun, data) in wxClosure_gen.ts), which the generated wrapper accepts as a
// Pointer.
constexpr std::string_view kTsEventHandlerType =
    "(closure: Pointer) => void  // native callback, wrapped with createWxClosure";

// wx method names a UI role may map to, in priority order.  Every entry is resolved through
// UiFindMethod, so the recorded symbol still comes from the model rather than from this table.
[[nodiscard]] static std::vector<std::string_view> TsUiRoleMethods(std::string_view role)
{
    if (role == "show")
    {
        return { "Show" };
    }
    if (role == "hide")
    {
        return { "Hide" };
    }
    if (role == "set_title")
    {
        return { "SetTitle" };
    }
    if (role == "set_label")
    {
        return { "SetLabel" };
    }
    if (role == "set_value")
    {
        return { "SetValue" };
    }
    // A container append.  wxMenu takes the pre-built item (which carries the separator and
    // check kinds itself); a class without AppendItem falls back to its own Append.
    if (role == "append")
    {
        return { "AppendItem", "Append" };
    }
    // The id form of a menu append: wxMenu::AppendById, the shape all six ports prove.
    if (role == "append_by_id")
    {
        return { "AppendById" };
    }
    if (role == "set_size")
    {
        return { "SetSize" };
    }
    if (role == "set_min_size")
    {
        return { "SetMinSize" };
    }
    if (role == "center")
    {
        return { "Center", "Centre" };
    }
    if (role == "set_sizer")
    {
        return { "SetSizer" };
    }
    if (role == "set_size_hints")
    {
        return { "SetSizeHints" };
    }
    if (role == "set_font")
    {
        return { "SetFont" };
    }
    if (role == "set_icon")
    {
        return { "SetIcon" };
    }
    if (role == "set_bitmap")
    {
        return { "SetBitmap" };
    }
    if (role == "create_statusbar")
    {
        return { "CreateStatusBar" };
    }
    if (role == "set_menubar")
    {
        return { "SetMenuBar" };
    }
    if (role == "show_modal")
    {
        return { "ShowModal" };
    }
    if (role == "end_modal")
    {
        return { "EndModal" };
    }
    if (role == "set_escape_id")
    {
        return { "SetEscapeId" };
    }
    if (role == "set_affirmative_id")
    {
        return { "SetAffirmativeId" };
    }
    if (role == "destroy")
    {
        return { "Destroy" };
    }
    if (role == "add_window")
    {
        return { "AddWindow" };
    }
    if (role == "add_sizer")
    {
        return { "AddSizer" };
    }
    if (role == "add_spacer")
    {
        return { "AddSpacer" };
    }
    if (role == "realize")
    {
        return { "Realize" };
    }
    if (role == "add_button")
    {
        return { "AddButton" };
    }
    if (role == "proportion")
    {
        return { "Proportion" };
    }
    if (role == "expand")
    {
        return { "Expand" };
    }
    if (role == "border")
    {
        return { "Border" };
    }
    if (role == "left")
    {
        return { "Left" };
    }
    if (role == "right")
    {
        return { "Right" };
    }
    if (role == "top")
    {
        return { "Top" };
    }
    if (role == "bottom")
    {
        return { "Bottom" };
    }
    if (role == "align_h")
    {
        return { "CenterHorizontal", "Align" };
    }
    if (role == "align_v")
    {
        return { "CenterVertical", "Align" };
    }
    if (role == "create")
    {
        return { "Create" };
    }
    if (role == "get_bitmap")
    {
        return { "GetBitmap" };
    }
    if (role == "from_base64")
    {
        return { "CreateFromBase64" };
    }
    // Bind(first, last, type, closure) serves both event roles: a port that binds one id
    // passes it as both first and last.
    if (role == "bind" || role == "bind_id")
    {
        return { "Bind" };
    }
    return {};
}

// Emitted instance-member names per class, keyed by the declaration the name came from.  The
// sequence mirrors EmitClassFile exactly -- own methods first, then the mixin methods it
// re-emits, with the same duplicate-skip and ancestor-shadow rules -- so a role can never name
// a member the emitted file omits.
struct TsUiNameContext
{
    const ParsedFFI* ffi = nullptr;
    std::unordered_map<std::string, const ClassInfo*> class_index;
    std::unordered_set<std::string> wrapped_classes;
    std::map<std::string, std::map<const FunctionDecl*, std::string>> class_members;
};

// Member names of one class, computed on first use and cached.  Purely model-derived: it reads
// none of the cross-file state (registry return types, denied returns) that Generate() sets up,
// so building a descriptor cannot disturb the emitted text.
[[nodiscard]] static const std::map<const FunctionDecl*, std::string>&
    TsUiClassMembers(TsUiNameContext& context, const std::string& class_name)
{
    const std::map<std::string, std::map<const FunctionDecl*, std::string>>::const_iterator cached =
        context.class_members.find(class_name);
    if (cached != context.class_members.end())
    {
        return cached->second;
    }

    std::map<const FunctionDecl*, std::string>& members = context.class_members[class_name];
    const std::unordered_map<std::string, const ClassInfo*>::const_iterator class_iter =
        context.class_index.find(class_name);
    if (class_iter == context.class_index.end())
    {
        return members;
    }
    const ClassInfo& cls = *class_iter->second;
    const AncestorMembers ancestors = CollectAncestorMembers(
        class_name, *context.ffi, context.wrapped_classes, context.class_index);
    std::set<std::string> taken;

    const auto record = [&](const FunctionDecl& func, const std::string& owner)
    {
        const std::string declared_name = TsMethodName(owner, func);
        if (taken.contains(declared_name))
        {
            return;  // EmitClassFile drops the duplicate wrapper
        }
        AncestorMemberInfo own_info = BuildAncestorMemberInfo(func, owner, context.wrapped_classes);
        own_info.origin_name = declared_name;
        const std::vector<AncestorMemberInfo> own_overloads { own_info };
        const MemberNameResolution resolution =
            ResolveMemberName(declared_name, owner, own_overloads, ancestors, taken);
        members[&func] = resolution.name;
        taken.insert(resolution.name);
    };

    for (const auto& func: cls.methods)
    {
        if (!IsValidFunction(func) || IsFactoryMethod(func) || IsTrueDestructor(func) ||
            IsStaticClassFunction(func, cls))
        {
            continue;
        }
        record(func, class_name);
    }

    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        context.ffi->mixin_map.find(class_name);
    if (mixin_iter == context.ffi->mixin_map.end())
    {
        return members;
    }
    for (const std::string& mixin_name: mixin_iter->second)
    {
        const std::unordered_map<std::string, const ClassInfo*>::const_iterator mixin_found =
            context.class_index.find(mixin_name);
        if (mixin_found == context.class_index.end())
        {
            continue;
        }
        for (const auto& func: mixin_found->second->methods)
        {
            if (!IsValidFunction(func) || IsFactoryMethod(func) || IsTrueDestructor(func) ||
                IsStaticClassFunction(func, *mixin_found->second))
            {
                continue;
            }
            const std::string mixin_member_name = TsMethodName(mixin_name, func);
            if (ancestors.instance_names.contains(mixin_member_name))
            {
                continue;  // a wrapped ancestor already exposes this member
            }
            if (taken.contains(mixin_member_name))
            {
                continue;  // the consumer already exposes this name
            }
            record(func, mixin_name);
        }
    }
    return members;
}

// The identifier the generated tree exposes for one declaration, searched from `searched_class`
// outward.  Empty when the emitter writes no wrapper for it.
[[nodiscard]] static std::string TsUiMemberName(TsUiNameContext& context,
                                                const std::string& searched_class,
                                                const FunctionDecl& func)
{
    const std::map<const FunctionDecl*, std::string>& searched =
        TsUiClassMembers(context, searched_class);
    const std::map<const FunctionDecl*, std::string>::const_iterator found = searched.find(&func);
    if (found != searched.end())
    {
        return found->second;
    }

    if (!func.class_name.empty())
    {
        const std::map<const FunctionDecl*, std::string>& declaring =
            TsUiClassMembers(context, func.class_name);
        const std::map<const FunctionDecl*, std::string>::const_iterator decl_found =
            declaring.find(&func);
        if (decl_found != declaring.end())
        {
            return decl_found->second;
        }
    }

    // The wrapper may live on a wrapped ancestor, which is where EmitClassFile writes it.
    std::set<std::string> visited;
    visited.insert(searched_class);
    std::unordered_map<std::string, std::string>::const_iterator iter =
        context.ffi->parent_map.find(searched_class);
    while (iter != context.ffi->parent_map.end())
    {
        const std::string& parent = iter->second;
        if (!visited.insert(parent).second)
        {
            break;  // cycle guard
        }
        const std::map<const FunctionDecl*, std::string>& parent_members =
            TsUiClassMembers(context, parent);
        const std::map<const FunctionDecl*, std::string>::const_iterator parent_found =
            parent_members.find(&func);
        if (parent_found != parent_members.end())
        {
            return parent_found->second;
        }
        iter = context.ffi->parent_map.find(parent);
    }
    return {};
}

// Call-site parameters of an instance wrapper: the same receiver-skip rules EmitInstanceMethod
// applies, run through the same BuildWrapParams helper, so the arity matches the declaration.
[[nodiscard]] static std::vector<UiParam> TsUiMethodParams(const FunctionDecl& func)
{
    std::vector<UiParam> result;
    const bool pseudo_self = IsPseudoSelf(func);
    for (std::size_t param_index = 0; param_index < func.params.size(); ++param_index)
    {
        if (pseudo_self && param_index == 0)
        {
            continue;
        }
        for (const WrapParam& wrap_param: BuildWrapParams(func.params[param_index]))
        {
            if (wrap_param.is_self)
            {
                continue;
            }
            result.push_back(UiParam { .name = wrap_param.name, .type = wrap_param.ts_type });
        }
    }
    return result;
}

// Call-site parameters of a module-level factory: EmitClassFile lists every visible parameter.
[[nodiscard]] static std::vector<UiParam> TsUiFactoryParams(const FunctionDecl& func)
{
    std::vector<UiParam> result;
    for (const Param& param: func.params)
    {
        for (const WrapParam& wrap_param: BuildWrapParams(param))
        {
            if (wrap_param.is_self)
            {
                continue;
            }
            result.push_back(UiParam { .name = wrap_param.name, .type = wrap_param.ts_type });
        }
    }
    return result;
}

// Resolve one role against the model.  An empty symbol means the backend emits no wrapper for
// it; `reason_out` then distinguishes a missing method from an unnamed one.
[[nodiscard]] static UiCallable TsUiRoleCallable(TsUiNameContext& context,
                                                 const std::string& class_name,
                                                 std::string_view role, std::string& reason_out)
{
    reason_out = "no_method";
    if (role == "ptr")
    {
        UiCallable callable;
        callable.symbol = std::string(kTsPointerAccessor);
        callable.idiom = "method-on-self";
        return callable;
    }
    if (role == "delete")
    {
        // Every owned class gets Delete() from its true destructor wrapper; a class without one
        // inherits the ancestor's Delete().
        const FunctionDecl* const func = UiFindMethod(*context.ffi, class_name, "Delete");
        if (func == nullptr || !IsTrueDestructor(*func))
        {
            return UiCallable {};
        }
        UiCallable callable;
        callable.symbol = "Delete";
        callable.idiom = "method-on-self";
        return callable;
    }

    bool saw_method = false;
    for (const std::string_view method_name: TsUiRoleMethods(role))
    {
        const FunctionDecl* const func = UiFindMethod(*context.ffi, class_name, method_name);
        if (func == nullptr)
        {
            continue;
        }
        saw_method = true;
        const std::string owner = func->class_name.empty() ? class_name : func->class_name;
        if (IsFactoryMethod(*func))
        {
            // A static factory reached through the role table (CreateFromBase64) is a
            // module-level function in the generated output, not a member.
            UiCallable callable;
            callable.symbol = TsFactoryName(owner, *func);
            callable.idiom = "constructor";
            callable.returns = owner;
            callable.params = TsUiFactoryParams(*func);
            return callable;
        }
        const std::string member_name = TsUiMemberName(context, class_name, *func);
        if (member_name.empty())
        {
            continue;  // the method exists but this backend writes no wrapper for it
        }
        UiCallable callable;
        callable.symbol = member_name;
        callable.idiom = "method-on-self";
        callable.params = TsUiMethodParams(*func);
        return callable;
    }
    if (saw_method)
    {
        reason_out = "no_naming";
    }
    return UiCallable {};
}

static void MarkTsUiUnavailable(UiCallable& callable, std::string_view reason)
{
    if (!callable.symbol.empty())
    {
        return;
    }
    callable.idiom = "unsupported";
    callable.reason = std::string(reason);
}

UiDescriptor TypeScriptEmitter::BuildUiDescriptor(const ParsedFFI& parsed_ffi) const
{
    // Every name below comes from the helpers Generate() itself uses -- TsClassFileName,
    // TsMethodName, ResolveMemberName, TsFactoryName, BuildWrapParams -- so the descriptor
    // cannot drift from the emitted text.  Those helpers consume no cross-file state (the
    // registry and deny sets only shape import edges and return bodies), so building a
    // descriptor needs no Generate() side effect and changes no emitted byte.
    std::vector<std::string> missing;
    const std::vector<std::string> selected_classes =
        UiResolveClassSelection(parsed_ffi, ui_class_selection_, missing);
    // `missing` is main's business: unknown --classes names were rejected before we got here.

    m_ui_model = parsed_ffi;

    TsUiNameContext context;
    context.ffi = &parsed_ffi;
    context.wrapped_classes = CollectWrappedClasses(parsed_ffi);
    context.class_index.reserve(parsed_ffi.classes.size());
    for (const ClassInfo& cls: parsed_ffi.classes)
    {
        context.class_index.emplace(cls.name, &cls);
    }

    UiDescriptor descriptor;
    descriptor.schema = UI_SCHEMA_VERSION;
    descriptor.lang = std::string(Name());

    descriptor.naming["class_type"] = "export class named exactly like the wx class in "
                                      "TsClassFileName(), e.g. wxFrame in wxFrame_gen.ts";
    descriptor.naming["constructor"] =
        "module-level factory TsFactoryName(), e.g. createWxFrame(...) in wxFrame_gen.ts";
    descriptor.naming["method"] =
        "PascalCase instance method on the wrapper class, e.g. frame.SetTitle(text)";
    descriptor.naming["constant"] = "export const NAME: number in kwx_constants_gen.ts";
    descriptor.naming["module"] =
        "one ES module per class (wx<Class>_gen.ts) re-exported by kwx_gen.ts";
    descriptor.naming["event_bind"] = "Bind(first, last, type, closure) on the wrapper class";

    // The constants GenerateConstants really declares, through the same filters it applies.
    std::unordered_set<std::string> emitted_constants;
    for (const EventDecl& event: parsed_ffi.events)
    {
        emitted_constants.insert(TsEscapeName(event.event_name));
    }
    for (const KeyDecl& key: parsed_ffi.keys)
    {
        emitted_constants.insert(TsEscapeName(key.key_name));
    }
    for (const ConstantDecl& cnst: parsed_ffi.constants)
    {
        if (cnst.return_type.contains('*') || IsIntegerConstType(cnst.return_type))
        {
            emitted_constants.insert(TsEscapeName(cnst.constant_name));
        }
    }

    static const std::map<std::string, std::vector<std::string>> CLASS_CONSTANTS = {
        { "wxFrame", { "ID_ANY", "DEFAULT_FRAME_STYLE" } },
        { "wxDialog", { "ID_ANY" } },
        { "wxTextCtrl", { "ID_ANY" } },
        { "wxBoxSizer", { "VERTICAL", "HORIZONTAL" } },
        { "wxStaticBitmap", { "ID_ANY" } },
        { "wxStdDialogButtonSizer", { "ID_ANY" } },
        { "wxSizerFlags",
          { "EXPAND", "ALL", "ALIGN_CENTER", "ALIGN_LEFT", "ALIGN_RIGHT", "ALIGN_TOP",
            "ALIGN_BOTTOM" } },
    };

    // A generic class gets a descriptor entry only when Generate() really declares it, so a
    // consumer is never pointed at text that was not emitted.
    const CoverageInfo coverage = Coverage(parsed_ffi);
    const std::unordered_set<std::string> wrapped(coverage.wrapped_classes.begin(),
                                                  coverage.wrapped_classes.end());

    for (const std::string& class_name: selected_classes)
    {
        if (!UiIsRequiredClass(class_name))
        {
            if (UiFindClass(parsed_ffi, class_name) == nullptr)
            {
                continue;
            }
            if (!wrapped.contains(class_name))
            {
                descriptor.unsupported.push_back(UiUnsupported {
                    .class_name = class_name, .role = "", .reason = "not_supported" });
                continue;
            }
            const FunctionDecl* const generic_ctor =
                UiFindCanonicalConstructor(parsed_ffi, class_name);
            if (generic_ctor == nullptr)
            {
                descriptor.unsupported.push_back(
                    UiUnsupported { .class_name = class_name, .role = "", .reason = "no_method" });
                continue;
            }

            UiClass generic_info;
            generic_info.type = class_name;
            generic_info.idiom = "constructor";
            // EmitClassFile writes a factory only from the class's own factory methods and
            // always names it after the class block it writes (TsFactoryName(cls.name, func));
            // an inherited Create is never emitted on a derived class. The grid-cell classes
            // declare _Ctor instead of Create, which IsFactoryMethod() accepts.
            const ClassInfo* const generic_class = UiFindClass(parsed_ffi, class_name);
            const FunctionDecl* emitted_factory = nullptr;
            if (generic_class != nullptr)
            {
                for (const FunctionDecl& func: generic_class->methods)
                {
                    if (IsValidFunction(func) && IsFactoryMethod(func))
                    {
                        emitted_factory = &func;
                        break;
                    }
                }
            }
            if (emitted_factory == nullptr)
            {
                descriptor.unsupported.push_back(UiUnsupported {
                    .class_name = class_name, .role = "ctor", .reason = "no_naming" });
                continue;
            }
            generic_info.ctor.symbol = TsFactoryName(class_name, *emitted_factory);
            generic_info.ctor.params = TsUiFactoryParams(*emitted_factory);
            generic_info.ctor.idiom = "constructor";
            generic_info.ctor.returns = class_name;

            if (generic_info.type.empty() || generic_info.ctor.symbol.empty())
            {
                descriptor.unsupported.push_back(UiUnsupported {
                    .class_name = class_name, .role = "ctor", .reason = "no_naming" });
                continue;
            }

            // A class with a role contract outside UiRequiredClasses() (the menu tree) publishes
            // that role here; every other generic class keeps its constructor-only entry.
            for (const std::string_view optional_role_view: UiRequiredRolesForClass(class_name))
            {
                const std::string role(optional_role_view);
                if (role == "ctor")
                {
                    continue;
                }
                std::string reason;
                UiCallable callable = TsUiRoleCallable(context, class_name, role, reason);
                if (callable.symbol.empty())
                {
                    descriptor.unsupported.push_back(
                        UiUnsupported { .class_name = class_name, .role = role, .reason = reason });
                    continue;
                }
                generic_info.roles[role] = std::move(callable);
            }

            descriptor.classes.emplace(class_name, std::move(generic_info));
            continue;
        }

        UiClass class_info;
        class_info.type = class_name;
        class_info.idiom = "constructor";

        if (class_name == "wxStdDialogButtonSizer")
        {
            // The class's own factory is not the idiom a port calls: wxDialog's
            // CreateStdDialogButtonSizer is, so that is the constructor recorded here.
            const FunctionDecl* const func =
                UiFindMethod(parsed_ffi, "wxDialog", "CreateStdDialogButtonSizer");
            class_info.idiom = "method-on-parent";
            if (func != nullptr)
            {
                class_info.ctor.symbol = TsUiMemberName(context, "wxDialog", *func);
                class_info.ctor.params = TsUiMethodParams(*func);
                class_info.ctor.idiom = "method-on-parent";
                class_info.ctor.owner = std::string("wxDialog");
                class_info.ctor.returns = class_name;
            }
        }
        else
        {
            const FunctionDecl* const func = UiFindConstructor(parsed_ffi, class_name);
            if (func != nullptr)
            {
                const std::string owner = func->class_name.empty() ? class_name : func->class_name;
                class_info.ctor.symbol = TsFactoryName(owner, *func);
                class_info.ctor.params = TsUiFactoryParams(*func);
                class_info.ctor.idiom = "constructor";
                class_info.ctor.returns = class_name;
            }
        }

        if (class_info.ctor.symbol.empty())
        {
            // No usable constructor wrapper: the whole class is unsupported.
            descriptor.unsupported.push_back(
                UiUnsupported { .class_name = class_name, .role = "", .reason = "no_method" });
            continue;
        }

        for (const std::string_view required_role_view: UiRequiredRolesForClass(class_name))
        {
            const std::string role(required_role_view);
            if (role == "ctor")
            {
                continue;
            }
            std::string reason;
            UiCallable callable = TsUiRoleCallable(context, class_name, role, reason);
            if (callable.symbol.empty())
            {
                descriptor.unsupported.push_back(
                    UiUnsupported { .class_name = class_name, .role = role, .reason = reason });
                continue;
            }
            class_info.roles[role] = std::move(callable);
        }

        const std::map<std::string, std::vector<std::string>>::const_iterator constants_iter =
            CLASS_CONSTANTS.find(class_name);
        if (constants_iter != CLASS_CONSTANTS.end())
        {
            for (const std::string& constant_name: constants_iter->second)
            {
                if (emitted_constants.contains(constant_name))
                {
                    class_info.constants[constant_name] = constant_name;
                }
            }
        }

        descriptor.classes[class_name] = std::move(class_info);
    }

    const auto class_ctor = [&descriptor](const std::string& class_name) -> UiCallable
    {
        const std::map<std::string, UiClass>::const_iterator iter =
            descriptor.classes.find(class_name);
        return iter == descriptor.classes.end() ? UiCallable {} : iter->second.ctor;
    };
    const auto class_role = [&descriptor](const std::string& class_name,
                                          const std::string& role) -> UiCallable
    {
        const std::map<std::string, UiClass>::const_iterator iter =
            descriptor.classes.find(class_name);
        if (iter == descriptor.classes.end())
        {
            return UiCallable {};
        }
        const std::map<std::string, UiCallable>::const_iterator role_iter =
            iter->second.roles.find(role);
        return role_iter == iter->second.roles.end() ? UiCallable {} : role_iter->second;
    };

    // ---- sizers ----
    descriptor.sizers.wx_box_sizer.ctor = class_ctor("wxBoxSizer");
    descriptor.sizers.wx_box_sizer.add_window = class_role("wxBoxSizer", "add_window");
    descriptor.sizers.wx_box_sizer.add_sizer = class_role("wxBoxSizer", "add_sizer");
    descriptor.sizers.wx_box_sizer.add_spacer = class_role("wxBoxSizer", "add_spacer");
    MarkTsUiUnavailable(descriptor.sizers.wx_box_sizer.ctor, "no_method");
    MarkTsUiUnavailable(descriptor.sizers.wx_box_sizer.add_window, "no_method");
    MarkTsUiUnavailable(descriptor.sizers.wx_box_sizer.add_sizer, "no_method");
    MarkTsUiUnavailable(descriptor.sizers.wx_box_sizer.add_spacer, "no_method");

    descriptor.sizers.flags.ctor = class_ctor("wxSizerFlags");
    descriptor.sizers.flags.proportion = class_role("wxSizerFlags", "proportion");
    descriptor.sizers.flags.expand = class_role("wxSizerFlags", "expand");
    descriptor.sizers.flags.border = class_role("wxSizerFlags", "border");
    descriptor.sizers.flags.left = class_role("wxSizerFlags", "left");
    descriptor.sizers.flags.right = class_role("wxSizerFlags", "right");
    descriptor.sizers.flags.top = class_role("wxSizerFlags", "top");
    descriptor.sizers.flags.bottom = class_role("wxSizerFlags", "bottom");
    descriptor.sizers.flags.align_h = class_role("wxSizerFlags", "align_h");
    descriptor.sizers.flags.align_v = class_role("wxSizerFlags", "align_v");
    MarkTsUiUnavailable(descriptor.sizers.flags.ctor, "no_method");
    MarkTsUiUnavailable(descriptor.sizers.flags.proportion, "no_method");
    MarkTsUiUnavailable(descriptor.sizers.flags.expand, "no_method");
    MarkTsUiUnavailable(descriptor.sizers.flags.border, "no_method");
    MarkTsUiUnavailable(descriptor.sizers.flags.left, "no_method");
    MarkTsUiUnavailable(descriptor.sizers.flags.right, "no_method");
    MarkTsUiUnavailable(descriptor.sizers.flags.top, "no_method");
    MarkTsUiUnavailable(descriptor.sizers.flags.bottom, "no_method");
    MarkTsUiUnavailable(descriptor.sizers.flags.align_h, "no_method");
    MarkTsUiUnavailable(descriptor.sizers.flags.align_v, "no_method");

    // ---- events ----
    std::string bind_reason;
    descriptor.events.bind = TsUiRoleCallable(context, "wxEvtHandler", "bind", bind_reason);
    std::string bind_id_reason;
    descriptor.events.bind_id =
        TsUiRoleCallable(context, "wxEvtHandler", "bind_id", bind_id_reason);
    MarkTsUiUnavailable(descriptor.events.bind, bind_reason);
    MarkTsUiUnavailable(descriptor.events.bind_id, bind_id_reason);
    descriptor.events.handler_type = std::string(kTsEventHandlerType);

    // ---- bitmap ----
    std::string from_base64_reason;
    descriptor.bitmap.from_base64 =
        TsUiRoleCallable(context, "wxBitmap", "from_base64", from_base64_reason);
    std::string get_bitmap_reason;
    descriptor.bitmap.get_bitmap =
        TsUiRoleCallable(context, "wxStaticBitmap", "get_bitmap", get_bitmap_reason);
    std::string bitmap_delete_reason;
    descriptor.bitmap.delete_fn =
        TsUiRoleCallable(context, "wxBitmap", "delete", bitmap_delete_reason);
    MarkTsUiUnavailable(descriptor.bitmap.from_base64, from_base64_reason);
    MarkTsUiUnavailable(descriptor.bitmap.get_bitmap, get_bitmap_reason);
    MarkTsUiUnavailable(descriptor.bitmap.delete_fn, bitmap_delete_reason);

    // ---- font ----
    const FunctionDecl* const font_ctor = UiFindConstructor(parsed_ffi, "wxFont");
    if (font_ctor != nullptr)
    {
        const std::string font_owner =
            font_ctor->class_name.empty() ? std::string("wxFont") : font_ctor->class_name;
        descriptor.font.create.symbol = TsFactoryName(font_owner, *font_ctor);
        descriptor.font.create.idiom = "constructor";
        descriptor.font.create.returns = std::string("wxFont");
        descriptor.font.create.params = TsUiFactoryParams(*font_ctor);
    }
    std::string font_delete_reason;
    descriptor.font.delete_fn = TsUiRoleCallable(context, "wxFont", "delete", font_delete_reason);
    MarkTsUiUnavailable(descriptor.font.create, "no_method");
    MarkTsUiUnavailable(descriptor.font.delete_fn, font_delete_reason);

    // ---- std_buttons ----
    // The create callable is the wxDialog method the class ctor already resolved to.
    descriptor.std_buttons.create = class_ctor("wxStdDialogButtonSizer");
    descriptor.std_buttons.add_button = class_role("wxStdDialogButtonSizer", "add_button");
    descriptor.std_buttons.realize = class_role("wxStdDialogButtonSizer", "realize");
    MarkTsUiUnavailable(descriptor.std_buttons.create, "no_method");
    MarkTsUiUnavailable(descriptor.std_buttons.add_button, "no_method");
    MarkTsUiUnavailable(descriptor.std_buttons.realize, "no_method");

    // ---- app ----
    // The lifecycle layer is generated app output (kwxApp.ts), so the descriptor names the
    // symbols that file exports.
    descriptor.app.entry = "run";
    descriptor.app.entry_signature = "run(): number";
    descriptor.app.set_top_window.symbol = "setTopWindow";
    descriptor.app.set_top_window.idiom = "procedure";
    descriptor.app.set_top_window.params = { UiParam { .name = "window", .type = "Pointer" } };
    descriptor.app.emit_entry = true;

    return descriptor;
}

// Declared arities of every TypeScript member/function indexed from the generated output.
using TsDeclarationArities = std::unordered_map<std::string, std::unordered_set<std::size_t>>;

// Index just past the ')' that closes the '(' at open_index, or npos when unbalanced.
[[nodiscard]] static std::size_t TsSkipParentheses(const std::string& source,
                                                   std::size_t open_index)
{
    int depth = 0;
    for (std::size_t index = open_index; index < source.size(); ++index)
    {
        const char character = source[index];
        if (character == '(')
        {
            ++depth;
        }
        else if (character == ')')
        {
            --depth;
            if (depth == 0)
            {
                return index + 1;
            }
        }
    }
    return std::string::npos;
}

// Count the top-level comma-separated parameters between open_index and close_index.
[[nodiscard]] static std::size_t TsCountParameters(const std::string& source,
                                                   std::size_t open_index, std::size_t close_index)
{
    std::size_t count = 0;
    bool has_content = false;
    int depth = 0;
    for (std::size_t index = open_index + 1; index < close_index; ++index)
    {
        const char character = source[index];
        if (character == '(' || character == '[' || character == '{' || character == '<')
        {
            ++depth;
            has_content = true;
            continue;
        }
        if (character == ')' || character == ']' || character == '}' || character == '>')
        {
            --depth;
            continue;
        }
        if (depth == 0 && character == ',')
        {
            ++count;
            continue;
        }
        if (std::isspace(static_cast<unsigned char>(character)) == 0)
        {
            has_content = true;
        }
    }
    return has_content ? count + 1 : 0;
}

// Index every identifier that is followed by a parameter list in one TypeScript file.  A member
// access (`lib.symbols.Foo(...)`, `this.Foo(...)`) is a call site, not a declaration, and is
// skipped so a body cannot satisfy an entry by accident.
static void CollectTsDeclarations(const std::string& source, TsDeclarationArities& arities)
{
    std::size_t index = 0;
    while (index < source.size())
    {
        const char character = source[index];
        // Skip comments and string/template literals so an identifier inside them cannot
        // satisfy a descriptor entry.
        if (character == '/' && index + 1 < source.size() &&
            (source[index + 1] == '/' || source[index + 1] == '*'))
        {
            const bool line_comment = source[index + 1] == '/';
            index += 2;
            while (index < source.size())
            {
                if (line_comment && source[index] == '\n')
                {
                    break;
                }
                if (!line_comment && source[index] == '*' && index + 1 < source.size() &&
                    source[index + 1] == '/')
                {
                    index += 2;
                    break;
                }
                ++index;
            }
            continue;
        }
        if (character == '"' || character == '\'' || character == '`')
        {
            const char quote = character;
            ++index;
            while (index < source.size())
            {
                if (source[index] == '\\')
                {
                    index += 2;
                    continue;
                }
                if (source[index] == quote)
                {
                    ++index;
                    break;
                }
                ++index;
            }
            continue;
        }
        if (std::isalpha(static_cast<unsigned char>(character)) == 0 && character != '_' &&
            character != '$')
        {
            ++index;
            continue;
        }

        const std::size_t name_start = index;
        while (index < source.size() &&
               (std::isalnum(static_cast<unsigned char>(source[index])) != 0 ||
                source[index] == '_' || source[index] == '$'))
        {
            ++index;
        }
        const std::string name = source.substr(name_start, index - name_start);

        std::size_t before = name_start;
        while (before > 0 && std::isspace(static_cast<unsigned char>(source[before - 1])) != 0)
        {
            --before;
        }
        const bool is_member_access = before > 0 && source[before - 1] == '.';

        std::size_t cursor = index;
        while (cursor < source.size() &&
               std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
        {
            ++cursor;
        }
        if (cursor >= source.size() || source[cursor] != '(')
        {
            continue;
        }
        const std::size_t after_params = TsSkipParentheses(source, cursor);
        if (after_params == std::string::npos)
        {
            continue;
        }
        if (!is_member_access)
        {
            arities[name].insert(TsCountParameters(source, cursor, after_params));
        }
        index = after_params;
    }
}

// Every labelled callable a descriptor carries, using the labels check-ui reports so a MISMATCH
// line is directly comparable.
static void CollectTsUiCallables(const UiDescriptor& descriptor,
                                 std::vector<std::pair<std::string, const UiCallable*>>& out)
{
    const auto add_callable = [&out](const std::string& label, const UiCallable& callable)
    {
        out.emplace_back(label, &callable);
    };

    for (const auto& [class_name, class_info]: descriptor.classes)
    {
        add_callable(class_name + ".ctor", class_info.ctor);
        for (const auto& [role, callable]: class_info.roles)
        {
            add_callable(class_name + "." + role, callable);
        }
    }

    const UiSizerOps& sizer_ops = descriptor.sizers.wx_box_sizer;
    add_callable("sizers.wxBoxSizer.ctor", sizer_ops.ctor);
    add_callable("sizers.wxBoxSizer.add_window", sizer_ops.add_window);
    add_callable("sizers.wxBoxSizer.add_sizer", sizer_ops.add_sizer);
    add_callable("sizers.wxBoxSizer.add_spacer", sizer_ops.add_spacer);

    const UiFlags& flags = descriptor.sizers.flags;
    add_callable("sizers.flags.ctor", flags.ctor);
    add_callable("sizers.flags.proportion", flags.proportion);
    add_callable("sizers.flags.expand", flags.expand);
    add_callable("sizers.flags.border", flags.border);
    add_callable("sizers.flags.left", flags.left);
    add_callable("sizers.flags.right", flags.right);
    add_callable("sizers.flags.top", flags.top);
    add_callable("sizers.flags.bottom", flags.bottom);
    add_callable("sizers.flags.align_h", flags.align_h);
    add_callable("sizers.flags.align_v", flags.align_v);

    add_callable("events.bind", descriptor.events.bind);
    add_callable("events.bind_id", descriptor.events.bind_id);
    add_callable("bitmap.from_base64", descriptor.bitmap.from_base64);
    add_callable("bitmap.get_bitmap", descriptor.bitmap.get_bitmap);
    add_callable("bitmap.delete", descriptor.bitmap.delete_fn);
    add_callable("font.create", descriptor.font.create);
    add_callable("font.delete", descriptor.font.delete_fn);
    add_callable("std_buttons.create", descriptor.std_buttons.create);
    add_callable("std_buttons.add_button", descriptor.std_buttons.add_button);
    add_callable("std_buttons.realize", descriptor.std_buttons.realize);
    add_callable("app.set_top_window", descriptor.app.set_top_window);
}

std::vector<std::string> TypeScriptEmitter::VerifyUiDescriptor(const UiDescriptor& descriptor,
                                                               const fs::path& generated_dir) const
{
    // emit-ui hands this method an empty scratch directory and deletes it afterwards, so the
    // tree has to be regenerated from the model BuildUiDescriptor was called with; otherwise
    // no declared symbol would exist to compare against.  Nothing outside generated_dir is
    // touched, and files already there are only rewritten when they would change.
    if (m_ui_model.has_value())
    {
        GenerateInto(*m_ui_model, generated_dir);
    }

    // kwxApp.ts is app output, so GenerateInto (the API tree) does not write it, but the app
    // descriptor names setTopWindow, which only that file declares.
    GenerateAppFile(generated_dir);

    TsDeclarationArities arities;
    std::error_code exists_error;
    if (fs::exists(generated_dir, exists_error) && !exists_error)
    {
        for (const auto& entry: fs::recursive_directory_iterator(
                 generated_dir, fs::directory_options::skip_permission_denied))
        {
            std::error_code status_error;
            if (!entry.is_regular_file(status_error) || status_error)
            {
                continue;
            }
            const std::string extension = entry.path().extension().string();
            if (extension != ".ts" && extension != ".tsx")
            {
                // Non-TypeScript outputs (e.g. kwx_constants_table_gen.cpp) cannot declare a
                // callable; scanning them only lets an arity-0 prototype satisfy a call site.
                continue;
            }
            const std::ifstream input(entry.path(), std::ios::binary);
            if (!input.is_open())
            {
                continue;
            }
            std::ostringstream buffer;
            buffer << input.rdbuf();
            CollectTsDeclarations(buffer.str(), arities);
        }
    }

    std::vector<std::pair<std::string, const UiCallable*>> callables;
    CollectTsUiCallables(descriptor, callables);

    std::vector<std::string> mismatches;
    for (const auto& [label, callable]: callables)
    {
        if (callable->symbol.empty())
        {
            continue;
        }
        // Any generated declaration of the symbol with the recorded arity satisfies the entry:
        // the wrapper may live on a base class the generated class extends.
        const TsDeclarationArities::const_iterator arity_iter = arities.find(callable->symbol);
        if (arity_iter != arities.end() && arity_iter->second.contains(callable->params.size()))
        {
            continue;
        }
        mismatches.push_back("MISMATCH " + label + " " + callable->symbol);
    }
    return mismatches;
}

// -------------------------------------------------------------------------
// kwx_ffi_gen.ts — dlopen with all C symbols
// -------------------------------------------------------------------------

void TypeScriptEmitter::GenerateFfi(const ParsedFFI& ffi, const fs::path& out_dir)
{
    const fs::path file_path = out_dir / "kwx_ffi_gen.ts";
    ConditionalFileWriter output(file_path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + file_path.string());
        return;
    }

    WriteGeneratedHeader(output, "//");

    output << "import { dlopen } from \"kwx/platform\";\n\n";
    output << "export const lib = dlopen(\"" << EscapeTsString(ffi.lib_name) << "\", {\n";

    // Class methods
    std::unordered_set<std::string> emitted_symbols;
    size_t method_count = 0;
    size_t free_count = 0;
    for (const auto& cls: ffi.classes)
    {
        for (const auto& func: cls.methods)
        {
            if (!IsValidFunction(func))
            {
                continue;
            }
            const std::string func_name = CFuncName(func);
            if (!emitted_symbols.insert(func_name).second)
            {
                continue;
            }
            EmitSymbolDef(output, func);
            ++method_count;
        }
    }

    // Free functions
    for (const auto& func: ffi.free_functions)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        const std::string func_name = CFuncName(func);
        if (!emitted_symbols.insert(func_name).second)
        {
            continue;
        }
        EmitSymbolDef(output, func);
        ++free_count;
    }

    // Event accessor symbols (no parameters, return i32)
    for (const auto& event: ffi.events)
    {
        if (!emitted_symbols.insert(event.export_name).second)
        {
            continue;  // duplicate C export name
        }
        output << "  " << event.export_name << ": { parameters: [], result: \"i32\" },\n";
    }

    // Key accessor symbols (no parameters, return i32)
    for (const auto& key: ffi.keys)
    {
        if (!emitted_symbols.insert(key.export_name).second)
        {
            continue;  // duplicate C export name
        }
        output << "  " << key.export_name << ": { parameters: [], result: \"i32\" },\n";
    }

    // Constant accessor symbols (no parameters; result uses the mapped FFI type)
    for (const auto& cnst: ffi.constants)
    {
        if (!emitted_symbols.insert(cnst.export_name).second)
        {
            continue;  // duplicate C export name
        }
        output << "  " << cnst.export_name << ": { parameters: [], result: "
               << TsFFIReturnType(cnst.return_type, "", cnst.constant_name) << " },\n";
    }

    // Integer constant table accessors (always available — defined in the generated
    // kwx_constants_table_gen.cpp).
    if (emitted_symbols.insert("kwxConstants_IntCount").second)
    {
        output << "  kwxConstants_IntCount: { parameters: [], result: \"i32\" },\n";
    }
    if (emitted_symbols.insert("kwxConstants_IntTable").second)
    {
        output << "  kwxConstants_IntTable: { parameters: [], result: \"pointer\" },\n";
    }

    // Always-available kwxFFI symbols (string buffer utilities)
    if (emitted_symbols.insert("kwxUtf8Buffer_Create").second)
    {
        output << "  kwxUtf8Buffer_Create: { parameters: [\"pointer\"], result: \"pointer\" },\n";
    }
    if (emitted_symbols.insert("kwxUtf8Buffer_Data").second)
    {
        output << "  kwxUtf8Buffer_Data: { parameters: [\"pointer\"], result: \"pointer\" },\n";
    }
    if (emitted_symbols.insert("kwxUtf8Buffer_Delete").second)
    {
        output << "  kwxUtf8Buffer_Delete: { parameters: [\"pointer\"], result: \"void\" },\n";
    }

    output << "} as const);\n";

    std::println(stderr,
                 "  kwx_ffi_gen.ts:          {} class methods, {} free functions, "
                 "{} events, {} keys, {} constants",
                 method_count, free_count, ffi.events.size(), ffi.keys.size(),
                 ffi.constants.size());
}

// -------------------------------------------------------------------------
// kwx_helpers_gen.ts — wxString conversion utilities for generated code
// -------------------------------------------------------------------------

// The helper module imports the generated wxString wrapper, its UTF8 factory and its
// destructor.  Without all three the module (and the barrel that re-exports it) cannot
// compile, so only emit it when they exist.
[[nodiscard]] static bool HasWxStringHelpers(const ParsedFFI& ffi)
{
    const ClassInfo* wxstring_class = nullptr;
    for (const auto& cls: ffi.classes)
    {
        if (cls.name == "wxString")
        {
            wxstring_class = &cls;
            break;
        }
    }
    if (!wxstring_class)
    {
        return false;
    }
    bool has_factory = false;
    bool has_destructor = false;
    for (const auto& func: wxstring_class->methods)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        if (IsTrueDestructor(func))
        {
            // The helper module frees through the literal symbol wxString_Delete, so gate on
            // the destructor's actual C name rather than merely "a destructor exists".
            has_destructor = CFuncName(func) == "wxString_Delete";
        }
        else if (IsFactoryMethod(func))
        {
            has_factory = true;
        }
    }

    // readWxStringArray calls these two wxArrayString accessors by literal name.
    bool has_array_count = false;
    bool has_array_item = false;
    for (const auto& cls: ffi.classes)
    {
        for (const auto& func: cls.methods)
        {
            if (!IsValidFunction(func))
            {
                continue;
            }
            const std::string symbol = CFuncName(func);
            if (symbol == "wxArrayString_GetCount")
            {
                has_array_count = true;
            }
            else if (symbol == "wxArrayString_Item")
            {
                has_array_item = true;
            }
        }
    }

    return has_factory && has_destructor && has_array_count && has_array_item;
}

// One row per function kwx_helpers_gen.ts declares.  The anchor is the exact leading text of
// the declaration in the emitted module, which is what CheckLayerTable claims and what
// EndFile resolves to a 1-based line.
static const std::array<LayerFunctionSpec, 6> kHelpersLayer = { {
    { .name = "createWxString",
      .params = { "s: string" },
      .ret = "wxString",
      .summary = "create a wxString from a JS string",
      .anchor = "export function createWxString(" },
    { .name = "readWxString",
      .params = { "wxStrPtr: Pointer" },
      .ret = "string",
      .summary = "read a JS string from a wxString*; borrowed, do not free",
      .anchor = "export function readWxString(" },
    { .name = "readAndDeleteWxString",
      .params = { "wxStrPtr: Pointer" },
      .ret = "string",
      .summary = "read and delete a wxString* returned from a getter; consumes the pointer",
      .anchor = "export function readAndDeleteWxString(" },
    { .name = "withWxString",
      .params = { "text: string", "fn: (ptr: Pointer) => T" },
      .ret = "T",
      .summary = "borrow a wxString for one call; released on every exit path",
      .anchor = "export function withWxString<T>(" },
    { .name = "withWxStrings",
      .params = { "texts: readonly string[]", "fn: (ptrs: Pointer[]) => T" },
      .ret = "T",
      .summary = "borrow several wxStrings for one call; released in reverse order",
      .anchor = "export function withWxStrings<T>(" },
    { .name = "readWxStringArray",
      .params = { "ptr: Pointer" },
      .ret = "string[]",
      .summary = "read a wxArrayString* into a JS string array; every element is consumed",
      .anchor = "export function readWxStringArray(" },
} };

void TypeScriptEmitter::GenerateHelpers(const ParsedFFI& ffi, const fs::path& out_dir,
                                        SurfaceRecorder* recorder)
{
    if (!HasWxStringHelpers(ffi))
    {
        std::println(stderr, "  kwx_helpers_gen.ts:       skipped — no wrapped wxString with a "
                             "CreateUTF8 factory and destructor");
        return;
    }

    const fs::path file_path = out_dir / "kwx_helpers_gen.ts";
    ConditionalFileWriter output(file_path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + file_path.string());
        return;
    }

    const std::string module = R"TS(import { lib } from "./kwx_ffi_gen.ts";
import { pointerOf, readCString, Pointer } from "kwx/platform";
import { %%FACTORY%%, wxString } from "./wxString_gen.ts";

// --- Helper: create a wxString from a JS string ---
export function createWxString(s: string): wxString
{
    const buf = new TextEncoder().encode(s + "\0");
    const ptr = pointerOf(buf);
    const result = %%FACTORY%%(ptr);
    if (!result)
    {
        throw new Error(`Failed to create wxString for: ${s}`);
    }
    return result;
}

// --- Helper: read a JS string from a wxString* ---
export function readWxString(wxStrPtr: Pointer): string
{
    if (!wxStrPtr) return "";
    const buf = lib.symbols.kwxUtf8Buffer_Create(wxStrPtr);
    const data = lib.symbols.kwxUtf8Buffer_Data(buf);
    const result = data ? readCString(data) : "";
    lib.symbols.kwxUtf8Buffer_Delete(buf);
    return result;
}

// --- Helper: read and delete a wxString* returned from a getter ---
// The pointer is assumed to be owned by the caller and is consumed (freed) by this
// call.  Never pass a borrowed or const pointer, and never call it twice.
export function readAndDeleteWxString(wxStrPtr: Pointer): string
{
    if (!wxStrPtr) return "";
    const result = readWxString(wxStrPtr);
    lib.symbols.wxString_Delete(wxStrPtr);
    return result;
}

// --- Helper: borrow a wxString for one call; released on every exit path ---
// WARNING: the pointer is valid only inside fn. Do not store it.
export function withWxString<T>(text: string, fn: (ptr: Pointer) => T): T
{
    const ws = createWxString(text);
    try
    {
        return fn(ws.ptr);
    }
    finally
    {
        ws.Delete();
    }
}

// --- Helper: borrow several wxStrings for one call; released in reverse order ---
export function withWxStrings<T>(texts: readonly string[], fn: (ptrs: Pointer[]) => T): T
{
    const owned: wxString[] = [];
    try
    {
        for (const text of texts)
        {
            owned.push(createWxString(text));
        }
        return fn(owned.map((ws) => ws.ptr));
    }
    finally
    {
        for (let i = owned.length - 1; i >= 0; --i)
        {
            owned[i].Delete();
        }
    }
}

// --- Helper: read a wxArrayString* into a JS string array ---
// Every element wxArrayString_Item returns is a heap copy, so each is consumed.
export function readWxStringArray(ptr: Pointer): string[]
{
    if (!ptr) return [];
    const count = lib.symbols.wxArrayString_GetCount(ptr);
    const result: string[] = [];
    for (let i = 0; i < count; ++i)
    {
        result.push(readAndDeleteWxString(lib.symbols.wxArrayString_Item(ptr, i)));
    }
    return result;
}
)TS";

    // Derive the wxString UTF8 factory wrapper name (falls back to the first factory).
    std::string factory_name;
    for (const auto& cls: ffi.classes)
    {
        if (cls.name != "wxString")
        {
            continue;
        }
        for (const auto& func: cls.methods)
        {
            if (!IsValidFunction(func) || !IsFactoryMethod(func))
            {
                continue;
            }
            if (factory_name.empty())
            {
                factory_name = TsFactoryName("wxString", func);
            }
            if (func.method_name == "CreateUTF8")
            {
                factory_name = TsFactoryName("wxString", func);
                break;
            }
        }
    }

    std::string escaped_module = module;
    const std::string placeholder = "%%FACTORY%%";
    for (std::string::size_type pos = escaped_module.find(placeholder); pos != std::string::npos;
         pos = escaped_module.find(placeholder, pos + factory_name.size()))
    {
        escaped_module.replace(pos, placeholder.size(), factory_name);
    }
    // Assemble the finished bytes in memory so the recorder resolves anchors against exactly
    // what is written to disk; the stream contents are unchanged.
    std::ostringstream buffer;
    WriteGeneratedHeader(buffer, "//");
    buffer << escaped_module;
    const std::string full_text = buffer.str();
    output << full_text;

    if (recorder != nullptr)
    {
        recorder->BeginFile("kwx_helpers_gen.ts");
        recorder->SetHelperGroup(
            "wx/kwx_helpers_gen.ts",
            { "src/kwx_platform.ts is the hand-written host runtime (Pointer, dlopen, pointerOf, "
              "readCString, Callback, exit, platform); it is not kwxgen output." });
        std::ignore =
            CheckLayerTable(kHelpersLayer, full_text, kLayerPrefixes, "wx/kwx_helpers_gen.ts");
        for (const LayerFunctionSpec& row: kHelpersLayer)
        {
            recorder->AddHelper(SurfaceLayerItem { .name = std::string(row.name),
                                                   .params = row.params,
                                                   .ret = row.ret,
                                                   .summary = row.summary,
                                                   .anchor = std::string(row.anchor),
                                                   .owned = row.owned,
                                                   .dispose = row.dispose });
        }
        recorder->EndFile(full_text);
    }

    std::println(stderr, "  kwx_helpers_gen.ts:       wxString conversion helpers");
}

// -------------------------------------------------------------------------
// kwx_hook_signatures_gen.ts / kwx_hook_shapes_gen.ts
// -------------------------------------------------------------------------

// One C spelling a hook parameter crosses the ABI with, mapped onto the runtime's NativeType
// vocabulary (the quoted spelling a TypeScript declaration writes).  The mapping matches
// typescript_type_map.h, so a hook's marshalling hint cannot disagree with the function that
// installs it.  `known` is false for a spelling outside the crossing set; the caller then
// marks the hook unsupported and names its typedef.
struct HookNativeType
{
    std::string native;  // quoted NativeType: "\"pointer\"", "\"i64\"", ...
    bool known = true;
};

[[nodiscard]] static HookNativeType ToHookNativeType(const std::string& c_type)
{
    if (c_type == "void*" || c_type == "void**" || c_type == "char*" || c_type == "char**" ||
        c_type == "wxString*")
    {
        return HookNativeType { "\"pointer\"", true };
    }
    // A typed wx*/kwx* pointer crosses as an opaque handle.
    if (c_type.ends_with('*'))
    {
        return HookNativeType { "\"pointer\"", true };
    }
    if (c_type == "int" || c_type == "bool")
    {
        return HookNativeType { "\"i32\"", true };
    }
    if (c_type == "unsigned")
    {
        return HookNativeType { "\"u32\"", true };
    }
    if (c_type == "long")
    {
        return HookNativeType { "\"c_long\"", true };
    }
    if (c_type == "int64_t" || c_type == "intptr_t")
    {
        return HookNativeType { "\"i64\"", true };
    }
    if (c_type == "uint64_t")
    {
        return HookNativeType { "\"u64\"", true };
    }
    if (c_type == "uintptr_t" || c_type == "size_t")
    {
        return HookNativeType { "\"usize\"", true };
    }
    if (c_type == "double")
    {
        return HookNativeType { "\"f64\"", true };
    }
    if (c_type == "float")
    {
        return HookNativeType { "\"f32\"", true };
    }
    return HookNativeType { "\"i32\"", false };
}

// A deterministic, readable slug for one C spelling: pointer stars become `ptr` and every other
// non-identifier byte is dropped.  "void**" -> "voidptrptr", "int*" -> "intptr".
[[nodiscard]] static std::string HookTypeSlug(const std::string& c_type)
{
    std::string slug;
    for (const char character: c_type)
    {
        if (std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_')
        {
            slug += character;
        }
        else if (character == '*')
        {
            slug += "ptr";
        }
    }
    return slug;
}

// The stable id of a (result, parameters) shape.  It is a slug of the real C spelling list, not
// a letter code: `long` and `size_t` stay distinguishable, so two hooks can never be conflated
// because a single-letter table collapsed their widths.
[[nodiscard]] static std::string HookShapeId(const std::string& c_result,
                                             const std::vector<std::string>& c_parameters)
{
    std::string id = "kwx_hook_" + HookTypeSlug(c_result) + "__";
    if (c_parameters.empty())
    {
        id += "noargs";
        return id;
    }
    for (std::size_t index = 0; index < c_parameters.size(); ++index)
    {
        if (index > 0)
        {
            id += "_";
        }
        id += HookTypeSlug(c_parameters[index]);
    }
    return id;
}

// The `wx`/`kwx` twin of an exported class name (kwxTimer <-> wxTimer).  A few hooks export their
// result publisher only under the twin spelling even though the setter is on this one, so the
// publisher lookup has to consider both.
[[nodiscard]] static std::string TwinnedClassName(const std::string& class_name)
{
    if (class_name.starts_with("kwx"))
    {
        return "wx" + class_name.substr(3);
    }
    if (class_name.starts_with("wx"))
    {
        return "kwx" + class_name.substr(2);
    }
    return {};
}

// The result-publisher member that carries a hook's answer, or an empty string when the hook has
// none.  `setter` is the exported `SetOn<Hook>`; the preferred publisher is `Set<Hook>Result`.
// A family that funnels every hook's status through one member (wxAccessible and
// wxFontEnumerator both spell it `SetHookResult`) is recognised through that fallback, because
// those hooks genuinely do publish -- just not under a per-hook name.
[[nodiscard]] static std::string
    FindHookPublisher(const std::string& class_name, const std::string& setter,
                      const std::unordered_set<std::string>& exported_symbols)
{
    if (!setter.starts_with("SetOn"))
    {
        return {};
    }
    const std::string publisher_member = "Set" + setter.substr(5) + "Result";
    const std::string generic_member = "SetHookResult";
    const std::string owners[] = { class_name, TwinnedClassName(class_name) };
    for (const std::string& owner: owners)
    {
        if (owner.empty())
        {
            continue;
        }
        if (exported_symbols.contains(owner + "_" + publisher_member))
        {
            return publisher_member;
        }
    }
    for (const std::string& owner: owners)
    {
        if (owner.empty())
        {
            continue;
        }
        if (exported_symbols.contains(owner + "_" + generic_member))
        {
            return generic_member;
        }
    }
    return {};
}

void TypeScriptEmitter::GenerateHookSignatures(const ParsedFFI& ffi, const fs::path& out_dir,
                                               SurfaceRecorder* recorder)
{
    // A result publisher can live on any exported method, so the whole emitted symbol surface is
    // the reference the publisher lookup resolves against.
    std::unordered_set<std::string> exported_symbols;
    for (const ClassInfo& cls: ffi.classes)
    {
        for (const FunctionDecl& method: cls.methods)
        {
            if (IsValidFunction(method))
            {
                exported_symbols.insert(CFuncName(method));
            }
        }
    }
    for (const FunctionDecl& free_function: ffi.free_functions)
    {
        if (IsValidFunction(free_function))
        {
            exported_symbols.insert(CFuncName(free_function));
        }
    }

    // Distinct shapes, keyed by id so the table is emitted in a stable order.  The id is a slug
    // of the C spelling list, so a collision means two different shapes spelled the same way,
    // which cannot happen; keep the first record and never rewrite it.
    std::map<std::string, std::pair<std::string, std::vector<std::string>>> shapes;
    // Hooks grouped by class, each list sorted by setter for a deterministic file.
    std::map<std::string, std::vector<const HookSignature*>> hooks_by_class;
    for (const HookSignature& signature: ffi.hook_signatures)
    {
        shapes.try_emplace(HookShapeId(signature.c_result, signature.c_params),
                           std::pair<std::string, std::vector<std::string>>(signature.c_result,
                                                                            signature.c_params));
        hooks_by_class[signature.class_name].push_back(&signature);
    }

    std::size_t unsupported_count = 0;

    // --- kwx_hook_signatures_gen.ts --------------------------------------
    const fs::path signatures_path = out_dir / "kwx_hook_signatures_gen.ts";
    ConditionalFileWriter signatures_output(signatures_path);
    if (!signatures_output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + signatures_path.string());
        return;
    }
    WriteGeneratedHeader(signatures_output, "//");
    signatures_output
        << "// One declaration object per exported SetOn* hook.  `key` names a record in\n";
    signatures_output
        << "// kwxHookShapes (kwx_hook_shapes_gen.ts), whose real C spellings are what a thunk\n";
    signatures_output << "// is declared with; `parameters` is the runtime's marshalling "
                         "vocabulary for the same\n";
    signatures_output
        << "// list.  `result` is \"void\" because every thunk returns void: a hook that must\n";
    signatures_output
        << "// produce a value names its publisher in `publishes`.  A hook whose C typedef\n";
    signatures_output
        << "// returns a value the FFI implementation discards is also \"void\" -- nothing reads\n";
    signatures_output
        << "// it, so installing a void thunk cannot change behaviour.  A hook the runtime\n";
    signatures_output << "// cannot express is \"unsupported\" and must be rejected, never "
                         "silently installed.\n\n";

    if (recorder != nullptr)
    {
        recorder->BeginFile("kwx_hook_signatures_gen.ts");
    }

    for (auto& [class_name, class_hooks]: hooks_by_class)
    {
        std::ranges::sort(class_hooks,
                          [](const HookSignature* left, const HookSignature* right)
                          {
                              return left->setter < right->setter;
                          });

        signatures_output << "export const " << class_name << "_Hooks = {\n";
        for (const HookSignature* signature: class_hooks)
        {
            const std::string publisher =
                FindHookPublisher(class_name, signature->setter, exported_symbols);
            // A non-void C result is only a problem when the implementation actually reads it.
            // The FFI helpers that discard it (an exception hook called as
            // `m_on_fatal_exception_func(m_object);`) behave exactly like a void hook, so the
            // declaration stays installable and no `Set<Hook>Result` publisher is required.  A
            // result the implementation *does* read still needs one.
            const bool needs_value = signature->c_result != "void" && signature->result_used;
            std::string result_field = "void";
            if (!signature->supported)
            {
                result_field = "unsupported";
                ReportDiagnostic(DiagnosticSeverity::warning,
                                 "kwx_hook_signatures_gen.ts: " + signature->typedef_name + " (" +
                                     class_name + "_" + signature->setter +
                                     "): a parameter crosses outside the marshalling set; the "
                                     "hook is emitted unsupported");
            }
            else if (needs_value && publisher.empty())
            {
                result_field = "unsupported";
                ReportDiagnostic(DiagnosticSeverity::warning,
                                 "kwx_hook_signatures_gen.ts: " + signature->typedef_name + " (" +
                                     class_name + "_" + signature->setter + "): result '" +
                                     signature->c_result +
                                     "' has no Set<Hook>Result publisher; the hook is emitted "
                                     "unsupported");
            }
            if (result_field == "unsupported")
            {
                ++unsupported_count;
            }

            signatures_output << "  " << signature->setter << ": { key: \""
                              << HookShapeId(signature->c_result, signature->c_params)
                              << "\", parameters: [";
            for (std::size_t index = 0; index < signature->c_params.size(); ++index)
            {
                if (index > 0)
                {
                    signatures_output << ", ";
                }
                signatures_output << ToHookNativeType(signature->c_params[index]).native;
            }
            signatures_output << "], result: \"" << result_field << "\", publishes: \"" << publisher
                              << "\" },\n";
        }
        signatures_output << "} as const;\n\n";

        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = class_name + "_Hooks";
            item.usage = item.name;
            item.form = "const";
            item.type = "readonly hook declaration table";
            item.anchor = "export const " + item.name + " =";
            item.notes = { "generated in wx/kwx_hook_signatures_gen.ts" };
            recorder->AddConstant(std::move(item));
        }
    }

    if (recorder != nullptr)
    {
        recorder->EndFile(signatures_output.str());
    }

    // --- kwx_hook_shapes_gen.ts ------------------------------------------
    const fs::path shapes_path = out_dir / "kwx_hook_shapes_gen.ts";
    ConditionalFileWriter shapes_output(shapes_path);
    if (!shapes_output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + shapes_path.string());
        return;
    }
    WriteGeneratedHeader(shapes_output, "//");
    shapes_output
        << "// One record per distinct (result, parameters) pair a SetOn* hook declares.  The C\n";
    shapes_output
        << "// spellings are authoritative: a thunk is declared with them, so `long` (32-bit on\n";
    shapes_output
        << "// Win64, 64-bit on Linux) and `size_t` (64-bit) keep their real width.  The key is\n";
    shapes_output << "// a deterministic slug of that list, never a one-letter code.\n\n";

    if (recorder != nullptr)
    {
        recorder->BeginFile("kwx_hook_shapes_gen.ts");
    }

    shapes_output << "export const kwxHookShapes = {\n";
    for (const auto& [shape_id, shape]: shapes)
    {
        shapes_output << "  \"" << shape_id << "\": { cResult: \"" << shape.first
                      << "\", cParameters: [";
        for (std::size_t index = 0; index < shape.second.size(); ++index)
        {
            if (index > 0)
            {
                shapes_output << ", ";
            }
            shapes_output << "\"" << shape.second[index] << "\"";
        }
        shapes_output << "] },\n";
    }
    shapes_output << "} as const;\n";

    if (recorder != nullptr)
    {
        SurfaceItem item;
        item.name = "kwxHookShapes";
        item.usage = item.name;
        item.form = "const";
        item.type = "readonly hook shape table";
        item.anchor = "export const kwxHookShapes =";
        item.notes = { "generated in wx/kwx_hook_shapes_gen.ts" };
        recorder->AddConstant(std::move(item));
        recorder->EndFile(shapes_output.str());
    }

    std::println(stderr,
                 "  kwx_hook_signatures_gen.ts: {:L} hooks in {:L} classes ({:L} unsupported)",
                 ffi.hook_signatures.size(), hooks_by_class.size(), unsupported_count);
    std::println(stderr, "  kwx_hook_shapes_gen.ts:  {:L} shapes", shapes.size());
}

// -------------------------------------------------------------------------
// kwx_constants_gen.ts — table-backed constants, events, and keys
// -------------------------------------------------------------------------

void TypeScriptEmitter::GenerateConstants(const ParsedFFI& ffi, const fs::path& out_dir,
                                          SurfaceRecorder* recorder)
{
    const fs::path file_path = out_dir / "kwx_constants_gen.ts";
    ConditionalFileWriter output(file_path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + file_path.string());
        return;
    }

    if (recorder != nullptr)
    {
        recorder->BeginFile("kwx_constants_gen.ts");
        recorder->SetGroupFile("events", "kwx_constants_gen.ts");
        recorder->SetGroupFile("keys", "kwx_constants_gen.ts");
        recorder->SetGroupFile("constants", "kwx_constants_gen.ts");
    }

    WriteGeneratedHeader(output, "//");

    std::ostringstream body;

    const std::vector<ConstTableEntry> table = BuildIntConstantTable(ffi);

    // Integer constants are read from a single generated C table (lazily filled) rather
    // than issuing one eager FFI accessor call per constant.
    body << "const _intCount = lib.symbols.kwxConstants_IntCount() as number;\n";
    body << "const _intTable = lib.symbols.kwxConstants_IntTable() as Pointer;\n";
    body << "const _ints = new Int32Array(\n";
    body << "    arrayBufferView(_intTable!, _intCount * 4)\n";
    body << ");\n\n";

    // Index each table entry by the name the shared builder assigned it, so the emitted
    // _ints[N] index cannot drift from kwx_constants_table_gen.cpp.
    std::unordered_map<std::string, std::size_t> int_index_by_name;
    int_index_by_name.reserve(table.size());
    for (std::size_t table_index = 0; table_index < table.size(); ++table_index)
    {
        int_index_by_name.emplace(table[table_index].ts_name, table_index);
    }

    // Events
    if (!ffi.events.empty())
    {
        body << "// Events\n";
        std::vector<EventDecl> sorted_events = ffi.events;
        std::ranges::stable_sort(sorted_events, {}, &EventDecl::event_name);

        std::string last_event;
        for (const auto& event: sorted_events)
        {
            if (event.event_name == last_event)
            {
                continue;
            }
            last_event = event.event_name;
            body << "export const " << TsEscapeName(event.event_name) << ": number = _ints["
                 << std::to_string(int_index_by_name.at(event.event_name)) << "];\n";
            if (recorder != nullptr)
            {
                SurfaceItem item;
                item.name = TsEscapeName(event.event_name);
                item.usage = item.name;
                item.form = "const";
                item.type = "int";
                item.anchor = "export const " + item.name + ":";
                recorder->AddEvent(std::move(item));
            }
        }
        body << "\n";
    }

    // Keys
    if (!ffi.keys.empty())
    {
        body << "// Keys\n";
        std::vector<KeyDecl> sorted_keys = ffi.keys;
        std::ranges::stable_sort(sorted_keys, {}, &KeyDecl::key_name);
        std::set<std::string> seen_keys;
        for (const auto& key: sorted_keys)
        {
            if (!seen_keys.insert(key.key_name).second)
            {
                continue;  // duplicate name
            }
            body << "export const " << TsEscapeName(key.key_name) << ": number = _ints["
                 << std::to_string(int_index_by_name.at(key.key_name)) << "];\n";
            if (recorder != nullptr)
            {
                SurfaceItem item;
                item.name = TsEscapeName(key.key_name);
                item.usage = item.name;
                item.form = "const";
                item.type = "int";
                item.anchor = "export const " + item.name + ":";
                recorder->AddKey(std::move(item));
            }
        }
        body << "\n";
    }

    // General constants
    if (!ffi.constants.empty())
    {
        body << "// Constants\n";
        std::vector<ConstantDecl> sorted_consts = ffi.constants;
        std::ranges::stable_sort(sorted_consts, {}, &ConstantDecl::constant_name);
        std::set<std::string> seen_consts;
        for (const auto& cnst: sorted_consts)
        {
            if (!seen_consts.insert(cnst.constant_name).second)
            {
                continue;  // duplicate name
            }
            const bool is_ptr = cnst.return_type.contains('*');
            if (recorder != nullptr)
            {
                SurfaceItem item;
                item.name = TsEscapeName(cnst.constant_name);
                item.usage = item.name;
                item.form = "const";
                item.anchor = "export const " + item.name + ":";
                if (cnst.return_type == "wxString*")
                {
                    item.type = "string";
                }
                else if (is_ptr)
                {
                    item.type = "Pointer";
                }
                else if (IsIntegerConstType(cnst.return_type))
                {
                    item.type = "number";
                    const std::unordered_map<std::string, long long>::const_iterator value_iter =
                        ffi.constant_values.find(cnst.constant_name);
                    if (value_iter != ffi.constant_values.end())
                    {
                        item.value = value_iter->second;
                    }
                }
                else
                {
                    item.anchor.clear();  // unsupported type: nothing is written
                }
                if (!item.anchor.empty())
                {
                    recorder->AddConstant(std::move(item));
                }
            }
            if (cnst.return_type == "wxString*")
            {
                if (HasWxStringHelpers(ffi))
                {
                    // The accessor allocates a wxString the caller owns; readAndDeleteWxString
                    // reads it and releases the allocation.
                    body << "export const " << TsEscapeName(cnst.constant_name)
                         << ": string = readAndDeleteWxString(lib.symbols." << cnst.export_name
                         << "() as Pointer);\n";
                }
                else
                {
                    ReportDiagnostic(DiagnosticSeverity::warning,
                                     "kwx_constants_gen.ts: no wxString helpers for " +
                                         cnst.constant_name + " — emitted as raw Pointer");
                    body << "export const " << TsEscapeName(cnst.constant_name)
                         << ": Pointer = lib.symbols." << cnst.export_name << "() as Pointer;\n";
                }
            }
            else if (is_ptr)
            {
                body << "export const " << TsEscapeName(cnst.constant_name)
                     << ": Pointer = lib.symbols." << cnst.export_name << "() as Pointer;\n";
            }
            else if (IsIntegerConstType(cnst.return_type))
            {
                body << "export const " << TsEscapeName(cnst.constant_name) << ": number = _ints["
                     << std::to_string(int_index_by_name.at(cnst.constant_name)) << "];\n";
            }
            // Else: unsupported return type — reported by BuildIntConstantTable, skipped here
        }
    }

    // Enumeration values the C surface accepts as a plain integer and exports no accessor for.
    // They are written as literals so the generated int table (compiled into kwxFFI) is
    // unchanged by this addition.
    const std::vector<EnumConstant> enum_constants = CollectEnumConstants(ffi);
    if (!enum_constants.empty())
    {
        body << "\n// Enumeration values accepted as plain integers by the C surface.\n";
        for (const EnumConstant& enum_constant: enum_constants)
        {
            const std::string enum_name(enum_constant.name);
            body << "export const " << enum_name << ": number = " << enum_constant.value << ";\n";
            if (recorder != nullptr)
            {
                SurfaceItem item;
                item.name = enum_name;
                item.usage = enum_name;
                item.form = "const";
                item.type = "number";
                item.value = enum_constant.value;
                item.anchor = "export const " + enum_name + ":";
                recorder->AddConstant(std::move(item));
            }
        }
    }

    const std::string body_str = body.str();
    output << "import { lib } from \"./kwx_ffi_gen.ts\";\n";
    // kwx_helpers_gen.ts is only written when HasWxStringHelpers() holds; importing it
    // unconditionally would leave an unresolved module (TS2307).
    if (HasWxStringHelpers(ffi))
    {
        if (body_str.find("readAndDeleteWxString") != std::string::npos)
        {
            output << "import { readAndDeleteWxString } from \"./kwx_helpers_gen.ts\";\n";
        }
        if (body_str.find("createWxString(") != std::string::npos)
        {
            output << "import { createWxString } from \"./kwx_helpers_gen.ts\";\n";
        }
    }
    output << "import { arrayBufferView";
    if (body_str.find("Pointer") != std::string::npos)
    {
        output << ", Pointer";
    }
    output << " } from \"kwx/platform\";\n\n";
    output << body_str;

    if (recorder != nullptr)
    {
        recorder->EndFile(output.str());
    }

    std::println(stderr,
                 "  kwx_constants_gen.ts:    {} events, {} keys, {} constants, "
                 "{} in int table",
                 ffi.events.size(), ffi.keys.size(), ffi.constants.size() + enum_constants.size(),
                 table.size());
}

// -------------------------------------------------------------------------
// kwx_constants_table_gen.cpp — the integer constant table (C side)
// -------------------------------------------------------------------------

// Emits the C translation unit that exposes the integer-valued events, keys and
// constants through a single lazily-filled int array.  Declarations are written as
// bare `extern "C" int name();` prototypes (the events/keys/constants headers are not
// included: events/keys declare C++ linkage and some constants have no prototype).
void TypeScriptEmitter::GenerateConstantsTableC(const ParsedFFI& ffi, const fs::path& out_dir)
{
    const fs::path file_path = out_dir / "kwx_constants_table_gen.cpp";
    ConditionalFileWriter output(file_path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + file_path.string());
        return;
    }

    const std::vector<ConstTableEntry> table = BuildIntConstantTable(ffi);

    output << "// Generated by kwxgen -- do not edit\n";
    output << "#include \"kwx_def.h\"\n";
    output << "#include <cstddef>\n";
    output << "#include <mutex>\n\n";

    output << "extern \"C\"\n{\n";

    // One declaration per distinct (C export name, C return type) pair, in table order.
    std::set<std::pair<std::string, std::string>> declared;
    for (const auto& entry: table)
    {
        if (!declared.insert({ entry.c_name, entry.c_type }).second)
        {
            continue;
        }
        output << "    " << entry.c_type << " " << entry.c_name << "();\n";
    }
    output << "\n";

    // Cast to a plain decimal string — the output stream may carry a locale that
    // inserts thousands separators, which would corrupt the generated C.
    const std::string table_size = std::to_string(table.size());

    if (table.empty())
    {
        output << "    static int s_values[1];\n";
    }
    else
    {
        output << "    static int s_values[" << table_size << "];\n";
    }
    output << "    static std::once_flag s_once;\n\n";

    output << "    WXFFI_EXPORT(int, kwxConstants_IntCount)()\n    {\n";
    output << "        return " << table_size << ";\n";
    output << "    }\n\n";

    output << "    WXFFI_EXPORT(const int*, kwxConstants_IntTable)()\n    {\n";
    output << "        std::call_once(s_once,\n";
    output << "                       []\n";
    output << "                       {\n";
    if (!table.empty())
    {
        output << "                           int i = 0;\n";
        for (const auto& entry: table)
        {
            output << "                           s_values[i++] = " << entry.c_name << "();\n";
        }
    }
    output << "                       });\n";
    output << "        return s_values;\n";
    output << "    }\n\n";

    // Name table: one entry per value, in the same order and cardinality so callers can
    // pair kwxConstants_IntTable()[i] with kwxConstants_NameTable()[i].
    if (table.empty())
    {
        output << "    WXFFI_EXPORT(const char* const*, kwxConstants_NameTable)()\n    {\n";
        output << "        static const char* const s_names[1] = { nullptr };\n";
        output << "        return s_names;\n";
        output << "    }\n";
    }
    else
    {
        output << "    WXFFI_EXPORT(const char* const*, kwxConstants_NameTable)()\n    {\n";
        output << "        static const char* const s_names[" << table_size << "] = {\n";
        for (const auto& entry: table)
        {
            output << "            \"" << entry.ts_name << "\",\n";
        }
        output << "        };\n";
        output << "        return s_names;\n";
        output << "    }\n";
    }

    output << "}\n";

    std::println(stderr, "  kwx_constants_table_gen.cpp: {} table entries", table.size());
}

// -------------------------------------------------------------------------
// kwx_free_functions_gen.ts — free-function wrappers
// -------------------------------------------------------------------------

void TypeScriptEmitter::GenerateFreeFunctions(const ParsedFFI& ffi, const fs::path& out_dir,
                                              SurfaceRecorder* recorder)
{
    std::set<std::string> emitted_free_names;

    if (!HasModuleLevelFunctions(ffi))
    {
        return;
    }

    const fs::path file_path = out_dir / "kwx_free_functions_gen.ts";
    ConditionalFileWriter output(file_path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + file_path.string());
        return;
    }

    if (recorder != nullptr)
    {
        recorder->BeginFile("kwx_free_functions_gen.ts");
        recorder->SetFreeFile("kwx_free_functions_gen.ts");
    }

    WriteGeneratedHeader(output, "//");

    // Owned returns from free/static functions need the same wrapper classes the
    // per-class files emit, so build the emitted-class set the same way.
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi);

    std::ostringstream body;
    std::set<std::string> return_imports;
    size_t func_count = 0;
    size_t free_func_count = 0;
    for (const auto& func: ffi.free_functions)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }

        const std::string func_name = CFuncName(func);
        // Two declarations can map to the same exported identifier; emitting both would be a
        // duplicate declaration (TS2393) and an ambiguous barrel export.
        const std::string free_export_name = TsEscapeName(func.method_name);
        if (!emitted_free_names.insert(free_export_name).second)
        {
            ReportDiagnostic(DiagnosticSeverity::warning,
                             "free function " + free_export_name + " (C symbol " + func_name +
                                 ") duplicates an earlier export — skipped");
            continue;
        }
        // Free functions have no enclosing class, so the factory path never applies.
        const std::string ret_type = WrapReturnType(func, "", wrapped_classes);
        if (func.returns_owned && IsWrappedClassReturn(func, wrapped_classes))
        {
            return_imports.insert(func.return_arg);
        }

        // Build visible parameters
        std::vector<WrapParam> wrap_params;
        for (const auto& param: func.params)
        {
            const std::vector<WrapParam> params = BuildWrapParams(param);
            wrap_params.insert(wrap_params.end(), params.begin(), params.end());
        }

        body << "export function " << free_export_name << "(";
        bool first = true;
        for (const auto& wpar: wrap_params)
        {
            if (wpar.is_self)
            {
                continue;
            }
            if (!first)
            {
                body << ", ";
            }
            body << wpar.name << ": " << wpar.ts_type;
            first = false;
        }
        body << "): " << ret_type << " {\n";
        const EmittedCall call = BuildWrapParamCall(func_name, wrap_params);
        EmitCallBody(body, func, "", call, wrapped_classes, "    ");

        body << "}\n\n";
        ++func_count;
        ++free_func_count;

        if (recorder != nullptr)
        {
            SurfaceFreeFunction record;
            record.name = TsEscapeName(func.method_name);
            for (const WrapParam& wpar: wrap_params)
            {
                if (wpar.is_self)
                {
                    continue;
                }
                record.params.push_back(wpar.name + ": " + wpar.ts_type);
            }
            record.ret = ret_type;
            record.owned = IsOwningWrappedReturn(func);
            if (record.owned)
            {
                record.dispose = IsOwnedWxStringReturn(func) ? "readAndDeleteWxString" : "delete";
            }
            record.anchor = "export function " + record.name + "(";
            if (ret_type.find("| null") != std::string::npos)
            {
                record.failure = "nil";
            }
            recorder->AddFree(std::move(record));
        }
    }

    // Functions declared inside a class block without a receiver are static in wxWidgets, so
    // they are emitted at module scope as <Class>_<Method> instead of instance methods.
    std::set<std::string> emitted_static_names;
    for (const auto& cls: ffi.classes)
    {
        for (const auto& func: cls.methods)
        {
            if (!IsValidFunction(func) || !IsStaticClassFunction(func, cls))
            {
                continue;
            }

            const std::string export_name = cls.name + "_" + TsEscapeName(func.method_name);
            if (!emitted_static_names.insert(export_name).second)
            {
                ReportDiagnostic(DiagnosticSeverity::warning,
                                 cls.name + ": dropping duplicate static " + export_name +
                                     " (C symbol " + CFuncName(func) + ")");
                continue;
            }

            const std::string func_name = CFuncName(func);
            // No enclosing class, so the factory path of WrapReturnType must never trigger.
            const std::string ret_type = WrapReturnType(func, "", wrapped_classes);
            if (func.returns_owned && IsWrappedClassReturn(func, wrapped_classes))
            {
                return_imports.insert(func.return_arg);
            }

            std::vector<WrapParam> wrap_params;
            for (const auto& param: func.params)
            {
                const std::vector<WrapParam> params = BuildWrapParams(param);
                wrap_params.insert(wrap_params.end(), params.begin(), params.end());
            }

            body << "export function " << export_name << "(";
            bool first = true;
            for (const auto& wpar: wrap_params)
            {
                if (wpar.is_self)
                {
                    continue;
                }
                if (!first)
                {
                    body << ", ";
                }
                body << wpar.name << ": " << wpar.ts_type;
                first = false;
            }
            body << "): " << ret_type << " {\n";

            const EmittedCall call = BuildWrapParamCall(func_name, wrap_params);
            EmitCallBody(body, func, "", call, wrapped_classes, "    ");

            body << "}\n\n";
            ++func_count;

            if (recorder != nullptr)
            {
                SurfaceFreeFunction record;
                record.name = export_name;
                for (const WrapParam& wpar: wrap_params)
                {
                    if (wpar.is_self)
                    {
                        continue;
                    }
                    record.params.push_back(wpar.name + ": " + wpar.ts_type);
                }
                record.ret = ret_type;
                record.owned = IsOwningWrappedReturn(func);
                if (record.owned)
                {
                    record.dispose =
                        IsOwnedWxStringReturn(func) ? "readAndDeleteWxString" : "delete";
                }
                record.anchor = "export function " + export_name + "(";
                if (ret_type.find("| null") != std::string::npos)
                {
                    record.failure = "nil";
                }
                recorder->AddFree(std::move(record));
            }
        }
    }

    const std::string body_str = body.str();
    output << "import { lib } from \"./kwx_ffi_gen.ts\";\n";
    if (body_str.find("createWxString(") != std::string::npos)
    {
        output << "import { createWxString } from \"./kwx_helpers_gen.ts\";\n";
    }
    if (body_str.find("Pointer") != std::string::npos)
    {
        output << "import { Pointer } from \"kwx/platform\";\n";
    }
    for (const std::string& imported_class: return_imports)
    {
        output << "import { " << imported_class << " } from \"" << TsClassImportPath(imported_class)
               << "\";\n";
    }
    output << "\n";
    output << body_str;

    if (recorder != nullptr)
    {
        recorder->EndFile(output.str());
    }

    std::println(stderr,
                 "  kwx_free_functions_gen.ts: {} free functions, {} static class functions",
                 free_func_count, func_count - free_func_count);
}

// -------------------------------------------------------------------------
// wx{Class}_gen.ts — per-class TypeScript wrapper
// -------------------------------------------------------------------------

void TypeScriptEmitter::EmitClassFile(
    std::ostream& output, const ClassInfo& cls, const ParsedFFI& ffi,
    const std::unordered_map<std::string, const ClassInfo*>& class_index,
    const std::unordered_set<std::string>& wrapped_classes, SurfaceRecorder* recorder)
{
    // The import block at the end of this function consumes this per-file state.
    s_registry_return_types.clear();
    s_inherited_return_types.clear();
    s_uses_class_registry = false;

    std::string dispose_name;

    // Find the nearest wrapped ancestor for extends-based inheritance.
    const std::string parent_name = FindTsWrappedParent(cls.name, ffi, wrapped_classes);
    const AncestorMembers ancestors =
        CollectAncestorMembers(cls.name, ffi, wrapped_classes, class_index);

    WriteGeneratedHeader(output, "//");

    std::ostringstream body;
    body << "export class " << cls.name;
    if (!parent_name.empty())
    {
        body << " extends " << parent_name;
    }
    body << " {\n";
    if (parent_name.empty())
    {
        // Root class (no wrapped parent) — own the pointer field.
        body << "  protected readonly _ptr: Pointer;\n";
        body << "  protected _borrowed: boolean = false;\n";
        body << "  protected _disposed: boolean = false;\n\n";
        body << "  constructor(ptr: Pointer, borrowed: boolean = false) {\n";
        body << "    this._ptr = ptr;\n";
        body << "    this._borrowed = borrowed;\n";
        body << "  }\n\n";
    }
    body << "  /** Returns the underlying native pointer. */\n";
    body << "  " << (ancestors.has_ptr ? "override " : "") << "get ptr(): Pointer {\n";
    body << "    return this._ptr;\n";
    body << "  }\n\n";

    // --- Destructor ---
    for (const auto& func: cls.methods)
    {
        if (!IsValidFunction(func) || !IsTrueDestructor(func))
        {
            continue;
        }

        const std::string func_name = CFuncName(func);
        const std::string override_prefix = ancestors.has_delete ? "override " : "";
        dispose_name = "Delete";

        body << "  " << override_prefix << "Delete(): void {\n";
        body << "    if (this._disposed || this._borrowed) return;\n";
        body << "    this._disposed = true;\n";
        body << "    lib.symbols." << func_name << "(this._ptr);\n";
        body << "  }\n\n";
        body << "  " << override_prefix << "[Symbol.dispose](): void {\n";
        body << "    this.Delete();\n";
        body << "  }\n\n";
        break;
    }

    // --- Regular methods ---
    // Classes named by an emitted return type must be imported at the top of the file.
    // Both the method wrappers here and the factories below append to this set.
    std::set<std::string> return_imports;
    std::set<std::string> emitted_instance_names;
    // Signatures already emitted under each member name.  The FFI corpus declares some methods
    // twice under two C-symbol spellings with an identical visible signature; those duplicates
    // are harmless and dropped silently, while a duplicate with a different signature is a
    // genuinely lost overload and still reports a warning.
    std::unordered_map<std::string, std::vector<AncestorMemberInfo>> emitted_signatures;
    for (const auto& func: cls.methods)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        // Skip constructors (emitted below as module-level factory functions)
        if (IsFactoryMethod(func))
        {
            continue;
        }
        // Skip the true destructor (emitted above)
        if (IsTrueDestructor(func))
        {
            continue;
        }
        // Skip statics (emitted at module scope in kwx_free_functions_gen.ts)
        if (IsStaticClassFunction(func, cls))
        {
            continue;
        }

        const std::string method_name = TsMethodName(cls.name, func);
        if (emitted_instance_names.contains(method_name))
        {
            const std::unordered_map<std::string, std::vector<AncestorMemberInfo>>::const_iterator
                recorded = emitted_signatures.find(method_name);
            if (recorded != emitted_signatures.end())
            {
                const AncestorMemberInfo signature =
                    BuildAncestorMemberInfo(func, cls.name, wrapped_classes);
                if (std::ranges::any_of(recorded->second,
                                        [&signature](const AncestorMemberInfo& existing)
                                        {
                                            return IsSameSignature(existing, signature);
                                        }))
                {
                    continue;  // duplicate with the same visible signature
                }
            }
            ReportDiagnostic(DiagnosticSeverity::warning,
                             cls.name + ": dropping duplicate method " + method_name +
                                 " (C symbol " + CFuncName(func) + ")");
            continue;  // skip duplicate overload
        }
        const std::string emitted_name =
            EmitInstanceMethod(body, ancestors, cls.name, func, emitted_instance_names,
                               wrapped_classes, recorder, cls.name);
        emitted_instance_names.insert(emitted_name);
        emitted_signatures[emitted_name].push_back(
            BuildAncestorMemberInfo(func, cls.name, wrapped_classes));
        if (IsWrappedClassReturn(func, wrapped_classes) &&
            !IsDeniedWrappedReturn(cls.name, func.return_arg))
        {
            return_imports.insert(func.return_arg);
        }
    }

    // --- Mixin methods ---
    // A consumer class (e.g. wxTextCtrl) declares part of its API against a mixin class
    // (e.g. wxTextEntry).  Re-emit the mixin's non-factory, non-destructor methods here
    // so the consumer exposes them, calling the mixin class's C symbols with the
    // consumer's this._ptr.
    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        ffi.mixin_map.find(cls.name);
    if (mixin_iter != ffi.mixin_map.end())
    {
        for (const std::string& mixin_name: mixin_iter->second)
        {
            const std::unordered_map<std::string, const ClassInfo*>::const_iterator mixin_found =
                class_index.find(mixin_name);
            const ClassInfo* const mixin_class =
                mixin_found != class_index.end() ? mixin_found->second : nullptr;
            if (!mixin_class)
            {
                continue;
            }
            for (const auto& func: mixin_class->methods)
            {
                if (!IsValidFunction(func) || IsFactoryMethod(func) || IsTrueDestructor(func) ||
                    IsStaticClassFunction(func, *mixin_class))
                {
                    continue;
                }
                const std::string mixin_member_name = TsMethodName(mixin_name, func);
                if (ancestors.instance_names.contains(mixin_member_name))
                {
                    // A wrapped ancestor already exposes this member; re-emitting it here
                    // would produce a duplicate member (TS4114) or a signature clash (TS2416).
                    continue;
                }
                if (emitted_instance_names.contains(mixin_member_name))
                {
                    continue;  // consumer already exposes this name
                }
                const std::string emitted_name =
                    EmitInstanceMethod(body, ancestors, mixin_name, func, emitted_instance_names,
                                       wrapped_classes, recorder, cls.name);
                emitted_instance_names.insert(emitted_name);
                emitted_signatures[emitted_name].push_back(
                    BuildAncestorMemberInfo(func, mixin_name, wrapped_classes));
                if (IsWrappedClassReturn(func, wrapped_classes) &&
                    !IsDeniedWrappedReturn(mixin_name, func.return_arg))
                {
                    return_imports.insert(func.return_arg);
                }
            }
        }
    }

    body << "}\n";

    // --- Constructors as module-level factory functions ---
    // Static factories cannot be inherited: TypeScript requires every derived static
    // member to be assignable to the ancestor's static side (TS2417), which is
    // impossible when each class declares a different Create() signature.
    std::set<std::string> emitted_factory_names;
    for (const auto& func: cls.methods)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        if (!IsFactoryMethod(func))
        {
            continue;
        }

        const std::string factory_name = TsFactoryName(cls.name, func);
        if (!emitted_factory_names.insert(factory_name).second)
        {
            ReportDiagnostic(DiagnosticSeverity::warning,
                             cls.name + ": dropping duplicate factory " + factory_name +
                                 " (C symbol " + CFuncName(func) + ")");
            continue;  // skip duplicate overload
        }

        const std::string func_name = CFuncName(func);
        const std::string ret_type = WrapReturnType(func, cls.name, wrapped_classes);

        // A factory may construct a different generated class; that name must be imported
        // or the emitted identifier is unresolved (TS2552).
        const std::string created_class = EffectiveFactoryClass(func, cls.name, wrapped_classes);
        if (created_class != cls.name && created_class != parent_name)
        {
            return_imports.insert(created_class);
        }

        std::vector<WrapParam> wrap_params;
        for (const auto& param: func.params)
        {
            const std::vector<WrapParam> params = BuildWrapParams(param);
            wrap_params.insert(wrap_params.end(), params.begin(), params.end());
        }
        body << "\nexport function " << factory_name << "(";
        bool first = true;
        for (const auto& wpar: wrap_params)
        {
            if (wpar.is_self)
            {
                continue;
            }
            if (!first)
            {
                body << ", ";
            }
            body << wpar.name << ": " << wpar.ts_type;
            first = false;
        }
        body << "): " << ret_type << " {\n";

        if (recorder != nullptr)
        {
            SurfaceMethod record;
            record.name = factory_name;
            record.kind = "function";
            for (const WrapParam& wpar: wrap_params)
            {
                if (wpar.is_self)
                {
                    continue;
                }
                record.params.push_back(wpar.name + ": " + wpar.ts_type);
            }
            record.ret = ret_type;
            record.anchor = "export function " + factory_name + "(";
            record.owned = true;
            recorder->AddCtor(cls.name, std::move(record));
        }

        const EmittedCall call = BuildWrapParamCall(func_name, wrap_params);
        EmitCallBody(body, func, cls.name, call, wrapped_classes, "    ");

        body << "}\n";
    }

    // Non-owning factory: the pointer belongs to wxWidgets, so Delete() is a no-op.
    // Dropping the wx prefix gives wrapWxWindow / wrapWxNotebook.
    std::string wrap_suffix = cls.name;
    if (wrap_suffix.starts_with(WX_PREFIX) && wrap_suffix.size() > WX_PREFIX.size())
    {
        wrap_suffix = wrap_suffix.substr(WX_PREFIX.size());
    }
    body << "\n/** Wraps a pointer to an object owned by wxWidgets; Delete() is a no-op. */\n";
    body << "export function wrapWx" << wrap_suffix << "(ptr: Pointer): " << cls.name << " {\n";
    body << "    return new " << cls.name << "(ptr, true);\n";
    body << "}\n";

    const std::string body_str = body.str();
    output << "import { lib } from \"./kwx_ffi_gen.ts\";\n";
    if (s_uses_class_registry)
    {
        output << "import { getClass, registerClass } from \"./kwx_class_registry_gen.ts\";\n";
    }
    else
    {
        output << "import { registerClass } from \"./kwx_class_registry_gen.ts\";\n";
    }
    if (body_str.find("createWxString(") != std::string::npos)
    {
        output << "import { createWxString } from \"./kwx_helpers_gen.ts\";\n";
    }
    if (body_str.find("Pointer") != std::string::npos)
    {
        output << "import { Pointer } from \"kwx/platform\";\n";
    }
    if (!parent_name.empty())
    {
        output << "import { " << parent_name << " } from \"" << TsClassImportPath(parent_name)
               << "\";\n";
    }
    for (const std::string& imported_class: return_imports)
    {
        // A class file never imports itself, and the extends target is imported above.
        if (imported_class == cls.name || imported_class == parent_name)
        {
            continue;
        }
        output << "import { " << imported_class << " } from \"" << TsClassImportPath(imported_class)
               << "\";\n";
    }
    // A re-emitted inherited declaration names its ancestor's wrapped-class return.  A denied
    // return keeps the type-only import the owning class writes, which the registry loop below
    // emits.
    for (const std::string& imported_class: s_inherited_return_types)
    {
        if (imported_class == cls.name || imported_class == parent_name ||
            return_imports.contains(imported_class) ||
            IsDeniedWrappedReturn(cls.name, imported_class))
        {
            continue;
        }
        // Type positions only: an inherited overload names an ancestor's return class but no
        // value edge is emitted, so a fatal extends-crossing cycle cannot be introduced here.
        output << "import type { " << imported_class << " } from \""
               << TsClassImportPath(imported_class) << "\";\n";
    }
    // A cyclic return keeps its wrapper type through a type-only import: no value edge is
    // created, so the module graph cannot close a cycle through this file.
    for (const std::string& registry_type: s_registry_return_types)
    {
        if (registry_type == cls.name || registry_type == parent_name ||
            return_imports.contains(registry_type))
        {
            continue;
        }
        output << "import type { " << registry_type << " } from \""
               << TsClassImportPath(registry_type) << "\";\n";
    }
    output << "\n";
    output << body_str;

    // Comes after the class declaration so the class binding is initialized when it runs.
    output << "registerClass(\"" << cls.name << "\", " << cls.name << ");\n";

    if (recorder != nullptr)
    {
        SurfaceClass record;
        record.name = cls.name;
        record.file = TsClassFileName(cls.name);
        record.parent = parent_name;
        record.dispose = dispose_name;
        if (cls.is_mixin)
        {
            record.kind = "mixin";
        }
        const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixins =
            ffi.mixin_map.find(cls.name);
        if (mixins != ffi.mixin_map.end())
        {
            record.mixins = mixins->second;
        }
        recorder->AddClass(std::move(record));

        // A static class function is bound at module scope in kwx_free_functions_gen.ts, not as
        // a wrapped member, so it is exactly what `raw` documents.
        for (const FunctionDecl& func: cls.methods)
        {
            if (IsValidFunction(func) && IsStaticClassFunction(func, cls))
            {
                recorder->AddRaw(cls.name, CFuncName(func));
            }
        }
    }
}

void TypeScriptEmitter::GenerateClassFiles(const ParsedFFI& ffi, const fs::path& out_dir,
                                           SurfaceRecorder* recorder)
{
    std::vector<std::string> class_names;
    size_t total_methods = 0;

    std::unordered_map<std::string, const ClassInfo*> class_index;
    class_index.reserve(ffi.classes.size());
    for (const auto& cls: ffi.classes)
    {
        class_index.emplace(cls.name, &cls);
    }

    // Build the set of classes that actually have generated wrapper methods.  It is
    // identical for every class file, so compute it once.
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi);

    for (const auto& cls: ffi.classes)
    {
        if (!ShouldWrapClass(cls, ffi))
        {
            continue;
        }

        const fs::path file_path = out_dir / TsClassFileName(cls.name);
        ConditionalFileWriter output(file_path);
        if (!output.is_open())
        {
            ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + file_path.string());
            return;
        }

        if (recorder != nullptr)
        {
            recorder->BeginFile(TsClassFileName(cls.name));
        }
        EmitClassFile(output, cls, ffi, class_index, wrapped_classes, recorder);
        if (recorder != nullptr)
        {
            recorder->EndFile(output.str());
        }
        class_names.push_back(cls.name);

        for (const auto& func: cls.methods)
        {
            if (IsValidFunction(func))
            {
                ++total_methods;
            }
        }
    }

    std::println(stderr, "  class files:             {} classes, {} methods", class_names.size(),
                 total_methods);
}

// -------------------------------------------------------------------------
// kwx_class_registry_gen.ts — runtime registry of generated wrapper classes
// -------------------------------------------------------------------------

void TypeScriptEmitter::GenerateClassRegistry(const fs::path& out_dir)
{
    const fs::path file_path = out_dir / "kwx_class_registry_gen.ts";
    ConditionalFileWriter output(file_path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + file_path.string());
        return;
    }

    WriteGeneratedHeader(output, "//");

    output << R"TS(import type { Pointer } from "kwx/platform";

export type WxWrapperConstructor<T> = new (ptr: Pointer, borrowed?: boolean) => T;

const s_registered = new Map<string, WxWrapperConstructor<unknown>>();

/** Register a generated wrapper class so cyclic return sites can construct it. */
export function registerClass<T>(name: string, wrapper: WxWrapperConstructor<T>): void
{
    s_registered.set(name, wrapper as WxWrapperConstructor<unknown>);
}

/**
 * Look up a generated wrapper class.  Throws when that class module was never evaluated,
 * which can only happen when neither the class module nor the kwx_gen.ts barrel was imported.
 */
export function getClass<T>(name: string): WxWrapperConstructor<T>
{
    const wrapper = s_registered.get(name);
    if (wrapper === undefined)
    {
        throw new Error(
            `kwxFFI: wrapper class ${name} is not loaded - import its module or the kwx_gen.ts barrel before calling this method`,
        );
    }
    return wrapper as WxWrapperConstructor<T>;
}
)TS";

    std::println(stderr, "  kwx_class_registry_gen.ts: emitted");
}

// -------------------------------------------------------------------------
// kwx_gen.ts — master barrel re-export
// -------------------------------------------------------------------------

void TypeScriptEmitter::GenerateIndex(const ParsedFFI& ffi, const fs::path& out_dir)
{
    const fs::path file_path = out_dir / "kwx_gen.ts";
    ConditionalFileWriter output(file_path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + file_path.string());
        return;
    }

    WriteGeneratedHeader(output, "//");
    output << "// Master barrel re-export for all generated kwxFFI TypeScript bindings.\n";
    output << "// Usage: import { wxButton, EVT_BUTTON } from \"./kwx_gen.ts\";\n\n";

    output << "export { lib } from \"./kwx_ffi_gen.ts\";\n";
    output << "export * from \"./kwx_constants_gen.ts\";\n";

    if (HasModuleLevelFunctions(ffi))
    {
        output << "export * from \"./kwx_free_functions_gen.ts\";\n";
    }

    if (HasWxStringHelpers(ffi))
    {
        output << "export * from \"./kwx_helpers_gen.ts\";\n";
    }

    // Hook declarations and their shape table are always emitted, so the barrel always names
    // them: the runtime installs a thunk from a declaration object, and it must exist even when
    // a class has no wxString helper.
    if (!ffi.hook_signatures.empty())
    {
        output << "export * from \"./kwx_hook_signatures_gen.ts\";\n";
        output << "export * from \"./kwx_hook_shapes_gen.ts\";\n";
    }

    // Sort class names for deterministic output
    std::vector<std::string> class_names;
    for (const auto& cls: ffi.classes)
    {
        if (ShouldWrapClass(cls, ffi))
        {
            class_names.push_back(cls.name);
        }
    }
    std::ranges::sort(class_names);

    output << "\n";
    for (const auto& name: class_names)
    {
        // Re-export the class and its module-level factory functions.
        output << "export * from \"" << TsClassImportPath(name) << "\";\n";
    }

    std::println(stderr, "  kwx_gen.ts:              {} class exports", class_names.size());
}
