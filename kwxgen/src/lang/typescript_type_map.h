/////////////////////////////////////////////////////////////////////////////
// Purpose:   TypeScript FFI type mapping
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ..\..\LICENSE
/////////////////////////////////////////////////////////////////////////////
// CR: [12-04-2026]

#pragma once

// Native FFI type mapping for TypeScript code generation.
// Maps parsed kwx FFI model types to native type strings for dlopen symbol definitions.
//
// Native type strings: "void", "i8", "u8", "i16", "u16", "i32", "u32",
//   "i64", "u64", "usize", "isize", "f32", "f64", "c_long", "c_ulong",
//   "pointer", "buffer", "function"
//
// JavaScript runtime types:
//   number     — i8, u8, i16, u16, i32, u32, f32, f64
//   bigint     — i64, u64, usize, isize, c_long, c_ulong
//   Pointer — pointer, function
//   BufferSource | null — buffer
//   void       — void (result only)
//
// "c_long"/"c_ulong" describe C's `long`/`unsigned long`, whose width is ABI-specific:
// 32 bits on Win64 (LLP64) and 64 bits on macOS/Linux (LP64).  Every supported platform
// has 64-bit pointers, but that says nothing about `long`, so spelling a `long` return as
// "i64" made the thunk read 64 bits of a 32-bit result — wxGetNumberFromUser() handed a
// cancelled dialog back as 4294967295 instead of -1.  kwxTypeScript declares the emitted
// prototype with `long` and widens the value before marshalling it as a bigint, so the
// width is correct on every ABI.
//
// "time_t" is 64 bits on every supported platform and stays "i64";
// "wxUIntPtr"/"uintptr_t"/"size_t" are pointer-sized and stay "usize".
// No platform-conditional selection is emitted anywhere — 32-bit targets are unsupported.

#include "../model.h"
#include "lang_common.h"
#include "scalar_types.h"

#include <sstream>
#include <string>
#include <vector>

// A single native FFI parameter: a NativeType string and a TypeScript identifier name.
struct TsFFIParam
{
    std::string native_type;  // "\"i32\"", "\"pointer\"", "\"void\"", etc.
    std::string name;         // TypeScript-safe parameter name
};

// TypeScript / JavaScript keywords that must not be used as identifiers.
inline std::string TsEscapeName(const std::string& name)
{
    if (name == "in" || name == "if" || name == "do" || name == "for" || name == "let" ||
        name == "new" || name == "try" || name == "var" || name == "case" || name == "else" ||
        name == "enum" || name == "null" || name == "this" || name == "true" || name == "void" ||
        name == "with" || name == "break" || name == "catch" || name == "class" ||
        name == "const" || name == "false" || name == "super" || name == "throw" ||
        name == "while" || name == "yield" || name == "delete" || name == "export" ||
        name == "import" || name == "return" || name == "static" || name == "switch" ||
        name == "typeof" || name == "default" || name == "extends" || name == "finally" ||
        name == "function" || name == "continue" || name == "debugger" || name == "instanceof" ||
        name == "from" || name == "of" || name == "type" || name == "interface" ||
        name == "implements" || name == "private" || name == "protected" || name == "public" ||
        name == "abstract" || name == "declare" || name == "override" || name == "readonly" ||
        name == "satisfies" || name == "as" || name == "namespace" || name == "async" ||
        name == "await" || name == "arguments" || name == "eval")
    {
        return name + "_";
    }
    return name;
}

// Split a comma-separated macro argument string into individual names: "x, y" → {"x", "y"}
inline std::vector<std::string> TsSplitMacroArg(const std::string& arg)
{
    std::vector<std::string> parts;
    std::istringstream stream(arg);
    std::string part;
    while (std::getline(stream, part, ','))
    {
        const std::string::size_type start_pos = part.find_first_not_of(" \t");
        const std::string::size_type end_pos = part.find_last_not_of(" \t");
        if (start_pos != std::string::npos)
        {
            parts.push_back(part.substr(start_pos, end_pos - start_pos + 1ULL));
        }
    }
    return parts;
}

// Convert a kwx return type to a native type string (quoted, ready to embed in TS source).
// Returns "\"void\"" for void/empty, "\"i32\"" for int, "\"pointer\"" for pointer types, etc.
inline std::string TsFFIReturnType(const std::string& return_type, const std::string& return_macro,
                                   const std::string& context = {})
{
    if (return_type == "void" || return_type.empty())
    {
        return "\"void\"";
    }
    if (return_macro == "TClass" || return_macro == "TSelf" || return_macro == "TClassRef")
    {
        return "\"pointer\"";
    }
    if (return_type == "TBool" || return_type == "TBoolInt")
    {
        return "\"i32\"";
    }
    if (return_type == "TString" || return_type == "TStringOut" || return_type == "TStringVoid")
    {
        return "\"pointer\"";
    }
    if (return_type == "int" || return_type == "TArrayLen" || return_type == "TStringLen" ||
        return_type == "TByteStringLen")
    {
        return "\"i32\"";
    }
    if (return_type == "TInt64" || return_type == "int64_t")
    {
        return "\"i64\"";
    }
    if (return_type == "long")
    {
        return "\"c_long\"";
    }
    if (return_type == "time_t")
    {
        return "\"i64\"";
    }
    if (return_type == "unsigned" || return_type == "unsigned int")
    {
        return "\"u32\"";
    }
    if (return_type == "unsigned long")
    {
        return "\"c_ulong\"";
    }
    if (return_type == "wxUIntPtr")
    {
        return "\"usize\"";
    }
    if (return_type == "uintptr_t")
    {
        return "\"usize\"";
    }
    if (return_type == "double")
    {
        return "\"f64\"";
    }
    if (return_type == "float")
    {
        return "\"f32\"";
    }
    if (return_type == "size_t")
    {
        return "\"usize\"";
    }
    if (return_type == "TChar")
    {
        return "\"u8\"";
    }
    // The TypeScript runtime (NativeType in kwxTypeScript/src/kwx_platform.ts and the allow-list
    // in kwxts/tools/gen_bindings.cpp) supports only pointer, function, i32, u32, u8, usize, i64,
    // u64, c_long, c_ulong, f32, f64.  There is no u16/i16/i8/isize, so 16-bit and 8-bit signed
    // values widen to i32/u8 and the C++ thunk narrows at the call site; the 64-bit and
    // ABI-width types use i64/u64/c_long/c_ulong, which the runtime marshals as bigint.
    if (return_type == "TUInt16" || return_type == "unsigned short")
    {
        return "\"u32\"";
    }
    if (return_type == "TUInt32" || return_type == "TUInt")
    {
        return "\"u32\"";
    }
    if (return_type == "unsigned char")
    {
        return "\"u8\"";
    }
    if (return_type == "char" || return_type == "signed char" || return_type == "int8_t" ||
        return_type == "int16_t" || return_type == "int32_t")
    {
        return "\"i32\"";
    }
    if (return_type == "uint64_t" || return_type == "TUInt64")
    {
        return "\"u64\"";
    }
    if (return_type == "intptr_t" || return_type == "TIntPtr" || return_type == "ptrdiff_t")
    {
        return "\"i64\"";
    }
    if (return_type == "TUInt8")
    {
        return "\"u8\"";
    }
    if (return_type == "void*")
    {
        return "\"pointer\"";
    }
    // Any remaining pointer type → pointer
    if (return_type.find('*') != std::string::npos)
    {
        return "\"pointer\"";
    }
    ReportUnmappedScalarType("typescript", return_type, context);
    return "\"i32\"";
}

// Expand a single kwx Param into one or more native FFI TsFFIParam entries.
// Geometry macros expand to multiple scalar params; most types expand to exactly one.
inline std::vector<TsFFIParam> ExpandParamToTsFFI(const Param& param_in,
                                                  const std::string& context = {})
{
    std::vector<TsFFIParam> result;

    // Geometry expansion macros: TPoint, TSize, TVector → two "i32" params
    if (param_in.macro_name == "TPoint" || param_in.macro_name == "TSize" ||
        param_in.macro_name == "TVector")
    {
        for (const auto& name_str: TsSplitMacroArg(param_in.macro_arg))
        {
            result.push_back({ "\"i32\"", TsEscapeName(name_str) });
        }
        return result;
    }

    if (param_in.macro_name == "TRect")
    {
        for (const auto& name_str: TsSplitMacroArg(param_in.macro_arg))
        {
            result.push_back({ "\"i32\"", TsEscapeName(name_str) });
        }
        return result;
    }

    if (param_in.macro_name == "TPointLong" || param_in.macro_name == "TSizeLong" ||
        param_in.macro_name == "TRectLong" || param_in.macro_name == "TVectorLong")
    {
        for (const auto& name_str: TsSplitMacroArg(param_in.macro_arg))
        {
            result.push_back({ "\"c_long\"", TsEscapeName(name_str) });
        }
        return result;
    }

    // Output geometry: int* output pointers → "pointer"
    if (param_in.macro_name == "TPointOut" || param_in.macro_name == "TSizeOut" ||
        param_in.macro_name == "TRectOut" || param_in.macro_name == "TVectorOut")
    {
        for (const auto& name_str: TsSplitMacroArg(param_in.macro_arg))
        {
            result.push_back({ "\"pointer\"", TsEscapeName(name_str) });
        }
        return result;
    }

    // Output long geometry: long* output pointers → "pointer"
    if (param_in.macro_name == "TPointOutLong" || param_in.macro_name == "TSizeOutLong")
    {
        for (const auto& name_str: TsSplitMacroArg(param_in.macro_arg))
        {
            result.push_back({ "\"pointer\"", TsEscapeName(name_str) });
        }
        return result;
    }

    if (param_in.macro_name == "TPointOutVoid" || param_in.macro_name == "TSizeOutVoid" ||
        param_in.macro_name == "TRectOutVoid" || param_in.macro_name == "TVectorOutVoid")
    {
        for (const auto& name_str: TsSplitMacroArg(param_in.macro_arg))
        {
            result.push_back({ "\"pointer\"", TsEscapeName(name_str) });
        }
        return result;
    }

    if (param_in.macro_name == "TSizeOutDouble")
    {
        for (const auto& name_str: TsSplitMacroArg(param_in.macro_arg))
        {
            result.push_back({ "\"pointer\"", TsEscapeName(name_str) });
        }
        return result;
    }

    if (param_in.macro_name == "TColorRGB")
    {
        for (const auto& name_str: TsSplitMacroArg(param_in.macro_arg))
        {
            result.push_back({ "\"u8\"", TsEscapeName(name_str) });
        }
        return result;
    }

    // Array types: count (i32) + pointer to data
    if (param_in.macro_name == "TArrayString" || param_in.macro_name == "TArrayInt")
    {
        const std::vector<std::string> names = TsSplitMacroArg(param_in.macro_arg);
        if (names.size() >= 2ULL)
        {
            result.push_back({ "\"i32\"", TsEscapeName(names[0]) });
            result.push_back({ "\"pointer\"", TsEscapeName(names[1]) });
        }
        return result;
    }

    // TArrayObject(n, tp, p) is `int n, TClass(tp)* p` -- a count plus the address of a
    // caller-owned table of object pointers, so the shape matches TArrayInt.
    if (param_in.macro_name == "TArrayObject")
    {
        const std::vector<std::string> names = TsSplitMacroArg(param_in.macro_arg);
        if (names.size() >= 3ULL)
        {
            result.push_back({ "\"i32\"", TsEscapeName(names[0]) });
            result.push_back({ "\"pointer\"", TsEscapeName(names[2]) });
        }
        return result;
    }

    // Byte strings: data pointer first, then length (REVERSED vs TArrayString).
    if (param_in.macro_name == "TByteString" || param_in.macro_name == "TByteStringLazy")
    {
        const std::vector<std::string> names = TsSplitMacroArg(param_in.macro_arg);
        if (names.size() >= 2ULL)
        {
            result.push_back({ "\"pointer\"", TsEscapeName(names[0]) });  // char** data
            result.push_back({ "\"i32\"", TsEscapeName(names[1]) });      // int length
        }
        return result;
    }

    if (param_in.macro_name == "TArrayObjectOutVoid")
    {
        const std::string pname = param_in.param_name.empty() ? "arr" : param_in.param_name;
        result.push_back({ "\"pointer\"", TsEscapeName(pname) });
        return result;
    }

    if (IsTypedPointerMacro(param_in.raw_type))
    {
        const std::string pname = param_in.param_name.empty() ? "arg_" : param_in.param_name;
        result.push_back({ "\"pointer\"", TsEscapeName(pname) });
        return result;
    }

    // Scalar value passed through a pointer: the FFI layer sees a generic pointer and the
    // runtime API keeps its existing Pointer shape.
    if (ScalarPointerInfo scalar_pointer; LookupScalarPointer(param_in, scalar_pointer))
    {
        const std::string pname = param_in.param_name.empty() ? "arg_" : param_in.param_name;
        result.push_back({ "\"pointer\"", TsEscapeName(pname) });
        return result;
    }

    // Single-valued macro types
    if (param_in.macro_name == "TClass" || param_in.macro_name == "TSelf" ||
        param_in.macro_name == "TClassRef")
    {
        const std::string pname = param_in.param_name.empty() ? "self_" : param_in.param_name;
        result.push_back({ "\"pointer\"", TsEscapeName(pname) });
        return result;
    }

    if (param_in.macro_name == "TBool" || param_in.raw_type == "TBool")
    {
        const std::string pname = param_in.param_name.empty() ? "flag" : param_in.param_name;
        result.push_back({ "\"i32\"", TsEscapeName(pname) });
        return result;
    }

    if (param_in.raw_type == "TBoolInt")
    {
        const std::string pname = param_in.param_name.empty() ? "flag" : param_in.param_name;
        result.push_back({ "\"i32\"", TsEscapeName(pname) });
        return result;
    }

    if (param_in.raw_type == "TBool*")
    {
        const std::string pname = param_in.param_name.empty() ? "flag" : param_in.param_name;
        result.push_back({ "\"pointer\"", TsEscapeName(pname) });
        return result;
    }

    if (param_in.macro_name == "TClosureFun" || param_in.raw_type == "TClosureFun")
    {
        const std::string pname = param_in.param_name.empty() ? "func_" : param_in.param_name;
        result.push_back({ "\"function\"", TsEscapeName(pname) });
        return result;
    }

    if (param_in.raw_type == "TStringVoid" || param_in.macro_name == "TStringVoid")
    {
        const std::string pname = param_in.param_name.empty() ? "wstr" : param_in.param_name;
        result.push_back({ "\"pointer\"", TsEscapeName(pname) });
        return result;
    }

    if (param_in.raw_type == "TArrayIntOutVoid" || param_in.raw_type == "TArrayIntPtrOutVoid" ||
        param_in.raw_type == "TArrayStringOutVoid" || param_in.raw_type == "TByteStringOut" ||
        param_in.raw_type == "TByteStringLazyOut" || param_in.raw_type == "TArrayObjectOutVoid")
    {
        const std::string pname = param_in.param_name.empty() ? "arrp" : param_in.param_name;
        result.push_back({ "\"pointer\"", TsEscapeName(pname) });
        return result;
    }

    if (param_in.raw_type == "TChar")
    {
        const std::string pname = param_in.param_name.empty() ? "char_" : param_in.param_name;
        result.push_back({ "\"u8\"", TsEscapeName(pname) });
        return result;
    }

    if (param_in.raw_type == "TUInt8")
    {
        const std::string pname = param_in.param_name.empty() ? "byte_" : param_in.param_name;
        result.push_back({ "\"u8\"", TsEscapeName(pname) });
        return result;
    }

    if (param_in.raw_type == "TString")
    {
        const std::string pname = param_in.param_name.empty() ? "wstr" : param_in.param_name;
        result.push_back({ "\"pointer\"", TsEscapeName(pname) });
        return result;
    }

    if (param_in.raw_type == "TStringOut")
    {
        const std::string pname = param_in.param_name.empty() ? "wbuf" : param_in.param_name;
        result.push_back({ "\"pointer\"", TsEscapeName(pname) });
        return result;
    }

    // Plain C types
    const std::string pname =
        TsEscapeName(param_in.param_name.empty() ? "arg_" : param_in.param_name);
    const std::string& rtype = param_in.raw_type;

    if (rtype.empty() || rtype == "int" || rtype == "TArrayLen" || rtype == "TStringLen" ||
        rtype == "TByteStringLen")
    {
        result.push_back({ "\"i32\"", pname });
    }
    else if (rtype == "long")
    {
        result.push_back({ "\"c_long\"", pname });
    }
    else if (rtype == "time_t")
    {
        result.push_back({ "\"i64\"", pname });
    }
    else if (rtype == "unsigned" || rtype == "unsigned int")
    {
        result.push_back({ "\"u32\"", pname });
    }
    else if (rtype == "unsigned long")
    {
        result.push_back({ "\"c_ulong\"", pname });
    }
    else if (rtype == "wxUIntPtr")
    {
        result.push_back({ "\"usize\"", pname });
    }
    else if (rtype == "uintptr_t")
    {
        result.push_back({ "\"usize\"", pname });
    }
    else if (rtype == "double")
    {
        result.push_back({ "\"f64\"", pname });
    }
    else if (rtype == "float")
    {
        result.push_back({ "\"f32\"", pname });
    }
    else if (rtype == "size_t")
    {
        result.push_back({ "\"usize\"", pname });
    }
    else if (rtype == "TInt64" || rtype == "int64_t")
    {
        result.push_back({ "\"i64\"", pname });
    }
    else if (rtype == "TUInt16" || rtype == "unsigned short")
    {
        result.push_back({ "\"u32\"", pname });
    }
    else if (rtype == "TUInt32" || rtype == "TUInt")
    {
        result.push_back({ "\"u32\"", pname });
    }
    else if (rtype == "unsigned char")
    {
        result.push_back({ "\"u8\"", pname });
    }
    else if (rtype == "char" || rtype == "signed char" || rtype == "int8_t" || rtype == "int16_t" ||
             rtype == "int32_t")
    {
        result.push_back({ "\"i32\"", pname });
    }
    else if (rtype == "uint64_t" || rtype == "TUInt64")
    {
        result.push_back({ "\"u64\"", pname });
    }
    else if (rtype == "intptr_t" || rtype == "TIntPtr" || rtype == "ptrdiff_t")
    {
        result.push_back({ "\"i64\"", pname });
    }
    else if (rtype.find('*') != std::string::npos)
    {
        result.push_back({ "\"pointer\"", pname });
    }
    else
    {
        ReportUnmappedScalarType("typescript", rtype,
                                 context + " parameter '" + param_in.param_name + "'");
        result.push_back({ "\"i32\"", pname });
    }

    return result;
}

// True when a kwx scalar return type reaches the wrapper layer as a JavaScript bigint.  The
// answer comes from the canonical scalar table rather than from TsFFIReturnType, so a
// signature probe of an unmapped type cannot report a diagnostic the FFI emitter has not
// reported as well.  Every kind listed below maps to a bigint-marshalled native type
// (i64/u64/usize/c_long/c_ulong) in TsFFIReturnType, so the wrapper annotation, the wrapper
// body and the kwx_ffi_gen.ts declaration for one symbol always agree — a mismatch is a
// TS2322 in the generated tree.
[[nodiscard]] inline bool TsReturnTypeIsBigInt(const std::string& return_type)
{
    ScalarTypeKind kind {};
    if (!LookupScalarTypeKind(return_type, kind))
    {
        return false;
    }
    switch (kind)
    {
        case ScalarTypeKind::long_plain:
        case ScalarTypeKind::ulong_plain:
        case ScalarTypeKind::int64:
        case ScalarTypeKind::uint64:
        case ScalarTypeKind::size:
        case ScalarTypeKind::intptr:
        case ScalarTypeKind::uintptr:
        case ScalarTypeKind::ptrdiff:
        case ScalarTypeKind::time_value:
            return true;
        case ScalarTypeKind::bool_int:
        case ScalarTypeKind::int_plain:
        case ScalarTypeKind::uint_plain:
        case ScalarTypeKind::char_plain:
        case ScalarTypeKind::int8:
        case ScalarTypeKind::uint8:
        case ScalarTypeKind::int16:
        case ScalarTypeKind::uint16:
        case ScalarTypeKind::int32:
        case ScalarTypeKind::uint32:
        case ScalarTypeKind::float_plain:
        case ScalarTypeKind::double_plain:
            return false;
    }
    return false;
}

// True when the native FFI type a symbol is declared with is one the runtime marshals as a
// JavaScript bigint.
[[nodiscard]] inline bool TsNativeTypeIsBigInt(const std::string& native_type)
{
    return native_type == "\"i64\"" || native_type == "\"u64\"" || native_type == "\"usize\"" ||
           native_type == "\"isize\"" || native_type == "\"c_long\"" ||
           native_type == "\"c_ulong\"";
}

// Map a native type string to the corresponding TypeScript runtime type annotation.
inline std::string TsRuntimeType(const std::string& native_type)
{
    if (native_type == "\"void\"")
    {
        return "void";
    }
    if (native_type == "\"i8\"" || native_type == "\"u8\"" || native_type == "\"i16\"" ||
        native_type == "\"u16\"" || native_type == "\"i32\"" || native_type == "\"u32\"" ||
        native_type == "\"f32\"" || native_type == "\"f64\"")
    {
        return "number";
    }
    if (TsNativeTypeIsBigInt(native_type))
    {
        return "bigint";
    }
    if (native_type == "\"pointer\"" || native_type == "\"function\"")
    {
        return "Pointer";
    }
    if (native_type == "\"buffer\"")
    {
        return "BufferSource | null";
    }
    return "unknown";
}
