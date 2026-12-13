/////////////////////////////////////////////////////////////////////////////
// Purpose:   Rust FFI code generator with safe wrappers
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////
// CR: [11-27-2026]

#include "lang_rust.h"

#include "../file_writer.h"
#include "lang_common.h"
#include "rust_type_map.h"
#include "scalar_types.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <map>
#include <optional>
#include <print>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

// NOLINTBEGIN(readability-magic-string)

namespace fs = std::filesystem;

// Build a C function name from a FunctionDecl.

// Strip wx/kwx prefix: "wxButton" → "Button"
[[nodiscard]] static std::string StripPrefix(const std::string& name)
{
    if (name.size() > WX_PREFIX.length() && name.starts_with(WX_PREFIX) &&
        std::isupper(name[WX_PREFIX.length()]))
    {
        return name.substr(WX_PREFIX.length());
    }
    if (name.size() > KWX_PREFIX.length() && name.starts_with(KWX_PREFIX) &&
        std::isupper(name[KWX_PREFIX.length()]))
    {
        return name.substr(KWX_PREFIX.length());
    }
    return name;
}

// Convert CamelCase to snake_case: "SetDefault" → "set_default"

// Convert a method name to a safe Rust method name (snake_case, keyword-escaped).
[[nodiscard]] static std::string RustSafeMethodName(const std::string& methodName)
{
    const std::string snake = ToSnakeCase(methodName);
    // Check for Rust keywords
    if (snake == "move" || snake == "break" || snake == "continue" || snake == "return" ||
        snake == "type" || snake == "self" || snake == "super" || snake == "crate" ||
        snake == "match" || snake == "ref" || snake == "mod" || snake == "use" || snake == "fn" ||
        snake == "let" || snake == "mut" || snake == "pub" || snake == "if" || snake == "else" ||
        snake == "for" || snake == "while" || snake == "loop" || snake == "in" || snake == "as" ||
        snake == "impl" || snake == "trait" || snake == "struct" || snake == "enum" ||
        snake == "union" || snake == "const" || snake == "static" || snake == "extern" ||
        snake == "unsafe" || snake == "async" || snake == "await" || snake == "dyn" ||
        snake == "where" || snake == "yield" || snake == "box" || snake == "macro" ||
        snake == "true" || snake == "false" || snake == "abstract" || snake == "become" ||
        snake == "do" || snake == "final" || snake == "override" || snake == "priv" ||
        snake == "try" || snake == "typeof" || snake == "unsized" || snake == "virtual")
    {
        return snake + "_";
    }
    // Identifiers starting with a digit are invalid in Rust
    if (!snake.empty() && std::isdigit(static_cast<unsigned char>(snake[0])))
    {
        return "_" + snake;
    }
    return snake;
}

// Lowercase a string entirely.

// Rust module name from class name: "wxButton" → "button"
[[nodiscard]] static std::string RustModuleName(const std::string& className)
{
    return ToSnakeCase(StripPrefix(className));
}

// Modules the crate root writes itself, or that GenerateObject owns. A class file must never
// be written into one of them: the duplicate `pub mod` plus the self-import it produces break
// the generated crate (kwxObject → "object" collided with the hand-written root handle).
[[nodiscard]] static bool IsReservedRustModule(const std::string& moduleName)
{
    return moduleName == "sys" || moduleName == "object" || moduleName == "support" ||
           moduleName == "traits" || moduleName == "events" || moduleName == "keys" ||
           moduleName == "constants" || moduleName == "freefuncs";
}

// Emit a single extern "C" declaration for sys.rs.
static void EmitExternDecl(std::ostream& out, const std::string& funcName,
                           const std::string& returnType, const std::vector<RustFFIParam>& params)
{
    out << "    pub fn " << funcName << "(";
    for (size_t i = 0; i < params.size(); ++i)
    {
        if (i > 0)
        {
            out << ", ";
        }
        out << params[i].name << ": " << params[i].rust_type;
    }
    out << ")";
    if (!returnType.empty())
    {
        out << " -> " << returnType;
    }
    out << ";\n";
}

// Emit an extern "C" declaration from a FunctionDecl.
static void EmitFunctionExternDecl(std::ostream& out, const FunctionDecl& func)
{
    const std::string retType =
        RustFFIReturnType(func.return_type, func.return_macro, CFuncName(func));
    const std::string funcName = CFuncName(func);

    std::vector<RustFFIParam> params;
    for (const auto& param: func.params)
    {
        std::vector<RustFFIParam> expanded = ExpandParamToRustFFI(param, funcName);
        for (auto& rust_param: expanded)
        {
            params.push_back(std::move(rust_param));
        }
    }

    EmitExternDecl(out, funcName, retType, params);
}

// Check if a function declaration looks valid (skip malformed ones).

// A true destructor takes only self as its parameter.
[[nodiscard]] static bool IsDestructor(const FunctionDecl& func)
{
    return func.is_destructor && func.params.size() == 1;
}

// Determine the safe Rust return type for a method.
[[nodiscard]] static std::string
    RustSafeReturnType(const FunctionDecl& func, [[maybe_unused]] const std::string& rustClassName)
{
    if (func.return_type == "void" || func.return_type.empty())
    {
        return "";
    }
    if (func.return_macro == "TClass" || func.return_macro == "TSelf" ||
        func.return_macro == "TClassRef")
    {
        return "*mut c_void";
    }
    if (func.return_type == "TBool" || func.return_type == "TBoolInt")
    {
        return "bool";
    }
    if (func.return_type == "TString" || func.return_type == "TStringOut" ||
        func.return_type == "TStringVoid")
    {
        return "*mut c_void";
    }
    if (func.return_type == "int" || func.return_type == "TArrayLen" ||
        func.return_type == "TStringLen" || func.return_type == "TByteStringLen")
    {
        return "i32";
    }
    if (func.return_type == "long")
    {
        return "i64";
    }
    // time_t is 64-bit on every supported platform.
    if (func.return_type == "time_t")
    {
        return "i64";
    }
    if (func.return_type == "TInt64" || func.return_type == "int64_t")
    {
        return "i64";
    }
    if (func.return_type == "unsigned" || func.return_type == "unsigned int")
    {
        return "u32";
    }
    if (func.return_type == "unsigned long")
    {
        return "u64";
    }
    // wxUIntPtr now returns usize from the FFI layer, so the wrapper must match.
    if (func.return_type == "wxUIntPtr")
    {
        return "usize";
    }
    if (func.return_type == "uintptr_t")
    {
        return "usize";
    }
    if (func.return_type == "TIntPtr" || func.return_type == "intptr_t" ||
        func.return_type == "ptrdiff_t")
    {
        return "isize";
    }
    if (func.return_type == "double")
    {
        return "f64";
    }
    if (func.return_type == "float")
    {
        return "f32";
    }
    if (func.return_type == "TChar")
    {
        return "u8";
    }
    if (func.return_type == "TUInt8")
    {
        return "u8";
    }
    if (func.return_type == "TUInt16" || func.return_type == "unsigned short")
    {
        return "u16";
    }
    if (func.return_type == "TUInt32" || func.return_type == "TUInt")
    {
        return "u32";
    }
    if (func.return_type == "unsigned char")
    {
        return "u8";
    }
    if (func.return_type == "char")
    {
        return "c_char";
    }
    if (func.return_type == "signed char" || func.return_type == "int8_t")
    {
        return "i8";
    }
    if (func.return_type == "int16_t")
    {
        return "i16";
    }
    if (func.return_type == "int32_t")
    {
        return "i32";
    }
    if (func.return_type == "uint64_t" || func.return_type == "TUInt64")
    {
        return "u64";
    }
    if (func.return_type == "size_t")
    {
        return "usize";
    }
    if (func.return_type == "void*")
    {
        return "*mut c_void";
    }
    if (func.return_type.contains('*'))
    {
        return "*mut c_void";
    }

    ReportUnmappedScalarType("rust", func.return_type, CFuncName(func));
    return "i32";
}

// Generate the conversion expression wrapping a raw FFI return value to safe Rust type.
// `call_expr` is the unsafe FFI call expression.
[[nodiscard]] static std::string WrapReturnExpr(const FunctionDecl& func,
                                                const std::string& callExpr)
{
    const std::string safeType = RustSafeReturnType(func, "");

    if (safeType.empty())
    {
        return callExpr;  // void
    }
    if (safeType == "bool")
    {
        return callExpr + " != 0";
    }
    if (safeType == "i32")
    {
        return callExpr + " as i32";
    }
    if (safeType == "i64")
    {
        return callExpr + " as i64";
    }
    if (safeType == "u32")
    {
        return callExpr + " as u32";
    }
    if (safeType == "u64")
    {
        return callExpr + " as u64";
    }
    if (safeType == "f64")
    {
        return callExpr + " as f64";
    }
    if (safeType == "f32")
    {
        return callExpr + " as f32";
    }
    if (safeType == "u8")
    {
        return callExpr + " as u8";
    }
    if (safeType == "usize")
    {
        return callExpr + " as usize";
    }
    if (safeType == "isize")
    {
        return callExpr + " as isize";
    }
    if (safeType == "u16")
    {
        return callExpr + " as u16";
    }
    if (safeType == "i16")
    {
        return callExpr + " as i16";
    }
    if (safeType == "i8")
    {
        return callExpr + " as i8";
    }
    if (safeType == "c_char")
    {
        return callExpr + " as c_char";
    }

    // Pointers pass through
    return callExpr;
}

// Info about a safe Rust parameter in a method signature.
struct RustSafeParam
{
    std::string name;
    std::string safe_type;      // Safe Rust type for the method signature
    std::string ffi_expr;       // Expression(s) to convert and pass to the FFI call
    std::string setup;          // Local declaration emitted before the FFI call
    std::string new_default;    // FFI arguments used by `new` when the parameter is defaulted
    bool new_excluded = false;  // Omitted from `new`; `new_default` supplies its arguments
};

// Context shared by the parameter converter.
struct RustConvertContext
{
    const ParsedFFI& ffi;
    const std::set<std::string>& trait_classes;
    const std::string& rust_name;
    std::set<std::string>& support_imports;
    // Names already used in the signature being built; nullptr disables uniquing.
    std::set<std::string>* used_param_names = nullptr;
    // Declaration whose parameters are being converted.  Consulted for the nullable-parameter
    // mapping (IsNullableClassParam); nullptr means the caller has no declaration to offer and
    // every class-valued parameter stays a non-null reference.
    const FunctionDecl* func = nullptr;
};

// Convert a C parameter name to a Rust-safe snake_case identifier.
[[nodiscard]] static std::string RustSafeParamName(const std::string& raw_name)
{
    return RustEscapeName(ToSnakeCase(raw_name));
}

// Allocate a parameter name unique within the current signature. Macro-expanded parameters
// (TRect, TPoint, TArrayString, ...) can repeat a component name, which would otherwise
// produce a duplicate binding in the generated function.
[[nodiscard]] static std::string UniqueParamName(const std::string& base,
                                                 const RustConvertContext& context)
{
    if (context.used_param_names == nullptr)
    {
        return base;
    }
    if (context.used_param_names->insert(base).second)
    {
        return base;
    }

    int suffix = 2;
    while (true)
    {
        const std::string candidate = base + "_" + std::to_string(suffix);
        if (context.used_param_names->insert(candidate).second)
        {
            return candidate;
        }
        ++suffix;
    }
}

// Defined below; needed here to decide which classes get a marker trait.
[[nodiscard]] static bool HasGeneratedClass(const std::string& class_name, const ParsedFFI& ffi);

// Classes that get a marker trait in traits.rs: every class with a generated wrapper module,
// plus every class used as a parent.  A class left out of this set degrades a `TClass(T)` /
// `TSelf(T)` parameter to `&impl WxObject`, which lets a caller hand over an unrelated
// wrapper whose pointer the native adapter then misuses.  Parents are unioned in so a
// wrapper's supertrait chain never dangles.
[[nodiscard]] static std::set<std::string> BuildTraitClassSet(const ParsedFFI& ffi)
{
    std::set<std::string> trait_classes;
    for (const auto& [child, parent]: ffi.parent_map)
    {
        trait_classes.insert(parent);
    }
    for (const auto& cls: ffi.classes)
    {
        if (!cls.parent.empty())
        {
            trait_classes.insert(cls.parent);
        }
        if (HasGeneratedClass(cls.name, ffi))
        {
            trait_classes.insert(cls.name);
        }
    }
    return trait_classes;
}

// Marker trait generated for a class, or empty when the class has no trait.
[[nodiscard]] static std::string TraitForClass(const std::string& class_name,
                                               const std::set<std::string>& trait_classes)
{
    if (!trait_classes.contains(class_name))
    {
        return {};
    }
    const std::string trait_name = StripPrefix(class_name);
    if (trait_name == "Object")
    {
        return {};
    }
    return "Wx" + trait_name;
}

// True for the geometry value types emitted in support.rs.
[[nodiscard]] static bool IsSupportTypeName(const std::string& type_name)
{
    return type_name == "Point" || type_name == "Size" || type_name == "Rect";
}

// Type name for a support.rs value type inside a generated module. A module that defines a
// type with the same name (point.rs, size.rs, rect.rs) must use the qualified path.
[[nodiscard]] static std::string SupportTypeName(const std::string& type_name,
                                                 const std::string& rust_name)
{
    if (type_name == rust_name)
    {
        return "crate::support::" + type_name;
    }
    return type_name;
}

// True when BuildEmitClasses will emit a module for this class.
[[nodiscard]] static bool HasGeneratedClass(const std::string& class_name, const ParsedFFI& ffi)
{
    if (class_name == "wxObject")
    {
        return true;
    }
    if (ffi.parent_map.contains(class_name))
    {
        return true;
    }
    for (const auto& cls: ffi.classes)
    {
        if (cls.name == class_name || cls.parent == class_name)
        {
            return true;
        }
    }
    return false;
}

// Generated wrapper name overrides that are part of the public binding contract.
[[nodiscard]] static std::string RustWrapperMethodName(const FunctionDecl& func)
{
    const std::string c_func_name = CFuncName(func);
    if (c_func_name == "wxSizer_Add")
    {
        return "add_sized_spacer";
    }
    if (c_func_name == "wxDialog_CreateStdDialogButtonSizer")
    {
        return "create_std_button_sizer";
    }

    const std::string name = RustSafeMethodName(func.method_name);
    // These names are already defined by the generated handle type (from_raw, as_ptr, from_ptr,
    // delete, new, new_full) or by the WxObject trait (is_null); suffixing keeps the inherent
    // impl free of duplicates.
    if (name == "from_raw" || name == "as_ptr" || name == "is_null" || name == "from_ptr" ||
        name == "delete" || name == "new" || name == "new_full")
    {
        return name + "_wx";
    }
    return name;
}

// Expand a value-geometry parameter (TRect/TPoint/TSize) into one support.rs struct argument.
[[nodiscard]] static std::vector<RustSafeParam>
    ConvertGeometryParam(const Param& param, const RustConvertContext& context)
{
    std::vector<RustSafeParam> result;
    const std::vector<std::string> components = RustSplitMacroArg(param.macro_arg);

    std::string type_name;
    std::vector<std::string> fields;
    std::string default_name;
    if (param.macro_name == "TRect")
    {
        type_name = "Rect";
        default_name = "rect";
        fields = { "x", "y", "width", "height" };
    }
    else if (param.macro_name == "TPoint")
    {
        type_name = "Point";
        default_name = "point";
        fields = { "x", "y" };
    }
    else if (param.macro_name == "TSize")
    {
        type_name = "Size";
        default_name = "size";
        fields = { "width", "height" };
    }

    if (fields.empty() || components.size() != fields.size())
    {
        // Unexpected shape: keep the raw component expansion so the FFI call stays correct.
        for (const std::string& component: components)
        {
            const std::string name = UniqueParamName(RustSafeParamName(component), context);
            result.push_back({ name, "i32", name + " as c_int", {}, {}, false });
        }
        return result;
    }

    RustSafeParam safe_param;
    safe_param.name = UniqueParamName(
        RustSafeParamName(param.param_name.empty() ? default_name : param.param_name), context);
    const std::string display_type = SupportTypeName(type_name, context.rust_name);
    if (display_type == type_name)
    {
        context.support_imports.insert(type_name);
    }
    safe_param.safe_type = display_type;

    std::string ffi_expr;
    std::string new_default;
    for (size_t i = 0; i < fields.size(); ++i)
    {
        if (i > 0)
        {
            ffi_expr += ", ";
            new_default += ", ";
        }
        ffi_expr += safe_param.name + "." + fields[i] + " as c_int";
        new_default += display_type + "::default()." + fields[i] + " as c_int";
    }
    safe_param.ffi_expr = ffi_expr;
    // Only TRect has a default in the short constructor; Point/Size stay required.
    if (param.macro_name == "TRect")
    {
        safe_param.new_excluded = true;
        safe_param.new_default = new_default;
    }
    result.push_back(std::move(safe_param));
    return result;
}

// Convert one Param to safe Rust parameters (for method wrappers).
[[nodiscard]] static std::vector<RustSafeParam>
    ConvertParamToSafe(const Param& param, const RustConvertContext& context)
{
    std::vector<RustSafeParam> result;

    if (param.macro_name == "TRect" || param.macro_name == "TPoint" || param.macro_name == "TSize")
    {
        return ConvertGeometryParam(param, context);
    }

    // Vector geometry and long geometry types keep their component expansion.
    if (param.macro_name == "TVector" || param.macro_name == "TPointLong" ||
        param.macro_name == "TSizeLong" || param.macro_name == "TRectLong" ||
        param.macro_name == "TVectorLong")
    {
        const bool is_long = param.macro_name != "TVector";
        const std::string type_name = is_long ? "i64" : "i32";
        const std::string cast = is_long ? " as c_long" : " as c_int";
        for (const std::string& component: RustSplitMacroArg(param.macro_arg))
        {
            const std::string name = UniqueParamName(RustSafeParamName(component), context);
            result.push_back({ name, type_name, name + cast, {}, {}, false });
        }
        return result;
    }

    // Output geometry passes through as raw pointers.
    if (param.macro_name == "TPointOut" || param.macro_name == "TSizeOut" ||
        param.macro_name == "TRectOut" || param.macro_name == "TVectorOut")
    {
        for (const std::string& component: RustSplitMacroArg(param.macro_arg))
        {
            const std::string name = UniqueParamName(RustSafeParamName(component), context);
            result.push_back({ name, "*mut i32", name + " as *mut c_int", {}, {}, false });
        }
        return result;
    }

    // Output long geometry passes through as *mut c_long (the C type is already c_long).
    if (param.macro_name == "TPointOutLong" || param.macro_name == "TSizeOutLong")
    {
        for (const std::string& component: RustSplitMacroArg(param.macro_arg))
        {
            const std::string name = UniqueParamName(RustSafeParamName(component), context);
            result.push_back({ name, "*mut c_long", name, {}, {}, false });
        }
        return result;
    }

    if (param.macro_name == "TPointOutVoid" || param.macro_name == "TSizeOutVoid" ||
        param.macro_name == "TRectOutVoid" || param.macro_name == "TVectorOutVoid")
    {
        for (const std::string& component: RustSplitMacroArg(param.macro_arg))
        {
            const std::string name = UniqueParamName(RustSafeParamName(component), context);
            result.push_back({ name, "*mut c_void", name, {}, {}, false });
        }
        return result;
    }

    if (param.macro_name == "TSizeOutDouble")
    {
        for (const std::string& component: RustSplitMacroArg(param.macro_arg))
        {
            const std::string name = UniqueParamName(RustSafeParamName(component), context);
            result.push_back({ name, "*mut f64", name + " as *mut c_double", {}, {}, false });
        }
        return result;
    }

    if (param.macro_name == "TColorRGB")
    {
        for (const std::string& component: RustSplitMacroArg(param.macro_arg))
        {
            const std::string name = UniqueParamName(RustSafeParamName(component), context);
            result.push_back({ name, "u8", name, {}, {}, false });
        }
        return result;
    }

    // Array types stay raw.
    if (param.macro_name == "TArrayString" || param.macro_name == "TArrayInt" ||
        param.macro_name == "TByteString" || param.macro_name == "TByteStringLazy")
    {
        const std::vector<std::string> names = RustSplitMacroArg(param.macro_arg);
        if (names.size() >= 2)
        {
            const std::string count_name = UniqueParamName(RustSafeParamName(names[0]), context);
            const std::string array_name = UniqueParamName(RustSafeParamName(names[1]), context);
            result.push_back({ count_name, "i32", count_name + " as c_int", {}, {}, false });
            result.push_back({ array_name, "*mut c_void", array_name, {}, {}, false });
        }
        return result;
    }

    if (param.macro_name == "TArrayObjectOutVoid")
    {
        const std::string name = UniqueParamName(
            RustSafeParamName(param.param_name.empty() ? "arr" : param.param_name), context);
        result.push_back({ name, "*mut c_void", name, {}, {}, false });
        return result;
    }

    // TArrayObject(n, tp, p) is `int n, TClass(tp)* p` -- a count plus a caller-owned table.
    if (param.macro_name == "TArrayObject")
    {
        const std::vector<std::string> names = RustSplitMacroArg(param.macro_arg);
        if (names.size() >= 3)
        {
            const std::string count_name = UniqueParamName(RustSafeParamName(names[0]), context);
            const std::string array_name = UniqueParamName(RustSafeParamName(names[2]), context);
            result.push_back({ count_name, "i32", count_name + " as c_int", {}, {}, false });
            result.push_back({ array_name, "*mut c_void", array_name, {}, {}, false });
        }
        return result;
    }

    // Single parameter
    RustSafeParam safe_param;
    safe_param.name = UniqueParamName(
        RustSafeParamName(param.param_name.empty() ? "arg" : param.param_name), context);

    if (ScalarPointerInfo scalar_pointer; LookupScalarPointer(param, scalar_pointer))
    {
        safe_param.safe_type = RustScalarPointerSafeType(scalar_pointer.c_type);
        safe_param.ffi_expr =
            safe_param.name + " as " + RustScalarPointerFfiType(scalar_pointer.c_type);
    }
    else if (param.macro_name == "TSelf")
    {
        const std::string trait_name = TraitForClass(param.macro_arg, context.trait_classes);
        safe_param.safe_type =
            "&impl " + (trait_name.empty() ? std::string { "WxObject" } : trait_name);
        safe_param.ffi_expr = safe_param.name + ".as_ptr()";
    }
    else if (param.macro_name == "TClass" || param.macro_name == "TClassRef")
    {
        // A parameter the C surface accepts null for is Option<...>, so the caller can pass the
        // null the underlying wxWidgets member acts on.  Option<&dyn Trait> rather than
        // Option<&impl Trait>: `None` cannot be inferred for a generic parameter.
        const bool nullable = context.func != nullptr && IsNullableClassParam(*context.func, param);
        // A TClassOut(wxString) is written by the callee, so it must never be converted from a
        // Rust &str: the WxStr temporary would be filled and then dropped, losing the result.
        // It falls through to the class-handle path below, which passes the caller's own
        // wxString handle by pointer without taking ownership.
        if (param.macro_arg == "wxString" && !param.is_class_out)
        {
            if (nullable)
            {
                // A null wxString* is the "no out-parameter" form; an empty string is not the
                // same call, so the parameter takes Option<&str>.
                safe_param.safe_type = "Option<&str>";
                const std::string local = safe_param.name + "_wx";
                safe_param.setup = "let " + local + " = " + safe_param.name + ".map(WxStr::new);";
                safe_param.ffi_expr =
                    local + ".as_ref().map_or(std::ptr::null_mut(), |value| value.as_ptr())";
                context.support_imports.insert("WxStr");
            }
            else
            {
                safe_param.safe_type = "impl AsRef<str>";
                const std::string local = safe_param.name + "_wx";
                safe_param.setup =
                    "let " + local + " = WxStr::new(" + safe_param.name + ".as_ref());";
                safe_param.ffi_expr = local + ".as_ptr()";
                context.support_imports.insert("WxStr");
            }
        }
        else if (nullable)
        {
            const std::string trait_name = TraitForClass(param.macro_arg, context.trait_classes);
            safe_param.safe_type = "Option<&dyn " +
                                   (trait_name.empty() ? std::string { "WxObject" } : trait_name) +
                                   ">";
            safe_param.ffi_expr =
                safe_param.name + ".map_or(std::ptr::null_mut(), |handle| handle.as_ptr())";
        }
        else
        {
            const std::string trait_name = TraitForClass(param.macro_arg, context.trait_classes);
            safe_param.safe_type =
                "&impl " + (trait_name.empty() ? std::string { "WxObject" } : trait_name);
            safe_param.ffi_expr = safe_param.name + ".as_ptr()";
        }
    }
    else if (param.raw_type == "TBool*")
    {
        safe_param.safe_type = "*mut c_int";
        safe_param.ffi_expr = safe_param.name;
    }
    else if (param.macro_name == "TBool" || param.raw_type == "TBool" ||
             param.raw_type == "TBoolInt")
    {
        safe_param.safe_type = "bool";
        safe_param.ffi_expr = safe_param.name + " as c_int";
    }
    else if (param.macro_name == "TClosureFun" || param.raw_type == "TClosureFun")
    {
        safe_param.safe_type = "*mut c_void";
        safe_param.ffi_expr = safe_param.name;
    }
    else if (param.raw_type == "TStringVoid" || param.macro_name == "TStringVoid")
    {
        safe_param.safe_type = "*mut c_void";
        safe_param.ffi_expr = safe_param.name;
    }
    else if (param.raw_type == "TArrayIntOutVoid" || param.raw_type == "TArrayIntPtrOutVoid" ||
             param.raw_type == "TArrayStringOutVoid" || param.raw_type == "TByteStringOut" ||
             param.raw_type == "TByteStringLazyOut" || param.raw_type == "TArrayObjectOutVoid")
    {
        safe_param.safe_type = "*mut c_void";
        safe_param.ffi_expr = safe_param.name;
    }
    else if (param.raw_type == "TChar")
    {
        safe_param.safe_type = "u8";
        safe_param.ffi_expr = safe_param.name + " as c_char";
    }
    else if (param.raw_type == "TUInt8")
    {
        safe_param.safe_type = "u8";
        safe_param.ffi_expr = safe_param.name;
    }
    else if (param.raw_type == "TString")
    {
        // char* input: build a NUL-terminated copy for the FFI call.
        safe_param.safe_type = "impl AsRef<str>";
        const std::string local = safe_param.name + "_c";
        safe_param.setup = "let " + local + " = std::ffi::CString::new(" + safe_param.name +
                           ".as_ref()).unwrap_or_else(|_| std::ffi::CString::new(\"\").unwrap());";
        safe_param.ffi_expr = local + ".as_ptr()";
    }
    else if (param.raw_type == "TStringOut")
    {
        safe_param.safe_type = "*mut c_char";
        safe_param.ffi_expr = safe_param.name;
    }
    else
    {
        const std::string& raw_type = param.raw_type;
        if (raw_type.empty() || raw_type == "int" || raw_type == "TArrayLen" ||
            raw_type == "TStringLen" || raw_type == "TByteStringLen")
        {
            safe_param.safe_type = "i32";
            safe_param.ffi_expr = safe_param.name + " as c_int";
        }
        else if (raw_type == "long")
        {
            safe_param.safe_type = "c_long";
            safe_param.ffi_expr = safe_param.name;
        }
        else if (raw_type == "TInt64" || raw_type == "int64_t")
        {
            safe_param.safe_type = "i64";
            safe_param.ffi_expr = safe_param.name;
        }
        else if (raw_type == "unsigned" || raw_type == "unsigned int")
        {
            safe_param.safe_type = "u32";
            safe_param.ffi_expr = safe_param.name + " as c_uint";
        }
        else if (raw_type == "unsigned long")
        {
            safe_param.safe_type = "u64";
            safe_param.ffi_expr = safe_param.name + " as c_ulong";
        }
        // wxUIntPtr now reaches the FFI layer as usize.
        else if (raw_type == "wxUIntPtr")
        {
            safe_param.safe_type = "usize";
            safe_param.ffi_expr = safe_param.name + " as usize";
        }
        else if (raw_type == "uintptr_t")
        {
            safe_param.safe_type = "usize";
            safe_param.ffi_expr = safe_param.name + " as usize";
        }
        else if (raw_type == "time_t")
        {
            safe_param.safe_type = "i64";
            safe_param.ffi_expr = safe_param.name + " as i64";
        }
        else if (raw_type == "TUInt16" || raw_type == "unsigned short")
        {
            safe_param.safe_type = "u16";
            safe_param.ffi_expr = safe_param.name + " as u16";
        }
        else if (raw_type == "TUInt32" || raw_type == "TUInt")
        {
            safe_param.safe_type = "u32";
            safe_param.ffi_expr = safe_param.name + " as u32";
        }
        else if (raw_type == "unsigned char")
        {
            safe_param.safe_type = "u8";
            safe_param.ffi_expr = safe_param.name + " as u8";
        }
        else if (raw_type == "char")
        {
            safe_param.safe_type = "c_char";
            safe_param.ffi_expr = safe_param.name + " as c_char";
        }
        else if (raw_type == "signed char" || raw_type == "int8_t")
        {
            safe_param.safe_type = "i8";
            safe_param.ffi_expr = safe_param.name + " as i8";
        }
        else if (raw_type == "int16_t")
        {
            safe_param.safe_type = "i16";
            safe_param.ffi_expr = safe_param.name + " as i16";
        }
        else if (raw_type == "int32_t")
        {
            safe_param.safe_type = "i32";
            safe_param.ffi_expr = safe_param.name + " as i32";
        }
        else if (raw_type == "uint64_t" || raw_type == "TUInt64")
        {
            safe_param.safe_type = "u64";
            safe_param.ffi_expr = safe_param.name + " as u64";
        }
        else if (raw_type == "intptr_t" || raw_type == "TIntPtr" || raw_type == "ptrdiff_t")
        {
            safe_param.safe_type = "isize";
            safe_param.ffi_expr = safe_param.name + " as isize";
        }
        else if (raw_type == "double")
        {
            safe_param.safe_type = "f64";
            safe_param.ffi_expr = safe_param.name + " as c_double";
        }
        else if (raw_type == "float")
        {
            safe_param.safe_type = "f32";
            safe_param.ffi_expr = safe_param.name + " as c_float";
        }
        else if (raw_type == "size_t")
        {
            safe_param.safe_type = "usize";
            safe_param.ffi_expr = safe_param.name;
        }
        else if (IsTypedPointerMacro(raw_type))
        {
            safe_param.safe_type = "*mut c_void";
            safe_param.ffi_expr = safe_param.name;
        }
        else if (raw_type.contains('*'))
        {
            safe_param.safe_type = "*mut c_void";
            safe_param.ffi_expr = safe_param.name;
        }
        else
        {
            const std::string func_name =
                context.func != nullptr ? CFuncName(*context.func) : std::string();
            ReportUnmappedScalarType("rust", raw_type,
                                     func_name + " parameter '" + safe_param.name + "'");
            safe_param.safe_type = "i32";
            safe_param.ffi_expr = safe_param.name + " as c_int";
        }
    }

    // `id` and `style` have sensible defaults in the short constructor.
    if (param.macro_name.empty())
    {
        if (safe_param.name == "id")
        {
            safe_param.new_excluded = true;
            // Use the literal wxID_ANY value so the short constructor compiles
            // whether ID_ANY is emitted as a `const` or as an accessor function.
            // Pointer-typed ids (for example wxDataViewItem_Create(void* id)) need a null
            // pointer, not an integer literal.
            safe_param.new_default =
                safe_param.safe_type.contains('*') ? "std::ptr::null_mut()" : "-1";
        }
        else if (safe_param.name == "style")
        {
            safe_param.new_excluded = true;
            safe_param.new_default = "0";
        }
    }

    result.push_back(std::move(safe_param));
    return result;
}

// How a method's return value crosses back into safe Rust.
struct SafeReturn
{
    enum class Kind
    {
        none,
        scalar,
        string,
        cstring,
        borrowed_cstring,
        class_ptr
    };

    Kind kind = Kind::none;
    std::string type;        // Type shown in the wrapper signature
    std::string class_type;  // Type used to build the returned handle
};

// Context needed to classify a method return and collect its imports.
struct RustReturnContext
{
    const ParsedFFI& ffi;
    const std::string& rust_name;
    const std::string& current_module;
    const std::string& parent_type;
    std::set<std::string>& class_imports;
    std::set<std::string>& support_imports;
};

// Classify a method return, recording any module imports the signature needs.
[[nodiscard]] static SafeReturn ClassifyMethodReturn(const FunctionDecl& method,
                                                     const RustReturnContext& context)
{
    SafeReturn result;

    if (method.return_type == "void" || method.return_type.empty())
    {
        return result;
    }

    const std::string string_type =
        (context.rust_name == "String") ? "::std::string::String" : "String";
    const bool is_class_return =
        method.return_macro == "TClass" || method.return_macro == "TClassRef";

    // A bare TString/TStringVoid return is a strdup'ed C string the caller frees with wxCFree,
    // never a wxString handle (see IsBareCStringReturn).  The borrowed accessors are the
    // exception: their buffer belongs to another object (see IsBorrowedCStringReturn), so it is
    // copied and never freed.
    if (IsBareCStringReturn(method))
    {
        result.kind = SafeReturn::Kind::cstring;
        result.type = string_type;
        context.support_imports.insert("take_cstring");
        return result;
    }

    if (IsBorrowedCStringReturn(method))
    {
        result.kind = SafeReturn::Kind::borrowed_cstring;
        result.type = string_type;
        context.support_imports.insert("borrow_cstring");
        return result;
    }

    if (is_class_return && method.return_arg == "wxString")
    {
        result.kind = SafeReturn::Kind::string;
        result.type = string_type;
        context.support_imports.insert("take_string");
        return result;
    }

    if (is_class_return && !method.return_arg.empty() &&
        HasGeneratedClass(method.return_arg, context.ffi))
    {
        const std::string type_name = StripPrefix(method.return_arg);
        const std::string module_name = RustModuleName(method.return_arg);
        std::string display_type;
        if (module_name == context.current_module || type_name == context.rust_name ||
            type_name == context.parent_type)
        {
            display_type = type_name;
        }
        else if (IsSupportTypeName(type_name))
        {
            // The support.rs value type of the same name already owns the bare name.
            display_type = "crate::" + module_name + "::" + type_name;
        }
        else
        {
            context.class_imports.insert("use crate::" + module_name + "::" + type_name + ";");
            display_type = type_name;
        }
        result.kind = SafeReturn::Kind::class_ptr;
        result.class_type = display_type;
        result.type = "Option<" + display_type + ">";
        return result;
    }

    result.kind = SafeReturn::Kind::scalar;
    result.type = RustSafeReturnType(method, context.rust_name);
    if (result.type.empty())
    {
        result.kind = SafeReturn::Kind::none;
    }
    return result;
}

// Build the list of trait names a class should implement based on its hierarchy.
// Returns the chain from the most derived parent to the root.
[[nodiscard]] static std::vector<std::string> BuildTraitChain(const ClassInfo& cls,
                                                              const ParsedFFI& ffi)
{
    std::vector<std::string> chain;
    std::string current = cls.parent;
    std::set<std::string> visited;

    while (!current.empty() && !visited.contains(current))
    {
        visited.insert(current);
        chain.push_back(current);
        const std::unordered_map<std::string, std::string>::const_iterator parent_iter =
            ffi.parent_map.find(current);
        if (parent_iter != ffi.parent_map.end())
        {
            current = parent_iter->second;
        }
        else
        {
            break;
        }
    }

    return chain;
}

// -------------------------------------------------------------------------
// RustEmitter public interface
// -------------------------------------------------------------------------

void RustEmitter::Generate(const ParsedFFI& ffi, const fs::path& outDir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    if (!EnsureDirectory(outDir))
    {
        return;
    }
    const fs::path srcDir = outDir / "src";
    if (!EnsureDirectory(srcDir))
    {
        return;
    }

    GenerateCargoToml(outDir);
    GenerateSys(ffi, srcDir);
    GenerateObject(ffi, srcDir);
    GenerateSupport(ffi, srcDir);
    GenerateTraits(ffi, srcDir);
    GenerateEvents(ffi, srcDir, surface_recorder());
    GenerateKeys(ffi, srcDir, surface_recorder());
    GenerateConstants(ffi, srcDir, surface_recorder());
    GenerateFreeFunctions(ffi, srcDir, surface_recorder());
    // Emitted with the crate, not left to generate-app: lib.rs declares `pub mod app_host;`
    // unconditionally, so the file must exist for cargo to parse the generated module tree.
    GenerateAppHostFile(srcDir);

    std::vector<std::string> classModules;
    GenerateClassFiles(ffi, srcDir, classModules, surface_recorder());
    GenerateLib(ffi, srcDir, classModules);

    std::println(stderr, "Rust: generated crate in {}", outDir.string());
}

VerifyResult RustEmitter::Verify(const ParsedFFI& /* ffi */, const fs::path& /* dir */)
{
    VerifyResult result;
    result.success = true;
    result.messages.emplace_back("Rust verify: per-file verification is not implemented for Rust");
    return result;
}

// -------------------------------------------------------------------------
// App output — independently selectable from the API tree
// -------------------------------------------------------------------------

void RustEmitter::GenerateApp([[maybe_unused]] const ParsedFFI& ffi, const fs::path& appDir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    // appDir is the crate root, exactly like generate-app's --out and sample-gate's per-language
    // directory. The generated src/lib.rs declares `pub mod app_host;`, which Rust resolves as
    // <crate root>/src/app_host.rs, so the file cannot be written beside Cargo.toml.
    const fs::path srcDir = appDir / "src";
    if (!EnsureDirectory(srcDir))
    {
        return;
    }
    GenerateAppHostFile(srcDir);

    std::println(stderr, "Rust app: checked src/app_host.rs in {}", appDir.string());
}

// The wxApp entry calls every sample used to hand-write in its own src/app_host.rs (26 copies).
// The file is deliberately NOT app.rs: the crate already has a generated src/app.rs holding the
// wxApp class wrapper, so generate-app must never overwrite it.
// appDir is the directory the file is written into, which GenerateApp computes as
// <crate root>/src because the generated lib.rs declares `pub mod app_host;`. Generate calls this
// with the generated crate's src/ for the same reason, keeping declaration and file in lockstep.
// Diffed against ../kwxRust/samples/minimal/src/app_host.rs, the text below differs three
// times, plus the init_all_image_handlers addition from the combo/dialogs/treectrl copies:
//   * no #[link(name = "kwxFFI")] on the extern block — the crate's hand-written build.rs
//     already supplies the link directive, and a second one links the library twice;
//   * crate::traits::WxObject, not kwxffi_sys::traits::WxObject — this file compiles inside
//     the crate, not inside a sample;
//   * #[inline] on every wrapper — see the link-surface invariant below. Do not remove it.
// The sample's doc comments are kept verbatim.
//
// LINK-SURFACE INVARIANT. Every kwxApp_* symbol is defined by src/kwxApp.cpp, which only a GUI
// sample's build.rs compiles; a console sample (archive, console) links libkwxFFI.a alone.
// rustc merges this module's functions into a codegen unit that also defines wrapper types the
// console sample does use (PrintDialog, Choice, ...), so the linker pulls that object and must
// resolve every undefined symbol inside it. Without #[inline] the object carries `U
// kwxApp_Initialize/MainLoop/Shutdown/InitAllImageHandlers` and a console binary fails with
// `undefined symbol: kwxApp_Initialize`. #[inline] makes rustc keep the body out of this
// crate's objects and codegen it in the consuming crate instead, so a console crate that never
// names app_host inherits no kwxApp_* reference while a GUI crate that calls these wrappers
// still resolves them. (Verified cross-crate: console links, GUI links and runs.)
static constexpr std::string_view kAppHost =
    R"RS(//! The sample's single hand-written `extern "C"` block.
//!
//! These are the GUI entry points implemented by the repository's only
//! hand-written C++ file, `src/kwxApp.cpp`. `kwxgen` does not generate
//! declarations for them, so a sample declares exactly the ones it calls.
//!
//! Every wrapper is `#[inline]` on purpose: that keeps these symbols (and the
//! `kwxApp_*` references they contain) out of the generated crate's object
//! files, so a console binary that links the same codegen unit as the wrapper
//! modules does not have to resolve the GUI entry points. Do not remove it.

use std::os::raw::{c_char, c_void};

use crate::traits::WxObject;

extern "C" {
    fn kwxApp_Initialize(argc: i32, argv: *mut *mut c_char) -> i32;
    fn kwxApp_MainLoop() -> i32;
    fn kwxApp_Shutdown();
    fn kwxApp_SetTopWindow(window: *mut c_void);
    fn kwxApp_InitAllImageHandlers();
}

/// `MyApp::OnInit()`: starts wxWidgets and calls the hidden app's `OnInit`.
/// Returns non-zero on success.
#[inline]
pub fn initialize() -> i32 {
    // No command line is forwarded; the shim substitutes a dummy argv.
    unsafe { kwxApp_Initialize(0, std::ptr::null_mut()) }
}

/// `wxTheApp->OnRun()`; returns the process exit code, or `-1` if the app
/// was never initialized.
#[inline]
pub fn main_loop() -> i32 {
    unsafe { kwxApp_MainLoop() }
}

/// Calls `OnExit()` and then `wxEntryCleanup()`.
#[inline]
pub fn shutdown() {
    unsafe { kwxApp_Shutdown() }
}

/// `wxTheApp->SetTopWindow(window)`.
#[inline]
pub fn set_top_window(window: &impl WxObject) {
    unsafe { kwxApp_SetTopWindow(window.as_ptr()) }
}

/// `wxInitAllImageHandlers()`.
#[inline]
pub fn init_all_image_handlers() {
    unsafe { kwxApp_InitAllImageHandlers() }
}
)RS";

// The one declaration prefix app_host.rs uses for a wrapper.  CheckLayerTable extracts each
// candidate declaration by dropping this prefix from the trimmed line, so the `fn kwxApp_*`
// functions of the `extern "C"` block are never candidates.
static constexpr std::array<std::string_view, 1> kRustLayerPrefixes = { "pub fn " };

// One row per wrapper app_host.rs declares.  The anchor is the exact leading text of the
// declaration in the emitted module: CheckLayerTable claims declarations with it and EndFile
// resolves the same text to a 1-based line, so the table cannot drift from the text.
static const std::array<LayerFunctionSpec, 5> kRustAppLayer = { {
    { .name = "initialize",
      .params = {},
      .ret = "i32",
      .summary = "`MyApp::OnInit()`: starts wxWidgets and calls the hidden app's `OnInit`. "
                 "Returns non-zero on success.",
      .anchor = "pub fn initialize()" },
    { .name = "main_loop",
      .params = {},
      .ret = "i32",
      .summary = "`wxTheApp->OnRun()`; returns the process exit code, or `-1` if the app was "
                 "never initialized.",
      .anchor = "pub fn main_loop()" },
    { .name = "shutdown",
      .params = {},
      .ret = "void",
      .summary = "Calls `OnExit()` and then `wxEntryCleanup()`.",
      .anchor = "pub fn shutdown()" },
    { .name = "set_top_window",
      .params = { "window: &impl WxObject" },
      .ret = "void",
      .summary = "`wxTheApp->SetTopWindow(window)`.",
      .anchor = "pub fn set_top_window(" },
    { .name = "init_all_image_handlers",
      .params = {},
      .ret = "void",
      .summary = "`wxInitAllImageHandlers()`.",
      .anchor = "pub fn init_all_image_handlers()" },
} };

// Builds the exact bytes GenerateAppHostFile writes, so RecordSurfaceAppLayer can hand EndFile
// the same text the emitter wrote rather than re-deriving it.
[[nodiscard]] static std::string BuildAppHostText()
{
    std::ostringstream buffer;
    WriteGeneratedAppHeader(buffer);
    // kAppHost is a raw string literal, so it copies the checkout's line endings.  Strip CR so
    // src/app_host.rs stays LF-only and byte-identical across LF and CRLF checkouts.
    std::string appHostText { kAppHost };
    std::erase(appHostText, '\r');
    buffer << appHostText;
    return buffer.str();
}

void RustEmitter::GenerateAppHostFile(const fs::path& appDir)
{
    const fs::path path = appDir / "app_host.rs";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    const std::string text = BuildAppHostText();
    writer << text;

    RecordSurfaceAppLayer();
}

// -------------------------------------------------------------------------
// Coverage report
// -------------------------------------------------------------------------

void RustEmitter::RecordSurfaceAppLayer() const
{
    SurfaceRecorder* const recorder = surface_recorder();
    if (recorder == nullptr)
    {
        return;
    }

    const std::string text = BuildAppHostText();

    recorder->BeginFile("src/app_host.rs");
    recorder->SetAppGroup(
        "wx/src/app_host.rs",
        { "Rust has no generated helper or app module beyond this file: `src/sys.rs` is the raw "
          "FFI declaration layer, and each GUI sample may carry its own copy of these entry "
          "points, which kwxgen does not generate." });
    std::ignore = CheckLayerTable(kRustAppLayer, text, kRustLayerPrefixes, "wx/src/app_host.rs");
    for (const LayerFunctionSpec& row: kRustAppLayer)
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
    recorder->AddAppFile("wx/src/app_host.rs");
}

// The emitted module set for a model; defined with the class-file emitters further down.
[[nodiscard]] static std::vector<ClassInfo> BuildEmitClasses(const ParsedFFI& ffi);

// Support value types that live in support.rs rather than in a generated class module.
static constexpr std::array<std::string_view, 3> RUST_SUPPORT_CLASSES { "wxPoint", "wxSize",
                                                                        "wxRect" };

// The Rust member name EmitMethodWrappers gives a method.  A destructor becomes the explicit
// delete() member, a constructor becomes new/new_full, a new_with_state* fallback or a named
// factory, and every other member is named through RustWrapperMethodName.
[[nodiscard]] static std::string RustEmittedMethodKey(const FunctionDecl& method)
{
    if (IsDestructor(method))
    {
        return "delete";
    }
    if (method.is_constructor && !method.has_self)
    {
        const bool is_pointer_return = method.return_type.contains('*') ||
                                       method.return_macro == "TClass" ||
                                       method.return_macro == "TSelf";
        if (!is_pointer_return)
        {
            return CFuncName(method);
        }
        if (method.method_name == "Create")
        {
            return "new";
        }
    }
    return RustWrapperMethodName(method);
}

// The name EmitMethodWrappers gives a receiver-less Create constructor whose class already
// owns new/new_full from the merged wx* base: new_with_state, then new_with_state_2, ...
[[nodiscard]] static std::string
    RustFallbackConstructorName(const std::set<std::string>& emitted_methods)
{
    std::string candidate = "new_with_state";
    for (size_t suffix = 2; emitted_methods.contains(candidate); ++suffix)
    {
        candidate = "new_with_state_" + std::to_string(suffix);
    }
    return candidate;
}

// Count the methods EmitMethodWrappers writes for one class.  A consumer also re-emits the
// methods of every mixin it implements, so those count toward the consumer.
static void CountRustClassMethods(const ClassInfo& cls, const ParsedFFI& ffi,
                                  const std::map<std::string, const ClassInfo*>& class_index,
                                  CoverageInfo& report)
{
    std::set<std::string> emitted_methods;
    size_t wrapped_count = 0;
    size_t collapsed_count = 0;

    const auto count_method =
        [&emitted_methods, &wrapped_count, &collapsed_count](const std::string& method_key)
    {
        if (emitted_methods.insert(method_key).second)
        {
            ++wrapped_count;
        }
        else if (method_key == "new")
        {
            // A merged kwx* helper class keeps its constructor under a fallback name, so it
            // is wrapped rather than collapsed.  Mirror the emitter's name choice exactly.
            emitted_methods.insert(RustFallbackConstructorName(emitted_methods));
            ++wrapped_count;
        }
        else
        {
            ++collapsed_count;
        }
    };

    for (const FunctionDecl& method: cls.methods)
    {
        if (IsValidFunction(method))
        {
            count_method(RustEmittedMethodKey(method));
        }
    }

    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        ffi.mixin_map.find(cls.name);
    if (mixin_iter != ffi.mixin_map.end())
    {
        for (const std::string& mixin_name: mixin_iter->second)
        {
            const std::map<std::string, const ClassInfo*>::const_iterator mixin_found =
                class_index.find(mixin_name);
            if (mixin_found == class_index.end())
            {
                continue;
            }
            for (const FunctionDecl& method: mixin_found->second->methods)
            {
                if (!IsValidFunction(method))
                {
                    continue;
                }
                // A mixin constructor or destructor is not re-emitted on the consumer, but
                // it is still part of the consumer's model method surface, so it is counted
                // the same way as the mixin's own module counts it.
                count_method(RustEmittedMethodKey(method));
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

CoverageInfo RustEmitter::Coverage(const ParsedFFI& ffi) const
{
    CoverageInfo report;
    report.free_function_count = ffi.free_functions.size();
    report.event_count = ffi.events.size();
    report.key_count = ffi.keys.size();
    report.constant_count = ffi.constants.size();

    std::map<std::string, const ClassInfo*> class_index;
    for (const auto& cls: ffi.classes)
    {
        class_index.emplace(cls.name, &cls);
    }

    // BuildEmitClasses returns one entry per emitted module, owned by its wx* class.  A
    // kwx* alias shares the wx* owner's module name, so coverage is tested by module name
    // rather than by an exact class-name match.
    const std::vector<ClassInfo> emit_classes = BuildEmitClasses(ffi);
    std::set<std::string> emitted_modules;
    for (const ClassInfo& cls: emit_classes)
    {
        emitted_modules.insert(RustModuleName(cls.name));
    }
    // GenerateObject owns the object module and folds every class that maps to it (kwxObject
    // included), so those classes are wrapped rather than skipped.
    emitted_modules.insert("object");

    constexpr auto is_support_class = [](const std::string& class_name)
    {
        return std::ranges::find(RUST_SUPPORT_CLASSES, class_name) != RUST_SUPPORT_CLASSES.end();
    };

    for (const auto& cls: ffi.classes)
    {
        // object.rs owns the root handle and its methods, so wxObject is provided by the
        // consumer side of the crate rather than by a generated class module.
        if (cls.name == "wxObject")
        {
            report.consumer_provided_classes.emplace_back(cls.name);
            CountRustClassMethods(cls, ffi, class_index, report);
            continue;
        }

        if (!emitted_modules.contains(RustModuleName(cls.name)))
        {
            if (!is_support_class(cls.name))
            {
                report.skipped_classes.push_back(cls.name);
            }
            continue;
        }

        // The class is covered even when its methods are merged into a sibling module: a
        // kwx* alias shares its wx* owner's module, so it is never reported as skipped.
        report.wrapped_classes.push_back(cls.name);
        CountRustClassMethods(cls, ffi, class_index, report);
    }

    // A synthesized parent has its own module but is not a parsed class.
    for (const ClassInfo& cls: emit_classes)
    {
        if (!class_index.contains(cls.name))
        {
            report.wrapped_classes.push_back(cls.name);
        }
    }

    // support.rs owns the value types when they do not produce a class module.
    for (const std::string_view support_name: RUST_SUPPORT_CLASSES)
    {
        if (!emitted_modules.contains(RustModuleName(std::string(support_name))))
        {
            report.consumer_provided_classes.emplace_back(support_name);
        }
    }

    std::ranges::sort(report.wrapped_classes);
    std::ranges::sort(report.consumer_provided_classes);
    std::ranges::sort(report.skipped_classes);
    return report;
}

// -------------------------------------------------------------------------
// Cargo.toml
// -------------------------------------------------------------------------

void RustEmitter::GenerateCargoToml(const fs::path& outDir)
{
    const fs::path path = outDir / "Cargo.toml";
    ConditionalFileWriter out(path);
    if (!out.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    out << "# Code generated by kwxgen. DO NOT EDIT.\n\n";
    out << "[package]\n";
    out << "name = \"kwxffi-sys\"\n";
    out << "version = \"0.1.0\"\n";
    out << "edition = \"2021\"\n";
    out << "description = \"Raw FFI bindings to kwxFFI (wxWidgets C wrapper)\"\n";
    out << "publish = false\n";
    out << "\n";
    out << "[lib]\n";
    out << "name = \"kwxffi_sys\"\n";
    out << "path = \"src/lib.rs\"\n";

    std::println(stderr, "  Cargo.toml");
}

// -------------------------------------------------------------------------
// src/sys.rs — All extern "C" declarations
// -------------------------------------------------------------------------

void RustEmitter::GenerateSys(const ParsedFFI& ffi, const fs::path& srcDir)
{
    const fs::path path = srcDir / "sys.rs";
    ConditionalFileWriter out(path);
    if (!out.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(out);
    out << "#![allow(non_snake_case)]\n\n";
    out << "use std::os::raw::*;\n\n";

    out << "extern \"C\" {\n";

    // Events
    {
        std::vector<EventDecl> sorted = ffi.events;
        std::ranges::sort(sorted, {}, &EventDecl::event_name);

        out << "    // Events\n";
        std::string lastEvtExport;
        for (const auto& event: sorted)
        {
            if (event.export_name == lastEvtExport)
            {
                continue;
            }
            lastEvtExport = event.export_name;
            out << "    pub fn " << event.export_name << "() -> c_int;\n";
        }
        out << "\n";
    }

    // Keys
    {
        std::vector<KeyDecl> sorted = ffi.keys;
        std::ranges::sort(sorted, {}, &KeyDecl::key_name);

        out << "    // Keys\n";
        std::set<std::string> emittedExports;
        for (const auto& k: sorted)
        {
            // keys.rs dedupes by name, so the model can repeat a declaration; a repeated
            // extern would be a duplicate definition in sys.rs.
            if (!emittedExports.insert(k.export_name).second)
            {
                continue;
            }
            out << "    pub fn " << k.export_name << "() -> c_int;\n";
        }
        out << "\n";
    }

    // Constants
    {
        std::vector<ConstantDecl> sorted = ffi.constants;
        std::ranges::sort(sorted, {}, &ConstantDecl::export_name);

        out << "    // Constants\n";
        std::set<std::string> emittedExports;
        for (const auto& cnst: sorted)
        {
            // constants.rs dedupes by name, so the model can repeat a declaration; a repeated
            // extern would be a duplicate definition in sys.rs.
            if (!emittedExports.insert(cnst.export_name).second)
            {
                continue;
            }
            const std::string retType = cnst.return_type.contains('*') ? "*mut c_void" : "c_int";
            out << "    pub fn " << cnst.export_name << "() -> " << retType << ";\n";
        }
        out << "\n";
    }

    // Free functions
    if (!ffi.free_functions.empty())
    {
        out << "    // Free functions\n";
        for (const auto& func: ffi.free_functions)
        {
            if (!IsValidFunction(func))
            {
                continue;
            }
            EmitFunctionExternDecl(out, func);
        }
        out << "\n";
    }

    // Class methods
    size_t methodCount = 0;
    size_t skippedCount = 0;
    for (const auto& cls: ffi.classes)
    {
        if (cls.methods.empty())
        {
            continue;
        }

        out << "    // " << cls.name << "\n";
        for (const auto& method: cls.methods)
        {
            if (!IsValidFunction(method))
            {
                ++skippedCount;
                continue;
            }
            EmitFunctionExternDecl(out, method);
            ++methodCount;
        }
        out << "\n";
    }

    out << "}\n";

    std::print(stderr, "  sys.rs:              {} events, {} keys, {} constants, {} methods",
               ffi.events.size(), ffi.keys.size(), ffi.constants.size(), methodCount);
    if (skippedCount > 0)
    {
        std::print(stderr, " ({} skipped)", skippedCount);
    }
    std::println(stderr, "");
}

// -------------------------------------------------------------------------
// src/traits.rs — Trait hierarchy for safe wrappers
// -------------------------------------------------------------------------

void RustEmitter::GenerateTraits(const ParsedFFI& ffi, const fs::path& srcDir)
{
    const fs::path path = srcDir / "traits.rs";
    ConditionalFileWriter out(path);
    if (!out.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(out);
    out << "use std::os::raw::c_void;\n\n";

    // Every class with a generated wrapper, plus every parent class.
    const std::set<std::string> traitClasses = BuildTraitClassSet(ffi);

    // Root trait: WxObject — all wxWidgets objects impl this.
    out << "/// Base trait for all wxWidgets objects providing raw pointer access.\n";
    out << "pub trait WxObject {\n";
    out << "    /// Returns the underlying raw pointer.\n";
    out << "    fn as_ptr(&self) -> *mut c_void;\n";
    out << "\n";
    out << "    /// Returns true if the underlying pointer is null.\n";
    out << "    fn is_null(&self) -> bool {\n";
    out << "        self.as_ptr().is_null()\n";
    out << "    }\n";
    out << "}\n\n";

    // Generate a trait for each class with a generated wrapper, establishing the hierarchy.
    // Sort for deterministic output.
    std::vector<std::string> sortedClasses(traitClasses.begin(), traitClasses.end());
    std::ranges::sort(sortedClasses);

    // A kwx* alias and its wx* class share one Rust type and therefore one trait name
    // (kwxLog/wxLog -> WxLog); emitting it twice would not compile.  Aliases share their
    // parent, so the first definition in sorted order is the correct one.
    std::set<std::string> emittedTraits;
    size_t traitCount = 0;
    for (const auto& className: sortedClasses)
    {
        const std::string traitName = StripPrefix(className);

        // Skip wxObject — it's already defined as the root trait WxObject above.
        if (traitName == "Object")
        {
            continue;
        }
        if (!emittedTraits.insert(traitName).second)
        {
            continue;
        }

        // Find the class's parent to establish the supertrait.  An alias parent resolves back
        // onto this trait's own name (kwxPanel -> wxPanel -> WxPanel), so walk past such a
        // self-reference instead of collapsing the hierarchy to WxObject.
        const std::unordered_map<std::string, std::string>::const_iterator parent_iter =
            ffi.parent_map.find(className);
        std::string supertrait = "WxObject";
        std::set<std::string> walked;
        std::string parent_name =
            parent_iter == ffi.parent_map.end() ? std::string {} : parent_iter->second;
        while (!parent_name.empty() && traitClasses.contains(parent_name) &&
               walked.insert(parent_name).second)
        {
            const std::string parent_trait = StripPrefix(parent_name);
            if (parent_trait != traitName)
            {
                supertrait = "Wx" + parent_trait;
                break;
            }
            const std::unordered_map<std::string, std::string>::const_iterator next_iter =
                ffi.parent_map.find(parent_name);
            if (next_iter == ffi.parent_map.end())
            {
                break;
            }
            parent_name = next_iter->second;
        }

        out << "pub trait Wx" << traitName << ": " << supertrait << " {}\n";
        ++traitCount;
    }

    std::println(stderr, "  traits.rs:           {} traits", traitCount);
}

// -------------------------------------------------------------------------
// src/events.rs
// -------------------------------------------------------------------------

// One constant-like name emitted into events.rs / keys.rs / constants.rs.
struct ConstEmitEntry
{
    std::string rust_name;
    std::string export_name;
};

// Emit `pub const NAME: i32 = VALUE;` when a value is known, otherwise keep the
// `#[inline] pub fn NAME() -> i32` accessor wrapper.  Returns true when the const form
// was emitted.
static bool EmitConstOrFallback(std::ostream& out, const std::string& rust_name,
                                const std::string& export_name, bool has_value, long long value)
{
    if (has_value)
    {
        // std::to_string never adds locale grouping, unlike integer stream insertion.
        // Normalise to i32 so a value outside that range prints a valid literal instead of an
        // out-of-range one.
        out << "pub const " << rust_name
            << ": i32 = " << std::to_string(static_cast<std::int32_t>(value)) << ";\n\n";
        return true;
    }
    out << "#[inline]\n";
    out << "pub fn " << rust_name << "() -> i32 {\n";
    out << "    unsafe { sys::" << export_name << "() as i32 }\n";
    out << "}\n\n";
    return false;
}

// Emit a test module asserting every emitted const matches the FFI accessor, so a stale
// --constants-values dump fails the build instead of silently assigning wrong values.
static void WriteDriftTests(std::ostream& out, const std::vector<ConstEmitEntry>& const_entries)
{
    if (const_entries.empty())
    {
        return;
    }

    out << "#[cfg(test)]\n";
    out << "mod drift {\n";
    out << "    use super::*;\n";
    out << "    use crate::sys;\n\n";
    out << "    #[test]\n";
    out << "    fn matches_ffi() {\n";
    for (const auto& entry: const_entries)
    {
        out << "        assert_eq!(" << entry.rust_name << ", unsafe { sys::" << entry.export_name
            << "() } as i32);\n";
    }
    out << "    }\n";
    out << "}\n";
}

// Event type ids are assigned by wxNewEventType() while the static initializers of the linked
// wxWidgets libraries run, so the number a given binary observes depends on link order.  There
// is no snapshot to compare against; the invariant that must hold is that each event name is
// wired to the accessor for that same name and yields a usable event type.
static void WriteEventDriftTest(std::ostream& out, const std::vector<ConstEmitEntry>& entries)
{
    if (entries.empty())
    {
        return;
    }

    out << "#[cfg(test)]\n";
    out << "mod drift {\n";
    out << "    use super::*;\n\n";
    out << "    #[test]\n";
    out << "    fn assigns_event_ids() {\n";
    for (const auto& entry: entries)
    {
        out << "        assert!(" << entry.rust_name << "() >= 10000, \"" << entry.rust_name
            << " is not a wx event type\");\n";
    }
    out << "    }\n";
    out << "}\n";
}

void RustEmitter::GenerateEvents(const ParsedFFI& ffi, const fs::path& srcDir,
                                 SurfaceRecorder* recorder)
{
    const fs::path path = srcDir / "events.rs";
    ConditionalFileWriter out(path);
    if (!out.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(out);
    out << "use crate::sys;\n\n";
    if (recorder != nullptr)
    {
        recorder->BeginFile("src/events.rs");
        recorder->SetGroupFile("events", "src/events.rs");
    }

    std::vector<EventDecl> sorted = ffi.events;
    std::ranges::sort(sorted, {}, &EventDecl::event_name);

    std::vector<ConstEmitEntry> const_entries;
    size_t fallback_count = 0;
    std::string lastEvtName;
    for (const auto& event: sorted)
    {
        if (event.event_name == lastEvtName)
        {
            continue;
        }
        lastEvtName = event.event_name;

        // Event type ids are produced by wxNewEventType() while the static initializers of
        // the linked wxWidgets libraries run, so their numeric value depends on link order.
        // A value captured by a separate --constants-values dump is therefore never equal to
        // the value this binary assigns, and hard-coding it would make every generated
        // Connect() use an event type wxWidgets never raises.  Always go through the exported
        // accessor so the id is resolved at run time.
        std::ignore = EmitConstOrFallback(out, event.event_name, event.export_name, false, 0);
        ++fallback_count;
        const_entries.push_back({ event.event_name, event.export_name });
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = event.event_name;
            item.usage = event.event_name + "()";
            item.form = "function";
            item.type = "i32";
            item.anchor = "pub fn " + event.event_name + "(";
            recorder->AddEvent(std::move(item));
        }
    }

    WriteEventDriftTest(out, const_entries);
    if (recorder != nullptr)
    {
        recorder->EndFile(out.str());
    }

    std::println(stderr, "  events.rs:           {} events (0 consts, {} accessors)",
                 ffi.events.size(), fallback_count);
}

// -------------------------------------------------------------------------
// src/keys.rs
// -------------------------------------------------------------------------

void RustEmitter::GenerateKeys(const ParsedFFI& ffi, const fs::path& srcDir,
                               SurfaceRecorder* recorder)
{
    const fs::path path = srcDir / "keys.rs";
    ConditionalFileWriter out(path);
    if (!out.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(out);
    out << "use crate::sys;\n\n";
    if (recorder != nullptr)
    {
        recorder->BeginFile("src/keys.rs");
        recorder->SetGroupFile("keys", "src/keys.rs");
    }

    std::vector<KeyDecl> sorted = ffi.keys;
    std::ranges::sort(sorted, {}, &KeyDecl::key_name);

    std::vector<ConstEmitEntry> const_entries;
    std::set<std::string> emitted_names;
    size_t const_count = 0;
    size_t fallback_count = 0;
    for (const auto& k: sorted)
    {
        if (!emitted_names.insert(k.key_name).second)
        {
            continue;
        }

        const std::unordered_map<std::string, long long>::const_iterator value_iter =
            ffi.constant_values.find(k.key_name);
        const bool has_value = value_iter != ffi.constant_values.end();
        if (EmitConstOrFallback(out, k.key_name, k.export_name, has_value,
                                has_value ? value_iter->second : 0))
        {
            ++const_count;
            const_entries.push_back({ k.key_name, k.export_name });
        }
        else
        {
            ++fallback_count;
        }
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = k.key_name;
            item.usage = has_value ? k.key_name : k.key_name + "()";
            item.form = has_value ? "const" : "function";
            item.type = "i32";
            item.anchor =
                has_value ? "pub const " + k.key_name + ":" : "pub fn " + k.key_name + "(";
            if (has_value)
            {
                item.value = value_iter->second;
            }
            recorder->AddKey(std::move(item));
        }
    }

    WriteDriftTests(out, const_entries);
    if (recorder != nullptr)
    {
        recorder->EndFile(out.str());
    }

    std::println(stderr, "  keys.rs:             {} keys ({} consts, {} fallbacks)",
                 ffi.keys.size(), const_count, fallback_count);
}

// -------------------------------------------------------------------------
// src/constants.rs
// -------------------------------------------------------------------------

void RustEmitter::GenerateConstants(const ParsedFFI& ffi, const fs::path& srcDir,
                                    SurfaceRecorder* recorder)
{
    const fs::path path = srcDir / "constants.rs";
    ConditionalFileWriter out(path);
    if (!out.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(out);

    // A wxString*-valued constant returns an allocation the caller owns, so it needs the
    // support helper that copies the string out and releases it.
    const bool uses_take_string =
        std::ranges::any_of(ffi.constants,
                            [](const ConstantDecl& constant)
                            {
                                return constant.return_type == "wxString*";
                            });

    out << "use std::os::raw::c_void;\n\n";
    out << "use crate::sys;\n";
    if (uses_take_string)
    {
        out << "use crate::support::take_string;\n";
    }
    out << "\n";
    if (recorder != nullptr)
    {
        recorder->BeginFile("src/constants.rs");
        recorder->SetGroupFile("constants", "src/constants.rs");
    }

    std::vector<ConstantDecl> sorted = ffi.constants;
    std::ranges::sort(sorted, {}, &ConstantDecl::export_name);

    std::vector<ConstEmitEntry> const_entries;
    std::set<std::string> emitted_names;
    size_t const_count = 0;
    size_t fallback_count = 0;
    for (const auto& cnst: sorted)
    {
        if (!emitted_names.insert(cnst.constant_name).second)
        {
            continue;
        }

        if (cnst.return_type == "wxString*")
        {
            // The accessor allocates a wxString the caller owns; take_string copies it into a
            // Rust String and releases the allocation, matching every other wxString* wrapper.
            out << "#[inline]\n";
            out << "pub fn " << cnst.constant_name << "() -> String {\n";
            out << "    take_string(unsafe { sys::" << cnst.export_name << "() })\n";
            out << "}\n\n";
            ++fallback_count;
            if (recorder != nullptr)
            {
                SurfaceItem item;
                item.name = cnst.constant_name;
                item.usage = cnst.constant_name + "()";
                item.form = "function";
                item.type = "String";
                item.anchor = "pub fn " + cnst.constant_name + "(";
                recorder->AddConstant(std::move(item));
            }
            continue;
        }

        const bool isPointer = cnst.return_type.contains('*');
        const std::unordered_map<std::string, long long>::const_iterator value_iter =
            ffi.constant_values.find(cnst.constant_name);
        // Pointer-valued constants are exported directly and never appear in the integer
        // dump, so they always keep the accessor wrapper.
        const bool has_value = !isPointer && value_iter != ffi.constant_values.end();
        if (has_value)
        {
            // Normalise to i32 so a dump value outside that range still prints a valid literal.
            out << "pub const " << cnst.constant_name
                << ": i32 = " << std::to_string(static_cast<std::int32_t>(value_iter->second))
                << ";\n\n";
            ++const_count;
            const_entries.push_back({ cnst.constant_name, cnst.export_name });
            if (recorder != nullptr)
            {
                SurfaceItem item;
                item.name = cnst.constant_name;
                item.usage = cnst.constant_name;
                item.form = "const";
                item.type = "i32";
                item.value = value_iter->second;
                item.anchor = "pub const " + cnst.constant_name + ":";
                recorder->AddConstant(std::move(item));
            }
            continue;
        }

        const std::string retType = isPointer ? "*mut c_void" : "i32";
        const std::string cast = isPointer ? "" : " as i32";

        out << "#[inline]\n";
        out << "pub fn " << cnst.constant_name << "() -> " << retType << " {\n";
        out << "    unsafe { sys::" << cnst.export_name << "()" << cast << " }\n";
        out << "}\n\n";
        ++fallback_count;
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = cnst.constant_name;
            item.usage = cnst.constant_name + "()";
            item.form = "function";
            item.type = retType;
            item.anchor = "pub fn " + cnst.constant_name + "(";
            recorder->AddConstant(std::move(item));
        }
    }

    // Enumeration values the C surface takes as a plain integer and exports no accessor for.
    const std::vector<EnumConstant> enum_constants = CollectEnumConstants(ffi);
    for (const EnumConstant& enum_constant: enum_constants)
    {
        const std::string enum_name(enum_constant.name);
        out << "pub const " << enum_name
            << ": i32 = " << std::to_string(static_cast<std::int32_t>(enum_constant.value))
            << ";\n\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = enum_name;
            item.usage = enum_name;
            item.form = "const";
            item.type = "i32";
            item.value = enum_constant.value;
            item.anchor = "pub const " + enum_name + ":";
            recorder->AddConstant(std::move(item));
        }
    }

    WriteDriftTests(out, const_entries);
    if (recorder != nullptr)
    {
        recorder->EndFile(out.str());
    }

    std::println(stderr, "  constants.rs:        {} constants ({} consts, {} fallbacks)",
                 ffi.constants.size() + enum_constants.size(), const_count, fallback_count);
}

// -------------------------------------------------------------------------
// src/freefuncs.rs
// -------------------------------------------------------------------------

void RustEmitter::GenerateFreeFunctions(const ParsedFFI& ffi, const fs::path& srcDir,
                                        SurfaceRecorder* recorder)
{
    if (ffi.free_functions.empty())
    {
        return;
    }

    const fs::path path = srcDir / "freefuncs.rs";
    ConditionalFileWriter out(path);
    if (!out.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(out);
    out << "#![allow(non_snake_case)]\n\n";
    out << "use std::os::raw::*;\n\n";
    if (recorder != nullptr)
    {
        recorder->BeginFile("src/freefuncs.rs");
        recorder->SetFreeFile("src/freefuncs.rs");
    }

    std::ostringstream body;
    std::set<std::string> supportImports;
    std::set<std::string> classImports;
    const std::set<std::string> traitClasses = BuildTraitClassSet(ffi);
    const std::string noName;
    RustConvertContext context { ffi, traitClasses, noName, supportImports };
    const RustReturnContext returnContext { ffi,    noName,       noName,
                                            noName, classImports, supportImports };

    size_t count = 0;
    for (const auto& func: ffi.free_functions)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }

        const std::string funcName = CFuncName(func);
        const SafeReturn ret = ClassifyMethodReturn(func, returnContext);

        // Each free function gets a fresh namespace for its parameter names: macro-expanded
        // parameters may otherwise repeat a component name and produce duplicate bindings.
        std::set<std::string> usedParamNames;
        context.used_param_names = &usedParamNames;
        context.func = &func;

        // Collect safe params
        std::vector<RustSafeParam> params;
        for (const auto& param: func.params)
        {
            std::vector<RustSafeParam> expanded = ConvertParamToSafe(param, context);
            for (auto& safe_param: expanded)
            {
                params.push_back(std::move(safe_param));
            }
        }

        // Function signature
        body << "#[inline]\n";
        body << "pub fn " << funcName << "(";
        for (size_t i = 0; i < params.size(); ++i)
        {
            if (i > 0)
            {
                body << ", ";
            }
            body << params[i].name << ": " << params[i].safe_type;
        }
        body << ")";
        if (!ret.type.empty())
        {
            body << " -> " << ret.type;
        }
        body << " {\n";

        for (const auto& safe_param: params)
        {
            if (!safe_param.setup.empty())
            {
                body << "    " << safe_param.setup << "\n";
            }
        }

        // Build FFI call
        std::string call = "sys::" + funcName + "(";
        for (size_t i = 0; i < params.size(); ++i)
        {
            if (i > 0)
            {
                call += ", ";
            }
            call += params[i].ffi_expr;
        }
        call += ")";

        if (ret.kind == SafeReturn::Kind::none)
        {
            body << "    unsafe { " << call << " }\n";
        }
        else if (ret.kind == SafeReturn::Kind::cstring)
        {
            body << "    take_cstring(unsafe { " << call << " })\n";
        }
        else if (ret.kind == SafeReturn::Kind::borrowed_cstring)
        {
            body << "    borrow_cstring(unsafe { " << call << " })\n";
        }
        else if (ret.kind == SafeReturn::Kind::string)
        {
            body << "    take_string(unsafe { " << call << " })\n";
        }
        else if (ret.kind == SafeReturn::Kind::class_ptr)
        {
            body << "    let ptr = unsafe { " << call << " };\n";
            body << "    if ptr.is_null() {\n";
            body << "        None\n";
            body << "    } else {\n";
            body << "        Some(" << ret.class_type << "::from_raw(ptr))\n";
            body << "    }\n";
        }
        else
        {
            body << "    unsafe { " << WrapReturnExpr(func, call) << " }\n";
        }

        body << "}\n\n";
        if (recorder != nullptr)
        {
            SurfaceFreeFunction record;
            record.name = funcName;
            for (const RustSafeParam& safe_param: params)
            {
                record.params.push_back(safe_param.name + ": " + safe_param.safe_type);
            }
            record.ret = ret.type.empty() ? "void" : ret.type;
            // Only a genuinely owned return carries the release recipe: a TClass wrapper is
            // from_raw-built and the caller owns the handle, a wxString was consumed by
            // take_string, but a borrowed TClassRef/TSelf wrapper (func.returns_owned false)
            // stays bare so the manifest does not claim an ownership it never emits.
            if (ret.kind == SafeReturn::Kind::class_ptr || ret.kind == SafeReturn::Kind::string)
            {
                record.owned = func.returns_owned;
                if (record.owned)
                {
                    record.dispose = ret.kind == SafeReturn::Kind::string ? "drop" : "delete";
                }
            }
            if (ret.kind == SafeReturn::Kind::class_ptr)
            {
                record.failure = "option";
            }
            record.anchor = "pub fn " + funcName + "(";
            recorder->AddFree(std::move(record));
        }
        ++count;
    }

    out << "use crate::sys;\n";
    out << "use crate::traits::*;\n";
    for (const std::string& name: supportImports)
    {
        out << "use crate::support::" << name << ";\n";
    }
    for (const std::string& line: classImports)
    {
        out << line << "\n";
    }
    out << "\n" << body.str();
    if (recorder != nullptr)
    {
        recorder->EndFile(out.str());
    }

    std::println(stderr, "  freefuncs.rs:        {} free functions", count);
}

// -------------------------------------------------------------------------
// Per-class safe wrapper files
// -------------------------------------------------------------------------

// True when the class does not derive from another generated wrapper; such a class wraps
// the root Object handle directly.
[[nodiscard]] static bool WrapsObject(const ClassInfo& cls)
{
    return cls.parent.empty() || cls.parent == "wxObject";
}

// Report a fatal generation problem and stop. A Deref target that has no generated type
// would fail the whole generated crate at compile time, so generation must not continue.
[[noreturn]] static void AbortGeneration(const std::string& message)
{
    std::println(stderr, "Error: {}", message);
    std::exit(EXIT_FAILURE);
}

// Add a class to the module-keyed emit map. Classes that would share a Rust module name
// (the kwx* wrappers duplicate their wx* counterparts) are merged into a single type; the
// wx* declaration wins because it carries the real parent and the full method set.
static void AddClassToEmitGroups(std::map<std::string, ClassInfo>& groups, ClassInfo cls)
{
    const std::string moduleName = RustModuleName(cls.name);
    const std::map<std::string, ClassInfo>::iterator groupIter = groups.find(moduleName);
    if (groupIter == groups.end())
    {
        groups.emplace(moduleName, std::move(cls));
        return;
    }

    ClassInfo& existing = groupIter->second;
    if (existing.name.starts_with(KWX_PREFIX) && !cls.name.starts_with(KWX_PREFIX))
    {
        cls.methods.insert(cls.methods.end(), existing.methods.begin(), existing.methods.end());
        existing = std::move(cls);
        return;
    }

    existing.methods.insert(existing.methods.end(), cls.methods.begin(), cls.methods.end());
}

// A mixin declares its receiver as TClass(OwnClass) rather than TSelf.  A consumer that
// re-emits the method takes &self instead and passes its own handle to the mixin C function.
[[nodiscard]] static FunctionDecl AsConsumerMethod(const FunctionDecl& mixin_method,
                                                   const std::string& mixin_name)
{
    FunctionDecl consumer_method = mixin_method;
    if (!consumer_method.params.empty() && consumer_method.params.front().macro_name == "TClass" &&
        consumer_method.params.front().macro_arg == mixin_name)
    {
        consumer_method.params.erase(consumer_method.params.begin());
        consumer_method.has_self = true;
    }
    return consumer_method;
}

// A consumer re-emits each mixin's methods so its generated type exposes the full C++
// interface; the mixin class keeps its own module as well.
static void AddMixinMethods(const ParsedFFI& ffi, std::map<std::string, ClassInfo>& groups)
{
    for (auto& group: groups)
    {
        ClassInfo& class_info = group.second;
        const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
            ffi.mixin_map.find(class_info.name);
        if (mixin_iter == ffi.mixin_map.end())
        {
            continue;
        }

        for (const std::string& mixin_name: mixin_iter->second)
        {
            const std::vector<ClassInfo>::const_iterator mixin_found =
                std::find_if(ffi.classes.begin(), ffi.classes.end(),
                             [&mixin_name](const ClassInfo& candidate)
                             {
                                 return candidate.name == mixin_name;
                             });
            if (mixin_found == ffi.classes.end())
            {
                continue;
            }
            for (const FunctionDecl& method: mixin_found->methods)
            {
                if (!IsValidFunction(method) || method.is_constructor || method.is_destructor)
                {
                    continue;
                }
                class_info.methods.push_back(AsConsumerMethod(method, mixin_name));
            }
        }
    }
}

// Build the complete list of classes to emit, sorted by module name. Every parent that a
// generated type dereferences to is itself part of the list.
[[nodiscard]] static std::vector<ClassInfo> BuildEmitClasses(const ParsedFFI& ffi)
{
    std::map<std::string, ClassInfo> groups;

    for (const ClassInfo& classInfo: ffi.classes)
    {
        // wxObject is the root handle emitted by object.rs, including its methods.
        if (classInfo.name == "wxObject")
        {
            continue;
        }
        // A class whose module name is one the crate root already writes would overwrite that
        // module. kwxObject → "object" is the live case; GenerateObject emits its methods.
        if (const std::string moduleName = RustModuleName(classInfo.name);
            IsReservedRustModule(moduleName))
        {
            if (moduleName != "object")
            {
                std::println(stderr, "  skipping class '{}': module '{}' is reserved",
                             classInfo.name, moduleName);
            }
            continue;
        }
        AddClassToEmitGroups(groups, classInfo);
    }

    // Classes that only appear in the parent map still need a generated type.
    for (const auto& [child, parent]: ffi.parent_map)
    {
        if (child == "wxObject" || groups.contains(RustModuleName(child)) ||
            IsReservedRustModule(RustModuleName(child)))
        {
            continue;
        }
        ClassInfo classInfo;
        classInfo.name = child;
        classInfo.parent = parent;
        AddClassToEmitGroups(groups, std::move(classInfo));
    }

    // Headers do not declare every parent class (for example wxAccessibleBase), so
    // synthesize a root-derived wrapper for each parent that has no declaration.
    bool added = true;
    while (added)
    {
        added = false;
        std::vector<std::string> missingParents;
        for (const auto& group: groups)
        {
            const ClassInfo& classInfo = group.second;
            if (WrapsObject(classInfo) || groups.contains(RustModuleName(classInfo.parent)))
            {
                continue;
            }
            missingParents.push_back(classInfo.parent);
        }

        for (const std::string& parentName: missingParents)
        {
            if (parentName == "wxObject" || groups.contains(RustModuleName(parentName)) ||
                IsReservedRustModule(RustModuleName(parentName)))
            {
                continue;
            }
            ClassInfo classInfo;
            classInfo.name = parentName;
            const std::unordered_map<std::string, std::string>::const_iterator parentIter =
                ffi.parent_map.find(parentName);
            if (parentIter != ffi.parent_map.end())
            {
                classInfo.parent = parentIter->second;
            }
            AddClassToEmitGroups(groups, std::move(classInfo));
            added = true;
        }
    }

    // A class whose parent resolves to its own module has no generated parent type: that parent
    // is the un-wrapped wx* class the module is named after (kwxAuiSerializer → wxAuiSerializer,
    // both module aui_serializer). Such a class derives from wxObject, so re-root it to the
    // Object handle instead of emitting a self-referential Deref.
    for (auto& group: groups)
    {
        ClassInfo& classInfo = group.second;
        if (!WrapsObject(classInfo) && RustModuleName(classInfo.parent) == group.first)
        {
            classInfo.parent.clear();
        }
    }

    // Every Deref target must resolve to a generated type.
    for (const auto& group: groups)
    {
        const ClassInfo& classInfo = group.second;
        if (WrapsObject(classInfo) || groups.contains(RustModuleName(classInfo.parent)))
        {
            continue;
        }
        AbortGeneration("class '" + classInfo.name + "' has parent '" + classInfo.parent +
                        "' with no generated type");
    }

    // Consumers expose their mixins' methods, so the emitted wrapper set includes them.
    AddMixinMethods(ffi, groups);

    std::vector<ClassInfo> classes;
    classes.reserve(groups.size());
    for (const auto& group: groups)
    {
        classes.push_back(group.second);
    }
    return classes;
}

// The parsed class with this name, or nullptr.
[[nodiscard]] static const ClassInfo* RustFindClass(const ParsedFFI& ffi, const std::string& name)
{
    for (const ClassInfo& class_info: ffi.classes)
    {
        if (class_info.name == name)
        {
            return &class_info;
        }
    }
    return nullptr;
}

// The wxFooBase sibling whose methods the curated surface hides from wxFoo: both classes are
// declared with the same parent although wxFoo really derives from wxFooBase (wxStaticBitmap and
// wxStaticBitmapBase both name wxControl).  Null when the pair is chained properly, when the Base
// is a mixin (a consumer already receives its methods), or when there is no such sibling.
[[nodiscard]] static const ClassInfo* RustFlattenedBase(const ClassInfo& class_info,
                                                        const ParsedFFI& ffi)
{
    const std::string base_name = class_info.name + "Base";
    const ClassInfo* const base_info = RustFindClass(ffi, base_name);
    if (base_info == nullptr || base_info->is_mixin)
    {
        return nullptr;
    }
    const std::unordered_map<std::string, std::string>::const_iterator class_parent =
        ffi.parent_map.find(class_info.name);
    const std::unordered_map<std::string, std::string>::const_iterator base_parent =
        ffi.parent_map.find(base_name);
    if (class_parent == ffi.parent_map.end() || base_parent == ffi.parent_map.end() ||
        class_parent->second != base_parent->second)
    {
        return nullptr;
    }
    return base_info;
}

// The parameter types of a method with its receiver removed: two declarations that share a name
// and this key are the same call, which Rust can only expose once.
[[nodiscard]] static std::string RustMethodSignature(const FunctionDecl& func)
{
    std::string signature;
    bool receiver_seen = false;
    for (const Param& param: func.params)
    {
        if (!receiver_seen && param.macro_name == "TSelf")
        {
            receiver_seen = true;
            continue;
        }
        if (!signature.empty())
        {
            signature += ", ";
        }
        signature += param.raw_type.empty() ? param.macro_name : param.raw_type;
    }
    return signature;
}

// The '_'-separated words of a snake_case identifier.
[[nodiscard]] static std::vector<std::string> RustSnakeWords(const std::string& name)
{
    std::vector<std::string> words;
    std::string current;
    for (const char character: name)
    {
        if (character == '_')
        {
            if (!current.empty())
            {
                words.push_back(current);
                current.clear();
            }
            continue;
        }
        current += character;
    }
    if (!current.empty())
    {
        words.push_back(current);
    }
    return words;
}

// True when `word` is one of the '_'-separated words of `name`.
[[nodiscard]] static bool RustNameHasWord(const std::string& name, const std::string& word)
{
    const std::vector<std::string> words = RustSnakeWords(name);
    return std::ranges::find(words, word) != words.end();
}

// The Rust member name for a method re-emitted from a flattened wxFooBase sibling.  Rust has no
// overloading, so a name the class already dispatches takes the distinguishing parameter type as
// a suffix, with any word the member name already carries dropped: wxStaticBitmapBase's
// SetBitmap(wxBitmapBundle*) becomes set_bitmap_bundle beside wxStaticBitmap's
// set_bitmap(wxBitmap*).  A numeric suffix keeps it unique when no type distinguishes them.
[[nodiscard]] static std::string
    RustFlattenedBaseMethodName(const FunctionDecl& func,
                                const std::set<std::string>& reserved_names)
{
    const std::string base_name = RustWrapperMethodName(func);
    if (!reserved_names.contains(base_name))
    {
        return base_name;
    }

    std::string tag;
    for (const Param& param: func.params)
    {
        if (param.macro_name != "TClass" && param.macro_name != "TClassRef")
        {
            continue;
        }
        for (const std::string& word: RustSnakeWords(RustModuleName(param.macro_arg)))
        {
            if (RustNameHasWord(base_name, word) || RustNameHasWord(tag, word))
            {
                continue;
            }
            if (!tag.empty())
            {
                tag += "_";
            }
            tag += word;
        }
    }
    if (tag.empty())
    {
        tag = "overload";
    }

    std::string candidate = base_name + "_" + tag;
    for (size_t ordinal = 2; reserved_names.contains(candidate); ++ordinal)
    {
        candidate = base_name + "_" + tag + "_" + std::to_string(ordinal);
    }
    return candidate;
}

// Emit the wrapper methods for a class inside an impl block.  A destructor becomes the
// explicit delete() member: handles are non-owning Copy values, so no Drop is emitted (it
// would double-free) and delete() is the deliberate opt-in, as in Go and TypeScript.
static void EmitMethodWrappers(std::ostream& out, const ClassInfo& cls, const std::string& rustName,
                               const ParsedFFI& ffi, const std::string& parentType,
                               SurfaceRecorder* recorder)
{
    std::ostringstream body;
    size_t methodCount = 0;
    std::set<std::string> emittedMethods;
    std::set<std::string> supportImports;
    std::set<std::string> classImports;

    const std::set<std::string> traitClasses = BuildTraitClassSet(ffi);
    const std::string currentModule = RustModuleName(cls.name);
    RustConvertContext context { ffi, traitClasses, rustName, supportImports, nullptr };
    const RustReturnContext returnContext { ffi,        rustName,     currentModule,
                                            parentType, classImports, supportImports };

    // Emission order: the class's own methods first, then the methods its flattened wxFooBase
    // sibling declares.  A base method is renamed up front (Rust has no overloading) so the
    // emission loop below runs unchanged for both.
    std::vector<std::pair<const FunctionDecl*, std::string>> method_jobs;
    method_jobs.reserve(cls.methods.size());
    for (const FunctionDecl& own_method: cls.methods)
    {
        method_jobs.emplace_back(&own_method, std::string());
    }

    // ---------- methods hidden by a flattened wxFoo/wxFooBase pair ----------
    // The curated C surface declares some wxWidgets base classes as siblings of their derived
    // class (wxStaticBitmap and wxStaticBitmapBase both derive from wxControl) instead of
    // chaining wxFoo : wxFooBase.  A Rust handle derefs to its declared parent only, so the
    // derived class silently loses every wxFooBase method: set_bitmap taking a wxBitmapBundle was
    // missing for exactly that reason, even though wxStaticBitmapBase_SetBitmap takes a bundle.
    // Re-emit the sibling's own instance methods against this class, calling the Base C symbols
    // and skipping any signature the class already dispatches.
    if (const ClassInfo* const flattened_base = RustFlattenedBase(cls, ffi);
        flattened_base != nullptr)
    {
        std::set<std::string> dispatched_signatures;
        std::set<std::string> reserved_names;
        for (const FunctionDecl& own_method: cls.methods)
        {
            if (IsValidFunction(own_method))
            {
                dispatched_signatures.insert(RustMethodSignature(own_method));
                reserved_names.insert(RustEmittedMethodKey(own_method));
            }
        }

        for (const FunctionDecl& base_method: flattened_base->methods)
        {
            // Only a true instance method transfers: a receiver-less helper belongs to the base,
            // and a constructor or destructor stays on the base's own handle.
            if (!IsValidFunction(base_method) || !base_method.has_self ||
                base_method.is_constructor || base_method.is_destructor)
            {
                continue;
            }
            // Same call, different declaration: the class's own wrapper already covers it.
            if (!dispatched_signatures.insert(RustMethodSignature(base_method)).second)
            {
                continue;
            }
            const std::string member_name =
                RustFlattenedBaseMethodName(base_method, reserved_names);
            reserved_names.insert(member_name);
            method_jobs.emplace_back(&base_method, member_name);
        }
    }

    for (const auto& [method_ptr, member_name]: method_jobs)
    {
        const FunctionDecl& method = *method_ptr;
        if (!IsValidFunction(method))
        {
            continue;
        }

        if (IsDestructor(method))
        {
            // At most one delete() per handle: a merged class carries both wx*_Delete and
            // kwx*_Delete.
            if (!emittedMethods.insert("delete").second)
            {
                continue;
            }
            body << "    /// Deletes the native object.  Call this only when this handle owns it, "
                    "i.e.\n";
            body << "    /// for a value returned by a factory and not handed to wxWidgets; a\n";
            body << "    /// wx-owned window or child is destroyed by wx.\n";
            body << "    pub unsafe fn delete(&self) {\n";
            body << "        unsafe { sys::" << CFuncName(method) << "(self.as_ptr()) }\n";
            body << "    }\n\n";
            ++methodCount;
            continue;
        }

        // Each method gets a fresh namespace for its parameter names: macro-expanded
        // parameters may otherwise repeat a component name and produce duplicate bindings.
        std::set<std::string> usedParamNames;
        context.used_param_names = &usedParamNames;
        context.func = &method;

        // Collect safe params (excluding the first TSelf which becomes &self)
        std::vector<RustSafeParam> params;
        bool selfSkipped = false;
        for (const auto& param: method.params)
        {
            if (!selfSkipped && param.macro_name == "TSelf")
            {
                selfSkipped = true;
                continue;
            }
            std::vector<RustSafeParam> expanded = ConvertParamToSafe(param, context);
            for (auto& safeParam: expanded)
            {
                params.push_back(std::move(safeParam));
            }
        }

        const std::string cFuncName = CFuncName(method);

        if (method.is_constructor && !method.has_self)
        {
            // Only treat as constructor if the return type is a pointer.
            const bool isPointerReturn = method.return_type.contains('*') ||
                                         method.return_macro == "TClass" ||
                                         method.return_macro == "TSelf";
            if (!isPointerReturn)
            {
                continue;  // Skip non-pointer constructors (e.g., returns int)
            }

            if (method.method_name != "Create")
            {
                // Named factory (for example wxString_CreateUTF8).
                const std::string factoryName = RustWrapperMethodName(method);
                if (!emittedMethods.insert(factoryName).second)
                {
                    continue;
                }

                body << "    pub fn " << factoryName << "(";
                bool firstFactoryParam = true;
                for (const auto& safeParam: params)
                {
                    if (!firstFactoryParam)
                    {
                        body << ", ";
                    }
                    body << safeParam.name << ": " << safeParam.safe_type;
                    firstFactoryParam = false;
                }
                body << ") -> Self {\n";
                for (const auto& safeParam: params)
                {
                    if (!safeParam.setup.empty())
                    {
                        body << "        " << safeParam.setup << "\n";
                    }
                }
                body << "        let ptr = unsafe { sys::" << cFuncName << "(";
                bool firstFactoryArg = true;
                for (const auto& safeParam: params)
                {
                    if (!firstFactoryArg)
                    {
                        body << ", ";
                    }
                    body << safeParam.ffi_expr;
                    firstFactoryArg = false;
                }
                body << ") };\n";
                body << "        assert!(!ptr.is_null(), \"" << cFuncName << " returned null\");\n";
                body << "        Self::from_raw(ptr)\n";
                body << "    }\n\n";
                if (recorder != nullptr)
                {
                    SurfaceMethod record;
                    record.name = factoryName;
                    record.kind = "function";
                    for (const RustSafeParam& safe_param: params)
                    {
                        record.params.push_back(safe_param.name + ": " + safe_param.safe_type);
                    }
                    record.ret = "Self";
                    record.owned = true;
                    record.anchor = "pub fn " + factoryName + "(";
                    recorder->AddCtor(rustName, std::move(record));
                }
            }
            else
            {
                if (!emittedMethods.insert("new").second)
                {
                    // new/new_full already wrap the wx* base's own constructor, which a merged
                    // kwx* helper class shares a handle with.  Keep the helper's factory
                    // reachable under a fallback name instead of dropping it.
                    const std::string fallbackName = RustFallbackConstructorName(emittedMethods);
                    emittedMethods.insert(fallbackName);

                    body << "    /// Alternative constructor wrapping `" << cFuncName
                         << "`; takes every\n";
                    body << "    /// declared parameter.  `new`/`new_full` wrap the wxWidgets-own "
                            "constructor.\n";
                    body << "    pub fn " << fallbackName << "(";
                    bool firstFallbackParam = true;
                    for (const auto& safeParam: params)
                    {
                        if (!firstFallbackParam)
                        {
                            body << ", ";
                        }
                        body << safeParam.name << ": " << safeParam.safe_type;
                        firstFallbackParam = false;
                    }
                    body << ") -> Self {\n";
                    for (const auto& safeParam: params)
                    {
                        if (!safeParam.setup.empty())
                        {
                            body << "        " << safeParam.setup << "\n";
                        }
                    }
                    body << "        let ptr = unsafe { sys::" << cFuncName << "(";
                    bool firstFallbackArg = true;
                    for (const auto& safeParam: params)
                    {
                        if (!firstFallbackArg)
                        {
                            body << ", ";
                        }
                        body << safeParam.ffi_expr;
                        firstFallbackArg = false;
                    }
                    body << ") };\n";
                    body << "        assert!(!ptr.is_null(), \"" << cFuncName
                         << " returned null\");\n";
                    body << "        Self::from_raw(ptr)\n";
                    body << "    }\n\n";
                    if (recorder != nullptr)
                    {
                        SurfaceMethod record;
                        record.name = fallbackName;
                        record.kind = "function";
                        for (const RustSafeParam& safe_param: params)
                        {
                            record.params.push_back(safe_param.name + ": " + safe_param.safe_type);
                        }
                        record.ret = "Self";
                        record.owned = true;
                        record.anchor = "pub fn " + fallbackName + "(";
                        recorder->AddCtor(rustName, std::move(record));
                    }
                    ++methodCount;
                    continue;
                }
                emittedMethods.insert("new_full");

                // `new` drops the parameters that have a sensible default.
                body << "    pub fn new(";
                bool firstUserParam = true;
                for (const auto& safeParam: params)
                {
                    if (safeParam.new_excluded)
                    {
                        continue;
                    }
                    if (!firstUserParam)
                    {
                        body << ", ";
                    }
                    body << safeParam.name << ": " << safeParam.safe_type;
                    firstUserParam = false;
                }
                body << ") -> Self {\n";
                for (const auto& safeParam: params)
                {
                    if (!safeParam.new_excluded && !safeParam.setup.empty())
                    {
                        body << "        " << safeParam.setup << "\n";
                    }
                }
                body << "        let ptr = unsafe { sys::" << cFuncName << "(";
                bool firstArg = true;
                for (const auto& safeParam: params)
                {
                    if (!firstArg)
                    {
                        body << ", ";
                    }
                    body << (safeParam.new_excluded ? safeParam.new_default : safeParam.ffi_expr);
                    firstArg = false;
                }
                body << ") };\n";
                body << "        assert!(!ptr.is_null(), \"" << cFuncName << " returned null\");\n";
                body << "        Self::from_raw(ptr)\n";
                body << "    }\n\n";

                // `new_full` exposes every constructor parameter.
                body << "    pub fn new_full(";
                bool firstFullParam = true;
                for (const auto& safeParam: params)
                {
                    if (!firstFullParam)
                    {
                        body << ", ";
                    }
                    body << safeParam.name << ": " << safeParam.safe_type;
                    firstFullParam = false;
                }
                body << ") -> Self {\n";
                for (const auto& safeParam: params)
                {
                    if (!safeParam.setup.empty())
                    {
                        body << "        " << safeParam.setup << "\n";
                    }
                }
                body << "        let ptr = unsafe { sys::" << cFuncName << "(";
                bool firstFullArg = true;
                for (const auto& safeParam: params)
                {
                    if (!firstFullArg)
                    {
                        body << ", ";
                    }
                    body << safeParam.ffi_expr;
                    firstFullArg = false;
                }
                body << ") };\n";
                body << "        assert!(!ptr.is_null(), \"" << cFuncName << " returned null\");\n";
                body << "        Self::from_raw(ptr)\n";
                body << "    }\n\n";
                if (recorder != nullptr)
                {
                    SurfaceMethod short_ctor;
                    short_ctor.name = "new";
                    short_ctor.kind = "ctor";
                    for (const RustSafeParam& safe_param: params)
                    {
                        if (!safe_param.new_excluded)
                        {
                            short_ctor.params.push_back(safe_param.name + ": " +
                                                        safe_param.safe_type);
                        }
                    }
                    short_ctor.ret = "Self";
                    short_ctor.owned = true;
                    short_ctor.anchor = "pub fn new(";
                    recorder->AddCtor(rustName, std::move(short_ctor));

                    SurfaceMethod full_ctor;
                    full_ctor.name = "new_full";
                    full_ctor.kind = "ctor";
                    for (const RustSafeParam& safe_param: params)
                    {
                        full_ctor.params.push_back(safe_param.name + ": " + safe_param.safe_type);
                    }
                    full_ctor.ret = "Self";
                    full_ctor.owned = true;
                    full_ctor.anchor = "pub fn new_full(";
                    recorder->AddCtor(rustName, std::move(full_ctor));
                }
            }
        }
        else
        {
            // Receiver shape comes from the shared predicate in lang_common.h that the other
            // backends (go, lua, typescript, julia) consult: a function whose C wrapper takes
            // no receiver at all is an associated function, so it gets no &self.
            const bool is_static = IsStaticClassFunction(method, cls, /*member_of_class=*/true);
            const std::string methodName =
                member_name.empty() ? RustWrapperMethodName(method) : member_name;

            if (!emittedMethods.insert(methodName).second)
            {
                continue;  // Skip duplicate method name
            }

            const SafeReturn ret = ClassifyMethodReturn(method, returnContext);

            // Regular method: pub fn method_name(&self, ...) -> RetType
            body << "    pub fn " << methodName << "(";
            bool first_signature_param = true;
            if (!is_static)
            {
                body << "&self";
                first_signature_param = false;
            }
            for (const auto& safeParam: params)
            {
                if (!first_signature_param)
                {
                    body << ", ";
                }
                body << safeParam.name << ": " << safeParam.safe_type;
                first_signature_param = false;
            }
            body << ")";
            if (!ret.type.empty())
            {
                body << " -> " << ret.type;
            }
            body << " {\n";

            for (const auto& safeParam: params)
            {
                if (!safeParam.setup.empty())
                {
                    body << "        " << safeParam.setup << "\n";
                }
            }

            // Build FFI call
            std::string call = "sys::" + cFuncName + "(";
            bool first = true;
            if (method.has_self)
            {
                call += "self.as_ptr()";
                first = false;
            }
            for (const auto& safeParam: params)
            {
                if (!first)
                {
                    call += ", ";
                }
                call += safeParam.ffi_expr;
                first = false;
            }
            call += ")";

            if (ret.kind == SafeReturn::Kind::none)
            {
                body << "        unsafe { " << call << " }\n";
            }
            else if (ret.kind == SafeReturn::Kind::cstring)
            {
                body << "        take_cstring(unsafe { " << call << " })\n";
            }
            else if (ret.kind == SafeReturn::Kind::borrowed_cstring)
            {
                body << "        borrow_cstring(unsafe { " << call << " })\n";
            }
            else if (ret.kind == SafeReturn::Kind::string)
            {
                body << "        take_string(unsafe { " << call << " })\n";
            }
            else if (ret.kind == SafeReturn::Kind::class_ptr)
            {
                body << "        let ptr = unsafe { " << call << " };\n";
                body << "        if ptr.is_null() {\n";
                body << "            None\n";
                body << "        } else {\n";
                body << "            Some(" << ret.class_type << "::from_raw(ptr))\n";
                body << "        }\n";
            }
            else
            {
                body << "        unsafe { " << WrapReturnExpr(method, call) << " }\n";
            }

            body << "    }\n\n";

            if (recorder != nullptr)
            {
                SurfaceMethod record;
                record.name = methodName;
                if (method.method_name != methodName)
                {
                    record.cpp = method.method_name;
                }
                for (const RustSafeParam& safe_param: params)
                {
                    record.params.push_back(safe_param.name + ": " + safe_param.safe_type);
                }
                record.ret = ret.type.empty() ? "void" : ret.type;
                record.is_static = is_static;
                if (ret.kind == SafeReturn::Kind::class_ptr)
                {
                    record.failure = "option";
                }
                record.anchor = "pub fn " + methodName + "(";
                recorder->AddMethod(rustName, std::move(record));
            }
        }
        ++methodCount;
    }

    if (methodCount == 0)
    {
        return;
    }

    std::set<std::string> importLines;
    for (const std::string& name: supportImports)
    {
        importLines.insert("use crate::support::" + name + ";");
    }
    for (const std::string& line: classImports)
    {
        importLines.insert(line);
    }
    for (const std::string& line: importLines)
    {
        out << line << "\n";
    }
    if (!importLines.empty())
    {
        out << "\n";
    }

    out << "impl " << rustName << " {\n" << body.str() << "}\n\n";
}

void RustEmitter::GenerateClassFiles(const ParsedFFI& ffi, const fs::path& srcDir,
                                     std::vector<std::string>& classModules,
                                     SurfaceRecorder* recorder)
{
    const std::vector<ClassInfo> classes = BuildEmitClasses(ffi);
    size_t fileCount = 0;

    for (const auto& cls: classes)
    {
        const std::string moduleName = RustModuleName(cls.name);
        const fs::path path = srcDir / (moduleName + ".rs");
        ConditionalFileWriter out(path);
        if (!out.is_open())
        {
            ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
            continue;
        }

        if (recorder != nullptr)
        {
            recorder->BeginFile("src/" + moduleName + ".rs");
        }
        EmitClassFile(out, cls, ffi, recorder);
        if (recorder != nullptr)
        {
            recorder->EndFile(out.str());
        }
        // Record the module in the same pass that writes the file so lib.rs can never
        // declare a module the generator did not write, or miss one it did.
        classModules.push_back(moduleName);
        ++fileCount;
    }

    std::println(stderr, "  class files:         {} files", fileCount);
}

void RustEmitter::EmitClassFile(std::ostream& out, const ClassInfo& cls, const ParsedFFI& ffi,
                                SurfaceRecorder* recorder)
{
    WriteGeneratedHeader(out);
    out << "#![allow(non_snake_case)]\n\n";
    out << "use std::os::raw::*;\n\n";

    const std::string rustName = StripPrefix(cls.name);
    const bool wrapsObject = WrapsObject(cls);
    const std::string parentType = wrapsObject ? "Object" : StripPrefix(cls.parent);
    const std::string parentModule = wrapsObject ? "object" : RustModuleName(cls.parent);

    out << "use crate::" << parentModule << "::" << parentType << ";\n";
    out << "use crate::sys;\n";
    out << "use crate::traits::*;\n\n";

    // Type-safe handle: a parent-chained newtype so inherited methods resolve through
    // Deref without duplicating wrappers.
    out << "#[derive(Copy, Clone)]\n";
    out << "pub struct " << rustName << "(pub(crate) " << parentType << ");\n\n";

    out << "impl " << rustName << " {\n";
    out << "    pub(crate) const fn from_raw(ptr: *mut c_void) -> Self {\n";
    out << "        Self(" << parentType << "::from_raw(ptr))\n";
    out << "    }\n\n";
    out << "    /// Wraps a raw pointer without taking ownership of the native object.\n";
    out << "    /// Mirrors Go's `XFromPtr` and TypeScript's `(ptr, borrowed = true)`\n";
    out << "    /// constructor.  The pointer must really be an object of this type.\n";
    out << "    pub unsafe fn from_ptr(ptr: *mut c_void) -> Self {\n";
    out << "        Self::from_raw(ptr)\n";
    out << "    }\n\n";
    out << "    pub fn as_ptr(&self) -> *mut c_void {\n";
    out << "        self.0.as_ptr()\n";
    out << "    }\n";
    out << "}\n\n";

    out << "impl std::ops::Deref for " << rustName << " {\n";
    out << "    type Target = " << parentType << ";\n\n";
    out << "    fn deref(&self) -> &" << parentType << " {\n";
    out << "        &self.0\n";
    out << "    }\n";
    out << "}\n\n";

    out << "impl WxObject for " << rustName << " {\n";
    out << "    fn as_ptr(&self) -> *mut c_void {\n";
    out << "        self.0.as_ptr()\n";
    out << "    }\n";
    out << "}\n\n";

    // Trait implementations for parent chain
    {
        // Build the full trait chain: immediate parent up to the root.
        const std::vector<std::string> chain = BuildTraitChain(cls, ffi);

        // The trait set is the one traits.rs emits: shared through BuildTraitClassSet so the
        // two emitters can never disagree about which classes have a trait.
        const std::set<std::string> traitClasses = BuildTraitClassSet(ffi);

        // A chain can name the same trait twice (kwxLog -> wxLog); a type implements a trait
        // at most once, so skip a name already emitted for this wrapper.
        std::set<std::string> implementedTraits;
        for (const auto& parentName: chain)
        {
            const std::string traitName = "Wx" + StripPrefix(parentName);
            if (traitName == "WxObject")
            {
                continue;  // Already explicitly implemented above
            }
            if (traitClasses.contains(parentName) && implementedTraits.insert(traitName).second)
            {
                out << "impl " << traitName << " for " << rustName << " {}\n";
            }
        }

        // Every class with a wrapper has its own trait, so the handle implements it.
        if (traitClasses.contains(cls.name) && implementedTraits.insert("Wx" + rustName).second)
        {
            out << "impl Wx" << rustName << " for " << rustName << " {}\n";
        }

        if (!chain.empty())
        {
            out << "\n";
        }
    }

    // A class with no own methods can still inherit from a flattened wxFooBase sibling;
    // EmitMethodWrappers writes nothing when it finds no member to emit.
    EmitMethodWrappers(out, cls, rustName, ffi, parentType, recorder);

    if (recorder != nullptr)
    {
        SurfaceClass record;
        record.name = rustName;
        if (cls.name != rustName)
        {
            record.cpp = cls.name;
        }
        record.file = "src/" + RustModuleName(cls.name) + ".rs";
        record.parent = wrapsObject ? std::string() : StripPrefix(cls.parent);
        for (const FunctionDecl& method: cls.methods)
        {
            if (IsValidFunction(method) && IsDestructor(method))
            {
                record.dispose = "delete";
                break;
            }
        }
        recorder->AddClass(std::move(record));
    }
}

// -------------------------------------------------------------------------
// src/support.rs — string and geometry helpers shared by every wrapper
// -------------------------------------------------------------------------

void RustEmitter::GenerateSupport(const ParsedFFI& ffi, const fs::path& srcDir)
{
    const fs::path path = srcDir / "support.rs";
    ConditionalFileWriter out(path);
    if (!out.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(out);
    out << "#![allow(non_snake_case)]\n\n";
    out << "use std::os::raw::*;\n\n";
    out << "use crate::sys;\n";
    out << "use crate::traits::*;\n\n";

    // support.rs calls these externs directly, so a model that omits one leaves an unresolved
    // reference; report it at generation time rather than letting the crate fail to compile.
    {
        static constexpr std::array<std::string_view, 4> SUPPORT_EXTERNS {
            "wxString_CreateLen", "wxString_GetString", "wxString_Delete", "wxCFree"
        };
        for (const std::string_view symbol: SUPPORT_EXTERNS)
        {
            bool found = false;
            for (const FunctionDecl& func: ffi.free_functions)
            {
                if (IsValidFunction(func) && CFuncName(func) == symbol)
                {
                    found = true;
                    break;
                }
            }
            // GenerateSys also emits class methods as externs, and declarations such as the
            // wxString helpers are parsed as members of their class — so check those too.
            if (!found)
            {
                for (const ClassInfo& cls: ffi.classes)
                {
                    for (const FunctionDecl& method: cls.methods)
                    {
                        if (IsValidFunction(method) && CFuncName(method) == symbol)
                        {
                            found = true;
                            break;
                        }
                    }
                    if (found)
                    {
                        break;
                    }
                }
            }
            if (!found)
            {
                ReportDiagnostic(DiagnosticSeverity::error,
                                 "support.rs requires the " + std::string(symbol) + " extern");
            }
        }
    }

    out << "/// Owned wxString used to pass a Rust string across the FFI boundary.\n";
    out << "/// The wxString is released when this value goes out of scope.\n";
    out << "pub struct WxStr(*mut c_void);\n\n";
    out << "impl WxStr {\n";
    out << "    pub fn new(value: &str) -> Self {\n";
    out << "        let bytes = value.as_bytes();\n";
    out << "        let ptr = unsafe {\n";
    out << "            sys::wxString_CreateLen(bytes.as_ptr() as *const c_char, bytes.len() as "
           "c_int)\n";
    out << "        };\n";
    out << "        Self(ptr)\n";
    out << "    }\n\n";
    out << "    pub fn as_ptr(&self) -> *mut c_void {\n";
    out << "        self.0\n";
    out << "    }\n";
    out << "}\n\n";
    out << "impl Drop for WxStr {\n";
    out << "    fn drop(&mut self) {\n";
    out << "        unsafe {\n";
    out << "            sys::wxString_Delete(self.0);\n";
    out << "        }\n";
    out << "    }\n";
    out << "}\n\n";

    out << "/// Copies a wxString returned by the FFI into a Rust String and releases it.\n";
    out << "pub fn take_string(ptr: *mut c_void) -> String {\n";
    out << "    if ptr.is_null() {\n";
    out << "        return String::new();\n";
    out << "    }\n";
    out << "    let len = unsafe { sys::wxString_GetString(ptr, std::ptr::null_mut()) };\n";
    out << "    if len <= 0 {\n";
    out << "        unsafe {\n";
    out << "            sys::wxString_Delete(ptr);\n";
    out << "        }\n";
    out << "        return String::new();\n";
    out << "    }\n";
    out << "    // wxString_GetString() writes len bytes plus a terminating NUL, so the\n";
    out << "    // buffer is one byte larger than the reported byte count.\n";
    out << "    let mut buffer = vec![0u8; len as usize + 1];\n";
    out << "    unsafe {\n";
    out << "        sys::wxString_GetString(ptr, buffer.as_mut_ptr() as *mut c_char);\n";
    out << "        sys::wxString_Delete(ptr);\n";
    out << "    }\n";
    out << "    String::from_utf8_lossy(&buffer[..len as usize]).into_owned()\n";
    out << "}\n\n";

    out << "/// Copies a strdup'ed UTF-8 C string returned by the FFI into a Rust String and "
           "frees\n";
    out << "/// it with the library allocator.\n";
    out << "pub fn take_cstring(ptr: *mut c_void) -> String {\n";
    out << "    if ptr.is_null() {\n";
    out << "        return String::new();\n";
    out << "    }\n";
    out << "    let text = unsafe {\n";
    out << "        std::ffi::CStr::from_ptr(ptr as *const std::ffi::c_char)\n";
    out << "            .to_string_lossy()\n";
    out << "            .into_owned()\n";
    out << "    };\n";
    out << "    unsafe {\n";
    out << "        sys::wxCFree(ptr);\n";
    out << "    }\n";
    out << "    text\n";
    out << "}\n\n";

    out << "/// Copies a borrowed UTF-8 C string returned by the FFI into a Rust String WITHOUT\n";
    out << "/// freeing it. The buffer is owned by another object, or is one of the call's own\n";
    out << "/// arguments, so it must never be passed to wxCFree.\n";
    out << "pub fn borrow_cstring(ptr: *mut c_void) -> String {\n";
    out << "    if ptr.is_null() {\n";
    out << "        return String::new();\n";
    out << "    }\n";
    out << "    unsafe {\n";
    out << "        std::ffi::CStr::from_ptr(ptr as *const std::ffi::c_char)\n";
    out << "            .to_string_lossy()\n";
    out << "            .into_owned()\n";
    out << "    }\n";
    out << "}\n\n";

    out << "/// Copies a borrowed wxString into a Rust String WITHOUT taking ownership.\n";
    out << "/// Use this for the `const wxString*` a callback receives as an argument: the\n";
    out << "/// callee owns that string, so it must never be passed to wxString_Delete.\n";
    out << "pub fn borrow_string(ptr: *mut c_void) -> String {\n";
    out << "    if ptr.is_null() {\n";
    out << "        return String::new();\n";
    out << "    }\n";
    out << "    let len = unsafe { sys::wxString_GetString(ptr, std::ptr::null_mut()) };\n";
    out << "    if len <= 0 {\n";
    out << "        return String::new();\n";
    out << "    }\n";
    out << "    // wxString_GetString() writes len bytes plus a terminating NUL, so the\n";
    out << "    // buffer is one byte larger than the reported byte count.\n";
    out << "    let mut buffer = vec![0u8; len as usize + 1];\n";
    out << "    unsafe {\n";
    out << "        sys::wxString_GetString(ptr, buffer.as_mut_ptr() as *mut c_char);\n";
    out << "    }\n";
    out << "    String::from_utf8_lossy(&buffer[..len as usize]).into_owned()\n";
    out << "}\n\n";

    out << "#[derive(Copy, Clone, Default)]\n";
    out << "pub struct Point {\n";
    out << "    pub x: i32,\n";
    out << "    pub y: i32,\n";
    out << "}\n\n";

    out << "#[derive(Copy, Clone, Default)]\n";
    out << "pub struct Size {\n";
    out << "    pub width: i32,\n";
    out << "    pub height: i32,\n";
    out << "}\n\n";

    out << "#[derive(Copy, Clone)]\n";
    out << "pub struct Rect {\n";
    out << "    pub x: i32,\n";
    out << "    pub y: i32,\n";
    out << "    pub width: i32,\n";
    out << "    pub height: i32,\n";
    out << "}\n\n";
    out << "impl Rect {\n";
    out << "    pub const fn new(x: i32, y: i32, width: i32, height: i32) -> Self {\n";
    out << "        Self { x, y, width, height }\n";
    out << "    }\n";
    out << "}\n\n";
    out << "impl Default for Rect {\n";
    out << "    fn default() -> Self {\n";
    out << "        Self {\n";
    out << "            x: -1,\n";
    out << "            y: -1,\n";
    out << "            width: -1,\n";
    out << "            height: -1,\n";
    out << "        }\n";
    out << "    }\n";
    out << "}\n\n";

    out << "/// Stands in for a missing parent window in top-level constructors.\n";
    out << "pub struct NoParent;\n\n";
    out << "impl WxObject for NoParent {\n";
    out << "    fn as_ptr(&self) -> *mut c_void {\n";
    out << "        std::ptr::null_mut()\n";
    out << "    }\n";
    out << "}\n\n";
    // WxEvtHandler/WxWindow exist only when the model emits wxEvtHandler/wxWindow; a curated
    // surface that drops either class must not leave an unresolved trait impl behind.
    const std::set<std::string> traitClasses = BuildTraitClassSet(ffi);
    if (traitClasses.contains("wxEvtHandler"))
    {
        out << "impl WxEvtHandler for NoParent {}\n";
    }
    if (traitClasses.contains("wxWindow"))
    {
        out << "impl WxWindow for NoParent {}\n";
    }
    out << "\n";
    out << "pub const NO_PARENT: NoParent = NoParent;\n";

    std::println(stderr, "  support.rs:          WxStr + take_string + Point/Size/Rect");
}

// -------------------------------------------------------------------------
// src/object.rs — root handle shared by every wrapper
// -------------------------------------------------------------------------

void RustEmitter::GenerateObject(const ParsedFFI& ffi, const fs::path& srcDir)
{
    const fs::path path = srcDir / "object.rs";
    ConditionalFileWriter out(path);
    if (!out.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(out);
    out << "#![allow(non_snake_case)]\n\n";
    out << "use std::os::raw::*;\n\n";
    out << "use crate::sys;\n";
    out << "use crate::traits::*;\n\n";

    out << "/// Non-owning handle to a wxWidgets object.\n";
    out << "#[derive(Copy, Clone)]\n";
    out << "pub struct Object(*mut c_void);\n\n";

    out << "impl Object {\n";
    out << "    pub(crate) const fn from_raw(ptr: *mut c_void) -> Self {\n";
    out << "        Self(ptr)\n";
    out << "    }\n\n";
    out << "    /// Wraps a raw pointer without taking ownership of the native object.\n";
    out << "    /// Mirrors Go's `XFromPtr` and TypeScript's `(ptr, borrowed = true)`\n";
    out << "    /// constructor.  The pointer must really be an object of this type.\n";
    out << "    pub unsafe fn from_ptr(ptr: *mut c_void) -> Self {\n";
    out << "        Self::from_raw(ptr)\n";
    out << "    }\n\n";
    out << "    pub fn as_ptr(&self) -> *mut c_void {\n";
    out << "        self.0\n";
    out << "    }\n\n";
    out << "    pub fn is_null(&self) -> bool {\n";
    out << "        self.0.is_null()\n";
    out << "    }\n";
    out << "}\n\n";

    out << "impl WxObject for Object {\n";
    out << "    fn as_ptr(&self) -> *mut c_void {\n";
    out << "        self.0\n";
    out << "    }\n";
    out << "}\n\n";

    // Every class that lands in the object module (wxObject, then kwxObject whose module name
    // is also "object") folds into the single root handle impl. Exactly one EmitMethodWrappers
    // call: its emittedMethods set is what dedupes set_on_get_class_info, which wxObject and
    // kwxObject both declare.
    ClassInfo root;
    root.name = "wxObject";
    for (const ClassInfo& classInfo: ffi.classes)
    {
        if (RustModuleName(classInfo.name) != "object")
        {
            continue;
        }
        root.methods.insert(root.methods.end(), classInfo.methods.begin(), classInfo.methods.end());
    }
    EmitMethodWrappers(out, root, "Object", ffi, {}, nullptr);

    std::println(stderr, "  object.rs:           root handle");
}

// -------------------------------------------------------------------------
// src/lib.rs — Module root
// -------------------------------------------------------------------------

void RustEmitter::GenerateLib(const ParsedFFI& ffi, const fs::path& srcDir,
                              const std::vector<std::string>& classModules)
{
    const fs::path path = srcDir / "lib.rs";
    ConditionalFileWriter out(path);
    if (!out.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(out);
    out << "#![allow(non_snake_case, non_camel_case_types, unused_imports)]\n\n";

    // Core modules
    out << "pub mod sys;\n";
    out << "pub mod object;\n";
    out << "pub mod support;\n";
    out << "pub mod traits;\n";
    out << "pub mod events;\n";
    out << "pub mod keys;\n";
    out << "pub mod constants;\n";

    if (!ffi.free_functions.empty())
    {
        out << "pub mod freefuncs;\n";
    }

    // Emitted unconditionally so the crate surface is deterministic: Generate writes
    // src/app_host.rs together with this declaration, and generate-app rewrites the same file into
    // a sample crate, so the module always resolves without a separate generate-app step.
    out << "pub mod app_host;\n";

    out << "\n";

    // One module per class file written by GenerateClassFiles. The set is seeded with the core
    // modules so a class module can never redeclare one of them.
    std::set<std::string> emittedModules { "sys",    "object", "support",   "traits",
                                           "events", "keys",   "constants", "app_host" };
    if (!ffi.free_functions.empty())
    {
        emittedModules.insert("freefuncs");
    }
    size_t classModuleCount = 0;
    for (const auto& moduleName: classModules)
    {
        if (!emittedModules.insert(moduleName).second)
        {
            continue;
        }
        out << "pub mod " << moduleName << ";\n";
        ++classModuleCount;
    }

    std::println(stderr, "  lib.rs:              {} class modules", classModuleCount);
}

// -------------------------------------------------------------------------
// UI descriptor (emit-ui / check-ui)
// -------------------------------------------------------------------------

// EmitClassFile writes this accessor into every generated handle, so it is the only member a
// descriptor may name without a model method behind it.
static constexpr std::string_view RUST_POINTER_ACCESSOR { "as_ptr" };

// Handle type a class is emitted as: "wxFrame" → "Frame".
[[nodiscard]] static std::string UiHandleType(const std::string& class_name)
{
    return StripPrefix(class_name);
}

// True for the constructors EmitMethodWrappers turns into new/new_full or a named factory; a
// TBool constructor is the two-phase Create() pattern and gets no wrapper.
[[nodiscard]] static bool EmitsConstructor(const FunctionDecl& method)
{
    if (!method.is_constructor || method.has_self)
    {
        return false;
    }
    return method.return_type.contains('*') || method.return_macro == "TClass" ||
           method.return_macro == "TSelf";
}

// The parameters an emitted declaration takes, receiver excluded. This walks the same
// converter EmitMethodWrappers uses, so the arity and the names cannot drift.
[[nodiscard]] static std::vector<UiParam>
    EmittedMethodParams(const FunctionDecl& method, const std::string& rust_name,
                        const std::set<std::string>& trait_classes, const ParsedFFI& ffi,
                        bool short_ctor)
{
    std::set<std::string> support_imports;
    std::set<std::string> used_names;
    const RustConvertContext context { ffi,         trait_classes, rust_name, support_imports,
                                       &used_names, &method };

    std::vector<UiParam> params;
    bool self_skipped = false;
    for (const Param& param: method.params)
    {
        if (!self_skipped && param.macro_name == "TSelf")
        {
            self_skipped = true;
            continue;
        }
        const std::vector<RustSafeParam> expanded = ConvertParamToSafe(param, context);
        for (const RustSafeParam& safe_param: expanded)
        {
            // The short constructor omits every defaulted parameter.
            if (short_ctor && safe_param.new_excluded)
            {
                continue;
            }
            params.push_back({ .name = safe_param.name, .type = safe_param.safe_type });
        }
    }
    return params;
}

// The literal each defaulted constructor parameter receives in the short form.
[[nodiscard]] static std::map<std::string, std::string>
    EmittedConstructorSentinels(const FunctionDecl& method, const std::string& rust_name,
                                const std::set<std::string>& parent_classes, const ParsedFFI& ffi)
{
    std::set<std::string> support_imports;
    std::set<std::string> used_names;
    const RustConvertContext context { ffi,         parent_classes, rust_name, support_imports,
                                       &used_names, &method };

    std::map<std::string, std::string> sentinels;
    bool self_skipped = false;
    for (const Param& param: method.params)
    {
        if (!self_skipped && param.macro_name == "TSelf")
        {
            self_skipped = true;
            continue;
        }
        const std::vector<RustSafeParam> expanded = ConvertParamToSafe(param, context);
        for (const RustSafeParam& safe_param: expanded)
        {
            // Only a plain literal is a sentinel; a geometry default is an FFI expression.
            if (safe_param.new_excluded && !safe_param.new_default.empty() &&
                !safe_param.new_default.contains("::"))
            {
                sentinels.emplace(safe_param.name, safe_param.new_default);
            }
        }
    }
    return sentinels;
}

// A valid method the class declares itself.
[[nodiscard]] static const FunctionDecl* FindOwnMethod(const ClassInfo& class_info,
                                                       const std::string& method_name)
{
    for (const FunctionDecl& method: class_info.methods)
    {
        if (IsValidFunction(method) && method.method_name == method_name)
        {
            return &method;
        }
    }
    return nullptr;
}

// A mixin method a consumer re-emits, already converted to the consumer's &self shape.
[[nodiscard]] static std::optional<FunctionDecl> FindMixinMethod(const ParsedFFI& ffi,
                                                                 const ClassInfo& class_info,
                                                                 const std::string& method_name)
{
    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        ffi.mixin_map.find(class_info.name);
    if (mixin_iter == ffi.mixin_map.end())
    {
        return std::nullopt;
    }
    for (const std::string& mixin_name: mixin_iter->second)
    {
        const ClassInfo* const mixin_class = UiFindClass(ffi, mixin_name);
        if (mixin_class == nullptr)
        {
            continue;
        }
        for (const FunctionDecl& method: mixin_class->methods)
        {
            if (!IsValidFunction(method) || method.is_constructor || method.is_destructor)
            {
                continue;
            }
            if (method.method_name == method_name)
            {
                return AsConsumerMethod(method, mixin_name);
            }
        }
    }
    return std::nullopt;
}

// Describe the call a UI role makes, resolving the method the way the emitter does and naming
// it through the emitter's own helpers. `prefer_self` keeps a role that the emitter exposes
// as an inherent wrapper on the handle itself even though the method is declared on an
// ancestor (bind, which every generated handle reaches through Deref).
[[nodiscard]] static UiCallable DescribeRole(const ParsedFFI& ffi, const std::string& class_name,
                                             const std::string& method_name,
                                             bool prefer_self = false)
{
    UiCallable callable;
    const ClassInfo* const class_info = UiFindClass(ffi, class_name);
    if (class_info == nullptr)
    {
        callable.idiom = "unsupported";
        callable.reason = "not_in_profile";
        return callable;
    }

    const FunctionDecl* method = FindOwnMethod(*class_info, method_name);
    std::optional<FunctionDecl> consumer_method;
    if (method == nullptr)
    {
        consumer_method = FindMixinMethod(ffi, *class_info, method_name);
        if (consumer_method.has_value())
        {
            method = &consumer_method.value();
        }
    }

    std::string owner_name = class_name;
    if (method == nullptr)
    {
        const FunctionDecl* const inherited = UiFindMethod(ffi, class_name, method_name);
        if (inherited != nullptr && !inherited->class_name.empty())
        {
            method = inherited;
            owner_name = inherited->class_name;
        }
    }

    if (method == nullptr)
    {
        callable.idiom = "unsupported";
        callable.reason = "no_method";
        return callable;
    }

    // A destructor becomes the explicit delete() member, which no UI role calls.
    if (IsDestructor(*method))
    {
        callable.idiom = "unsupported";
        callable.reason = "not_supported";
        return callable;
    }
    // The parser flags every method whose name starts with Create; only a receiver-less one
    // with an object return is an allocation, and only that gets new/new_full.
    const bool emits_ctor = EmitsConstructor(*method);
    if (method->is_constructor && !emits_ctor && !method->has_self)
    {
        callable.idiom = "unsupported";
        callable.reason = "no_method";
        return callable;
    }

    const std::set<std::string> trait_classes = BuildTraitClassSet(ffi);
    const std::string handle = UiHandleType(owner_name);
    const std::string member_name =
        emits_ctor ? RustEmittedMethodKey(*method) : RustWrapperMethodName(*method);
    // `new` drops every defaulted parameter, so its declared arity is the short one.
    const bool short_ctor = emits_ctor && method->method_name == "Create";
    callable.symbol = handle + "::" + member_name;
    callable.params = EmittedMethodParams(*method, handle, trait_classes, ffi, short_ctor);
    if (emits_ctor)
    {
        // A static factory (Bitmap::create_from_base64) allocates and returns a new handle.
        callable.idiom = "constructor";
    }
    else if (owner_name != class_name && !prefer_self)
    {
        // The wrapper lives on the ancestor's module but resolves through Deref, so the call
        // site is the derived handle while the owner stays the declaring class.  The receiver is
        // the instance itself, so this is method-on-self: method-on-parent is reserved for a
        // call on the parent that yields a child handle.
        callable.idiom = "method-on-self";
        callable.owner = owner_name;
    }
    else
    {
        callable.idiom = "method-on-self";
    }
    if ((method->return_macro == "TClass" || method->return_macro == "TSelf") &&
        !method->return_arg.empty())
    {
        callable.returns = UiHandleType(method->return_arg);
    }
    return callable;
}

// The wxWidgets method that satisfies a role for a class outside UiRequiredClasses().  A
// container append takes the pre-built item (which carries the separator and check kinds
// itself); a class without AppendItem falls back to its own Append.  `append_by_id` is the id
// form every port proves.
[[nodiscard]] static std::vector<std::string_view> RustUiOptionalRoleMethods(std::string_view role)
{
    if (role == "append")
    {
        return { "AppendItem", "Append" };
    }
    if (role == "append_by_id")
    {
        return { "AppendById" };
    }
    if (role == "set_value")
    {
        return { "SetValue" };
    }
    return {};
}

// The constructor EmitMethodWrappers turns into `new`: the class's own method named Create().
// A TBool Create() is the two-phase pattern and gets no wrapper, so it never qualifies.
[[nodiscard]] static const FunctionDecl* FindCreateConstructor(const ClassInfo& class_info)
{
    for (const FunctionDecl& method: class_info.methods)
    {
        if (IsValidFunction(method) && method.method_name == "Create" && EmitsConstructor(method))
        {
            return &method;
        }
    }
    return nullptr;
}

// The class whose module RustEmitter::Generate writes for `class_name`.
// AddClassToEmitGroups merges a kwx* helper into the wx* class that shares its Rust module
// name, and that merged impl -- including its new() -- wraps the wx* class's Create.  A
// reserved module (kwxObject -> "object") is written by GenerateObject from the kwxObject
// methods instead, so it keeps describing itself.
[[nodiscard]] static std::string RustEmittedOwner(const ParsedFFI& ffi,
                                                  const std::string& class_name)
{
    const std::string module_name = RustModuleName(class_name);
    if (IsReservedRustModule(module_name))
    {
        return class_name;
    }
    for (const ClassInfo& candidate: ffi.classes)
    {
        if (!candidate.name.starts_with(KWX_PREFIX) &&
            RustModuleName(candidate.name) == module_name)
        {
            return candidate.name;
        }
    }
    return class_name;
}

// How EmitMethodWrappers ends up spelling a class's own allocating constructor.
struct RustCtorEmission
{
    std::string member_name;
    // True for the short `new` form, which drops every defaulted parameter; the
    // new_with_state fallback keeps them all and so carries no sentinels.
    bool short_form = false;
};

// The member name and arity shape EmitMethodWrappers gives one of the class's own methods.
// `new` belongs to whichever method claims it first, and the emission order is the class's
// declaration order, so a header that declares a static `New` factory ahead of Create() emits
// that factory as `new` and pushes Create() onto the new_with_state fallback.  Nullopt when
// `target` is not one of this class's own methods (an inherited constructor is emitted on the
// ancestor's module, which this model cannot see).
[[nodiscard]] static std::optional<RustCtorEmission>
    RustCtorEmissionFor(const ClassInfo& class_info, const FunctionDecl* const target)
{
    std::set<std::string> emitted;
    for (const FunctionDecl& method: class_info.methods)
    {
        if (!IsValidFunction(method))
        {
            continue;
        }
        if (IsDestructor(method))
        {
            emitted.insert("delete");
            continue;
        }
        if (method.is_constructor && !method.has_self)
        {
            const bool pointer_return = method.return_type.contains('*') ||
                                        method.return_macro == "TClass" ||
                                        method.return_macro == "TSelf";
            if (!pointer_return)
            {
                continue;  // The two-phase TBool Create() gets no wrapper at all.
            }
            if (method.method_name != "Create")
            {
                emitted.insert(RustWrapperMethodName(method));
                continue;
            }
            if (emitted.insert("new").second)
            {
                if (&method == target)
                {
                    return RustCtorEmission { .member_name = "new", .short_form = true };
                }
                emitted.insert("new_full");
                continue;
            }
            const std::string fallback = RustFallbackConstructorName(emitted);
            if (&method == target)
            {
                return RustCtorEmission { .member_name = fallback, .short_form = false };
            }
            emitted.insert(fallback);
            continue;
        }
        const std::string member_name = RustWrapperMethodName(method);
        if (&method == target)
        {
            return RustCtorEmission { .member_name = member_name, .short_form = false };
        }
        emitted.insert(member_name);
    }
    return std::nullopt;
}

// Describe a class constructor as the emitted convenience constructor.
[[nodiscard]] static UiCallable BuildUiConstructor(const ParsedFFI& ffi,
                                                   const std::string& class_name)
{
    UiCallable callable;
    const ClassInfo* const class_info = UiFindClass(ffi, class_name);
    if (class_info == nullptr)
    {
        callable.idiom = "unsupported";
        callable.reason = "not_in_profile";
        return callable;
    }

    const FunctionDecl* ctor = FindCreateConstructor(*class_info);
    if (ctor == nullptr)
    {
        // No short Create(): a named factory is the only allocation the class emits.
        ctor = UiFindConstructor(ffi, class_name);
    }
    if (ctor == nullptr || !EmitsConstructor(*ctor))
    {
        callable.idiom = "unsupported";
        callable.reason = "no_method";
        return callable;
    }

    // An inherited allocator is emitted on the ancestor's module, not on this class.
    const std::string owner_name = ctor->class_name.empty() ? class_name : ctor->class_name;
    const std::string handle = UiHandleType(owner_name);
    const std::set<std::string> trait_classes = BuildTraitClassSet(ffi);
    // Only a Create() constructor has the short `new` form; a named factory keeps every param.
    const bool is_create = ctor->method_name == "Create";
    // Mirror the name EmitMethodWrappers actually gives it, which is not `new` when an earlier
    // member already claimed that key (wxMenu's and wxTipWindow's static New factory both do).
    const std::optional<RustCtorEmission> emission = RustCtorEmissionFor(*class_info, ctor);
    const bool short_form = emission.has_value() ? emission->short_form : is_create;
    const std::string member_name =
        emission.has_value() ? emission->member_name : RustEmittedMethodKey(*ctor);

    callable.symbol = handle + "::" + member_name;
    callable.params = EmittedMethodParams(*ctor, handle, trait_classes, ffi, short_form);
    // A Create() factory returns the class handle; a named factory returns what it declares.
    std::string declared_return = UiHandleType(class_name);
    if ((ctor->return_macro == "TClass" || ctor->return_macro == "TSelf") &&
        !ctor->return_arg.empty())
    {
        declared_return = UiHandleType(ctor->return_arg);
    }
    callable.returns = declared_return;
    if (owner_name != class_name)
    {
        // An inherited allocator is still called to produce this class's handle; the owner stays
        // the declaring class.  Only a genuine parent-receiver factory would be
        // method-on-parent, and this path is not one.
        callable.idiom = "method-on-self";
        callable.owner = owner_name;
    }
    else if (is_create)
    {
        callable.idiom = "builder";
    }
    else
    {
        // A named factory (wxBitmap_CreateFromBase64) still allocates a new handle.
        callable.idiom = "constructor";
    }

    // Only the short form substitutes literals for omitted parameters; the fallback takes all of
    // them, so claiming a sentinel there would describe an argument the caller must still pass.
    if (short_form)
    {
        std::map<std::string, std::string> sentinels =
            EmittedConstructorSentinels(*ctor, handle, trait_classes, ffi);
        if (!sentinels.empty())
        {
            callable.sentinels = std::move(sentinels);
        }
    }
    return callable;
}

// How constants.rs spells a constant, or empty when the backend does not emit it. A constant
// with a known non-pointer value is a `const`, otherwise it stays an accessor function.
[[nodiscard]] static std::string ConstantSpelling(const ParsedFFI& ffi, const std::string& name)
{
    const ConstantDecl* constant = nullptr;
    for (const ConstantDecl& candidate: ffi.constants)
    {
        if (candidate.constant_name == name)
        {
            constant = &candidate;
            break;
        }
    }
    if (constant == nullptr)
    {
        return {};
    }
    const bool is_pointer = constant->return_type.contains('*');
    const bool has_value = !is_pointer && ffi.constant_values.contains(name);
    if (has_value)
    {
        return "constants::" + name;
    }
    return "constants::" + name + "()";
}

UiDescriptor RustEmitter::BuildUiDescriptor(const ParsedFFI& ffi) const
{
    // --verify calls VerifyUiDescriptor with an empty directory and no model, so keep the
    // profiled model this descriptor was built from and regenerate the crate there.
    ui_ffi = std::make_shared<const ParsedFFI>(ffi);

    UiDescriptor descriptor;

    descriptor.naming = {
        { "class_type", "non-owning Copy newtype: pub struct Frame(pub(crate) Window)" },
        { "constructor", "associated fn Type::new; Type::new_full keeps every parameter" },
        { "method", "inherent &self method, snake_case" },
        { "constant", "constants::NAME (a const, or an accessor fn when no value is known)" },
        { "module", "src/<snake_case>.rs, declared in lib.rs as pub mod <snake_case>" },
    };

    // Record the callable, or record why the class cannot express the role.
    const auto add_role = [&ffi, &descriptor](UiClass& ui_class, const std::string& class_name,
                                              const std::string& role,
                                              const std::string& method_name)
    {
        UiCallable callable = DescribeRole(ffi, class_name, method_name);
        if (callable.symbol.empty())
        {
            descriptor.unsupported.push_back({ .class_name = class_name,
                                               .role = role,
                                               .reason = callable.reason.value_or("no_method") });
            return;
        }
        ui_class.roles.emplace(role, std::move(callable));
    };

    // Same, for a role the emitter exposes on the handle even though the method is inherited
    // (bind, which every generated handle reaches through Deref).
    const auto add_inherited_role =
        [&ffi, &descriptor](UiClass& ui_class, const std::string& class_name,
                            const std::string& role, const std::string& method_name)
    {
        UiCallable callable = DescribeRole(ffi, class_name, method_name, true);
        if (callable.symbol.empty())
        {
            descriptor.unsupported.push_back({ .class_name = class_name,
                                               .role = role,
                                               .reason = callable.reason.value_or("no_method") });
            return;
        }
        ui_class.roles.emplace(role, std::move(callable));
    };

    constexpr auto add_pointer_role = [](UiClass& ui_class, const std::string& class_name)
    {
        UiCallable callable;
        callable.symbol = UiHandleType(class_name) + "::" + std::string(RUST_POINTER_ACCESSOR);
        callable.idiom = "method-on-self";
        ui_class.roles.emplace("ptr", std::move(callable));
    };

    const auto class_constants = [&ffi](std::initializer_list<std::string_view> names)
    {
        std::map<std::string, std::string> constants;
        for (const std::string_view name: names)
        {
            const std::string constant_name(name);
            const std::string spelling = ConstantSpelling(ffi, constant_name);
            if (spelling.empty())
            {
                continue;
            }
            constants.emplace(constant_name, spelling);
        }
        return constants;
    };

    // Describe a required class, or record the whole class as unsupported and return nullptr.
    const auto describe_class = [&descriptor, &ffi](const std::string& class_name,
                                                    const std::string& type_name) -> UiClass*
    {
        UiCallable ctor = BuildUiConstructor(ffi, class_name);
        if (ctor.symbol.empty())
        {
            descriptor.unsupported.push_back({ .class_name = class_name,
                                               .role = "",
                                               .reason = ctor.reason.value_or("no_method") });
            return nullptr;
        }

        UiClass ui_class;
        ui_class.type = type_name;
        // A Rust class is obtained through an associated builder fn, not a constructor call.
        ui_class.idiom = ctor.idiom;
        ui_class.ctor = std::move(ctor);
        return &descriptor.classes.emplace(class_name, std::move(ui_class)).first->second;
    };

    if (UiClass* const frame_class = describe_class("wxFrame", "Frame"); frame_class != nullptr)
    {
        add_role(*frame_class, "wxFrame", "show", "Show");
        add_role(*frame_class, "wxFrame", "hide", "Hide");
        add_role(*frame_class, "wxFrame", "set_title", "SetTitle");
        add_role(*frame_class, "wxFrame", "set_size", "SetSize");
        add_role(*frame_class, "wxFrame", "set_min_size", "SetMinSize");
        add_role(*frame_class, "wxFrame", "center", "Center");
        add_role(*frame_class, "wxFrame", "set_sizer", "SetSizer");
        add_role(*frame_class, "wxFrame", "set_font", "SetFont");
        add_role(*frame_class, "wxFrame", "set_icon", "SetIcon");
        add_role(*frame_class, "wxFrame", "create_statusbar", "CreateStatusBar");
        add_role(*frame_class, "wxFrame", "set_menubar", "SetMenuBar");
        add_inherited_role(*frame_class, "wxFrame", "bind", "Bind");
        add_inherited_role(*frame_class, "wxFrame", "bind_id", "Bind");
        add_role(*frame_class, "wxFrame", "destroy", "Destroy");
        add_pointer_role(*frame_class, "wxFrame");
        add_role(*frame_class, "wxFrame", "delete", "Delete");
        frame_class->constants = class_constants({ "DEFAULT_FRAME_STYLE", "ID_ANY" });
    }

    if (UiClass* const dialog_class = describe_class("wxDialog", "Dialog"); dialog_class != nullptr)
    {
        add_role(*dialog_class, "wxDialog", "show", "Show");
        add_role(*dialog_class, "wxDialog", "hide", "Hide");
        add_role(*dialog_class, "wxDialog", "set_title", "SetTitle");
        add_role(*dialog_class, "wxDialog", "set_size", "SetSize");
        add_role(*dialog_class, "wxDialog", "set_min_size", "SetMinSize");
        add_role(*dialog_class, "wxDialog", "center", "Center");
        add_role(*dialog_class, "wxDialog", "set_sizer", "SetSizer");
        add_role(*dialog_class, "wxDialog", "set_font", "SetFont");
        add_role(*dialog_class, "wxDialog", "set_icon", "SetIcon");
        add_role(*dialog_class, "wxDialog", "show_modal", "ShowModal");
        add_role(*dialog_class, "wxDialog", "end_modal", "EndModal");
        add_role(*dialog_class, "wxDialog", "set_escape_id", "SetEscapeId");
        add_role(*dialog_class, "wxDialog", "set_affirmative_id", "SetAffirmativeId");
        add_inherited_role(*dialog_class, "wxDialog", "bind", "Bind");
        add_inherited_role(*dialog_class, "wxDialog", "bind_id", "Bind");
        add_role(*dialog_class, "wxDialog", "destroy", "Destroy");
        add_pointer_role(*dialog_class, "wxDialog");
        add_role(*dialog_class, "wxDialog", "delete", "Delete");
        dialog_class->constants = class_constants({ "ID_ANY" });
    }

    if (UiClass* const text_class = describe_class("wxTextCtrl", "TextCtrl"); text_class != nullptr)
    {
        add_role(*text_class, "wxTextCtrl", "show", "Show");
        add_role(*text_class, "wxTextCtrl", "hide", "Hide");
        add_role(*text_class, "wxTextCtrl", "set_value", "SetValue");
        add_role(*text_class, "wxTextCtrl", "set_label", "SetLabel");
        add_role(*text_class, "wxTextCtrl", "set_size", "SetSize");
        add_role(*text_class, "wxTextCtrl", "set_min_size", "SetMinSize");
        add_role(*text_class, "wxTextCtrl", "set_font", "SetFont");
        add_role(*text_class, "wxTextCtrl", "set_size_hints", "SetSizeHints");
        add_inherited_role(*text_class, "wxTextCtrl", "bind", "Bind");
        add_inherited_role(*text_class, "wxTextCtrl", "bind_id", "Bind");
        add_role(*text_class, "wxTextCtrl", "destroy", "Destroy");
        add_pointer_role(*text_class, "wxTextCtrl");
        add_role(*text_class, "wxTextCtrl", "delete", "Delete");
        text_class->constants = class_constants({ "ID_ANY" });
    }

    if (UiClass* const box_sizer_class = describe_class("wxBoxSizer", "BoxSizer");
        box_sizer_class != nullptr)
    {
        add_role(*box_sizer_class, "wxBoxSizer", "add_window", "AddWindow");
        add_role(*box_sizer_class, "wxBoxSizer", "add_sizer", "AddSizer");
        add_role(*box_sizer_class, "wxBoxSizer", "add_spacer", "AddSpacer");
        add_pointer_role(*box_sizer_class, "wxBoxSizer");
        add_role(*box_sizer_class, "wxBoxSizer", "destroy", "Destroy");
        add_role(*box_sizer_class, "wxBoxSizer", "delete", "Delete");
        box_sizer_class->constants = class_constants({ "VERTICAL", "HORIZONTAL" });
    }

    if (UiClass* const bitmap_class = describe_class("wxStaticBitmap", "StaticBitmap");
        bitmap_class != nullptr)
    {
        add_role(*bitmap_class, "wxStaticBitmap", "set_bitmap", "SetBitmap");
        add_role(*bitmap_class, "wxStaticBitmap", "set_size", "SetSize");
        add_role(*bitmap_class, "wxStaticBitmap", "set_min_size", "SetMinSize");
        add_role(*bitmap_class, "wxStaticBitmap", "show", "Show");
        add_role(*bitmap_class, "wxStaticBitmap", "hide", "Hide");
        add_role(*bitmap_class, "wxStaticBitmap", "destroy", "Destroy");
        add_pointer_role(*bitmap_class, "wxStaticBitmap");
        add_role(*bitmap_class, "wxStaticBitmap", "delete", "Delete");
        bitmap_class->constants = class_constants({ "ID_ANY" });
    }

    if (UiClass* const std_button_class =
            describe_class("wxStdDialogButtonSizer", "StdDialogButtonSizer");
        std_button_class != nullptr)
    {
        add_role(*std_button_class, "wxStdDialogButtonSizer", "add_button", "AddButton");
        add_role(*std_button_class, "wxStdDialogButtonSizer", "realize", "Realize");
        add_role(*std_button_class, "wxStdDialogButtonSizer", "add_window", "AddWindow");
        add_pointer_role(*std_button_class, "wxStdDialogButtonSizer");
        add_role(*std_button_class, "wxStdDialogButtonSizer", "destroy", "Destroy");
        add_role(*std_button_class, "wxStdDialogButtonSizer", "delete", "Delete");
    }

    if (UiClass* const flags_class = describe_class("wxSizerFlags", "SizerFlags");
        flags_class != nullptr)
    {
        add_role(*flags_class, "wxSizerFlags", "proportion", "Proportion");
        add_role(*flags_class, "wxSizerFlags", "expand", "Expand");
        add_role(*flags_class, "wxSizerFlags", "border", "Border");
        add_role(*flags_class, "wxSizerFlags", "left", "Left");
        add_role(*flags_class, "wxSizerFlags", "right", "Right");
        add_role(*flags_class, "wxSizerFlags", "top", "Top");
        add_role(*flags_class, "wxSizerFlags", "bottom", "Bottom");
        add_role(*flags_class, "wxSizerFlags", "align_h", "CenterHorizontal");
        add_role(*flags_class, "wxSizerFlags", "align_v", "CenterVertical");
        add_role(*flags_class, "wxSizerFlags", "delete", "Delete");
        flags_class->constants = class_constants({ "EXPAND", "ALL", "ALIGN_CENTER", "ALIGN_LEFT",
                                                   "ALIGN_RIGHT", "ALIGN_TOP", "ALIGN_BOTTOM" });
    }

    // --- global blocks -----------------------------------------------------
    descriptor.sizers.wx_box_sizer.ctor = BuildUiConstructor(ffi, "wxBoxSizer");
    descriptor.sizers.wx_box_sizer.add_window = DescribeRole(ffi, "wxBoxSizer", "AddWindow");
    descriptor.sizers.wx_box_sizer.add_sizer = DescribeRole(ffi, "wxBoxSizer", "AddSizer");
    descriptor.sizers.wx_box_sizer.add_spacer = DescribeRole(ffi, "wxBoxSizer", "AddSpacer");

    descriptor.sizers.flags.ctor = BuildUiConstructor(ffi, "wxSizerFlags");
    descriptor.sizers.flags.proportion = DescribeRole(ffi, "wxSizerFlags", "Proportion");
    descriptor.sizers.flags.expand = DescribeRole(ffi, "wxSizerFlags", "Expand");
    descriptor.sizers.flags.border = DescribeRole(ffi, "wxSizerFlags", "Border");
    descriptor.sizers.flags.left = DescribeRole(ffi, "wxSizerFlags", "Left");
    descriptor.sizers.flags.right = DescribeRole(ffi, "wxSizerFlags", "Right");
    descriptor.sizers.flags.top = DescribeRole(ffi, "wxSizerFlags", "Top");
    descriptor.sizers.flags.bottom = DescribeRole(ffi, "wxSizerFlags", "Bottom");
    descriptor.sizers.flags.align_h = DescribeRole(ffi, "wxSizerFlags", "CenterHorizontal");
    descriptor.sizers.flags.align_v = DescribeRole(ffi, "wxSizerFlags", "CenterVertical");

    // rust binds through EvtHandler::bind(first, last, type, closure), with id expressed by
    // passing the same value for both ends of the range.
    descriptor.events.bind = DescribeRole(ffi, "wxEvtHandler", "Bind", true);
    descriptor.events.bind_id = DescribeRole(ffi, "wxEvtHandler", "Bind", true);
    descriptor.events.handler_type = "&impl WxObject (a crate::closure::Closure handle)";

    descriptor.bitmap.from_base64 = DescribeRole(ffi, "wxBitmap", "CreateFromBase64");
    descriptor.bitmap.get_bitmap = DescribeRole(ffi, "wxStaticBitmap", "GetBitmap");
    descriptor.bitmap.delete_fn = DescribeRole(ffi, "wxBitmap", "Delete");

    descriptor.font.create = BuildUiConstructor(ffi, "wxFont");
    descriptor.font.delete_fn = DescribeRole(ffi, "wxFont", "Delete");

    descriptor.std_buttons.create = BuildUiConstructor(ffi, "wxStdDialogButtonSizer");
    descriptor.std_buttons.add_button = DescribeRole(ffi, "wxStdDialogButtonSizer", "AddButton");
    descriptor.std_buttons.realize = DescribeRole(ffi, "wxStdDialogButtonSizer", "Realize");

    descriptor.app.entry = "main";
    descriptor.app.entry_signature = "fn main()";
    descriptor.app.emit_entry = false;
    // Each sample's main() owns process entry; the host calls it makes — initialize, main_loop,
    // shutdown and set_top_window — are generated into src/app_host.rs by generate-app, whose app
    // directory for Rust is the crate root. The crate's build.rs stays hand-written by decision,
    // so no build script is claimed here.
    descriptor.app.set_top_window =
        UiCallable { .symbol = "app_host::set_top_window",
                     .params = { UiParam { .name = "window", .type = "&impl WxObject" } },
                     .idiom = "procedure" };

    // Every other class the selection names still gets a constructor entry when this backend
    // wraps it, so a consumer can tell "not modelled" from "the model has no such class".
    // A class this backend cannot express is recorded as unsupported instead of dropped, and a
    // class the model does not contain at all is left for main's not_in_profile accounting.
    // For --classes form the resolved list is exactly the seven classes described above, so this
    // loop adds nothing.
    std::vector<std::string> missing;
    const std::vector<std::string> selected_classes =
        UiResolveClassSelection(ffi, ui_class_selection_, missing);

    const CoverageInfo coverage = Coverage(ffi);
    const std::unordered_set<std::string> wrapped(coverage.wrapped_classes.begin(),
                                                  coverage.wrapped_classes.end());
    for (const std::string& class_name: selected_classes)
    {
        if (UiIsRequiredClass(class_name) || descriptor.classes.contains(class_name))
        {
            continue;  // owned by describe_class / add_role above
        }
        if (UiFindClass(ffi, class_name) == nullptr)
        {
            continue;
        }
        // A generic ctor may only name a wrapper this backend actually generates; the classes
        // absent from the coverage report are hand-maintained, skipped or consumer-provided.
        if (!wrapped.contains(class_name))
        {
            descriptor.unsupported.push_back(
                { .class_name = class_name, .role = "", .reason = "not_supported" });
            continue;
        }
        if (UiFindCanonicalConstructor(ffi, class_name) == nullptr)
        {
            descriptor.unsupported.push_back(
                { .class_name = class_name, .role = "", .reason = "no_method" });
            continue;
        }

        // BuildUiConstructor spells the symbol and the return handle exactly as Generate does,
        // for the class that owns the emitted module: a kwx* helper merged into its wx*
        // counterpart has no impl block of its own, so the wx* class's Create becomes new().
        const std::string emitted_owner = RustEmittedOwner(ffi, class_name);
        const std::string type_name = UiHandleType(emitted_owner);
        UiCallable ctor = BuildUiConstructor(ffi, emitted_owner);
        // EmitMethodWrappers takes `new` from a Create constructor in the module's own method
        // list and writes it on the module's handle, so a declaration the parser filed under a
        // differently named class -- wxMBConvUTF8_Create listed on wxMBConv -- is spelled
        // MBConv::new.  A constructor reached through an ancestor keeps the ancestor's handle:
        // that is the impl which emits it.
        const ClassInfo* const emitted_class = UiFindClass(ffi, emitted_owner);
        if (emitted_class != nullptr && FindCreateConstructor(*emitted_class) != nullptr)
        {
            const std::size_t handle_separator = ctor.symbol.find("::");
            if (handle_separator != std::string::npos &&
                ctor.symbol.substr(0, handle_separator) != type_name)
            {
                ctor.symbol = type_name + ctor.symbol.substr(handle_separator);
            }
        }
        if (ctor.symbol.empty() || type_name.empty())
        {
            descriptor.unsupported.push_back({ .class_name = class_name,
                                               .role = "ctor",
                                               .reason = ctor.reason.value_or("no_naming") });
            continue;
        }

        UiClass class_info;
        class_info.type = type_name;
        // The class idiom follows the ctor (builder for Create(), constructor for a factory),
        // exactly as describe_class sets it for a required class.
        class_info.idiom = ctor.idiom;
        class_info.ctor = std::move(ctor);
        // A class with a role contract outside UiRequiredClasses() (the menu tree) publishes that
        // role here; every other generic class keeps its constructor-only entry.
        for (const std::string_view optional_role_view: UiRequiredRolesForClass(class_name))
        {
            const std::string role(optional_role_view);
            if (role == "ctor")
            {
                continue;
            }
            UiCallable role_callable;
            for (const std::string_view method_name: RustUiOptionalRoleMethods(role))
            {
                role_callable = DescribeRole(ffi, class_name, std::string(method_name));
                if (!role_callable.symbol.empty())
                {
                    break;
                }
            }
            if (role_callable.symbol.empty())
            {
                descriptor.unsupported.push_back(
                    { .class_name = class_name,
                      .role = role,
                      .reason = role_callable.reason.value_or("no_method") });
                continue;
            }
            class_info.roles[role] = std::move(role_callable);
        }
        descriptor.classes.emplace(class_name, std::move(class_info));
    }

    return descriptor;
}

// -------------------------------------------------------------------------
// UI descriptor verification
// -------------------------------------------------------------------------

[[nodiscard]] static std::string TrimAscii(const std::string& text)
{
    const std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
    {
        return {};
    }
    const std::size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

[[nodiscard]] static bool IsReceiverParam(const std::string& param_text)
{
    const std::string text = TrimAscii(param_text);
    return text == "&self" || text == "self" || text == "&mut self" || text == "mut self";
}

// Count the parameters in a parameter-list text (already without the outer parentheses),
// ignoring the implicit receiver. `&self` is the only receiver EmitMethodWrappers writes.
[[nodiscard]] static std::size_t CountParamList(const std::string& param_list)
{
    std::size_t count = 0;
    std::string current;
    int angle_depth = 0;
    int paren_depth = 0;
    const auto flush = [&count, &current]()
    {
        if (!TrimAscii(current).empty() && !IsReceiverParam(current))
        {
            ++count;
        }
        current.clear();
    };

    for (const char character: param_list)
    {
        if (character == '<')
        {
            ++angle_depth;
            current += character;
            continue;
        }
        if (character == '>')
        {
            --angle_depth;
            current += character;
            continue;
        }
        if (character == '(')
        {
            ++paren_depth;
            current += character;
            continue;
        }
        if (character == ')')
        {
            --paren_depth;
            current += character;
            continue;
        }
        if (character == ',' && angle_depth == 0 && paren_depth == 0)
        {
            flush();
            continue;
        }
        current += character;
    }
    flush();
    return count;
}

// The type an `impl` header opens: `Frame`, `WxObject for Frame`, `Deref for Frame` → Frame.
[[nodiscard]] static std::string ImplTypeName(const std::string& header)
{
    std::string text = TrimAscii(header);
    const std::size_t for_pos = text.find(" for ");
    if (for_pos != std::string::npos)
    {
        text = TrimAscii(text.substr(for_pos + 5));
    }
    const std::size_t stop = text.find_first_of("< {");
    if (stop != std::string::npos)
    {
        text = text.substr(0, stop);
    }
    return TrimAscii(text);
}

// One `pub fn` declaration found inside an impl block.
struct UiEmittedDeclaration
{
    std::string type_name;
    std::string function_name;
    std::size_t param_count = 0;
};

// Record every `fn name(...)` declared directly in an impl body.
static void ScanImplBody(const std::string& type_name, const std::string& body,
                         std::vector<UiEmittedDeclaration>& emitted)
{
    if (type_name.empty())
    {
        return;
    }

    std::size_t cursor = 0;
    while (true)
    {
        const std::size_t fn_pos = body.find("fn ", cursor);
        if (fn_pos == std::string::npos)
        {
            return;
        }
        if (fn_pos > 0 && (std::isalnum(static_cast<unsigned char>(body[fn_pos - 1])) != 0 ||
                           body[fn_pos - 1] == '_'))
        {
            cursor = fn_pos + 3;
            continue;
        }

        std::size_t name_end = fn_pos + 3;
        while (name_end < body.size() &&
               (std::isalnum(static_cast<unsigned char>(body[name_end])) != 0 ||
                body[name_end] == '_'))
        {
            ++name_end;
        }
        const std::string function_name = body.substr(fn_pos + 3, name_end - fn_pos - 3);

        const std::size_t open = body.find('(', name_end);
        if (open == std::string::npos)
        {
            return;
        }
        // `fn` inside a comment or string has a statement terminator before any parameter list.
        const std::size_t stray = body.find_first_of("{;\n", name_end);
        if (stray != std::string::npos && stray < open)
        {
            cursor = open;
            continue;
        }

        std::string param_list;
        int depth = 0;
        std::size_t index = open;
        bool closed = false;
        for (; index < body.size(); ++index)
        {
            const char character = body[index];
            if (character == '(')
            {
                ++depth;
                if (depth > 1)
                {
                    param_list += character;
                }
                continue;
            }
            if (character == ')')
            {
                --depth;
                if (depth == 0)
                {
                    closed = true;
                    break;
                }
                param_list += character;
                continue;
            }
            param_list += character;
        }
        if (!closed)
        {
            return;
        }

        UiEmittedDeclaration declaration;
        declaration.type_name = type_name;
        declaration.function_name = function_name;
        declaration.param_count = CountParamList(param_list);
        emitted.push_back(std::move(declaration));
        cursor = index + 1;
    }
}

// Record every fn declared in every impl block of a source file, however it is laid out.
static void ScanRustSource(const std::string& text, std::vector<UiEmittedDeclaration>& emitted)
{
    std::size_t cursor = 0;
    while (true)
    {
        const std::size_t impl_pos = text.find("impl", cursor);
        if (impl_pos == std::string::npos)
        {
            return;
        }
        if (impl_pos > 0 && (std::isalnum(static_cast<unsigned char>(text[impl_pos - 1])) != 0 ||
                             text[impl_pos - 1] == '_'))
        {
            cursor = impl_pos + 4;
            continue;
        }
        // Ignore the word inside a line comment, which would otherwise look like a header.
        const std::size_t line_start = text.rfind('\n', impl_pos);
        const std::size_t line_begin = line_start == std::string::npos ? 0 : line_start + 1;
        if (text.find("//", line_begin) < impl_pos)
        {
            cursor = impl_pos + 4;
            continue;
        }

        const std::size_t open = text.find('{', impl_pos);
        if (open == std::string::npos)
        {
            return;
        }
        const std::string header = text.substr(impl_pos + 4, open - impl_pos - 4);
        // A header mentions no path and spans no line, which keeps prose in comments out.
        if (header.find('\n') != std::string::npos || header.find('/') != std::string::npos ||
            header.find(';') != std::string::npos)
        {
            cursor = open + 1;
            continue;
        }

        int depth = 0;
        std::size_t close = std::string::npos;
        for (std::size_t index = open; index < text.size(); ++index)
        {
            if (text[index] == '{')
            {
                ++depth;
                continue;
            }
            if (text[index] == '}')
            {
                --depth;
                if (depth == 0)
                {
                    close = index;
                    break;
                }
            }
        }
        if (close == std::string::npos)
        {
            return;
        }

        const std::string body = text.substr(open + 1, close - open - 1);
        ScanImplBody(ImplTypeName(header), body, emitted);
        cursor = close + 1;
    }
}

// Record every `pub fn` declared at module scope. A fn inside an impl block is always indented,
// so matching a `pub fn ` that starts a line leaves those to ScanImplBody. The file's module name
// stands in for the type, which is what lets a descriptor name app_host::set_top_window.
static void ScanRustModuleFunctions(const std::string& text, const std::string& module_name,
                                    std::vector<UiEmittedDeclaration>& emitted)
{
    if (module_name.empty())
    {
        return;
    }

    std::size_t cursor = 0;
    while (true)
    {
        const std::size_t fn_pos = text.find("\npub fn ", cursor);
        if (fn_pos == std::string::npos)
        {
            return;
        }
        const std::size_t name_begin = fn_pos + 8;
        std::size_t name_end = name_begin;
        while (name_end < text.size() &&
               (std::isalnum(static_cast<unsigned char>(text[name_end])) != 0 ||
                text[name_end] == '_'))
        {
            ++name_end;
        }
        const std::string function_name = text.substr(name_begin, name_end - name_begin);

        const std::size_t open = text.find('(', name_end);
        if (open == std::string::npos)
        {
            return;
        }

        int depth = 0;
        std::size_t index = open;
        bool closed = false;
        for (; index < text.size(); ++index)
        {
            if (text[index] == '(')
            {
                ++depth;
                continue;
            }
            if (text[index] == ')')
            {
                --depth;
                if (depth == 0)
                {
                    closed = true;
                    break;
                }
            }
        }
        if (!closed)
        {
            return;
        }

        UiEmittedDeclaration declaration;
        declaration.type_name = module_name;
        declaration.function_name = function_name;
        declaration.param_count = CountParamList(text.substr(open + 1, index - open - 1));
        emitted.push_back(std::move(declaration));
        cursor = index + 1;
    }
}

// Every callable a descriptor declares, labelled with its dotted path.
static void CollectUiCallables(const UiDescriptor& descriptor,
                               std::vector<std::pair<std::string, const UiCallable*>>& declared)
{
    for (const auto& [class_name, class_info]: descriptor.classes)
    {
        declared.emplace_back(class_name + ".ctor", &class_info.ctor);
        for (const auto& [role, callable]: class_info.roles)
        {
            declared.emplace_back(class_name + "." + role, &callable);
        }
    }

    declared.emplace_back("sizers.wxBoxSizer.ctor", &descriptor.sizers.wx_box_sizer.ctor);
    declared.emplace_back("sizers.wxBoxSizer.add_window",
                          &descriptor.sizers.wx_box_sizer.add_window);
    declared.emplace_back("sizers.wxBoxSizer.add_sizer", &descriptor.sizers.wx_box_sizer.add_sizer);
    declared.emplace_back("sizers.wxBoxSizer.add_spacer",
                          &descriptor.sizers.wx_box_sizer.add_spacer);

    declared.emplace_back("sizers.flags.ctor", &descriptor.sizers.flags.ctor);
    declared.emplace_back("sizers.flags.proportion", &descriptor.sizers.flags.proportion);
    declared.emplace_back("sizers.flags.expand", &descriptor.sizers.flags.expand);
    declared.emplace_back("sizers.flags.border", &descriptor.sizers.flags.border);
    declared.emplace_back("sizers.flags.left", &descriptor.sizers.flags.left);
    declared.emplace_back("sizers.flags.right", &descriptor.sizers.flags.right);
    declared.emplace_back("sizers.flags.top", &descriptor.sizers.flags.top);
    declared.emplace_back("sizers.flags.bottom", &descriptor.sizers.flags.bottom);
    declared.emplace_back("sizers.flags.align_h", &descriptor.sizers.flags.align_h);
    declared.emplace_back("sizers.flags.align_v", &descriptor.sizers.flags.align_v);

    declared.emplace_back("events.bind", &descriptor.events.bind);
    declared.emplace_back("events.bind_id", &descriptor.events.bind_id);
    declared.emplace_back("bitmap.from_base64", &descriptor.bitmap.from_base64);
    declared.emplace_back("bitmap.get_bitmap", &descriptor.bitmap.get_bitmap);
    declared.emplace_back("bitmap.delete", &descriptor.bitmap.delete_fn);
    declared.emplace_back("font.create", &descriptor.font.create);
    declared.emplace_back("font.delete", &descriptor.font.delete_fn);
    declared.emplace_back("std_buttons.create", &descriptor.std_buttons.create);
    declared.emplace_back("std_buttons.add_button", &descriptor.std_buttons.add_button);
    declared.emplace_back("std_buttons.realize", &descriptor.std_buttons.realize);
    declared.emplace_back("app.set_top_window", &descriptor.app.set_top_window);
}

std::vector<std::string>
    RustEmitter::VerifyUiDescriptor(const UiDescriptor& descriptor,
                                    const std::filesystem::path& generated_dir) const
{
    std::vector<std::string> mismatches;

    // The descriptor is verified against the crate this backend would write for the same
    // model, so the scanned tree is generated here rather than assumed to exist. Generate()
    // is non-const, hence the throwaway instance.
    if (ui_ffi == nullptr)
    {
        return mismatches;
    }
    RustEmitter generator;
    generator.Generate(*ui_ffi, generated_dir);
    // generate-app's app directory for Rust is the crate root and it places the file at
    // src/app_host.rs itself, so app.set_top_window is verified against the same file a real run
    // emits.
    generator.GenerateApp(*ui_ffi, generated_dir);

    std::error_code status_error;
    if (!fs::is_directory(generated_dir, status_error))
    {
        return mismatches;
    }

    std::vector<fs::path> rust_files;
    for (const auto& entry: fs::recursive_directory_iterator(
             generated_dir, fs::directory_options::skip_permission_denied))
    {
        std::error_code entry_error;
        if (!entry.is_regular_file(entry_error) || entry_error)
        {
            continue;
        }
        if (entry.path().extension() == ".rs")
        {
            rust_files.push_back(entry.path());
        }
    }
    std::ranges::sort(rust_files);

    std::vector<UiEmittedDeclaration> declarations;
    for (const fs::path& file_path: rust_files)
    {
        const std::ifstream input(file_path);
        if (!input.is_open())
        {
            continue;
        }

        std::ostringstream buffer;
        buffer << input.rdbuf();
        const std::string text = buffer.str();
        ScanRustSource(text, declarations);
        // Free functions belong to their module, so app_host.rs's pub fns are addressable as
        // app_host::set_top_window by the app descriptor.
        ScanRustModuleFunctions(text, file_path.stem().string(), declarations);
    }

    std::vector<std::pair<std::string, const UiCallable*>> declared;
    CollectUiCallables(descriptor, declared);

    for (const auto& [label, callable]: declared)
    {
        if (callable->symbol.empty())
        {
            continue;
        }

        const std::size_t separator = callable->symbol.find("::");
        if (separator == std::string::npos)
        {
            mismatches.push_back("MISMATCH " + label + " " + callable->symbol);
            continue;
        }
        const std::string type_name = callable->symbol.substr(0, separator);
        const std::string function_name = callable->symbol.substr(separator + 2);

        const bool matched = std::ranges::any_of(
            declarations,
            [&type_name, &function_name, &callable](const UiEmittedDeclaration& declaration)
            {
                return declaration.type_name == type_name &&
                       declaration.function_name == function_name &&
                       declaration.param_count == callable->params.size();
            });
        if (!matched)
        {
            mismatches.push_back("MISMATCH " + label + " " + callable->symbol);
        }
    }

    return mismatches;
}

// NOLINTEND(readability-magic-string)
