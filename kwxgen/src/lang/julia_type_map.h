// CR: [12-04-2026]

#pragma once

// Julia type mapping: converts parsed FFI model types to Julia ccall type strings.

#include "../model.h"
#include "lang_common.h"
#include "scalar_types.h"

#include <sstream>
#include <string>
#include <vector>

// A single Julia-typed parameter for ccall declarations.
struct JuliaParam
{
    std::string julia_type;  // "Cint", "Ptr{Cvoid}", "Cdouble", etc.
    std::string name;        // parameter name
};

// Julia reserved keywords that cannot be used as parameter names.
inline std::string JuliaEscapeName(const std::string& name)
{
    if (name == "baremodule" || name == "begin" || name == "break" || name == "catch" ||
        name == "const" || name == "continue" || name == "do" || name == "else" ||
        name == "elseif" || name == "end" || name == "export" || name == "false" ||
        name == "finally" || name == "for" || name == "function" || name == "global" ||
        name == "if" || name == "import" || name == "in" || name == "let" || name == "local" ||
        name == "macro" || name == "module" || name == "mutable" || name == "new" ||
        name == "outer" || name == "quote" || name == "return" || name == "struct" ||
        name == "true" || name == "try" || name == "using" || name == "where" || name == "while" ||
        name == "abstract" || name == "primitive" || name == "type")
    {
        return name + "_";
    }
    return name;
}

// Convert a return type to its Julia ccall type equivalent.
inline std::string JuliaReturnType(const std::string& return_type, const std::string& return_macro,
                                   const std::string& context = {})
{
    if (return_type == "void" || return_type.empty())
        return "Cvoid";
    if (return_macro == "TClass" || return_macro == "TSelf" || return_macro == "TClassRef")
        return "Ptr{Cvoid}";
    if (return_type == "TBool" || return_type == "TBoolInt")
        return "Cint";
    // TString/TStringOut are strdup'ed by the C side (see src/wx_locale.cpp), so the raw
    // wrapper must hand back a pointer the caller can free (wxstring_gen.jl::_wx_take_cstring).
    // A Cstring return type would copy the bytes and leak the original buffer.
    if (return_type == "TString" || return_type == "TStringOut")
        return "Ptr{Cchar}";
    if (return_type == "TStringVoid")
        return "Ptr{Cvoid}";
    if (return_type == "int" || return_type == "TArrayLen" || return_type == "TStringLen" ||
        return_type == "TByteStringLen")
        return "Cint";
    if (return_type == "TInt64" || return_type == "int64_t")
        return "Clonglong";
    if (return_type == "long")
        return "Clong";
    if (return_type == "time_t")
        return "Clonglong";
    if (return_type == "unsigned" || return_type == "unsigned int")
        return "Cuint";
    if (return_type == "unsigned long")
        return "Culong";
    if (return_type == "wxUIntPtr" || return_type == "uintptr_t")
        return "Csize_t";
    if (return_type == "double")
        return "Cdouble";
    if (return_type == "float")
        return "Cfloat";
    if (return_type == "size_t")
        return "Csize_t";
    if (return_type == "TChar")
        return "Cchar";
    if (return_type == "TUInt8")
        return "Cuchar";
    if (return_type == "TUInt16" || return_type == "unsigned short")
        return "Cushort";
    if (return_type == "TUInt32" || return_type == "TUInt")
        return "Cuint";
    if (return_type == "unsigned char")
        return "Cuchar";
    if (return_type == "char" || return_type == "signed char")
        return "Cchar";
    // Julia defines no Cint8/Cint16/Cint32 names, so the fixed-width aliases must use the C
    // spellings that do exist (Cchar/Cshort/Cint are Int8/Int16/Int32).  Emitting an undeclared
    // name here fails `using WxWidgets` for the whole package, not only the file it appears in.
    if (return_type == "int8_t")
        return "Cchar";
    if (return_type == "int16_t")
        return "Cshort";
    if (return_type == "int32_t")
        return "Cint";
    if (return_type == "uint8_t")
        return "Cuchar";
    if (return_type == "uint16_t")
        return "Cushort";
    if (return_type == "uint32_t")
        return "Cuint";
    if (return_type == "uint64_t" || return_type == "TUInt64")
        return "Culonglong";
    if (return_type == "intptr_t" || return_type == "TIntPtr" || return_type == "ptrdiff_t")
        return "Clonglong";
    if (return_type == "void*")
        return "Ptr{Cvoid}";

    // Any pointer type → Ptr{Cvoid}
    if (return_type.find('*') != std::string::npos)
        return "Ptr{Cvoid}";

    ReportUnmappedScalarType("julia", return_type, context);
    return "Cint";
}

// ccall type for the pointee of a scalar-pointer macro (raw layer).
[[nodiscard]] inline std::string JuliaScalarPointerType(const std::string& c_type)
{
    if (c_type == "long")
    {
        return "Ptr{Clong}";
    }
    if (c_type == "unsigned long")
    {
        return "Ptr{Culong}";
    }
    if (c_type == "double")
    {
        return "Ptr{Cdouble}";
    }
    if (c_type == "unsigned")
    {
        return "Ptr{Cuint}";
    }
    if (c_type == "size_t")
    {
        return "Ptr{Csize_t}";
    }
    if (c_type == "int64_t")
    {
        return "Ptr{Clonglong}";
    }
    return "Ptr{Cint}";
}

// Ref type for the same parameter in the idiomatic layer.
[[nodiscard]] inline std::string JuliaScalarRefType(const std::string& c_type)
{
    if (c_type == "long")
    {
        return "Ref{Clong}";
    }
    if (c_type == "unsigned long")
    {
        return "Ref{Culong}";
    }
    if (c_type == "double")
    {
        return "Ref{Cdouble}";
    }
    if (c_type == "unsigned")
    {
        return "Ref{Cuint}";
    }
    if (c_type == "size_t")
    {
        return "Ref{Csize_t}";
    }
    if (c_type == "int64_t")
    {
        return "Ref{Clonglong}";
    }
    return "Ref{Int32}";
}

// Split comma-separated macro arg: "x, y" → {"x", "y"}
inline std::vector<std::string> JuliaSplitMacroArg(const std::string& arg)
{
    std::vector<std::string> parts;
    std::istringstream ss(arg);
    std::string part;
    while (std::getline(ss, part, ','))
    {
        auto start = part.find_first_not_of(" \t");
        auto end = part.find_last_not_of(" \t");
        if (start != std::string::npos)
            parts.push_back(part.substr(start, end - start + 1));
    }
    return parts;
}

// Expand a Param to one or more Julia-typed parameters.
inline std::vector<JuliaParam> ExpandParamToJulia(const Param& p, const std::string& context = {})
{
    std::vector<JuliaParam> result;

    // Expanded geometry types: TPoint, TSize, TRect, TVector → individual Cint params
    if (p.macro_name == "TPoint" || p.macro_name == "TSize" || p.macro_name == "TRect" ||
        p.macro_name == "TVector")
    {
        for (auto& n: JuliaSplitMacroArg(p.macro_arg))
            result.push_back({ "Cint", n });
        return result;
    }

    if (p.macro_name == "TPointLong" || p.macro_name == "TSizeLong" ||
        p.macro_name == "TRectLong" || p.macro_name == "TVectorLong")
    {
        for (auto& n: JuliaSplitMacroArg(p.macro_arg))
            result.push_back({ "Clong", n });
        return result;
    }

    // Output geometry parameters → Ptr{Cint} pointers
    if (p.macro_name == "TPointOut" || p.macro_name == "TSizeOut" || p.macro_name == "TRectOut" ||
        p.macro_name == "TVectorOut")
    {
        for (auto& n: JuliaSplitMacroArg(p.macro_arg))
            result.push_back({ "Ptr{Cint}", n });
        return result;
    }

    // Output long geometry parameters → Ptr{Clong} pointers
    if (p.macro_name == "TPointOutLong" || p.macro_name == "TSizeOutLong")
    {
        for (auto& n: JuliaSplitMacroArg(p.macro_arg))
            result.push_back({ "Ptr{Clong}", n });
        return result;
    }

    // Opaque output geometry parameters → Ptr{Cint}: the declarations are void*, but the pointee
    // is an int and the idiomatic layer passes Ref{Int32}, which must match exactly.
    if (p.macro_name == "TPointOutVoid" || p.macro_name == "TSizeOutVoid" ||
        p.macro_name == "TRectOutVoid" || p.macro_name == "TVectorOutVoid")
    {
        for (auto& n: JuliaSplitMacroArg(p.macro_arg))
            result.push_back({ "Ptr{Cint}", n });
        return result;
    }

    // Output double geometry parameters → Ptr{Cdouble} pointers
    if (p.macro_name == "TSizeOutDouble" || p.macro_name == "TPointOutDouble")
    {
        for (auto& n: JuliaSplitMacroArg(p.macro_arg))
            result.push_back({ "Ptr{Cdouble}", n });
        return result;
    }

    if (p.macro_name == "TColorRGB")
    {
        for (auto& n: JuliaSplitMacroArg(p.macro_arg))
            result.push_back({ "Cuchar", n });
        return result;
    }

    // Array types: expand to count + pointer
    if (p.macro_name == "TArrayString" || p.macro_name == "TArrayInt" ||
        p.macro_name == "TByteString" || p.macro_name == "TByteStringLazy")
    {
        auto names = JuliaSplitMacroArg(p.macro_arg);
        if (names.size() >= 2)
        {
            result.push_back({ "Cint", names[0] });
            result.push_back({ "Ptr{Cvoid}", names[1] });
        }
        return result;
    }

    if (p.macro_name == "TArrayObjectOutVoid")
    {
        std::string name = p.param_name.empty() ? "arr" : p.param_name;
        result.push_back({ "Ptr{Cvoid}", name });
        return result;
    }

    // TArrayObject(n, tp, p) is `int n, TClass(tp)* p` -- a count plus the address of a
    // caller-owned table of object pointers.
    if (p.macro_name == "TArrayObject")
    {
        const std::vector<std::string> names = JuliaSplitMacroArg(p.macro_arg);
        if (names.size() >= 3)
        {
            result.push_back({ "Cint", names[0] });
            result.push_back({ "Ptr{Cvoid}", names[2] });
        }
        return result;
    }

    // TIntIn / TBoolIn are `int*` the callee retains and writes back through, and the idiomatic
    // layer emits Ref{Cint} plus Base.unsafe_convert(Ptr{Cint}, ...).  Declare the low-level
    // parameter with the same pointee type: Julia does not convert Ptr{Int32} to Ptr{Cvoid} at a
    // call, so a generic Ptr{Cvoid} here makes every generated wrapper a MethodError.
    if (p.raw_type == "TIntIn" || p.raw_type == "TBoolIn")
    {
        result.push_back({ "Ptr{Cint}", p.param_name.empty() ? "arg" : p.param_name });
        return result;
    }

    if (IsTypedPointerMacro(p.raw_type))
    {
        result.push_back({ "Ptr{Cvoid}", p.param_name.empty() ? "arg" : p.param_name });
        return result;
    }

    // Scalar value passed through a pointer.
    if (ScalarPointerInfo scalar_pointer; LookupScalarPointer(p, scalar_pointer))
    {
        result.push_back({ JuliaScalarPointerType(scalar_pointer.c_type),
                           p.param_name.empty() ? "arg" : p.param_name });
        return result;
    }

    // Single-valued macro types
    if (p.macro_name == "TClass" || p.macro_name == "TSelf" || p.macro_name == "TClassRef")
    {
        result.push_back({ "Ptr{Cvoid}", p.param_name.empty() ? "arg" : p.param_name });
        return result;
    }

    if (p.macro_name == "TBool" || p.raw_type == "TBool")
    {
        result.push_back({ "Cint", p.param_name.empty() ? "arg" : p.param_name });
        return result;
    }

    if (p.raw_type == "TBoolInt")
    {
        result.push_back({ "Cint", p.param_name.empty() ? "arg" : p.param_name });
        return result;
    }

    if (p.raw_type == "TBool*")
    {
        result.push_back({ "Ptr{Cint}", p.param_name.empty() ? "arg" : p.param_name });
        return result;
    }

    if (p.macro_name == "TClosureFun" || p.raw_type == "TClosureFun")
    {
        result.push_back({ "Ptr{Cvoid}", p.param_name.empty() ? "fn" : p.param_name });
        return result;
    }

    if (p.raw_type == "TStringVoid" || p.macro_name == "TStringVoid")
    {
        result.push_back({ "Ptr{Cvoid}", p.param_name.empty() ? "str" : p.param_name });
        return result;
    }

    if (p.raw_type == "TArrayIntOutVoid" || p.raw_type == "TArrayIntPtrOutVoid" ||
        p.raw_type == "TArrayStringOutVoid" || p.raw_type == "TByteStringOut" ||
        p.raw_type == "TByteStringLazyOut" || p.raw_type == "TArrayObjectOutVoid")
    {
        result.push_back({ "Ptr{Cvoid}", p.param_name.empty() ? "arr" : p.param_name });
        return result;
    }

    if (p.raw_type == "TChar")
    {
        result.push_back({ "Cchar", p.param_name.empty() ? "ch" : p.param_name });
        return result;
    }

    if (p.raw_type == "TUInt8")
    {
        result.push_back({ "Cuchar", p.param_name.empty() ? "val" : p.param_name });
        return result;
    }

    // String types: TString = char* input, TStringOut = char* output buffer
    if (p.raw_type == "TString")
    {
        result.push_back({ "Cstring", p.param_name.empty() ? "str" : p.param_name });
        return result;
    }
    if (p.raw_type == "TStringOut")
    {
        result.push_back({ "Ptr{UInt8}", p.param_name.empty() ? "buf" : p.param_name });
        return result;
    }
    // Plain C types
    std::string name = p.param_name.empty() ? "arg" : p.param_name;
    std::string raw = p.raw_type;

    if (raw.empty() || raw == "int" || raw == "TArrayLen" || raw == "TStringLen" ||
        raw == "TByteStringLen")
        result.push_back({ "Cint", name });
    else if (raw == "TInt64" || raw == "int64_t")
        result.push_back({ "Clonglong", name });
    else if (raw == "long")
        result.push_back({ "Clong", name });
    else if (raw == "time_t")
        result.push_back({ "Clonglong", name });
    else if (raw == "unsigned" || raw == "unsigned int")
        result.push_back({ "Cuint", name });
    else if (raw == "unsigned long")
        result.push_back({ "Culong", name });
    else if (raw == "wxUIntPtr" || raw == "uintptr_t")
        result.push_back({ "Csize_t", name });
    else if (raw == "double")
        result.push_back({ "Cdouble", name });
    else if (raw == "float")
        result.push_back({ "Cfloat", name });
    else if (raw == "size_t")
        result.push_back({ "Csize_t", name });
    else if (raw == "TUInt16" || raw == "unsigned short")
        result.push_back({ "Cushort", name });
    else if (raw == "TUInt32" || raw == "TUInt")
        result.push_back({ "Cuint", name });
    else if (raw == "unsigned char")
        result.push_back({ "Cuchar", name });
    else if (raw == "char" || raw == "signed char")
        result.push_back({ "Cchar", name });
    // Cint8/Cint16/Cint32 are not Julia types; use the defined C spellings (see
    // JuliaReturnType above for the same mapping on the return side).
    else if (raw == "int8_t")
        result.push_back({ "Cchar", name });
    else if (raw == "int16_t")
        result.push_back({ "Cshort", name });
    else if (raw == "int32_t")
        result.push_back({ "Cint", name });
    else if (raw == "uint8_t")
        result.push_back({ "Cuchar", name });
    else if (raw == "uint16_t")
        result.push_back({ "Cushort", name });
    else if (raw == "uint32_t")
        result.push_back({ "Cuint", name });
    else if (raw == "uint64_t" || raw == "TUInt64")
        result.push_back({ "Culonglong", name });
    else if (raw == "intptr_t" || raw == "TIntPtr" || raw == "ptrdiff_t")
        result.push_back({ "Clonglong", name });
    else if (raw.find('*') != std::string::npos)
        result.push_back({ "Ptr{Cvoid}", name });
    else
    {
        ReportUnmappedScalarType("julia", raw, context + " parameter '" + p.param_name + "'");
        result.push_back({ "Cint", name });
    }

    return result;
}
