/////////////////////////////////////////////////////////////////////////////
// Purpose:   Portable Lua binding generator calling typed stubs (no ffi.cdef)
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////

#include "lang_lua_capi.h"

#include "../exports_gen.h"
#include "../file_writer.h"
#include "lang_common.h"
#include "lang_cpphost.h"
#include "luajit_type_map.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <ostream>
#include <print>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

// NOLINTBEGIN(readability-magic-string)

namespace fs = std::filesystem;

// What this backend emits, and why it differs from the LuaJIT tree in `wx/`
// -------------------------------------------------------------------------
//
// The LuaJIT tree declares every C prototype with `ffi.cdef` and reaches the symbols through
// `ffi.C`.  That path needs LuaJIT's parser, its cdata representation and its ABI-specific
// calling machinery, none of which exist on the five unmodified upstream Lua releases the port
// targets.  This backend therefore emits the same *Lua surface* -- one module per wrapped class,
// the aggregate modules, and an app/runtime pair -- against typed stubs:
//
//   * `require("kwx_stubs")` is the host's typed-stub table: one Lua-callable entry per C
//     export.  The crate this backend writes (kwx-stubs/src/lib.rs) implements them by
//     forwarding to the real kwxFFI exports through `#[link_name]` declarations, so the Lua
//     side never spells a C signature and never builds a call site at run time.
//   * `kwx_stubs.tsv` is the signature manifest: one row per export, in
//     `CollectExportSymbols()` order, so the crate and any future consumer are generated from
//     one description.
//   * the raw modules (kwxffi_events_gen.lua, kwxffi_keys_gen.lua, ...) become signature
//     indexes and lazy accessor tables instead of `ffi.cdef` blocks.  They carry the same
//     information in a form a plain Lua parser can hold.
//
// Two consequences decide the shape of the emitted guards:
//
//   D3.3 (`.private/luaport/feasibility.md`) -- a handle return is declared `intptr_t`, and a
//   handle is a plain Lua number.  `tonumber(ptr) == 0` therefore keeps its meaning for the
//   1,038 sites in the idiomatic layer that test it.  An export whose real return is `void*`
//   keeps `void*`: its null value arrives as Lua `nil`, which the same guard's first half
//   already catches (`ptr == nil or tonumber(ptr) == 0`).
//
//   Defect B -- no module may test `type(value) == "cdata"`.  A handle is a number and a null
//   pointer is nil, so that test can never be true; every predicate in the emitted tree is
//   written against `type(value) == "table"` (a wrapper) plus nil/number arithmetic instead.

// -------------------------------------------------------------------------
// Shared policy and type shaping
// -------------------------------------------------------------------------

// Classes with no generated idiomatic module: wxString's lifecycle belongs to
// kwxffi_helpers_gen.lua, exactly as it does in the LuaJIT backend.
static const std::unordered_set<std::string> kSkipClass = { "wxString" };

// Output filename for a class: "wxButton" -> "wxbutton_gen.lua".  The same spelling the
// LuaJIT backend uses, so the two trees can be compared module-for-module.
[[nodiscard]] static std::string CapiClassFileName(const std::string& class_name)
{
    std::string result;
    result.reserve(class_name.size() + 8);
    for (const char char_value: class_name)
    {
        result += static_cast<char>(std::tolower(static_cast<unsigned char>(char_value)));
    }
    return result + "_gen.lua";
}

// The generated module a return is routed through: "wxSize" -> "wxsize_gen".
[[nodiscard]] static std::string CapiClassModuleName(const std::string& class_name)
{
    const std::string file_name = CapiClassFileName(class_name);
    return file_name.substr(0, file_name.size() - 4);  // strip ".lua"
}

[[nodiscard]] static bool CapiIsVoidReturn(const std::string& return_type)
{
    return return_type.empty() || return_type == "void";
}

// True when the declaration hands back an object handle rather than a plain value or a
// borrowed string.  These are the returns D3.3 requires to cross as `intptr_t`.
[[nodiscard]] static bool CapiIsHandleReturn(const FunctionDecl& func)
{
    return func.return_macro == "TClass" || func.return_macro == "TSelf" ||
           func.return_macro == "TClassRef";
}

// True when the parameter is an object handle (a wrapper's `_ptr`), which also crosses as
// `intptr_t` so the whole stub surface speaks one representation for a handle.
[[nodiscard]] static bool CapiIsHandleParam(const Param& param)
{
    return param.macro_name == "TClass" || param.macro_name == "TSelf" ||
           param.macro_name == "TClassRef";
}

// The real C return type, the prototype the forwarding declaration must spell.
[[nodiscard]] static std::string CapiRealReturnType(const FunctionDecl& func)
{
    return LuaJITReturnType(func.return_type, func.return_macro, CFuncName(func));
}

// One parameter in both spellings: the stub-facing type (a handle as intptr_t) and the real C
// type the forwarding declaration must use.
struct CapiParamPair
{
    std::string stub_type;
    std::string real_type;
    std::string name;
};

// An expanded parameter list, in both spellings.
struct CapiSignature
{
    std::string stub_return;
    std::string real_return;
    std::vector<CapiParamPair> params;
};

[[nodiscard]] static CapiSignature CapiBuildSignature(const FunctionDecl& func)
{
    CapiSignature signature;
    const std::string context = CFuncName(func);
    signature.real_return = CapiRealReturnType(func);
    signature.stub_return =
        CapiIsHandleReturn(func) ? std::string("intptr_t") : signature.real_return;

    for (const Param& param: func.params)
    {
        const std::vector<LuaCParam> expanded = ExpandParamToC(param, context);
        const bool is_handle = CapiIsHandleParam(param);
        for (const LuaCParam& c_param: expanded)
        {
            const std::string stub_type =
                (is_handle && c_param.c_type == "void*") ? std::string("intptr_t") : c_param.c_type;
            signature.params.push_back(CapiParamPair { .stub_type = stub_type,
                                                       .real_type = c_param.c_type,
                                                       .name = LuaEscapeName(c_param.name) });
        }
    }
    return signature;
}

// Render a parameter list the way a C prototype spells it: "int id, void* parent".
[[nodiscard]] static std::string CapiJoinParams(const std::vector<CapiParamPair>& params,
                                                bool use_real_types)
{
    std::string text;
    for (std::size_t index = 0; index < params.size(); ++index)
    {
        if (index != 0)
        {
            text += ", ";
        }
        text += use_real_types ? params[index].real_type : params[index].stub_type;
        if (!params[index].name.empty())
        {
            text += ' ';
            text += params[index].name;
        }
    }
    return text;
}

// A complete C prototype, e.g. "intptr_t wxButton_Create(void* parent, int id)".
[[nodiscard]] static std::string CapiPrototype(const std::string& symbol,
                                               const CapiSignature& signature)
{
    const std::string& return_type = signature.real_return;
    std::string prototype = return_type.empty() ? std::string("void") : return_type;
    prototype += ' ';
    prototype += symbol;
    prototype += '(';
    if (signature.params.empty())
    {
        prototype += "void";
    }
    else
    {
        prototype += CapiJoinParams(signature.params, /*use_real_types=*/true);
    }
    prototype += ')';
    return prototype;
}

// True when a TClass() return names a class with a generated idiomatic module.
[[nodiscard]] static bool
    CapiIsWrappedClassReturn(const FunctionDecl& func,
                             const std::unordered_set<std::string>& wrapped_classes)
{
    return func.return_macro == "TClass" && !func.return_arg.empty() &&
           func.return_arg != "wxString" && !kSkipClass.contains(func.return_arg) &&
           wrapped_classes.contains(func.return_arg);
}

[[nodiscard]] static bool CapiIsStringReturn(const FunctionDecl& func)
{
    return func.return_macro == "TClass" && func.return_arg == "wxString";
}

[[nodiscard]] static bool CapiIsBorrowedStringReturn(const FunctionDecl& func)
{
    return !CapiIsStringReturn(func) && func.return_type.contains("wxString") &&
           func.return_type.contains("const");
}

[[nodiscard]] static bool CapiIsBoolReturn(const FunctionDecl& func)
{
    return func.return_type == "TBool" || func.return_type == "TBoolInt";
}

// Return type as the surface manifest reports it: the value the wrapper hands back.
[[nodiscard]] static std::string
    CapiSurfaceReturnType(const FunctionDecl& func,
                          const std::unordered_set<std::string>& wrapped_classes)
{
    if (CapiIsVoidReturn(func.return_type))
    {
        return "nil";
    }
    if (CapiIsBoolReturn(func))
    {
        return "boolean";
    }
    if (CapiIsStringReturn(func) || IsBareCStringReturn(func) || CapiIsBorrowedStringReturn(func))
    {
        return "string";
    }
    if (CapiIsHandleReturn(func))
    {
        const std::string type_name = func.return_arg.empty() ? func.class_name : func.return_arg;
        if (CapiIsWrappedClassReturn(func, wrapped_classes))
        {
            return type_name;
        }
        return "number";
    }
    return "number";
}

// Wrap a raw stub result in the helper that turns it into a Lua value.  Every branch names a
// helper in kwxffi_helpers_gen.lua; none of them tests `type(value) == "cdata"`.
[[nodiscard]] static std::string CapiReturnExpr(const FunctionDecl& func, const std::string& call)
{
    if (CapiIsBoolReturn(func))
    {
        return "_H.to_bool(" + call + ")";
    }
    if (IsBareCStringReturn(func))
    {
        return "_H.cstr_to_str(" + call + ")";
    }
    if (IsBorrowedCStringReturn(func))
    {
        return "_H.borrow_cstr(" + call + ")";
    }
    if (CapiIsStringReturn(func))
    {
        return "_H.wxs_to_str(" + call + ")";
    }
    if (CapiIsBorrowedStringReturn(func))
    {
        return "_H.borrow_wxs(" + call + ")";
    }
    return call;
}

[[nodiscard]] static std::string
    CapiWrappedReturnExpr(const FunctionDecl& func, const std::string& call,
                          const std::unordered_set<std::string>& wrapped_classes)
{
    if (!CapiIsWrappedClassReturn(func, wrapped_classes))
    {
        return CapiReturnExpr(func, call);
    }
    const std::string module_name = CapiClassModuleName(func.return_arg);
    return "_H.wrap(\"" + module_name + "\", " + call + (func.returns_owned ? ", true)" : ")");
}

// Find the nearest ancestor that has a generated module of its own.  A skipped class has no
// module, so the walk steps past it rather than emitting a `require` that cannot resolve.
[[nodiscard]] static std::string
    CapiFindWrappedParent(const std::string& class_name, const ParsedFFI& ffi_data,
                          const std::unordered_set<std::string>& wrapped_classes)
{
    std::unordered_map<std::string, std::string>::const_iterator iter =
        ffi_data.parent_map.find(class_name);
    std::set<std::string> visited;
    while (iter != ffi_data.parent_map.end())
    {
        const std::string& parent = iter->second;
        if (visited.contains(parent))
        {
            break;  // cycle guard
        }
        visited.insert(parent);
        if (wrapped_classes.contains(parent) && !kSkipClass.contains(parent))
        {
            return parent;
        }
        iter = ffi_data.parent_map.find(parent);
    }
    return "";
}

// A single Lua parameter of an idiomatic wrapper and the expression passed to the stub.
struct CapiIdiomParam
{
    std::string name;       // Lua parameter name in the function signature
    std::string call_expr;  // expression handed to the stub call
    std::string pre_call;   // statement before the call (empty when none)
    std::string post_call;  // statement after the call (empty when none)
};

// Convert one model parameter into the Lua parameters the wrapper declares.  The rules are the
// LuaJIT backend's, minus anything that needed cdata: a handle is passed through `_H.ptr()`,
// which returns a number or nil unchanged, and no branch inspects a value's type except to
// recognise a wrapper table.
[[nodiscard]] static std::vector<CapiIdiomParam> CapiConvertParam(const Param& param,
                                                                  bool in_constructor)
{
    std::vector<CapiIdiomParam> result;

    if (param.macro_name == "TSelf")
    {
        if (in_constructor)
        {
            return result;
        }
        const std::string name = LuaEscapeName(param.param_name.empty() ? "arg" : param.param_name);
        result.push_back(CapiIdiomParam { name, "_H.ptr(" + name + ")", "", "" });
        return result;
    }

    static constexpr std::array<std::string_view, 4> VALUE_GEOMETRY { "TPoint", "TSize", "TRect",
                                                                      "TVector" };
    static constexpr std::array<std::string_view, 4> VALUE_GEOMETRY_LONG { "TPointLong",
                                                                           "TSizeLong", "TRectLong",
                                                                           "TVectorLong" };
    static constexpr std::array<std::string_view, 4> OUT_GEOMETRY { "TPointOut", "TSizeOut",
                                                                    "TRectOut", "TVectorOut" };
    static constexpr std::array<std::string_view, 2> OUT_GEOMETRY_LONG { "TPointOutLong",
                                                                         "TSizeOutLong" };
    static constexpr std::array<std::string_view, 4> OUT_GEOMETRY_VOID {
        "TPointOutVoid", "TSizeOutVoid", "TRectOutVoid", "TVectorOutVoid"
    };
    static constexpr std::array<std::string_view, 4> BYTE_ARRAYS { "TArrayString", "TArrayInt",
                                                                   "TByteString",
                                                                   "TByteStringLazy" };

    const std::string& macro = param.macro_name;
    const bool is_split_macro =
        std::ranges::find(VALUE_GEOMETRY, macro) != VALUE_GEOMETRY.end() ||
        std::ranges::find(VALUE_GEOMETRY_LONG, macro) != VALUE_GEOMETRY_LONG.end() ||
        std::ranges::find(OUT_GEOMETRY, macro) != OUT_GEOMETRY.end() ||
        std::ranges::find(OUT_GEOMETRY_LONG, macro) != OUT_GEOMETRY_LONG.end() ||
        std::ranges::find(OUT_GEOMETRY_VOID, macro) != OUT_GEOMETRY_VOID.end() ||
        std::ranges::find(BYTE_ARRAYS, macro) != BYTE_ARRAYS.end() || macro == "TSizeOutDouble" ||
        macro == "TColorRGB";

    if (is_split_macro)
    {
        for (const std::string& name: LuaJITSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = LuaEscapeName(name);
            result.push_back(CapiIdiomParam { escaped, escaped, "", "" });
        }
        return result;
    }

    // TArrayObject(n, tp, p) is `int n, TClass(tp)* p`; TArrayObjectOutVoid is one pointer.
    if (macro == "TArrayObject")
    {
        const std::vector<std::string> names = LuaJITSplitMacroArg(param.macro_arg);
        if (names.size() >= 3)
        {
            result.push_back(
                CapiIdiomParam { LuaEscapeName(names[0]), LuaEscapeName(names[0]), "", "" });
            result.push_back(
                CapiIdiomParam { LuaEscapeName(names[2]), LuaEscapeName(names[2]), "", "" });
        }
        return result;
    }

    if (macro == "TArrayObjectOutVoid")
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "arr" : param.param_name);
        result.push_back(CapiIdiomParam { name, name, "", "" });
        return result;
    }

    // wxString input: build a temporary wxString, pass it, free it immediately after the call.
    if (IsWxStringInputParam(param))
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "str" : param.param_name);
        const std::string ws_variable = "_ws_" + name;
        result.push_back(CapiIdiomParam { name, ws_variable,
                                          "local " + ws_variable + " = _H.wxs(" + name + ")",
                                          "_H.wxs_free(" + ws_variable + ")" });
        return result;
    }

    if (CapiIsHandleParam(param))
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "arg" : param.param_name);
        result.push_back(CapiIdiomParam { name, "_H.ptr(" + name + ")", "", "" });
        return result;
    }

    // String, buffer and callback macros pass through as Lua strings / handles.
    static constexpr std::array<std::string_view, 7> PASS_THROUGH_TYPES {
        "TString", "TStringVoid", "TStringOut", "TClosureFun", "TStringLen", "TBoolInt", "TBool*"
    };
    for (const std::string_view spelling: PASS_THROUGH_TYPES)
    {
        if (param.raw_type == spelling || macro == spelling)
        {
            const std::string fallback = (spelling == "TClosureFun") ? "fn" : "arg";
            const std::string name =
                LuaEscapeName(param.param_name.empty() ? fallback : param.param_name);
            result.push_back(CapiIdiomParam { name, name, "", "" });
            return result;
        }
    }

    static constexpr std::array<std::string_view, 8> OPAQUE_POINTERS { "TArrayIntOutVoid",
                                                                       "TArrayIntPtrOutVoid",
                                                                       "TArrayStringOutVoid",
                                                                       "TByteStringOut",
                                                                       "TByteStringLazyOut",
                                                                       "TArrayObjectOutVoid",
                                                                       "TBytesIn",
                                                                       "TBytesOut" };
    for (const std::string_view spelling: OPAQUE_POINTERS)
    {
        if (param.raw_type == spelling)
        {
            const std::string name =
                LuaEscapeName(param.param_name.empty() ? "arr" : param.param_name);
            result.push_back(CapiIdiomParam { name, name, "", "" });
            return result;
        }
    }

    if (IsTypedPointerMacro(param.raw_type))
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "ptr" : param.param_name);
        result.push_back(CapiIdiomParam { name, name, "", "" });
        return result;
    }

    if (ScalarPointerInfo scalar_pointer; LookupScalarPointer(param, scalar_pointer))
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "arg" : param.param_name);
        result.push_back(CapiIdiomParam { name, name, "", "" });
        return result;
    }

    if (macro == "TBool" || param.raw_type == "TBool")
    {
        const std::string name =
            LuaEscapeName(param.param_name.empty() ? "flag" : param.param_name);
        result.push_back(CapiIdiomParam { name, "_H.from_bool(" + name + ")", "", "" });
        return result;
    }

    if (macro.empty() && param.raw_type == "void*")
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "ptr" : param.param_name);
        result.push_back(CapiIdiomParam { name, "_H.ptr(" + name + ")", "", "" });
        return result;
    }

    const std::string name = LuaEscapeName(param.param_name.empty() ? "arg" : param.param_name);
    result.push_back(CapiIdiomParam { name, name, "", "" });
    return result;
}

// -------------------------------------------------------------------------
// Emission helpers
// -------------------------------------------------------------------------

static void EmitParamNames(std::ostream& output,
                           const std::vector<std::vector<CapiIdiomParam>>& groups)
{
    bool first = true;
    for (const std::vector<CapiIdiomParam>& group: groups)
    {
        for (const CapiIdiomParam& lua_param: group)
        {
            if (!first)
            {
                output << ", ";
            }
            output << lua_param.name;
            first = false;
        }
    }
}

static void EmitPreCalls(std::ostream& output,
                         const std::vector<std::vector<CapiIdiomParam>>& groups)
{
    for (const std::vector<CapiIdiomParam>& group: groups)
    {
        for (const CapiIdiomParam& lua_param: group)
        {
            if (!lua_param.pre_call.empty())
            {
                output << "    " << lua_param.pre_call << "\n";
            }
        }
    }
}

static void EmitPostCalls(std::ostream& output,
                          const std::vector<std::vector<CapiIdiomParam>>& groups)
{
    for (const std::vector<CapiIdiomParam>& group: groups)
    {
        for (const CapiIdiomParam& lua_param: group)
        {
            if (!lua_param.post_call.empty())
            {
                output << "    " << lua_param.post_call << "\n";
            }
        }
    }
}

[[nodiscard]] static bool HasPostCalls(const std::vector<std::vector<CapiIdiomParam>>& groups)
{
    for (const std::vector<CapiIdiomParam>& group: groups)
    {
        for (const CapiIdiomParam& lua_param: group)
        {
            if (!lua_param.post_call.empty())
            {
                return true;
            }
        }
    }
    return false;
}

[[nodiscard]] static std::string
    BuildStubCall(const FunctionDecl& func, const std::vector<std::vector<CapiIdiomParam>>& groups,
                  const std::string& self_expr)
{
    std::string result = "C." + CFuncName(func) + "(";
    bool first = true;
    if (!self_expr.empty())
    {
        result += self_expr;
        first = false;
    }
    for (const std::vector<CapiIdiomParam>& group: groups)
    {
        for (const CapiIdiomParam& lua_param: group)
        {
            if (!first)
            {
                result += ", ";
            }
            result += lua_param.call_expr;
            first = false;
        }
    }
    result += ')';
    return result;
}

// The emitted member name a method publishes, or an empty string when it is not published.
// Mirrors the LuaJIT backend so the two trees expose the same member set.
[[nodiscard]] static std::string CapiEmittedMemberName(const FunctionDecl& func)
{
    if (!IsValidFunction(func))
    {
        return "";
    }
    if (func.is_constructor && !func.has_self)
    {
        return func.method_name;
    }
    if (func.is_destructor)
    {
        bool has_non_receiver_params = false;
        for (const Param& param: func.params)
        {
            if (param.macro_name != "TSelf")
            {
                has_non_receiver_params = true;
            }
        }
        if (!has_non_receiver_params)
        {
            return "Delete";
        }
    }
    return func.method_name;
}

// -------------------------------------------------------------------------
// The typed-stub surface
// -------------------------------------------------------------------------

// One row of the stub surface.
struct CapiStubRow
{
    std::string symbol;
    CapiSignature signature;
    std::string kind;  // method | free | event | key | constant | constant_table | bridge
};

// One bridge entry's parameter.  Written out rather than parsed: include/kwxapp_host.h is the
// authority for the prototypes, and a small explicit table cannot mis-split a pointer.
struct CapiBridgeParam
{
    std::string_view type;
    std::string_view name;
};

struct CapiBridgeSignature
{
    std::string_view symbol;
    std::string_view return_type;
    std::vector<CapiBridgeParam> params;
};

// The 37 C symbols include/kwxapp_host.h defines and kwxFFI exports.  They are not part of the
// parsed model, so their prototypes are recorded here; CppHostBridgeSymbols() is the authority
// for the *set*, and a name in one and not the other is reported as an error rather than
// silently dropped from the stub surface.
[[nodiscard]] static const std::vector<CapiBridgeSignature>& CapiBridgeSignatures()
{
    static const std::vector<CapiBridgeSignature> signatures = {
        { "kwxApp_Bell", "void", {} },
        { "kwxApp_ClearPostDispatchHook", "void", {} },
        { "kwxApp_Dispatch", "void", {} },
        { "kwxApp_EnableTooltips", "void", { { "int", "enable" } } },
        { "kwxApp_ExitMainLoop", "void", {} },
        { "kwxApp_FindWindowById", "void*", { { "int", "id" }, { "void*", "parent" } } },
        { "kwxApp_FindWindowByLabel",
          "void*",
          { { "const char*", "label" }, { "void*", "parent" } } },
        { "kwxApp_FindWindowByName",
          "void*",
          { { "const char*", "name" }, { "void*", "parent" } } },
        { "kwxApp_FreeString", "void", { { "char*", "str" } } },
        { "kwxApp_GetAppName", "const char*", {} },
        { "kwxApp_GetDisplaySize", "void", { { "int*", "width" }, { "int*", "height" } } },
        { "kwxApp_GetExitOnFrameDelete", "int", {} },
        { "kwxApp_GetIdleInterval", "int", {} },
        { "kwxApp_GetMousePosition", "void", { { "int*", "x" }, { "int*", "y" } } },
        { "kwxApp_GetOsDescription", "char*", {} },
        { "kwxApp_GetOsVersion", "int", { { "int*", "major" }, { "int*", "minor" } } },
        { "kwxApp_GetTopWindow", "void*", {} },
        { "kwxApp_GetUserId", "char*", {} },
        { "kwxApp_GetUserName", "char*", {} },
        { "kwxApp_GetVendorName", "const char*", {} },
        { "kwxApp_InitAllImageHandlers", "void", {} },
        { "kwxApp_Initialize", "int", { { "int", "argc" }, { "char**", "argv" } } },
        { "kwxApp_IsTerminating", "int", {} },
        { "kwxApp_MainLoop", "int", {} },
        { "kwxApp_MilliSleep", "void", { { "int", "milliseconds" } } },
        { "kwxApp_Pending", "int", {} },
        { "kwxApp_SafeYield", "int", { { "void*", "window" } } },
        { "kwxApp_SetAppName", "void", { { "const char*", "name" } } },
        { "kwxApp_SetExitOnFrameDelete", "void", { { "int", "flag" } } },
        { "kwxApp_SetIdleCallback",
          "void",
          { { "int", "interval_ms" },
            { "void*", "callback_func" },
            { "void*", "callback_data" } } },
        { "kwxApp_SetPostDispatchHook", "void", { { "void*", "callback" }, { "void*", "data" } } },
        { "kwxApp_SetTooltipDelay", "void", { { "int", "milliseconds" } } },
        { "kwxApp_SetTopWindow", "void", { { "void*", "window" } } },
        { "kwxApp_SetVendorName", "void", { { "const char*", "name" } } },
        { "kwxApp_Shutdown", "void", {} },
        { "kwxApp_Sleep", "void", { { "int", "seconds" } } },
        { "kwxApp_Yield", "int", {} },
    };
    return signatures;
}

// Build the complete stub surface: one row per symbol CollectExportSymbols() names.  The result
// is exactly the export set -- a symbol with no recorded signature gets a fallback plus an
// error diagnostic, so the surface can never shrink silently.
[[nodiscard]] static std::vector<CapiStubRow> BuildStubSurface(const ParsedFFI& ffi_data)
{
    std::unordered_map<std::string, CapiSignature> signatures;
    std::unordered_map<std::string, std::string> kinds;

    const auto add_row = [&signatures, &kinds](const std::string& symbol,
                                               const CapiSignature& signature,
                                               const std::string& kind)
    {
        // First declaration wins: class methods are added before free functions, exactly the
        // precedence RemoveDuplicateFunctions() applies.
        if (signatures.try_emplace(symbol, signature).second)
        {
            kinds.emplace(symbol, kind);
        }
    };

    for (const ClassInfo& class_decl: ffi_data.classes)
    {
        for (const FunctionDecl& func: class_decl.methods)
        {
            if (func.c_func_name.empty())
            {
                continue;
            }
            add_row(func.c_func_name, CapiBuildSignature(func), "method");
        }
    }

    for (const EventDecl& event: ffi_data.events)
    {
        CapiSignature signature;
        signature.stub_return = "int";
        signature.real_return = "int";
        add_row(event.export_name, signature, "event");
    }

    for (const KeyDecl& key_decl: ffi_data.keys)
    {
        CapiSignature signature;
        signature.stub_return = "int";
        signature.real_return = "int";
        add_row(key_decl.export_name, signature, "key");
    }

    for (const ConstantDecl& constant: ffi_data.constants)
    {
        CapiSignature signature;
        const std::string real_type =
            constant.return_type.contains('*') ? std::string("void*") : constant.return_type;
        signature.real_return = real_type.empty() ? std::string("int") : real_type;
        signature.stub_return = signature.real_return;
        add_row(constant.export_name, signature, "constant");
    }

    // Accessors generated into src/kwx_constants_table_gen.cpp; the model does not describe
    // them, so their prototypes are recorded here.
    {
        CapiSignature int_count;
        int_count.stub_return = "int";
        int_count.real_return = "int";
        add_row("kwxConstants_IntCount", int_count, "constant_table");

        CapiSignature int_table;
        int_table.stub_return = "void*";
        int_table.real_return = "const int*";
        add_row("kwxConstants_IntTable", int_table, "constant_table");

        CapiSignature name_table;
        name_table.stub_return = "void*";
        name_table.real_return = "const char* const*";
        add_row("kwxConstants_NameTable", name_table, "constant_table");
    }

    for (const FunctionDecl& func: ffi_data.free_functions)
    {
        const std::string symbol = CFuncName(func);
        if (symbol.empty())
        {
            continue;
        }
        add_row(symbol, CapiBuildSignature(func), "free");
    }

    for (const CapiBridgeSignature& bridge: CapiBridgeSignatures())
    {
        CapiSignature signature;
        signature.stub_return = std::string(bridge.return_type);
        signature.real_return = std::string(bridge.return_type);
        for (const CapiBridgeParam& param: bridge.params)
        {
            signature.params.push_back(CapiParamPair { .stub_type = std::string(param.type),
                                                       .real_type = std::string(param.type),
                                                       .name = std::string(param.name) });
        }
        add_row(std::string(bridge.symbol), signature, "bridge");
    }

    // The authoritative symbol set.  Every symbol it names must have a row; a symbol without
    // one is reported and emitted with a fallback `int (void)` prototype so the surface still
    // counts as complete rather than silently losing an export.
    const std::vector<std::string> exported = CollectExportSymbols(ffi_data);
    std::vector<CapiStubRow> rows;
    rows.reserve(exported.size());
    for (const std::string& symbol: exported)
    {
        const std::unordered_map<std::string, CapiSignature>::const_iterator found =
            signatures.find(symbol);
        if (found == signatures.end())
        {
            ReportDiagnostic(DiagnosticSeverity::error,
                             "lua_capi backend: no signature for exported symbol '" + symbol +
                                 "'; recorded as 'int (void)' in kwx_stubs.tsv");
            CapiSignature fallback;
            fallback.stub_return = "int";
            fallback.real_return = "int";
            rows.push_back(
                CapiStubRow { .symbol = symbol, .signature = fallback, .kind = "unknown" });
            continue;
        }
        const std::unordered_map<std::string, std::string>::const_iterator kind =
            kinds.find(symbol);
        rows.push_back(
            CapiStubRow { .symbol = symbol,
                          .signature = found->second,
                          .kind = kind == kinds.end() ? std::string("unknown") : kind->second });
    }
    return rows;
}

// The Rust type for a C spelling produced by the LuaJIT type map.  Anything outside the closed
// set the map produces is reported: a guessed type would be an ABI defect the compiler cannot
// see.
[[nodiscard]] static std::string RustTypeFor(const std::string& c_type, const std::string& symbol)
{
    static const std::unordered_map<std::string, std::string> RUST_TYPES = {
        { "void", "()" },
        { "void*", "*mut c_void" },
        { "const char*", "*const c_char" },
        { "char*", "*mut c_char" },
        { "const char* const*", "*const *const c_char" },
        { "char**", "*mut *mut c_char" },
        { "int", "c_int" },
        { "unsigned int", "c_uint" },
        { "long", "c_long" },
        { "unsigned long", "c_ulong" },
        { "double", "c_double" },
        { "float", "c_float" },
        { "size_t", "usize" },
        { "intptr_t", "isize" },
        { "uintptr_t", "usize" },
        { "ptrdiff_t", "isize" },
        { "int64_t", "i64" },
        { "uint64_t", "u64" },
        { "int32_t", "i32" },
        { "uint32_t", "u32" },
        { "int16_t", "i16" },
        { "uint16_t", "u16" },
        { "int8_t", "i8" },
        { "unsigned char", "u8" },
        { "char", "c_char" },
        { "signed char", "i8" },
        { "int*", "*mut c_int" },
        { "long*", "*mut c_long" },
        { "unsigned long*", "*mut c_ulong" },
        { "unsigned int*", "*mut c_uint" },
        { "double*", "*mut c_double" },
        { "size_t*", "*mut usize" },
        { "int64_t*", "*mut i64" },
        { "unsigned char*", "*mut u8" },
        { "const int*", "*const c_int" },
    };

    const std::unordered_map<std::string, std::string>::const_iterator found =
        RUST_TYPES.find(c_type);
    if (found != RUST_TYPES.end())
    {
        return found->second;
    }
    ReportDiagnostic(DiagnosticSeverity::error, "lua_capi backend: no Rust type for C type '" +
                                                    c_type + "' (in " + symbol +
                                                    "); emitted as *mut c_void");
    return "*mut c_void";
}

// The conversion an argument needs to cross from the stub type to the real type.  Only a
// handle differs, and a handle is a pointer-sized integer in the stub.
[[nodiscard]] static std::string RustArgConversion(const CapiParamPair& param,
                                                   const std::string& argument,
                                                   const std::string& symbol)
{
    if (param.stub_type == param.real_type)
    {
        return argument;
    }
    return argument + " as " + RustTypeFor(param.real_type, symbol);
}

[[nodiscard]] static std::string RustReturnConversion(const CapiSignature& signature,
                                                      const std::string& expression,
                                                      const std::string& symbol)
{
    if (signature.stub_return == signature.real_return || signature.real_return.empty())
    {
        return expression;
    }
    return expression + " as " + RustTypeFor(signature.stub_return, symbol);
}

static void EmitStubManifest(const fs::path& out_dir, const std::vector<CapiStubRow>& rows)
{
    const fs::path path = out_dir / "kwx_stubs.tsv";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    writer << "# Code generated by kwxgen. DO NOT EDIT.\n";
    writer << "# Typed-stub signature manifest: one row per exported C symbol.\n";
    writer << "#\n";
    writer << "# Columns: symbol, kind, stub return type, stub parameters, real C return type,\n";
    writer << "#          real C parameters.\n";
    writer << "#\n";
    writer
        << "# The stub types are what a Lua module sees.  A handle -- TClass/TSelf/TClassRef --\n";
    writer
        << "# crosses as intptr_t so a handle is a Lua number and `tonumber(v) == 0` keeps its\n";
    writer << "# meaning (D3.3).  The real C types are what the forwarding declaration in\n";
    writer << "# kwx-stubs/src/lib.rs spells.  They differ only for a handle.\n";

    for (const CapiStubRow& row: rows)
    {
        writer << row.symbol << '\t' << row.kind << '\t' << row.signature.stub_return << '\t'
               << CapiJoinParams(row.signature.params, /*use_real_types=*/false) << '\t'
               << row.signature.real_return << '\t'
               << CapiJoinParams(row.signature.params, /*use_real_types=*/true) << '\n';
    }

    std::print(stderr, "  kwx_stubs.tsv:               {:L} exported signatures\n", rows.size());
}

static void EmitStubCrate(const fs::path& out_dir, const std::vector<CapiStubRow>& rows)
{
    const fs::path crate_dir = out_dir / "kwx-stubs";
    const fs::path src_dir = crate_dir / "src";
    if (!EnsureDirectory(src_dir))
    {
        return;
    }

    {
        const fs::path path = crate_dir / "Cargo.toml";
        ConditionalFileWriter writer(path);
        if (!writer.is_open())
        {
            ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
            return;
        }
        writer << "# Code generated by kwxgen. DO NOT EDIT.\n\n";
        writer << "[package]\n";
        writer << "name = \"kwx-stubs\"\n";
        writer << "version = \"0.1.0\"\n";
        writer << "edition = \"2021\"\n";
        writer << "description = \"Typed stubs the portable Lua bindings call\"\n";
        writer << "publish = false\n\n";
        writer << "[lib]\n";
        writer << "name = \"kwx_stubs\"\n";
        writer << "crate-type = [\"cdylib\", \"staticlib\"]\n";
        writer << "path = \"src/lib.rs\"\n";
    }

    const fs::path path = src_dir / "lib.rs";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    writer << "// Code generated by kwxgen. DO NOT EDIT.\n";
    writer << "//\n";
    writer
        << "// Typed stubs for the portable Lua bindings: one `kwx_stub_<export>` function per\n";
    writer << "// kwxFFI export, forwarding to the real symbol through a `#[link_name]` "
              "declaration.\n";
    writer << "//\n";
    writer << "// Why the `kwx_stub_` prefix: a stub that defined the export's own name would "
              "collide\n";
    writer << "// with kwxFFI when both are linked into one binary, and the whole point of this "
              "crate\n";
    writer
        << "// is to sit in front of kwxFFI.  The host publishes these entries in its Lua table\n";
    writer << "// under their unprefixed names, which is what the emitted tree calls.\n";
    writer << "//\n";
    writer << "// Why `intptr_t`/`isize` for a handle: see kwxgen/docs/lua_capi.md and D3.3 in\n";
    writer << "// .private/luaport/feasibility.md.  A handle must reach Lua as a plain number.\n";
    writer << "//\n";
    writer << "// `kwx_stub_symbol_count` / `kwx_stub_symbol_name` let the entry-point module "
              "prove at\n";
    writer << "// `require` time that the host table carries the whole exported surface.\n\n";
    writer << "#![allow(non_snake_case)]\n";
    writer << "#![allow(clippy::missing_safety_doc)]\n\n";
    writer << "use std::os::raw::{c_char, c_double, c_float, c_int, c_long, c_uint, c_ulong,\n";
    writer << "                     c_void};\n\n";

    writer << "/// Declarations of the real kwxFFI exports this crate forwards to.\n";
    writer << "mod raw {\n";
    writer << "    use std::os::raw::*;\n\n";
    writer << "    extern \"C\" {\n";
    for (const CapiStubRow& row: rows)
    {
        writer << "        #[link_name = \"" << row.symbol << "\"]\n";
        writer << "        pub fn real_" << row.symbol << '(';
        for (std::size_t index = 0; index < row.signature.params.size(); ++index)
        {
            if (index != 0)
            {
                writer << ", ";
            }
            writer << "arg" << index << ": "
                   << RustTypeFor(row.signature.params[index].real_type, row.symbol);
        }
        writer << ')';
        if (!row.signature.real_return.empty() && row.signature.real_return != "void")
        {
            writer << " -> " << RustTypeFor(row.signature.real_return, row.symbol);
        }
        writer << ";\n";
    }
    writer << "    }\n";
    writer << "}\n\n";

    writer << "/// The number of exported symbols this crate stubs.\n";
    writer << "#[no_mangle]\n";
    writer << "pub extern \"C\" fn kwx_stub_symbol_count() -> usize {\n";
    writer << "    " << std::to_string(rows.size()) << "\n";
    writer << "}\n\n";

    writer << "/// The NUL-terminated exported name at `index` (0-based), or null out of range.\n";
    writer << "///\n";
    writer << "/// The pointer views a static byte string and must not be freed.\n";
    writer << "#[no_mangle]\n";
    writer << "pub extern \"C\" fn kwx_stub_symbol_name(index: usize) -> *const c_char {\n";
    writer << "    KWX_STUB_SYMBOLS\n";
    writer << "        .get(index)\n";
    writer << "        .map_or(std::ptr::null(), |name| name.as_ptr().cast::<c_char>())\n";
    writer << "}\n\n";

    for (const CapiStubRow& row: rows)
    {
        writer << "/// Stub for `" << row.symbol << "` (" << row.kind << ").\n";
        writer << "#[no_mangle]\n";
        writer << "pub extern \"C\" fn kwx_stub_" << row.symbol << '(';
        for (std::size_t index = 0; index < row.signature.params.size(); ++index)
        {
            if (index != 0)
            {
                writer << ", ";
            }
            writer << "arg" << index << ": "
                   << RustTypeFor(row.signature.params[index].stub_type, row.symbol);
        }
        writer << ')';
        const bool returns_value =
            !row.signature.stub_return.empty() && row.signature.stub_return != "void";
        if (returns_value)
        {
            writer << " -> " << RustTypeFor(row.signature.stub_return, row.symbol);
        }
        writer << " {\n";

        std::string call = "raw::real_" + row.symbol + '(';
        for (std::size_t index = 0; index < row.signature.params.size(); ++index)
        {
            if (index != 0)
            {
                call += ", ";
            }
            call += RustArgConversion(row.signature.params[index], "arg" + std::to_string(index),
                                      row.symbol);
        }
        call += ')';

        if (returns_value)
        {
            writer << "    unsafe { " << RustReturnConversion(row.signature, call, row.symbol)
                   << " }\n";
        }
        else
        {
            writer << "    unsafe { " << call << " };\n";
        }
        writer << "}\n\n";
    }

    // The name table the entry-point module enumerates.  Emitted last so the code above reads
    // first; every name is a NUL-terminated byte string of its own length, so the array type is
    // a slice.
    writer << "/// Every exported name, in kwx_stubs.tsv order, NUL-terminated.\n";
    writer << "static KWX_STUB_SYMBOLS: [&[u8]; " << std::to_string(rows.size()) << "] = [\n";
    for (const CapiStubRow& row: rows)
    {
        writer << "    b\"" << row.symbol << "\\0\",\n";
    }
    writer << "];\n";

    std::print(stderr, "  kwx-stubs/src/lib.rs:        {:L} stubs\n", rows.size());
}

// One combined pass over the stub surface, so the manifest, the crate and the signature indexes
// are all built from exactly the same rows and a missing signature is reported once.
void LuaCapiEmitter::GenerateStubSurface(const ParsedFFI& ffi_data, const fs::path& out_dir)
{
    const std::vector<CapiStubRow> rows = BuildStubSurface(ffi_data);
    EmitStubManifest(out_dir, rows);
    EmitStubCrate(out_dir, rows);
}

// -------------------------------------------------------------------------
// Raw layer: signature index modules
// -------------------------------------------------------------------------

// A signature index is a Lua table of `symbol -> prototype`.  It carries the same information
// the LuaJIT backend puts in `ffi.cdef`, in a form upstream Lua can load: nothing is declared,
// nothing is compiled, and the strings are exactly the manifest's real-C columns.
static void EmitSignatureIndex(std::ostream& output, const std::string& subject,
                               const std::vector<std::pair<std::string, std::string>>& entries)
{
    output << "-- Signature index: " << subject << ".\n";
    output << "-- Nothing here is passed to `ffi`: the declarations are implemented by the typed\n";
    output
        << "-- stubs in require(\"kwx_stubs\"), and this table documents the C prototypes they\n";
    output << "-- forward to.  kwx_stubs.tsv holds the same signatures in manifest form.\n";
    output << "return {\n";
    for (const std::pair<std::string, std::string>& entry: entries)
    {
        output << "    [\"" << entry.first << "\"] = \"" << entry.second << "\",\n";
    }
    output << "}\n";
}

void LuaCapiEmitter::GenerateStubLayer(const ParsedFFI& ffi_data, const fs::path& out_dir)
{
    // The entry-point module.  It is also where the completeness of the host stub table is
    // proved: a missing entry fails at `require` time, naming the first absent symbol, instead
    // of raising "attempt to call a nil value" from deep inside a wrapper.
    {
        const fs::path path = out_dir / "kwxffi_gen.lua";
        ConditionalFileWriter writer(path);
        if (!writer.is_open())
        {
            ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
            return;
        }
        WriteGeneratedHeader(writer, "--", false);
        writer << "-- Main entry point for the portable Lua bindings (typed stubs, no ffi).\n";
        writer << "-- Usage: local C = require(\"kwxffi_gen\")\n";
        writer << "--        C.wxButton_Create(parent, id, label, x, y, w, h, style)\n";
        writer << "--\n";
        writer
            << "-- Every export is reached through require(\"kwx_stubs\"), the host's typed-stub\n";
        writer
            << "-- table.  A handle is a plain Lua number and a null pointer is nil (D3.3), so a\n";
        writer
            << "-- caller tests `v == nil or tonumber(v) == 0` and never `type(v) == \"cdata\"`.\n";
        writer << "\n";
        writer << "local _S = require(\"kwx_stubs\")\n";
        writer << "\n";
        writer << "-- Prove the host table carries the whole exported surface, once.\n";
        writer << "local _count = _S.__symbol_count()\n";
        writer << "for _index = 0, _count - 1 do\n";
        writer << "    local _name = _S.__symbol_name(_index)\n";
        writer << "    if _S[_name] == nil then\n";
        writer
            << "        error(\"kwx_capi: the host stub table has no entry for '\" .. _name ..\n";
        writer << "              \"' (\" .. _count .. \" symbols expected)\", 0)\n";
        writer << "    end\n";
        writer << "end\n";
        writer << "\n";
        writer << "return _S\n";
        std::println(stderr, "  kwxffi_gen.lua:              main entry point");
    }

    // Per-class prototype index, in the same order the LuaJIT backend declares them.
    {
        const fs::path path = out_dir / "kwxffi_classes_gen.lua";
        ConditionalFileWriter writer(path);
        if (!writer.is_open())
        {
            ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
            return;
        }
        WriteGeneratedHeader(writer, "--", false);

        std::vector<std::pair<std::string, std::string>> entries;
        std::size_t method_count = 0;
        std::size_t skipped_count = 0;
        for (const ClassInfo& class_decl: ffi_data.classes)
        {
            for (const FunctionDecl& func: class_decl.methods)
            {
                if (!IsValidFunction(func))
                {
                    ++skipped_count;
                    continue;
                }
                const std::string symbol = CFuncName(func);
                entries.emplace_back(symbol, CapiPrototype(symbol, CapiBuildSignature(func)));
                ++method_count;
            }
        }
        std::ranges::sort(entries,
                          [](const std::pair<std::string, std::string>& left,
                             const std::pair<std::string, std::string>& right)
                          {
                              return left.first < right.first;
                          });
        EmitSignatureIndex(writer, "class methods", entries);
        std::print(stderr, "  kwxffi_classes_gen.lua:      {:L} methods", method_count);
        if (skipped_count != 0)
        {
            std::print(stderr, " ({} skipped)", skipped_count);
        }
        std::println(stderr, "");
    }

    // Free-function prototype index.
    {
        const fs::path path = out_dir / "kwxffi_freefuncs_gen.lua";
        ConditionalFileWriter writer(path);
        if (!writer.is_open())
        {
            ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
            return;
        }
        WriteGeneratedHeader(writer, "--", false);
        std::vector<std::pair<std::string, std::string>> entries;
        for (const FunctionDecl& func: ffi_data.free_functions)
        {
            if (!IsValidFunction(func))
            {
                continue;
            }
            const std::string symbol = CFuncName(func);
            entries.emplace_back(symbol, CapiPrototype(symbol, CapiBuildSignature(func)));
        }
        std::ranges::sort(entries,
                          [](const std::pair<std::string, std::string>& left,
                             const std::pair<std::string, std::string>& right)
                          {
                              return left.first < right.first;
                          });
        EmitSignatureIndex(writer, "free functions", entries);
        std::println(stderr, "  kwxffi_freefuncs_gen.lua:    {} free functions", entries.size());
    }
}

// -------------------------------------------------------------------------
// Lazy accessor tables: events, keys, constants
// -------------------------------------------------------------------------

[[nodiscard]] static bool CapiConstantIsOwnedWString(const ConstantDecl& constant)
{
    return constant.return_type.contains("wxString") && !constant.return_type.contains("const");
}

[[nodiscard]] static bool CapiConstantIsBorrowedWString(const ConstantDecl& constant)
{
    return constant.return_type.contains("wxString") && constant.return_type.contains("const");
}

// A lazily-resolved name table.  Each name calls its accessor on first use and the value is
// cached, so an older library missing one symbol degrades per-name instead of breaking the
// module.  This is the LuaJIT backend's table with the two cdata-only reads replaced: a wxString
// is read through the UTF-8 buffer accessors and a C string through the host's `__string`, never
// through `ffi.string`.
static void EmitLazySymbolTable(std::ostream& stream, const std::string& subject,
                                const std::vector<std::pair<std::string, std::string>>& entries,
                                const std::unordered_set<std::string>& wstring_names = {},
                                const std::unordered_set<std::string>& borrowed_wstring_names = {},
                                const std::vector<EnumConstant>& enum_constants = {})
{
    stream << "\nlocal C = require(\"kwxffi_gen\")\n\n";

    if (!wstring_names.empty())
    {
        stream
            << "-- wxString* accessor result -> Lua string.  The accessor returns a new wxString\n";
        stream << "-- that this module owns, so it is converted and then deleted.\n";
        stream << "local function _ws_to_str(ptr)\n";
        stream << "    local buf = C.kwxUtf8Buffer_Create(ptr)\n";
        stream << "    local str = C.__string(C.kwxUtf8Buffer_Data(buf))\n";
        stream << "    C.kwxUtf8Buffer_Delete(buf)\n";
        stream << "    C.wxString_Delete(ptr)\n";
        stream << "    return str\n";
        stream << "end\n\n";
    }

    if (!borrowed_wstring_names.empty())
    {
        stream << "-- Borrowed wxString* accessor result -> Lua string.  The wxString belongs to\n";
        stream << "-- another object, so it is read and never released.\n";
        stream << "local function _borrow_ws(ptr)\n";
        stream << "    local buf = C.kwxUtf8Buffer_Create(ptr)\n";
        stream << "    local str = C.__string(C.kwxUtf8Buffer_Data(buf))\n";
        stream << "    C.kwxUtf8Buffer_Delete(buf)\n";
        stream << "    return str\n";
        stream << "end\n\n";
    }

    std::vector<std::string> sorted_wstring_names(wstring_names.begin(), wstring_names.end());
    std::ranges::sort(sorted_wstring_names);
    stream << "local _wstring = {";
    if (!sorted_wstring_names.empty())
    {
        stream << "\n";
    }
    for (const std::string& name: sorted_wstring_names)
    {
        stream << "    " << name << " = true,\n";
    }
    stream << "}\n\n";

    std::vector<std::string> sorted_borrowed_names(borrowed_wstring_names.begin(),
                                                   borrowed_wstring_names.end());
    std::ranges::sort(sorted_borrowed_names);
    stream << "local _borrowed_wstring = {";
    if (!sorted_borrowed_names.empty())
    {
        stream << "\n";
    }
    for (const std::string& name: sorted_borrowed_names)
    {
        stream << "    " << name << " = true,\n";
    }
    stream << "}\n\n";

    stream << "-- " << subject << ".\n";
    stream << "local _symbols = {\n";
    for (const std::pair<std::string, std::string>& entry: entries)
    {
        stream << "    " << entry.first << " = \"" << entry.second << "\",\n";
    }
    stream << "}\n\n";

    if (!enum_constants.empty())
    {
        stream << "local _enum_values = {\n";
        for (const EnumConstant& enum_constant: enum_constants)
        {
            stream << "    " << enum_constant.name << " = " << enum_constant.value << ",\n";
        }
        stream << "}\n\n";
    }
    stream << "local M = setmetatable({}, {\n";
    stream << "    __index = function(self, name)\n";
    if (!enum_constants.empty())
    {
        stream << "        local literal = _enum_values[name]\n";
        stream << "        if literal ~= nil then\n";
        stream << "            rawset(self, name, literal)\n";
        stream << "            return literal\n";
        stream << "        end\n";
    }
    stream << "        local symbol = _symbols[name]\n";
    stream << "        if symbol == nil then\n";
    stream << "            return nil\n";
    stream << "        end\n";
    stream << "        local value = C[symbol]()\n";
    stream << "        if _wstring[name] then\n";
    stream << "            value = _ws_to_str(value)\n";
    stream << "        elseif _borrowed_wstring[name] then\n";
    stream << "            value = _borrow_ws(value)\n";
    stream << "        end\n";
    stream << "        rawset(self, name, value)\n";
    stream << "        return value\n";
    stream << "    end,\n";
    stream << "})\n\n";
    stream << "return M\n";
}

void LuaCapiEmitter::GenerateEvents(const ParsedFFI& ffi_data, const fs::path& out_dir,
                                    SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "kwxffi_events_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer, "--", false);
    if (recorder != nullptr)
    {
        recorder->BeginFile("kwxffi_events_gen.lua");
        recorder->SetGroupFile("events", "kwxffi_events_gen.lua");
    }

    std::vector<EventDecl> sorted = ffi_data.events;
    std::ranges::sort(sorted,
                      [](const EventDecl& left, const EventDecl& right)
                      {
                          if (left.event_name != right.event_name)
                          {
                              return left.event_name < right.event_name;
                          }
                          return left.export_name < right.export_name;
                      });

    std::vector<std::pair<std::string, std::string>> entries;
    std::unordered_set<std::string> emitted_names;
    for (const EventDecl& event: sorted)
    {
        if (emitted_names.insert(event.event_name).second)
        {
            entries.emplace_back(event.event_name, event.export_name);
        }
    }

    EmitLazySymbolTable(writer, "Event identifiers exported through EVT_* accessors", entries);

    if (recorder != nullptr)
    {
        for (const std::pair<std::string, std::string>& entry: entries)
        {
            SurfaceItem item;
            item.name = entry.first;
            item.usage = entry.first;
            item.form = "accessor";
            item.type = "number";
            item.anchor = "    " + entry.first + " = \"";
            recorder->AddEvent(std::move(item));
        }
        recorder->EndFile(writer.str());
    }

    std::println(stderr, "  kwxffi_events_gen.lua:       {:L} events", ffi_data.events.size());
}

void LuaCapiEmitter::GenerateKeys(const ParsedFFI& ffi_data, const fs::path& out_dir,
                                  SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "kwxffi_keys_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer, "--", false);
    if (recorder != nullptr)
    {
        recorder->BeginFile("kwxffi_keys_gen.lua");
        recorder->SetGroupFile("keys", "kwxffi_keys_gen.lua");
    }

    std::vector<KeyDecl> sorted = ffi_data.keys;
    std::ranges::sort(sorted,
                      [](const KeyDecl& left, const KeyDecl& right)
                      {
                          if (left.key_name != right.key_name)
                          {
                              return left.key_name < right.key_name;
                          }
                          return left.export_name < right.export_name;
                      });

    std::vector<std::pair<std::string, std::string>> entries;
    std::unordered_set<std::string> emitted_names;
    for (const KeyDecl& key_decl: sorted)
    {
        if (emitted_names.insert(key_decl.key_name).second)
        {
            entries.emplace_back(key_decl.key_name, key_decl.export_name);
        }
    }

    EmitLazySymbolTable(writer, "Key codes exported as K_* accessors", entries);

    if (recorder != nullptr)
    {
        for (const std::pair<std::string, std::string>& entry: entries)
        {
            SurfaceItem item;
            item.name = entry.first;
            item.usage = entry.first;
            item.form = "accessor";
            item.type = "number";
            item.anchor = "    " + entry.first + " = \"";
            recorder->AddKey(std::move(item));
        }
        recorder->EndFile(writer.str());
    }

    std::println(stderr, "  kwxffi_keys_gen.lua:         {:L} keys", ffi_data.keys.size());
}

void LuaCapiEmitter::GenerateConstants(const ParsedFFI& ffi_data, const fs::path& out_dir,
                                       SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "kwxffi_constants_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer, "--", false);
    if (recorder != nullptr)
    {
        recorder->BeginFile("kwxffi_constants_gen.lua");
        recorder->SetGroupFile("constants", "kwxffi_constants_gen.lua");
    }

    std::vector<ConstantDecl> sorted = ffi_data.constants;
    std::ranges::sort(sorted,
                      [](const ConstantDecl& left, const ConstantDecl& right)
                      {
                          if (left.constant_name != right.constant_name)
                          {
                              return left.constant_name < right.constant_name;
                          }
                          return left.export_name < right.export_name;
                      });

    std::vector<std::pair<std::string, std::string>> entries;
    std::unordered_set<std::string> wstring_names;
    std::unordered_set<std::string> borrowed_wstring_names;
    std::unordered_set<std::string> emitted_names;
    for (const ConstantDecl& constant: sorted)
    {
        if (!emitted_names.insert(constant.constant_name).second)
        {
            continue;
        }
        entries.emplace_back(constant.constant_name, constant.export_name);
        if (CapiConstantIsOwnedWString(constant))
        {
            wstring_names.insert(constant.constant_name);
        }
        else if (CapiConstantIsBorrowedWString(constant))
        {
            borrowed_wstring_names.insert(constant.constant_name);
        }
    }

    // Bind the historical stock-cursor spelling a ported sample may still write.  Emit-time
    // alias only: it adds no export, so parity is unchanged and it is skipped when unbound.
    for (const StockCursorAlias& alias: STOCK_CURSOR_ALIASES)
    {
        const std::string alias_name(alias.name);
        const std::string target_name(alias.target);
        if (emitted_names.contains(alias_name) || !emitted_names.contains(target_name))
        {
            continue;
        }
        const std::vector<std::pair<std::string, std::string>>::const_iterator target =
            std::ranges::find(entries, target_name, &std::pair<std::string, std::string>::first);
        if (target == entries.end())
        {
            continue;
        }
        entries.emplace_back(alias_name, target->second);
        emitted_names.insert(alias_name);
    }
    std::ranges::sort(entries,
                      [](const std::pair<std::string, std::string>& left,
                         const std::pair<std::string, std::string>& right)
                      {
                          return left.first < right.first;
                      });

    const std::vector<EnumConstant> enum_constants = CollectEnumConstants(ffi_data);
    EmitLazySymbolTable(writer, "Scalar, wxString and pointer constants exported as accessors",
                        entries, wstring_names, borrowed_wstring_names, enum_constants);

    if (recorder != nullptr)
    {
        for (const std::pair<std::string, std::string>& entry: entries)
        {
            SurfaceItem item;
            item.name = entry.first;
            item.usage = entry.first;
            item.form = "accessor";
            item.type = "number";
            if (wstring_names.contains(entry.first) || borrowed_wstring_names.contains(entry.first))
            {
                item.type = "string";
            }
            item.anchor = "    " + entry.first + " = \"";
            const std::unordered_map<std::string, long long>::const_iterator value_iter =
                ffi_data.constant_values.find(entry.first);
            if (item.type != "string" && value_iter != ffi_data.constant_values.end())
            {
                item.value = value_iter->second;
            }
            recorder->AddConstant(std::move(item));
        }
        for (const EnumConstant& enum_constant: enum_constants)
        {
            SurfaceItem item;
            item.name = enum_constant.name;
            item.usage = enum_constant.name;
            item.form = "const";
            item.type = "number";
            item.value = enum_constant.value;
            item.anchor = "    " + std::string(enum_constant.name) + " = ";
            recorder->AddConstant(std::move(item));
        }
        recorder->EndFile(writer.str());
    }

    std::println(stderr, "  kwxffi_constants_gen.lua:    {:L} constants",
                 ffi_data.constants.size() + enum_constants.size());
}

// -------------------------------------------------------------------------
// GenerateInto
// -------------------------------------------------------------------------

void LuaCapiEmitter::GenerateInto(const ParsedFFI& ffi_data, const fs::path& out_dir,
                                  SurfaceRecorder* recorder)
{
    if (!EnsureDirectory(out_dir))
    {
        return;
    }

    // The typed-stub surface is built once: the manifest, the crate and the signature indexes
    // all describe the same rows, and a missing signature is reported exactly once.
    GenerateStubSurface(ffi_data, out_dir);

    GenerateStubLayer(ffi_data, out_dir);
    GenerateEvents(ffi_data, out_dir, recorder);
    GenerateKeys(ffi_data, out_dir, recorder);
    GenerateConstants(ffi_data, out_dir, recorder);

    GenerateHelpers(out_dir, recorder);
    GenerateIdiomaticClasses(ffi_data, out_dir, recorder);
    GenerateIdiomaticFreeFunctions(ffi_data, out_dir, recorder);
}

// -------------------------------------------------------------------------
// Idiomatic layer: helpers
// -------------------------------------------------------------------------

// One row per function kwxffi_helpers_gen.lua declares, in emission order.  The anchor is the
// exact leading text of the declaration, which is what EndFile resolves to a line.
static const std::array<std::pair<std::string_view, std::string_view>, 11> kHelperLayer = { {
    { "wxs", "number" },
    { "wxs_free", "void" },
    { "wxs_to_str", "string" },
    { "borrow_wxs", "string" },
    { "with_wxs", "any" },
    { "cstr_to_str", "string" },
    { "borrow_cstr", "string" },
    { "ptr", "number|nil" },
    { "wrap", "table|nil" },
    { "to_bool", "boolean" },
    { "from_bool", "number" },
} };

void LuaCapiEmitter::GenerateHelpers(const fs::path& out_dir, SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "kwxffi_helpers_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer, "--", false);
    writer << "-- Helper utilities for the portable Lua bindings.\n";
    writer << "-- Required by every generated class module.\n";
    writer << "--\n";
    writer
        << "-- A handle is a plain Lua number and a null pointer is nil (D3.3), so nothing here\n";
    writer
        << "-- tests `type(value) == \"cdata\"` -- only a wrapper table is recognised by type.\n";
    writer << "\n";
    writer << "local C = require(\"kwxffi_gen\")\n";
    writer << "\n";
    writer << "local M = {}\n";
    writer << "\n";

    writer << "--- Create a wxString from a Lua string. nil is treated as empty string.\n";
    writer << "--- @param str string|nil\n";
    writer << "--- @return number wxString handle\n";
    writer << "function M.wxs(str)\n";
    writer << "    return C.wxString_CreateUTF8(str or \"\")\n";
    writer << "end\n\n";

    writer << "--- Free a wxString.\n";
    writer << "--- @param ws number|nil\n";
    writer << "function M.wxs_free(ws)\n";
    writer << "    if ws ~= nil then\n";
    writer << "        C.wxString_Delete(ws)\n";
    writer << "    end\n";
    writer << "end\n\n";

    writer << "--- Convert a wxString handle to a Lua string, then free the wxString.\n";
    writer << "--- @param ws_ptr number wxString handle returned by a stub\n";
    writer << "--- @return string\n";
    writer << "function M.wxs_to_str(ws_ptr)\n";
    writer << "    if ws_ptr == nil or tonumber(ws_ptr) == 0 then return \"\" end\n";
    writer << "    local buf = C.kwxUtf8Buffer_Create(ws_ptr)\n";
    writer << "    local str = C.__string(C.kwxUtf8Buffer_Data(buf))\n";
    writer << "    C.kwxUtf8Buffer_Delete(buf)\n";
    writer << "    C.wxString_Delete(ws_ptr)\n";
    writer << "    return str\n";
    writer << "end\n\n";

    writer << "--- Read a borrowed wxString handle WITHOUT freeing it. A hook callback argument,\n";
    writer << "--- or any wxString owned by another object, must be read this way: wxs_to_str()\n";
    writer << "--- deletes its argument and would corrupt the heap here.\n";
    writer << "--- @param ws_ptr number wxString handle owned by the callee\n";
    writer << "--- @return string\n";
    writer << "function M.borrow_wxs(ws_ptr)\n";
    writer << "    if ws_ptr == nil or tonumber(ws_ptr) == 0 then return \"\" end\n";
    writer << "    local buf = C.kwxUtf8Buffer_Create(ws_ptr)\n";
    writer << "    local str = C.__string(C.kwxUtf8Buffer_Data(buf))\n";
    writer << "    C.kwxUtf8Buffer_Delete(buf)\n";
    writer << "    return str\n";
    writer << "end\n\n";

    writer << "--- Borrow a wxString for the duration of fn and free it on every exit path.\n";
    writer << "--- The handle is valid only inside fn; do not store it.\n";
    writer << "--- @param str string\n";
    writer << "--- @param fn fun(ws: number): any\n";
    writer << "--- @return any\n";
    writer << "function M.with_wxs(str, fn)\n";
    writer << "    local ws = M.wxs(str)\n";
    writer << "    local ok, result = pcall(fn, ws)\n";
    writer << "    M.wxs_free(ws)\n";
    writer << "    if not ok then\n";
    writer << "        error(result, 0)\n";
    writer << "    end\n";
    writer << "    return result\n";
    writer << "end\n\n";

    writer << "--- Convert a strdup'ed UTF-8 C string to a Lua string, then release it with the\n";
    writer << "--- library allocator.\n";
    writer << "--- @param ptr number|nil C string pointer returned by a stub\n";
    writer << "--- @return string\n";
    writer << "function M.cstr_to_str(ptr)\n";
    writer << "    local s = C.__string(ptr)\n";
    writer << "    C.wxCFree(ptr)\n";
    writer << "    return s\n";
    writer << "end\n\n";

    writer
        << "--- Read a borrowed UTF-8 C string without freeing it. The buffer belongs to another\n";
    writer << "--- object (or is one of the call's own arguments), so wxCFree must not touch it.\n";
    writer << "--- @param ptr number|nil C string pointer returned by a stub\n";
    writer << "--- @return string\n";
    writer << "function M.borrow_cstr(ptr)\n";
    writer << "    return C.__string(ptr)\n";
    writer << "end\n\n";

    writer
        << "--- Extract the handle from a wrapper object.  A wrapper is the only value that is a\n";
    writer << "--- table; a handle is a number and a null pointer is nil, so both pass through.\n";
    writer << "--- @param obj table|number|nil\n";
    writer << "--- @return number|nil\n";
    writer << "function M.ptr(obj)\n";
    writer << "    if obj == nil then return nil end\n";
    writer << "    if type(obj) == \"table\" then return obj._ptr end\n";
    writer << "    return obj\n";
    writer << "end\n\n";

    writer << "M._wrap_cache = {}\n\n";
    writer << "--- Wrap a handle returned by a stub in its generated class module.\n";
    writer << "--- A wrapper table is returned unchanged, so a consumer may call this on an\n";
    writer << "--- already-wrapped value.\n";
    writer << "--- @param module_name string generated class module, e.g. \"wxsize_gen\"\n";
    writer << "--- @param ptr number|table|nil handle or existing wrapper\n";
    writer << "--- @param owned boolean|nil true when the caller owns the native allocation\n";
    writer << "--- @return table|nil\n";
    writer << "function M.wrap(module_name, ptr, owned)\n";
    writer << "    if ptr == nil then return nil end\n";
    writer << "    if type(ptr) == \"table\" then return ptr end\n";
    writer << "    if tonumber(ptr) == 0 then return nil end\n";
    writer << "    local mod = M._wrap_cache[module_name]\n";
    writer << "    if mod == nil then\n";
    writer << "        mod = require(module_name)\n";
    writer << "        M._wrap_cache[module_name] = mod\n";
    writer << "    end\n";
    writer << "    return mod.FromPtr(ptr, owned)\n";
    writer << "end\n\n";

    writer << "--- Convert a C int to a Lua boolean.\n";
    writer << "--- @param val number\n";
    writer << "--- @return boolean\n";
    writer << "function M.to_bool(val) return val ~= 0 end\n\n";

    writer << "--- Convert a Lua boolean to C int (1 or 0).\n";
    writer << "--- @param val boolean\n";
    writer << "--- @return number\n";
    writer << "function M.from_bool(val) return val and 1 or 0 end\n\n";

    writer << "return M\n";

    if (recorder != nullptr)
    {
        const std::string text = writer.str();
        recorder->BeginFile("kwxffi_helpers_gen.lua");
        recorder->SetHelperGroup(
            "wx_capi/kwxffi_helpers_gen.lua",
            { "The tree is reached through require(\"kwx_stubs\"), the host's typed-stub "
              "table; there is no ffi.cdef and no ffi.C." });
        for (const std::pair<std::string_view, std::string_view>& row: kHelperLayer)
        {
            recorder->AddHelper(
                SurfaceLayerItem { .name = std::string(row.first),
                                   .ret = std::string(row.second),
                                   .anchor = "function M." + std::string(row.first) + "(" });
        }
        recorder->EndFile(text);
    }

    std::println(stderr, "  kwxffi_helpers_gen.lua:      helper utilities");
}

// -------------------------------------------------------------------------
// Idiomatic layer: one module per class
// -------------------------------------------------------------------------

void LuaCapiEmitter::EmitIdiomaticClassFile(std::ostream& output, const ClassInfo& class_info,
                                            const ParsedFFI& ffi_data, SurfaceRecorder* recorder)
{
    WriteGeneratedHeader(output, "--", false);
    output << "-- Portable binding: every call goes to a typed stub; nothing is declared to ffi.\n";
    output << "local C = require(\"kwxffi_gen\")\n";
    output << "local _H = require(\"kwxffi_helpers_gen\")\n";
    output << "\n";

    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi_data);
    const std::string parent_name =
        CapiFindWrappedParent(class_info.name, ffi_data, wrapped_classes);

    if (!parent_name.empty())
    {
        output << "local _parent = require(\"" << CapiClassModuleName(parent_name) << "\")\n";
        output << "local M = setmetatable({}, { __index = _parent })\n";
    }
    else
    {
        output << "local M = {}\n";
    }
    output << "local MT = { __index = M }\n\n";

    output << "--- Wrap an existing handle.  The wrapper does not own the native object unless\n";
    output << "--- `owned` is true, so Delete() is a no-op on a borrowed wrapper.\n";
    output << "--- @param ptr number|table|nil\n";
    output << "--- @param owned boolean|nil\n";
    output << "--- @return table|nil\n";
    output << "function M.FromPtr(ptr, owned)\n";
    output << "    if ptr == nil then return nil end\n";
    output << "    if type(ptr) == \"table\" then return ptr end\n";
    output << "    return setmetatable({ _ptr = ptr, _borrowed = not owned }, MT)\n";
    output << "end\n\n";

    // Mixins: own members must outrank a mixin, and a mixin must outrank an inherited member.
    // `rawget(M, _k)` is the test because `M[_k]` follows __index into the parent module.
    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        ffi_data.mixin_map.find(class_info.name);
    if (mixin_iter != ffi_data.mixin_map.end())
    {
        for (const std::string& mixin_name: mixin_iter->second)
        {
            if (!wrapped_classes.contains(mixin_name) || kSkipClass.contains(mixin_name))
            {
                continue;
            }
            const std::string local_name = "_mixin_" + mixin_name;
            output << "local " << local_name << " = require(\"" << CapiClassModuleName(mixin_name)
                   << "\")\n";
            output << "-- rawget, not M[_k]: a mixin member outranks one reachable only through\n";
            output << "-- the parent chain.  Members defined below still outrank the mixin.\n";
            output << "for _k, _v in pairs(" << local_name
                   << ") do if rawget(M, _k) == nil then M[_k] = _v end end\n";
        }
        output << "\n";
    }

    output << "--- Get the underlying handle.\n";
    output << "function M:Ptr() return self._ptr end\n\n";

    std::unordered_set<std::string> emitted_members;
    bool has_delete = false;

    // Constructors.
    for (const FunctionDecl& func: class_info.methods)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        if (!func.is_constructor || func.has_self)
        {
            continue;
        }
        if (!emitted_members.insert(func.method_name).second)
        {
            continue;
        }

        std::vector<std::vector<CapiIdiomParam>> groups;
        for (const Param& param: func.params)
        {
            if (param.macro_name == "TSelf")
            {
                continue;
            }
            groups.push_back(CapiConvertParam(param, /*in_constructor=*/true));
        }

        output << "--- Constructor: " << CFuncName(func) << "\n";
        output << "function M." << func.method_name << "(";
        EmitParamNames(output, groups);
        output << ")\n";
        if (recorder != nullptr)
        {
            SurfaceMethod record;
            record.name = func.method_name;
            record.kind = "function";
            for (const std::vector<CapiIdiomParam>& group: groups)
            {
                for (const CapiIdiomParam& lua_param: group)
                {
                    record.params.push_back(lua_param.name);
                }
            }
            record.ret = class_info.name;
            record.owned = true;
            record.anchor = "function M." + func.method_name + "(";
            recorder->AddCtor(class_info.name, std::move(record));
        }

        EmitPreCalls(output, groups);
        output << "    local ptr = " << BuildStubCall(func, groups, "") << "\n";
        EmitPostCalls(output, groups);
        output << "    if ptr == nil or tonumber(ptr) == 0 then return nil end\n";
        output << "    return setmetatable({ _ptr = ptr }, MT)\n";
        output << "end\n\n";
    }

    // Methods.
    for (const FunctionDecl& func: class_info.methods)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        if (func.is_constructor && !func.has_self)
        {
            continue;
        }
        if (func.is_destructor)
        {
            continue;
        }
        if (!emitted_members.insert(func.method_name).second)
        {
            continue;
        }

        const bool is_void = CapiIsVoidReturn(func.return_type);
        const bool is_static = IsStaticClassFunction(func, class_info, /*member_of_class=*/true);

        std::vector<std::vector<CapiIdiomParam>> groups;
        for (std::size_t index = 0; index < func.params.size(); ++index)
        {
            if (!is_static && index == 0)
            {
                continue;  // Receiver: forwarded as self._ptr
            }
            groups.push_back(CapiConvertParam(func.params[index], /*in_constructor=*/false));
        }
        const bool has_post_calls = HasPostCalls(groups);

        const std::string hook_helper = HookHelperClassNameFor(ffi_data, class_info, func);
        if (!hook_helper.empty())
        {
            output << "--- " << func.method_name << " is a hook setter of the " << hook_helper
                   << " subclass, not of the plain " << class_info.name
                   << " this module creates.\n";
            output << "--- The C " << CFuncName(func) << " export casts its receiver to "
                   << hook_helper << ",\n";
            output << "--- so calling it here writes past the end of a plain " << class_info.name
                   << " allocation.\n";
            output << "--- Create the hook-carrying object and set the callback on that:\n";
            output << "---     local obj = require(\"" << CapiClassModuleName(hook_helper)
                   << "\").Create(nil)\n";
            output << "---     obj:" << func.method_name << "(fn)\n";
        }

        output << (is_static ? "function M." : "function M:") << func.method_name << "(";
        EmitParamNames(output, groups);
        output << ")\n";
        if (recorder != nullptr)
        {
            SurfaceMethod record;
            record.name = func.method_name;
            for (const std::vector<CapiIdiomParam>& group: groups)
            {
                for (const CapiIdiomParam& lua_param: group)
                {
                    record.params.push_back(lua_param.name);
                }
            }
            record.ret = CapiSurfaceReturnType(func, wrapped_classes);
            record.is_static = is_static;
            record.anchor =
                std::string(is_static ? "function M." : "function M:") + func.method_name + "(";
            recorder->AddMethod(class_info.name, std::move(record));
        }

        if (!hook_helper.empty())
        {
            output << "    error(\"" << func.method_name
                   << " is only available on the hook-carrying " << hook_helper
                   << "; create it with require(\\\"" << CapiClassModuleName(hook_helper)
                   << "\\\").Create(nil)\")\n";
            output << "end\n\n";
            continue;
        }

        EmitPreCalls(output, groups);
        const std::string call = BuildStubCall(func, groups, is_static ? "" : "self._ptr");

        if (is_void)
        {
            output << "    " << call << "\n";
            EmitPostCalls(output, groups);
        }
        else if (has_post_calls)
        {
            output << "    local _result = " << CapiWrappedReturnExpr(func, call, wrapped_classes)
                   << "\n";
            EmitPostCalls(output, groups);
            output << "    return _result\n";
        }
        else
        {
            output << "    return " << CapiWrappedReturnExpr(func, call, wrapped_classes) << "\n";
        }
        output << "end\n\n";
    }

    // Destructor, and a Delete that takes extra arguments (a list-item remove).
    for (const FunctionDecl& func: class_info.methods)
    {
        if (!IsValidFunction(func) || !func.is_destructor)
        {
            continue;
        }

        const bool is_static = IsStaticClassFunction(func, class_info, /*member_of_class=*/true);
        bool has_non_receiver_params = false;
        for (std::size_t index = 0; index < func.params.size(); ++index)
        {
            if (!is_static && index == 0)
            {
                continue;
            }
            has_non_receiver_params = true;
        }

        if (!has_non_receiver_params)
        {
            output << "--- Delete the underlying C++ object.\n";
            output << "function M:Delete()\n";
            output << "    if self._ptr ~= nil and not self._borrowed then\n";
            output << "        C." << CFuncName(func) << "(self._ptr)\n";
            output << "        self._ptr = nil\n";
            output << "    end\n";
            output << "end\n\n";
            has_delete = true;
            continue;
        }

        if (!emitted_members.insert(func.method_name).second)
        {
            continue;
        }
        std::vector<std::vector<CapiIdiomParam>> groups;
        for (std::size_t index = 0; index < func.params.size(); ++index)
        {
            if (!is_static && index == 0)
            {
                continue;
            }
            groups.push_back(CapiConvertParam(func.params[index], /*in_constructor=*/false));
        }
        const bool has_post_calls = HasPostCalls(groups);

        output << (is_static ? "function M." : "function M:") << func.method_name << "(";
        EmitParamNames(output, groups);
        output << ")\n";
        if (recorder != nullptr)
        {
            SurfaceMethod record;
            record.name = func.method_name;
            for (const std::vector<CapiIdiomParam>& group: groups)
            {
                for (const CapiIdiomParam& lua_param: group)
                {
                    record.params.push_back(lua_param.name);
                }
            }
            record.ret = CapiSurfaceReturnType(func, wrapped_classes);
            record.is_static = is_static;
            record.anchor =
                std::string(is_static ? "function M." : "function M:") + func.method_name + "(";
            recorder->AddMethod(class_info.name, std::move(record));
        }
        EmitPreCalls(output, groups);
        const std::string call = BuildStubCall(func, groups, is_static ? "" : "self._ptr");
        if (CapiIsVoidReturn(func.return_type))
        {
            output << "    " << call << "\n";
            EmitPostCalls(output, groups);
        }
        else if (has_post_calls)
        {
            output << "    local _result = " << CapiWrappedReturnExpr(func, call, wrapped_classes)
                   << "\n";
            EmitPostCalls(output, groups);
            output << "    return _result\n";
        }
        else
        {
            output << "    return " << CapiWrappedReturnExpr(func, call, wrapped_classes) << "\n";
        }
        output << "end\n\n";
    }

    if (recorder != nullptr)
    {
        SurfaceClass class_record;
        class_record.name = class_info.name;
        class_record.file = CapiClassFileName(class_info.name);
        class_record.parent = parent_name;
        if (class_info.is_mixin)
        {
            class_record.kind = "mixin";
        }
        if (has_delete)
        {
            class_record.dispose = "Delete";
            SurfaceMethod delete_record;
            delete_record.name = "Delete";
            delete_record.ret = "nil";
            delete_record.anchor = "function M:Delete()";
            recorder->AddMethod(class_info.name, std::move(delete_record));
        }
        const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
            ffi_data.mixin_map.find(class_info.name);
        if (mixin_iter != ffi_data.mixin_map.end())
        {
            class_record.mixins = mixin_iter->second;
        }
        recorder->AddClass(std::move(class_record));
    }

    output << "return M\n";
}

void LuaCapiEmitter::GenerateIdiomaticClasses(const ParsedFFI& ffi_data, const fs::path& out_dir,
                                              SurfaceRecorder* recorder)
{
    const fs::path master_path = out_dir / "kwxffi_idiomatic_gen.lua";
    ConditionalFileWriter master(master_path);
    if (!master.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + master_path.string());
        return;
    }
    WriteGeneratedHeader(master, "--", false);
    master << "-- Master module for the portable wxWidgets wrappers.\n";
    master << "-- Usage: local wx = require(\"kwxffi_idiomatic_gen\")\n";
    master << "--        local btn = wx.wxButton.Create(parent, id, \"OK\", ...)\n";
    master << "--        btn:SetLabel(\"Cancel\")\n";
    master << "\n";
    master << "local M = {}\n\n";

    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi_data);

    std::size_t class_count = 0;
    std::size_t skipped_count = 0;
    std::size_t method_count = 0;

    for (const ClassInfo& class_decl: ffi_data.classes)
    {
        if (!wrapped_classes.contains(class_decl.name))
        {
            continue;
        }
        if (kSkipClass.contains(class_decl.name))
        {
            ++skipped_count;
            continue;
        }

        const std::string file_name = CapiClassFileName(class_decl.name);
        const fs::path file_path = out_dir / file_name;

        ConditionalFileWriter writer(file_path);
        if (!writer.is_open())
        {
            ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + file_path.string());
            continue;
        }
        ++class_count;

        if (recorder != nullptr)
        {
            recorder->BeginFile(file_name);
        }
        EmitIdiomaticClassFile(writer, class_decl, ffi_data, recorder);
        if (recorder != nullptr)
        {
            recorder->EndFile(writer.str());
        }

        for (const FunctionDecl& func: class_decl.methods)
        {
            if (IsValidFunction(func))
            {
                ++method_count;
            }
        }

        master << "M." << class_decl.name << " = require(\"" << CapiClassModuleName(class_decl.name)
               << "\")\n";
    }

    master << "\n";
    master << "local _freefuncs = require(\"kwxffi_freefuncs_idiomatic_gen\")\n";
    master << "for _k, _v in pairs(_freefuncs) do if M[_k] == nil then M[_k] = _v end end\n";
    master << "\nreturn M\n";

    std::print(stderr, "  kwxffi_idiomatic_gen.lua:    {} classes, {} methods", class_count,
               method_count);
    if (skipped_count != 0)
    {
        std::print(stderr, " ({} skipped)", skipped_count);
    }
    std::println(stderr, "");
}

void LuaCapiEmitter::GenerateIdiomaticFreeFunctions(const ParsedFFI& ffi_data,
                                                    const fs::path& out_dir,
                                                    SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "kwxffi_freefuncs_idiomatic_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer, "--", false);
    writer << "local C = require(\"kwxffi_gen\")\n";
    writer << "local _H = require(\"kwxffi_helpers_gen\")\n";
    writer << "\n";
    writer << "local M = {}\n\n";
    if (recorder != nullptr)
    {
        recorder->BeginFile("kwxffi_freefuncs_idiomatic_gen.lua");
        recorder->SetFreeFile("kwxffi_freefuncs_idiomatic_gen.lua");
    }

    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi_data);

    std::size_t count = 0;
    for (const FunctionDecl& func: ffi_data.free_functions)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }

        std::vector<std::vector<CapiIdiomParam>> groups;
        groups.reserve(func.params.size());
        for (const Param& param: func.params)
        {
            groups.push_back(CapiConvertParam(param, /*in_constructor=*/false));
        }

        writer << "function M." << CFuncName(func) << "(";
        EmitParamNames(writer, groups);
        writer << ")\n";
        EmitPreCalls(writer, groups);

        const std::string call = BuildStubCall(func, groups, "");
        if (CapiIsVoidReturn(func.return_type))
        {
            writer << "    " << call << "\n";
            EmitPostCalls(writer, groups);
        }
        else if (HasPostCalls(groups))
        {
            writer << "    local _result = " << CapiWrappedReturnExpr(func, call, wrapped_classes)
                   << "\n";
            EmitPostCalls(writer, groups);
            writer << "    return _result\n";
        }
        else
        {
            writer << "    return " << CapiWrappedReturnExpr(func, call, wrapped_classes) << "\n";
        }
        writer << "end\n\n";
        if (recorder != nullptr)
        {
            SurfaceFreeFunction record;
            record.name = CFuncName(func);
            for (const std::vector<CapiIdiomParam>& group: groups)
            {
                for (const CapiIdiomParam& lua_param: group)
                {
                    record.params.push_back(lua_param.name);
                }
            }
            record.ret = CapiSurfaceReturnType(func, wrapped_classes);
            record.owned = CapiIsWrappedClassReturn(func, wrapped_classes) && func.returns_owned;
            if (record.owned)
            {
                record.dispose = ":Delete()";
            }
            record.anchor = "function M." + CFuncName(func) + "(";
            recorder->AddFree(std::move(record));
        }
        ++count;
    }

    writer << "return M\n";
    if (recorder != nullptr)
    {
        recorder->EndFile(writer.str());
    }

    std::println(stderr, "  kwxffi_freefuncs_idiomatic_gen.lua: {} free functions", count);
}

// -------------------------------------------------------------------------
// App output: events.lua and app.lua
// -------------------------------------------------------------------------

// events.lua.  The LuaJIT copy builds a C callback with `ffi.typeof`/`ffi.cast`, which needs
// LuaJIT's parser and its cdata representation.  This copy asks the host for the same thing
// through the stub table: `__callback(fn, arity)` returns the address of a per-signature
// trampoline, `__release(address)` returns the slot, and the data word a shared closure carries
// is a host-owned 8-byte cell (`__box_int`/`__unbox_int`/`__box_free`) because a Lua number
// cannot be handed to C by address without one.
void LuaCapiEmitter::GenerateEventsFile(const fs::path& app_dir)
{
    static constexpr std::string_view kEventsModule = R"EVENTS(--[[
    wx_capi/events.lua — Event callback system for the portable bindings

    Bridges Lua handlers to wxWidgets events through the kwxFFI wxClosure/wxCallback
    mechanism, over typed stubs instead of ffi.cdef.

    Architecture:
        Lua handler → trampoline → wxClosure → wxCallback → wxEvtHandler_Connect
        wxWidgets event → wxCallback::Invoke → wxClosure::Invoke → trampoline → pcall(handler)

    Host primitives this module requires from require("kwx_stubs"):
        __callback(fn, arity) -> integer   address of an arity-matched trampoline, anchored
        __release(address)                 release a trampoline created by __callback
        __box_int(value) -> integer        address of an anchored 8-byte cell
        __unbox_int(address) -> integer    the integer in that cell
        __box_free(address)                release the cell

    A handle is a plain Lua number and a null pointer is nil (D3.3), so `evt == nil` is the
    null-event destruction signal and `tonumber(ptr) == 0` is a null handle.  Nothing here
    tests `type(value) == "cdata"`; that spelling is Defect B and can never be true.

    Sharing one callback between widgets — connect_shared() / bind_shared():
        A trampoline slot is a scarce resource: connect() allocates one per connection and
        returns it only when that connection is released, so wiring one notification onto 85
        page instances costs 85 slots.  connect_shared() allocates one slot per
        (handler, event type) pair and reuses it, so the same 85 pages cost one slot per event
        type.  Each connection keeps its own wxClosure, handler binding and release.

    Releasing a connection:
        - a window that is destroyed emits the null-event destruction signal, which drops that
          connection and returns its share of the trampoline slot;
        - events.disconnect_all(obj_ptr) releases every connection of one window;
        - events.disconnect(cb_id) releases a single connection.
]]

local C = require("kwxffi_gen")

-- ============================================================================
-- Callback Registry
-- ============================================================================

local _M = {}

-- callback_id -> connection record:
--   cb_id, address, closure, handler, obj_ptr, event_type, id, map_key, released,
--   shared, pool_handler, box
local registry = {}
local next_id = 1

-- Map: "<handle>:<event_type>:<id>" -> { callback_id, ... }
local handler_map = {}

-- shared_pool[handler][event_type] = { address = integer, refs = n, freed = bool }
local shared_pool = {}

-- The trampoline arity of ClosureFun: void(void*, void*, void*).
local CLOSURE_ARITY = 3

local function error_handler(err)
    return debug.traceback(tostring(err), 2)
end

local function connection_key(obj_ptr, event_type, id)
    return tostring(tonumber(obj_ptr) or 0) .. ":" .. event_type .. ":" .. id
end

-- Report an error raised by a Lua handler.  It never propagates: the caller is C.
local function dispatch(entry, evt)
    local ok, err = xpcall(entry.handler, error_handler, evt)
    if not ok then
        io.stderr:write("event handler error:\n")
        io.stderr:write(tostring(err) .. "\n")
    end
end

local function track(entry)
    registry[entry.cb_id] = entry
    local ids = handler_map[entry.map_key]
    if ids == nil then
        ids = {}
        handler_map[entry.map_key] = ids
    end
    table.insert(ids, entry.cb_id)
end

-- Drop a connection's bookkeeping and give back its share of the trampoline slot.  Also
-- called from the null-event destruction signal, which runs INSIDE the callback, so it never
-- releases the trampoline it is running on: a single connection's slot is returned by
-- reclaim(), and a shared slot by the last connection to leave.
local function unlink(entry)
    if entry == nil or entry.released then
        return
    end
    entry.released = true
    registry[entry.cb_id] = nil

    local ids = handler_map[entry.map_key]
    if ids then
        for index, value in ipairs(ids) do
            if value == entry.cb_id then
                table.remove(ids, index)
                break
            end
        end
        if #ids == 0 then
            handler_map[entry.map_key] = nil
        end
    end

    local shared = entry.shared
    if shared == nil then
        return
    end
    shared.refs = shared.refs - 1
    if shared.refs <= 0 then
        local pool = shared_pool[entry.pool_handler]
        if pool then
            pool[entry.event_type] = nil
            if next(pool) == nil then
                shared_pool[entry.pool_handler] = nil
            end
        end
    end
end

-- Free the trampoline a released connection held.  Only ever called after
-- wxEvtHandler_Disconnect has returned: Disconnect destroys the wxCallback, whose ~wxClosure
-- runs the null-event signal, and a trampoline may not be released from inside its own
-- invocation.
local function reclaim(entry)
    local shared = entry.shared
    if shared ~= nil then
        if shared.refs > 0 or shared.freed then
            return
        end
        shared.freed = true
        if shared.address ~= nil then
            local address = shared.address
            shared.address = nil
            C.__release(address)
        end
        return
    end
    if entry.address ~= nil then
        local address = entry.address
        entry.address = nil
        C.__release(address)
    end
    if entry.box ~= nil then
        local box = entry.box
        entry.box = nil
        C.__box_free(box)
    end
end

-- ============================================================================
-- connect()
-- ============================================================================
-- Connect a Lua function to a wxWidgets event on a given object.
--
-- Parameters:
--   obj_ptr    — handle of the wxEvtHandler, e.g. window:Ptr()
--   event_type — integer event type, e.g. wx.EVT_BUTTON
--   handler    — Lua function, called as handler(evt_ptr) where evt_ptr is a handle
--   id         — optional: window id for the event source (default -1 = wxID_ANY)
--
-- The handler receives the wxEvent as a handle.  When it needs methods from a concrete event
-- class, wrap it with that class's generated non-owning constructor:
--
--   local checked = require("wxcommandevent_gen").FromPtr(evt):IsChecked()
--
-- Returns: callback_id for later disconnection

function _M.connect(obj_ptr, event_type, handler, id)
    id = id or -1

    local cb_id = next_id
    next_id = next_id + 1

    local address = C.__callback(function(fun, data, evt)
        local entry = registry[cb_id]
        if entry == nil then
            return
        end

        -- evt == nil means wxWidgets is destroying the closure: drop the entry now.
        if evt == nil then
            unlink(entry)
            return
        end

        dispatch(entry, evt)
    end, CLOSURE_ARITY)

    local closure = C.wxClosure_Create(address, nil)

    track({
        cb_id = cb_id,
        address = address,
        closure = closure,
        handler = handler,
        obj_ptr = obj_ptr,
        event_type = event_type,
        id = id,
        map_key = connection_key(obj_ptr, event_type, id),
    })

    C.wxEvtHandler_Connect(obj_ptr, id, id, event_type, closure)

    return cb_id
end

-- ============================================================================
-- connect_shared()
-- ============================================================================
-- Connect a Lua function to an event type, reusing one trampoline for every connection that
-- names the same (handler, event type) pair.  Parameters and return value are those of
-- connect(); only the cost model differs.

function _M.connect_shared(obj_ptr, event_type, handler, id)
    id = id or -1

    local pool = shared_pool[handler]
    if pool == nil then
        pool = {}
        shared_pool[handler] = pool
    end

    local shared = pool[event_type]
    if shared == nil then
        shared = { refs = 0, freed = false }
        -- One callback for every connection using this handler and event type.  The closure's
        -- data word carries the connection id, so one callback dispatches each event to the
        -- connection it belongs to and releases the right connection when wxWidgets destroys
        -- its handler.
        shared.address = C.__callback(function(fun, data, evt)
            if data == nil then
                return
            end
            local cb_id = C.__unbox_int(data)
            local entry = registry[cb_id]
            if entry == nil then
                return
            end

            if evt == nil then
                unlink(entry)
                return
            end

            dispatch(entry, evt)
        end, CLOSURE_ARITY)
        pool[event_type] = shared
    end
    shared.refs = shared.refs + 1

    local cb_id = next_id
    next_id = next_id + 1

    -- The data word outlives the call: the closure stores its address, and the record anchors
    -- the cell so it is not released while C still reads it.
    local box = C.__box_int(cb_id)
    local closure = C.wxClosure_Create(shared.address, box)

    track({
        cb_id = cb_id,
        closure = closure,
        handler = handler,
        obj_ptr = obj_ptr,
        event_type = event_type,
        id = id,
        map_key = connection_key(obj_ptr, event_type, id),
        shared = shared,
        pool_handler = handler,
        box = box,
    })

    C.wxEvtHandler_Connect(obj_ptr, id, id, event_type, closure)

    return cb_id
end

-- bind_shared() — connect_shared() for the wrapper a sample holds (window, frame, ...).
-- Returns nil for a nil wrapper.

function _M.bind_shared(obj, event_type, handler, id)
    if obj == nil then
        return nil
    end
    if type(obj) == "table" then
        obj = obj._ptr
    end
    return _M.connect_shared(obj, event_type, handler, id)
end

-- ============================================================================
-- disconnect()
-- ============================================================================

function _M.disconnect(cb_id)
    local entry = registry[cb_id]
    if not entry then
        return false
    end

    -- Disconnect destroys the wxCallback, whose ~wxClosure emits the null-event destruction
    -- signal: the entry may already be released when this call returns.  unlink() and
    -- reclaim() are idempotent, so both orders are safe.
    C.wxEvtHandler_Disconnect(entry.obj_ptr, entry.id, entry.id, entry.event_type, 0)

    unlink(entry)
    reclaim(entry)
    return true
end

-- ============================================================================
-- disconnect_all()
-- ============================================================================

function _M.disconnect_all(obj_ptr)
    local prefix = tostring(tonumber(obj_ptr) or 0) .. ":"
    local to_remove = {}

    for key, ids in pairs(handler_map) do
        if key:sub(1, #prefix) == prefix then
            for _, cb_id in ipairs(ids) do
                table.insert(to_remove, cb_id)
            end
        end
    end

    for _, cb_id in ipairs(to_remove) do
        _M.disconnect(cb_id)
    end
end

-- ============================================================================
-- shutdown()
-- ============================================================================
-- Disconnect ALL handlers for ALL objects and release every trampoline.  MUST be called
-- before lua_close() to prevent wxClosure destructors from calling released trampolines.

function _M.shutdown()
    local all_ids = {}
    for cb_id in pairs(registry) do
        table.insert(all_ids, cb_id)
    end

    for _, cb_id in ipairs(all_ids) do
        _M.disconnect(cb_id)
    end

    handler_map = {}
    shared_pool = {}
end

-- ============================================================================
-- stats() — for debugging
-- ============================================================================

function _M.stats()
    local count = 0
    for _ in pairs(registry) do
        count = count + 1
    end
    local shared_count = 0
    for _, pool in pairs(shared_pool) do
        for _ in pairs(pool) do
            shared_count = shared_count + 1
        end
    end
    return {
        active_callbacks = count,
        shared_callbacks = shared_count,
        next_id = next_id,
    }
end

return _M
)EVENTS";

    const fs::path path = app_dir / "events.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer, "--");
    writer << kEventsModule;
}

void LuaCapiEmitter::GenerateAppFile(const fs::path& app_dir)
{
    static constexpr std::string_view kAppModule = R"APP(--[[
    wx_capi/app.lua — Application class for the portable bindings

    Provides the wx.App class for managing the application lifecycle.  The kwxApp_* entry
    points come from the kwxFFI bridge (include/kwxapp_host.h) and are reached through the
    typed stubs in require("kwx_stubs"), like every other export.

    Usage:
        local app = wx.App()
        -- ... create windows ...
        app:MainLoop()
]]

local C = require("kwxffi_gen")

-- ============================================================================
-- App Class
-- ============================================================================

local App = {}
App.__index = App

-- Create a new wxApp wrapper.
-- Note: the actual wxApp is created and managed by the host (kwxApp_Initialize).
function App.new()
    local self = setmetatable({}, App)
    return self
end

-- Run the main event loop.
function App:MainLoop()
    return C.kwxApp_MainLoop()
end

-- Request to exit the main loop.
function App:ExitMainLoop()
    C.kwxApp_ExitMainLoop()
end

-- Exit the application (alias for ExitMainLoop).
function App:Exit()
    C.kwxApp_ExitMainLoop()
end

-- Process pending events without blocking.
-- @return boolean true if there are more events to process
function App:Yield()
    return C.kwxApp_Yield() ~= 0
end

-- Check if there are pending events.
-- @return boolean
function App:Pending()
    return C.kwxApp_Pending() ~= 0
end

-- Process a single event.
function App:Dispatch()
    C.kwxApp_Dispatch()
end

-- Get the application name.
-- @return string|nil
function App:GetAppName()
    local cstr = C.kwxApp_GetAppName()
    if cstr == nil or tonumber(cstr) == 0 then return nil end
    return C.__string(cstr)
end

-- Set the application name.
-- @param name string
function App:SetAppName(name)
    C.kwxApp_SetAppName(name)
end

-- Get the top window.
-- @return number|nil handle
function App:GetTopWindow()
    return C.kwxApp_GetTopWindow()
end

-- Set the top window.
-- @param window table with a _ptr field, or nil
function App:SetTopWindow(window)
    local ptr = window and window._ptr or nil
    C.kwxApp_SetTopWindow(ptr)
end

-- Initialize all image handlers (called automatically by the host).
function App:InitAllImageHandlers()
    C.kwxApp_InitAllImageHandlers()
end

-- Ring the system bell.
function App:Bell()
    C.kwxApp_Bell()
end

-- Sleep for the specified number of milliseconds.
-- @param ms number
function App:MilliSleep(ms)
    C.kwxApp_MilliSleep(ms)
end

-- Sleep for the specified number of seconds.
-- @param seconds number
function App:Sleep(seconds)
    C.kwxApp_Sleep(seconds)
end

return App
)APP";

    const fs::path path = app_dir / "app.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer, "--");
    writer << kAppModule;
}

// -------------------------------------------------------------------------
// Public interface
// -------------------------------------------------------------------------

void LuaCapiEmitter::Generate(const ParsedFFI& ffi_data, const fs::path& out_dir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    GenerateInto(ffi_data, out_dir, surface_recorder());

    if (ErrorCount() == 0)
    {
        std::println(stderr, "lua_capi: generated files in {}", out_dir.string());
    }
}

void LuaCapiEmitter::GenerateApp(const ParsedFFI& /* parsed_ffi */, const fs::path& app_dir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    if (!EnsureDirectory(app_dir))
    {
        return;
    }

    GenerateEventsFile(app_dir);
    GenerateAppFile(app_dir);

    if (ErrorCount() == 0)
    {
        std::println(stderr, "lua_capi app: wrote app.lua and events.lua in {}", app_dir.string());
    }
}

// `verify` for this backend compares bytes through the same path the LuaJIT backend uses: the
// run regenerates into a temporary tree and the CLI diffs it against --dir.  A per-file
// Verify() would repeat that comparison with less information.
VerifyResult LuaCapiEmitter::Verify(const ParsedFFI& /* ffi_data */, const fs::path& /* dir */)
{
    VerifyResult result;
    result.success = false;
    result.messages.emplace_back("lua_capi verify: use 'kwxgen verify' command instead");
    return result;
}

// -------------------------------------------------------------------------
// Coverage
// -------------------------------------------------------------------------

CoverageInfo LuaCapiEmitter::Coverage(const ParsedFFI& ffi_data) const
{
    CoverageInfo report;
    report.free_function_count = ffi_data.free_functions.size();
    report.event_count = ffi_data.events.size();
    report.key_count = ffi_data.keys.size();
    report.constant_count = ffi_data.constants.size();

    for (const std::string& skip_name: kSkipClass)
    {
        report.consumer_provided_classes.push_back(skip_name);
    }

    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi_data);

    std::unordered_map<std::string, const ClassInfo*> class_index;
    class_index.reserve(ffi_data.classes.size());
    for (const ClassInfo& class_decl: ffi_data.classes)
    {
        class_index.emplace(class_decl.name, &class_decl);
    }

    for (const ClassInfo& class_decl: ffi_data.classes)
    {
        if (kSkipClass.contains(class_decl.name))
        {
            // No idiomatic module, but the signature index still names every method.
            std::size_t raw_count = 0;
            for (const FunctionDecl& func: class_decl.methods)
            {
                if (IsValidFunction(func))
                {
                    ++raw_count;
                }
            }
            if (raw_count != 0)
            {
                report.method_counts_by_class[class_decl.name] = raw_count;
            }
            continue;
        }
        if (!wrapped_classes.contains(class_decl.name))
        {
            report.skipped_classes.push_back(class_decl.name);
            continue;
        }

        report.wrapped_classes.push_back(class_decl.name);

        std::set<std::string> emitted_names;
        std::size_t wrapped_count = 0;
        std::size_t collapsed_count = 0;

        for (const FunctionDecl& func: class_decl.methods)
        {
            const std::string member_name = CapiEmittedMemberName(func);
            if (member_name.empty())
            {
                continue;
            }
            if (emitted_names.insert(member_name).second)
            {
                ++wrapped_count;
            }
            else
            {
                ++collapsed_count;
            }
        }

        const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
            ffi_data.mixin_map.find(class_decl.name);
        if (mixin_iter != ffi_data.mixin_map.end())
        {
            for (const std::string& mixin_name: mixin_iter->second)
            {
                if (!wrapped_classes.contains(mixin_name) || kSkipClass.contains(mixin_name))
                {
                    continue;
                }
                const std::unordered_map<std::string, const ClassInfo*>::const_iterator found =
                    class_index.find(mixin_name);
                if (found == class_index.end())
                {
                    continue;
                }
                for (const FunctionDecl& func: found->second->methods)
                {
                    const std::string member_name = CapiEmittedMemberName(func);
                    if (member_name.empty())
                    {
                        continue;
                    }
                    if (emitted_names.insert(member_name).second)
                    {
                        ++wrapped_count;
                    }
                    else
                    {
                        ++collapsed_count;
                    }
                }
            }
        }

        report.method_counts_by_class[class_decl.name] = wrapped_count;
        if (collapsed_count != 0)
        {
            report.deduplicated_method_counts_by_class[class_decl.name] = collapsed_count;
            report.deduplicated_method_count += collapsed_count;
        }
    }

    std::ranges::sort(report.wrapped_classes);
    std::ranges::sort(report.consumer_provided_classes);
    std::ranges::sort(report.skipped_classes);
    return report;
}
