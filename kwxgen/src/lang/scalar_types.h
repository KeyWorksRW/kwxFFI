/////////////////////////////////////////////////////////////////////////////
// Purpose:   Canonical table of the scalar DSL types declared in kwx_types.h
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ..\..\LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

// One canonical list of every scalar type a kwxFFI declaration can name, shared by all binding
// backends.  It exists so that "is this a type the DSL knows about?" has exactly one answer:
// a name outside this table is a defect in the header, and a name inside it that reaches a
// backend's fallback is a defect in that backend.  Both are reported as errors instead of
// silently becoming a 32-bit signed int, which is how the 64-bit truncation in issue #65
// shipped in five published bindings.
//
// Adding a scalar to kwx_types.h means adding it here AND mapping the resulting ScalarTypeKind
// in every backend's return-type and parameter-type functions.

#include "../diagnostics.h"

#include <string>
#include <string_view>

// The distinctions the backends need to make.  Two DSL names that must become the same
// language type share a kind: TUInt32 and TUInt are both uint32_t; TArrayLen and
// TByteStringLen are both int.
enum class ScalarTypeKind
{
    bool_int,      // TBool, TBoolInt
    int_plain,     // int, TArrayLen, TStringLen, TByteStringLen
    long_plain,    // long
    ulong_plain,   // unsigned long
    uint_plain,    // unsigned, unsigned int
    char_plain,    // char, signed char
    int8,          // int8_t
    uint8,         // TUInt8, unsigned char
    int16,         // int16_t
    uint16,        // TUInt16, unsigned short
    int32,         // int32_t
    uint32,        // TUInt32, TUInt
    int64,         // TInt64, int64_t
    uint64,        // TUInt64, uint64_t
    float_plain,   // float
    double_plain,  // double
    size,          // size_t
    intptr,        // intptr_t, TIntPtr
    uintptr,       // uintptr_t, wxUIntPtr
    ptrdiff,       // ptrdiff_t
    time_value     // time_t
};

// Resolve a DSL scalar spelling to its kind. Returns false for anything that is not a scalar:
// a pointer/array spelling, a class macro (TClass/TClassRef/TClassOwned/TSelf), void, or empty.
[[nodiscard]] inline bool LookupScalarTypeKind(const std::string& name, ScalarTypeKind& kind)
{
    struct Entry
    {
        std::string_view name;
        ScalarTypeKind kind;
    };
    static constexpr Entry ENTRIES[] = {
        { "TBool", ScalarTypeKind::bool_int },
        { "TBoolInt", ScalarTypeKind::bool_int },
        { "int", ScalarTypeKind::int_plain },
        { "TArrayLen", ScalarTypeKind::int_plain },
        { "TStringLen", ScalarTypeKind::int_plain },
        { "TByteStringLen", ScalarTypeKind::int_plain },
        { "long", ScalarTypeKind::long_plain },
        { "unsigned long", ScalarTypeKind::ulong_plain },
        { "unsigned", ScalarTypeKind::uint_plain },
        { "unsigned int", ScalarTypeKind::uint_plain },
        { "char", ScalarTypeKind::char_plain },
        { "signed char", ScalarTypeKind::char_plain },
        { "int8_t", ScalarTypeKind::int8 },
        { "TUInt8", ScalarTypeKind::uint8 },
        { "unsigned char", ScalarTypeKind::uint8 },
        { "int16_t", ScalarTypeKind::int16 },
        { "TUInt16", ScalarTypeKind::uint16 },
        { "unsigned short", ScalarTypeKind::uint16 },
        { "int32_t", ScalarTypeKind::int32 },
        { "TUInt32", ScalarTypeKind::uint32 },
        { "TUInt", ScalarTypeKind::uint32 },
        { "TInt64", ScalarTypeKind::int64 },
        { "int64_t", ScalarTypeKind::int64 },
        { "TUInt64", ScalarTypeKind::uint64 },
        { "uint64_t", ScalarTypeKind::uint64 },
        { "float", ScalarTypeKind::float_plain },
        { "double", ScalarTypeKind::double_plain },
        { "size_t", ScalarTypeKind::size },
        { "intptr_t", ScalarTypeKind::intptr },
        { "TIntPtr", ScalarTypeKind::intptr },
        { "uintptr_t", ScalarTypeKind::uintptr },
        { "wxUIntPtr", ScalarTypeKind::uintptr },
        { "ptrdiff_t", ScalarTypeKind::ptrdiff },
        { "time_t", ScalarTypeKind::time_value },
    };
    for (const Entry& entry: ENTRIES)
    {
        if (name == entry.name)
        {
            kind = entry.kind;
            return true;
        }
    }
    return false;
}

// Backend-neutral spelling of a kind, used only in diagnostics.
[[nodiscard]] inline std::string_view ScalarTypeKindName(ScalarTypeKind kind)
{
    switch (kind)
    {
        case ScalarTypeKind::bool_int:
            return "boolean-as-int";
        case ScalarTypeKind::int_plain:
            return "int";
        case ScalarTypeKind::long_plain:
            return "long";
        case ScalarTypeKind::ulong_plain:
            return "unsigned long";
        case ScalarTypeKind::uint_plain:
            return "unsigned int";
        case ScalarTypeKind::char_plain:
            return "char";
        case ScalarTypeKind::int8:
            return "8-bit signed integer";
        case ScalarTypeKind::uint8:
            return "8-bit unsigned integer";
        case ScalarTypeKind::int16:
            return "16-bit signed integer";
        case ScalarTypeKind::uint16:
            return "16-bit unsigned integer";
        case ScalarTypeKind::int32:
            return "32-bit signed integer";
        case ScalarTypeKind::uint32:
            return "32-bit unsigned integer";
        case ScalarTypeKind::int64:
            return "64-bit signed integer";
        case ScalarTypeKind::uint64:
            return "64-bit unsigned integer";
        case ScalarTypeKind::float_plain:
            return "float";
        case ScalarTypeKind::double_plain:
            return "double";
        case ScalarTypeKind::size:
            return "size_t";
        case ScalarTypeKind::intptr:
            return "pointer-sized signed integer";
        case ScalarTypeKind::uintptr:
            return "pointer-sized unsigned integer";
        case ScalarTypeKind::ptrdiff:
            return "pointer difference";
        case ScalarTypeKind::time_value:
            return "time_t";
    }
    return "unknown scalar";
}

// A backend reached its fallback for `type`.  This is always an error: the emitted signature no
// longer describes the C prototype, so the run must not exit 0.  `context` names the C function
// (plus parameter, when the type is a parameter) so the missing case can be added.
// Callers still emit their fallback type so the rest of the tree is written and every missing
// mapping is reported in a single run rather than one per rebuild.
inline void ReportUnmappedScalarType(const char* backend, const std::string& type,
                                     const std::string& context)
{
    ScalarTypeKind kind {};
    std::string message;
    if (LookupScalarTypeKind(type, kind))
    {
        message = std::string("kwxgen ") + backend + " backend: known scalar type '" + type +
                  "' (" + std::string(ScalarTypeKindName(kind)) +
                  ") has no mapping — emitted as the 32-bit fallback";
    }
    else
    {
        message = std::string("kwxgen ") + backend + " backend: unmapped type '" + type +
                  "' — emitted as the 32-bit fallback; add it to kwx_types.h and to "
                  "scalar_types.h";
    }
    if (!context.empty())
    {
        message += " (in " + context + ")";
    }
    ReportDiagnostic(DiagnosticSeverity::error, message);
}
