/////////////////////////////////////////////////////////////////////////////
// Purpose:   Go/CGo FFI code generator
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////
// CR: [12-05-2026]

#include "lang_go.h"

#include "../file_writer.h"
#include "lang_common.h"
#include "scalar_types.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <print>
#include <sstream>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

// NOLINTBEGIN(readability-magic-string)

namespace fs = std::filesystem;

constexpr std::size_t COMMENT_BANNER_WIDTH = 70;

// -------------------------------------------------------------------------
// File header / preamble helpers
// -------------------------------------------------------------------------

constexpr size_t kFixedFileCount = 10;  // cgo_glue, helpers, constants, events, event_types, keys,
                                        // functions, modalhook, event, types

// Determine the Go expression for a constant.
// A wxString* constant allocates a fresh wxString, so it is copied into a Go
// string and freed. Every other constant keeps the raw cgo_ call, e.g.
// "cgo_expwxFOO()".
static std::string GoConstantExpr(const ConstantDecl& decl)
{
    if (decl.return_type == "wxString*")
    {
        return "WxStringToGoAndFree(cgo_" + decl.export_name + "())";
    }
    return "cgo_" + decl.export_name + "()";
}

// -----------------------------------------------------------------
// Class generation helpers
// -----------------------------------------------------------------

// Strip common prefixes for Go type names:
//   "wxButton"       → "Button"       (strip 'wx')
//   "wxNewFoo"       → "WxNewFoo"     (keep prefix when stripped name starts with 'New'
//                                       to avoid collision with NewFoo() constructor fns)
//   "kwxDropTarget"  → "KwxDropTarget" (capitalize 'kwx' — do NOT strip it, or kwx*
//                                       classes collide with their wx* counterparts)
static std::string StripPrefix(const std::string& name)
{
    if (name.starts_with(WX_PREFIX) &&
        std::isupper(static_cast<unsigned char>(name[WX_PREFIX.length()])))
    {
        const std::string stripped = name.substr(WX_PREFIX.length());
        // If stripping 'wx' leaves a name starting with 'New', it will collide
        // with NewFoo() constructor functions emitted for other wx* classes.
        // e.g. wxNewBitmapButton → keep as WxNewBitmapButton.
        if (stripped.starts_with("New"))
        {
            return "Wx" + stripped;
        }
        return stripped;
    }
    // kwx* classes: capitalize to "Kwx" rather than stripping, so that
    // kwxDropTarget → KwxDropTarget ≠ DropTarget (from wxDropTarget).
    if (name.starts_with(KWX_PREFIX) &&
        std::isupper(static_cast<unsigned char>(name[KWX_PREFIX.length()])))
    {
        return "Kwx" + name.substr(KWX_PREFIX.length());
    }
    return name;
}

// Go filename: "wxButton" -> "button_gen.go"
// Only strip the "wx" prefix -- kwx classes keep their prefix to
// avoid collisions (e.g. kwxDropTarget vs wxDropTarget).
static std::string GoFileName(const std::string& class_name)
{
    std::string stripped = class_name;
    if (class_name.starts_with(WX_PREFIX) &&
        std::isupper(static_cast<unsigned char>(class_name[WX_PREFIX.length()])))
    {
        stripped = class_name.substr(WX_PREFIX.length());
    }
    return ToLower(stripped) + "_gen.go";
}

// Classes whose Go value types GenerateApp emits into wx/types.go.  No <class>_gen.go wrapper
// is emitted for them, because that file would redeclare the type (a point_gen.go would define
// Point a second time and break the package).  The C accessors the module calls
// (wxSize_GetWidth and friends) still come from the generated glue.
static const std::unordered_set<std::string> kAppValueClasses = {
    "wxPoint",
    "wxSize",
    "wxRect",
};

// Package-level Go identifiers the app layer (wx/app.go) already declares.
//
// wx/app.go implements these four on top of the kwxApp_* runtime (kwxApp_Yield,
// kwxApp_SafeYield, kwxApp_InitAllImageHandlers, kwxApp_Bell), so emitting the same Go names
// from the free-function model redeclares them in package wx and the generated package no
// longer compiles (`Yield redeclared in this block`).  The app layer owns the names and the
// generated free-function layer skips them; adding a name here is a deliberate decision, not
// a way to silence a compile error.
static const std::unordered_set<std::string> kAppLayerFreeFunctions = {
    "Bell",
    "InitAllImageHandlers",
    "SafeYield",
    "Yield",
};

[[nodiscard]] static bool IsFixedGoGeneratedFile(const std::string& filename)
{
    return filename == "cgo_glue_gen.go" || filename == "helpers_gen.go" ||
           filename == "constants_gen.go" || filename == "events_gen.go" ||
           filename == "event_types_gen.go" || filename == "keys_gen.go" ||
           filename == "functions_gen.go" || filename == "modalhook.go";
}

[[nodiscard]] static bool EndsWith(const std::string& value, const std::string& suffix)
{
    if (value.size() < suffix.size())
    {
        return false;
    }
    return value.ends_with(suffix);
}

static size_t RemoveStaleGoClassFiles(const fs::path& out_dir,
                                      const std::unordered_set<std::string>& expected_class_files)
{
    if (!fs::exists(out_dir))
    {
        return 0;
    }

    size_t removed = 0;
    for (const auto& entry: fs::directory_iterator(out_dir))
    {
        if (!entry.is_regular_file())
        {
            continue;
        }

        const std::string filename = entry.path().filename().string();
        if (!EndsWith(filename, "_gen.go"))
        {
            continue;
        }
        if (IsFixedGoGeneratedFile(filename))
        {
            continue;
        }
        if (expected_class_files.contains(filename))
        {
            continue;
        }

        std::error_code errc;
        std::ignore = fs::remove(entry.path(), errc);
        if (errc)
        {
            ReportDiagnostic(DiagnosticSeverity::warning, "failed to remove stale generated file " +
                                                              entry.path().string() + ": " +
                                                              errc.message());
        }
        else
        {
            ++removed;
        }
    }

    return removed;
}

// Receiver variable: uniform "o" to avoid name collisions with parameter names.
constexpr const char* kReceiverVar = "o";
// Go reserved keywords that cannot be used as parameter names.
// Returns a safe replacement, or the original name if not a keyword.
static std::string RenameGoKeyword(const std::string& name)
{
    static const std::unordered_map<std::string, std::string> keywords = {
        { "type", "typ" },        { "select", "sel" }, { "range", "rng" },
        { "map", "mp" },          { "func", "fn" },    { "var", "v" },
        { "chan", "ch" },         { "go", "g" },       { "defer", "deferVal" },
        { "switch", "sw" },       { "case", "cs" },    { "default", "def" },
        { "interface", "iface" }, { "struct", "st" },  { "package", "pkg" },
        { "import", "imp" },      { "return", "ret" }, { "break", "brk" },
        { "continue", "cont" },   { "for", "loop" },   { "if", "cond" },
        { "else", "alt" },        { "goto", "jmp" },   { "fallthrough", "ft" },
        { "const", "constVal" },
    };
    const std::unordered_map<std::string, std::string>::const_iterator iter = keywords.find(name);
    return (iter != keywords.end()) ? iter->second : name;
}

// Ensure a Go identifier doesn't start with a digit (illegal in Go).
// e.g. "3STATE" → "X3STATE"
static std::string SafeGoIdentifier(const std::string& name)
{
    if (!name.empty() && std::isdigit(static_cast<unsigned char>(name[0])))
    {
        return "X" + name;
    }
    return RenameGoKeyword(name);
}

// Split comma-separated macro arg: "x, y" → {"x", "y"}
static std::vector<std::string> SplitMacroArg(const std::string& macro_arg)
{
    std::vector<std::string> parts;
    std::istringstream stream(macro_arg);
    std::string part;
    while (std::getline(stream, part, ','))
    {
        const size_t start = part.find_first_not_of(" \t");
        const size_t end_pos = part.find_last_not_of(" \t");
        if (start != std::string::npos)
        {
            parts.push_back(part.substr(start, end_pos - start + 1));
        }
    }
    return parts;
}

// Which layer of the generated Go API a parameter list is for. The public layer
// exposes idiomatic Go types ([]string for a C string table); the glue layer keeps
// the raw C ABI that the C wrapper actually reads.
enum class GoParamLayer
{
    Public,
    Glue,
};

struct GoParam
{
    std::string name;           // Go parameter name
    std::string go_type;        // Go type in class-file signature
    std::string cgo_expr;       // Expression to pass to the C call (used in glue body)
    std::string pre_call;       // Statement before call in class file
    std::string defer_call;     // Defer statement in class file
    bool needs_unsafe = false;  // Class file needs "unsafe" import for this param
    // Glue-layer overrides (empty strings → default to go_type / name)
    std::string glue_go_type;    // Type in glue function signature (empty → go_type)
    std::string glue_pass_expr;  // Expression in class body for glue call (empty → name)
    std::string glue_pre;        // Pre-call statement in glue body
    std::string glue_defer;      // Defer statement in glue body
    // Parameter that only exists in the glue call (e.g. the count of a TArrayString):
    // BuildGlueCall passes it in declaration order, public signatures skip it.
    bool signature_hidden = false;
};

// Capitalize first letter of a string
static std::string Capitalize(const std::string& text)
{
    if (text.empty())
    {
        return text;
    }
    std::string result = text;
    result[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[0])));
    return result;
}

// Rename a parameter that would shadow the emitted function's receiver argument
// or one of the locals the generated wrapper body declares.  `reserved_name` is
// "o" in class files and "self" in the cgo glue functions.
[[nodiscard]] static std::string ParamName(const std::string& name,
                                           const std::string& reserved_name)
{
    std::string result = RenameGoKeyword(name);
    // Wrapper bodies declare these locals, so a parameter with the same name
    // would redeclare it (`obj := ...`) and fail to compile in Go.
    const bool shadows_body_local = result == "obj" || result == "ptr" || result == "retPtr";
    if ((!reserved_name.empty() && result == reserved_name) || shadows_body_local)
    {
        result += "Value";
    }
    return result;
}

// Return the cgo scalar name for a single-indirection C pointer parameter:
// "const unsigned char*" -> "uchar". Returns an empty string when cgo has no
// scalar name for the element type (void*, or pointer-to-pointer); the caller
// then passes the Go unsafe.Pointer through unchanged.
[[nodiscard]] static std::string CgoScalarNameFor(const std::string& raw_type)
{
    const std::size_t begin = raw_type.find_first_not_of(" \t");
    if (begin == std::string::npos)
    {
        return {};
    }
    const std::size_t end = raw_type.find_last_not_of(" \t");
    std::string type = raw_type.substr(begin, end - begin + 1);

    // Only a single level of indirection is mapped; "char**" has no scalar name.
    if (!type.ends_with('*') || type.ends_with("**"))
    {
        return {};
    }
    type.pop_back();
    const std::size_t name_end = type.find_last_not_of(" \t");
    if (name_end == std::string::npos)
    {
        return {};
    }
    type.resize(name_end + 1);

    for (const std::string_view qualifier: { "const", "volatile" })
    {
        if (!type.starts_with(qualifier))
        {
            continue;
        }
        const std::size_t after = type.find_first_not_of(" \t", qualifier.size());
        if (after == std::string::npos)
        {
            return {};
        }
        type = type.substr(after);
    }

    if (type == "unsigned char")
    {
        return "uchar";
    }
    if (type == "signed char")
    {
        return "schar";
    }
    if (type == "char")
    {
        return "char";
    }
    if (type == "unsigned short" || type == "unsigned short int")
    {
        return "ushort";
    }
    if (type == "short" || type == "short int")
    {
        return "short";
    }
    if (type == "unsigned int" || type == "unsigned")
    {
        return "uint";
    }
    if (type == "int")
    {
        return "int";
    }
    // "unsigned long long" must be tested before "unsigned long".
    if (type == "unsigned long long" || type == "unsigned long long int")
    {
        return "ulonglong";
    }
    if (type == "unsigned long" || type == "unsigned long int")
    {
        return "ulong";
    }
    if (type == "long long" || type == "long long int")
    {
        return "longlong";
    }
    if (type == "long" || type == "long int")
    {
        return "long";
    }
    if (type == "double")
    {
        return "double";
    }
    if (type == "float")
    {
        return "float";
    }
    if (type == "size_t")
    {
        return "size_t";
    }
    if (type == "time_t")
    {
        return "time_t";
    }
    if (type == "intptr_t")
    {
        return "intptr_t";
    }
    if (type == "uintptr_t")
    {
        return "uintptr_t";
    }
    if (type == "TChar")
    {
        return "char";
    }
    if (type == "TBool" || type == "TBoolInt")
    {
        return "int";
    }
    if (type == "TUInt8")
    {
        return "uchar";
    }
    if (type == "TUInt16")
    {
        return "uint16_t";
    }
    if (type == "TUInt32" || type == "TUInt")
    {
        return "uint32_t";
    }
    if (type == "TInt64")
    {
        return "longlong";
    }
    if (type == "TIntPtr")
    {
        return "intptr_t";
    }
    if (type == "int8_t")
    {
        return "int8_t";
    }
    if (type == "uint8_t")
    {
        return "uint8_t";
    }
    if (type == "int16_t")
    {
        return "int16_t";
    }
    if (type == "uint16_t")
    {
        return "uint16_t";
    }
    if (type == "int32_t")
    {
        return "int32_t";
    }
    if (type == "uint32_t")
    {
        return "uint32_t";
    }
    if (type == "int64_t")
    {
        return "int64_t";
    }
    if (type == "uint64_t")
    {
        return "uint64_t";
    }
    return {};
}

// CGo type of the pointee behind a scalar-pointer macro. The wrapper accepts a bare
// unsafe.Pointer, so the generated call casts it to the type the C prototype expects.
[[nodiscard]] static std::string GoScalarPointerCType(const std::string& c_type)
{
    if (c_type == "long")
    {
        return "C.long";
    }
    if (c_type == "double")
    {
        return "C.double";
    }
    if (c_type == "unsigned")
    {
        return "C.uint";
    }
    if (c_type == "unsigned long")
    {
        return "C.ulong";
    }
    if (c_type == "size_t")
    {
        return "C.size_t";
    }
    if (c_type == "int64_t")
    {
        return "C.longlong";
    }
    if (c_type == "int")
    {
        return "C.int";
    }
    if (c_type == "TBool")
    {
        return "C.int";  // TBool is an int-sized C bool
    }
    return {};
}

// C reference to the pointee of the pointer parameter `raw_type` when it names a complete
// (non-opaque) struct, or an empty string when it does not. A complete struct is a real C type
// to cgo: the parameter is a struct pointer and a bare unsafe.Pointer does not convert. Opaque
// class pointers never take this path -- the FFI declares them void*, which cgo already maps to
// unsafe.Pointer.
//
// The reference is spelled the way the C prototype spells it (the typedef name, or
// `struct`/`union` plus the tag), never with cgo's internal `_Ctype_` prefix: the compiler
// rejects a literal `_Ctype_x` identifier in Go source with "may conflict with identifiers
// generated by cgo". `complete_structs` is ParsedFFI::complete_structs.
[[nodiscard]] static std::string CgoCompleteStructPointerType(
    const std::string& raw_type,
    const std::unordered_map<std::string, std::string>* complete_structs)
{
    if (complete_structs == nullptr || complete_structs->empty())
    {
        return {};
    }

    const std::size_t begin = raw_type.find_first_not_of(" \t");
    if (begin == std::string::npos)
    {
        return {};
    }
    const std::size_t end = raw_type.find_last_not_of(" \t");
    std::string pointee = raw_type.substr(begin, end - begin + 1);

    // Only a single level of indirection is mapped; "T**" keeps its pass-through form.
    if (!pointee.ends_with('*') || pointee.ends_with("**"))
    {
        return {};
    }
    pointee.pop_back();

    std::string tag_keyword;  // "struct"/"union" when written as `struct Tag*`, not a typedef
    std::string name;
    std::size_t cursor = 0;
    while (cursor < pointee.size())
    {
        const std::size_t token_end = pointee.find_first_of(" \t", cursor);
        const std::string token = pointee.substr(
            cursor, token_end == std::string::npos ? std::string::npos : token_end - cursor);
        if (token == "struct" || token == "union")
        {
            tag_keyword = token;
        }
        else if (!token.empty() && token != "const" && token != "volatile")
        {
            name = token;
        }
        if (token_end == std::string::npos)
        {
            break;
        }
        cursor = token_end + 1;
    }

    if (name.empty())
    {
        return {};
    }
    if (!tag_keyword.empty())
    {
        return "C." + tag_keyword + "_" + name;
    }
    if (!complete_structs->contains(name))
    {
        return {};
    }
    // A typedef reference is valid for a tagged and an untagged definition alike, which is why
    // the recorded tag itself is not needed here.
    return "C." + name;
}

// Convert one Param to one or more GoParams for the requested API layer.
static std::vector<GoParam>
    ConvertParam(const Param& param, const std::string& reserved_name = {},
                 GoParamLayer layer = GoParamLayer::Public,
                 const std::unordered_map<std::string, std::string>* complete_structs = nullptr)
{
    std::vector<GoParam> result;

    // TSelf is the receiver — skip in parameter list
    if (param.macro_name == "TSelf")
    {
        return result;
    }

    // Expanded geometry types: TPoint, TSize, TRect, TVector, etc.
    if (param.macro_name == "TPoint" || param.macro_name == "TSize" ||
        param.macro_name == "TRect" || param.macro_name == "TVector")
    {
        for (auto& field: SplitMacroArg(param.macro_arg))
        {
            const std::string n = ParamName(field, reserved_name);
            result.push_back({ n, "int", "C.int(" + n + ")", "", "", false });
        }
        return result;
    }

    if (param.macro_name == "TPointLong" || param.macro_name == "TSizeLong" ||
        param.macro_name == "TRectLong" || param.macro_name == "TVectorLong")
    {
        for (auto& field: SplitMacroArg(param.macro_arg))
        {
            const std::string n = ParamName(field, reserved_name);
            result.push_back({ n, "int", "C.long(" + n + ")", "", "", false });
        }
        return result;
    }

    if (param.macro_name == "TPointOut" || param.macro_name == "TSizeOut" ||
        param.macro_name == "TRectOut" || param.macro_name == "TVectorOut")
    {
        // Output int* geometry params — glue receives unsafe.Pointer, casts to (*C.int)
        // for C call
        for (auto& field: SplitMacroArg(param.macro_arg))
        {
            const std::string n = ParamName(field, reserved_name);
            result.push_back({ n, "unsafe.Pointer", "(*C.int)(" + n + ")", "", "", true });
        }
        return result;
    }

    if (param.macro_name == "TPointOutLong" || param.macro_name == "TSizeOutLong")
    {
        // Output long* geometry params — glue receives unsafe.Pointer, casts to (*C.long)
        // for the C call
        for (auto& field: SplitMacroArg(param.macro_arg))
        {
            const std::string n = ParamName(field, reserved_name);
            result.push_back({ n, "unsafe.Pointer", "(*C.long)(" + n + ")", "", "", true });
        }
        return result;
    }

    if (param.macro_name == "TPointOutVoid" || param.macro_name == "TSizeOutVoid" ||
        param.macro_name == "TRectOutVoid" || param.macro_name == "TVectorOutVoid")
    {
        // Output void* geometry params — unsafe.Pointer passes through as-is
        for (auto& field: SplitMacroArg(param.macro_arg))
        {
            const std::string n = ParamName(field, reserved_name);
            result.push_back({ n, "unsafe.Pointer", n, "", "", true });
        }
        return result;
    }

    if (param.macro_name == "TSizeOutDouble")
    {
        // Output double* geometry params — cast to (*C.double) for C call
        for (auto& field: SplitMacroArg(param.macro_arg))
        {
            const std::string n = ParamName(field, reserved_name);
            result.push_back({ n, "unsafe.Pointer", "(*C.double)(" + n + ")", "", "", true });
        }
        return result;
    }

    if (param.macro_name == "TColorRGB")
    {
        for (auto& field: SplitMacroArg(param.macro_arg))
        {
            const std::string n = ParamName(field, reserved_name);
            result.push_back({ n, "int", "C.uchar(" + n + ")", "", "", false });
        }
        return result;
    }

    // Array types: expand to count + pointer
    if (param.macro_name == "TArrayString")
    {
        // The C ABI is `int n, char** p` (TString* = char**). The public layer hides the
        // count behind a Go []string marshalled by wxStringTable: exposing the raw
        // pointer would let a caller pass a pointer to a single string, which the C
        // wrapper reads as a pointer table (silent memory corruption).
        const std::vector<std::string> names = SplitMacroArg(param.macro_arg);
        if (names.size() < 2)
        {
            ReportDiagnostic(DiagnosticSeverity::warning, "TArrayString macro_arg '" +
                                                              param.macro_arg +
                                                              "' has fewer than 2 components");
            return result;
        }
        const std::string count_name = ParamName(names[0], reserved_name);
        const std::string data_name = ParamName(names[1], reserved_name);

        if (layer == GoParamLayer::Glue)
        {
            result.push_back({ count_name, "int", "C.int(" + count_name + ")", "", "", false });
            result.push_back(
                { data_name, "unsafe.Pointer", "(**C.char)(" + data_name + ")", "", "", true });
            return result;
        }

        // Public layer. The hidden count comes first so the glue call keeps the C
        // argument order (count, data).
        GoParam count_param;
        count_param.name = count_name;
        count_param.go_type = "int";
        count_param.glue_pass_expr = "len(" + data_name + ")";
        count_param.signature_hidden = true;
        result.push_back(std::move(count_param));

        // Locals derived from the data name. ParamName has already renamed anything
        // that would shadow a wrapper body local (ptr/obj/retPtr/self/o), so these
        // cannot collide with the generated body.
        const std::string table_var = data_name + "Ptr";
        const std::string release_var = "release" + Capitalize(data_name);
        GoParam data_param;
        data_param.name = data_name;
        data_param.go_type = "[]string";
        data_param.pre_call =
            table_var + ", " + release_var + " := wxStringTable(" + data_name + ")";
        data_param.defer_call = "defer " + release_var + "()";
        data_param.glue_pass_expr = table_var;
        data_param.needs_unsafe = false;  // the public signature is a plain []string
        result.push_back(std::move(data_param));
        return result;
    }

    if (param.macro_name == "TArrayInt" || param.macro_name == "TArrayIntPtr")
    {
        // int n, int* p  (or intptr_t* p)
        const std::vector<std::string> names = SplitMacroArg(param.macro_arg);
        if (names.size() >= 2)
        {
            const std::string first_name = ParamName(names[0], reserved_name);
            const std::string second_name = ParamName(names[1], reserved_name);
            result.push_back({ first_name, "int", "C.int(" + first_name + ")", "", "", false });
            const std::string second_cast = param.macro_name == "TArrayIntPtr" ?
                                                "(*C.intptr_t)(" + second_name + ")" :
                                                "(*C.int)(" + second_name + ")";
            result.push_back({ second_name, "unsafe.Pointer", second_cast, "", "", true });
        }
        else
        {
            ReportDiagnostic(DiagnosticSeverity::warning, "TArrayInt macro_arg '" +
                                                              param.macro_arg +
                                                              "' has fewer than 2 components");
        }
        return result;
    }

    if (param.macro_name == "TByteString" || param.macro_name == "TByteStringLazy")
    {
        // TByteData* d, int n  =  char** d, int n  (args are REVERSED vs TArrayString)
        const std::vector<std::string> names = SplitMacroArg(param.macro_arg);
        if (names.size() >= 2)
        {
            const std::string first_name = ParamName(names[0], reserved_name);   // data pointer
            const std::string second_name = ParamName(names[1], reserved_name);  // length
            result.push_back(
                { first_name, "unsafe.Pointer", "(**C.char)(" + first_name + ")", "", "", true });
            result.push_back({ second_name, "int", "C.int(" + second_name + ")", "", "", false });
        }
        else
        {
            ReportDiagnostic(DiagnosticSeverity::warning, "TByteString macro_arg '" +
                                                              param.macro_arg +
                                                              "' has fewer than 2 components");
        }
        return result;
    }

    // Input array of object pointers: `TArrayObject(n, tp, p)` is `int n, TClass(tp)* p`,
    // i.e. a count plus a table of object pointers the caller keeps alive.  cgo maps the
    // `void**` table to *unsafe.Pointer, so both layers pass the raw pointer through (the
    // same shape as TArrayObjectOutVoid below).
    if (param.macro_name == "TArrayObject")
    {
        const std::vector<std::string> names = SplitMacroArg(param.macro_arg);
        if (names.size() < 3)
        {
            ReportDiagnostic(DiagnosticSeverity::warning, "TArrayObject macro_arg '" +
                                                              param.macro_arg +
                                                              "' has fewer than 3 components");
            return result;
        }
        const std::string count_name = ParamName(names[0], reserved_name);
        const std::string data_name = ParamName(names[2], reserved_name);

        if (layer == GoParamLayer::Glue)
        {
            result.push_back({ count_name, "int", "C.int(" + count_name + ")", "", "", false });
            result.push_back({ data_name, "unsafe.Pointer", "(*unsafe.Pointer)(" + data_name + ")",
                               "", "", true });
            return result;
        }

        result.push_back({ count_name, "int", "", "", "", false });
        result.push_back({ data_name, "unsafe.Pointer", "", "", "", true });
        return result;
    }

    // TArrayObjectOutVoid(tp) is `void*` (kwx_types.h), which cgo already represents as
    // unsafe.Pointer, so the glue body passes the parameter through unchanged. A
    // *unsafe.Pointer conversion would target void**, which this macro never declares.
    if (param.macro_name == "TArrayObjectOutVoid")
    {
        const std::string name =
            ParamName(param.param_name.empty() ? "arr" : param.param_name, reserved_name);
        result.push_back({ name, "unsafe.Pointer", name, "", "", true });
        return result;
    }

    // Scalar value passed through a pointer: the caller owns the storage.
    if (ScalarPointerInfo scalar_pointer; LookupScalarPointer(param, scalar_pointer))
    {
        const std::string name =
            ParamName(param.param_name.empty() ? "arg" : param.param_name, reserved_name);
        const std::string cgo_ptr_type = GoScalarPointerCType(scalar_pointer.c_type);
        if (cgo_ptr_type.empty())
        {
            ReportDiagnostic(DiagnosticSeverity::warning,
                             "unmapped scalar pointer type '" + scalar_pointer.c_type +
                                 "' for parameter '" + name + "' — passed as unsafe.Pointer");
            result.push_back({ name, "unsafe.Pointer", name, "", "", true });
            return result;
        }
        result.push_back(
            { name, "unsafe.Pointer", "(*" + cgo_ptr_type + ")(" + name + ")", "", "", true });
        return result;
    }

    // Single parameter
    GoParam go_param;
    go_param.name = ParamName(param.param_name.empty() ? "arg" : param.param_name, reserved_name);

    if (IsWxStringInputParam(param))
    {
        // wxString parameter: class file bridges Go string → NewWxString,
        // glue function receives the raw pointer directly.
        const std::string wx_var = "wx" + Capitalize(go_param.name);
        go_param.go_type = "string";
        go_param.pre_call = wx_var + " := NewWxString(" + go_param.name + ")";
        go_param.defer_call = "defer " + wx_var + ".Free()";
        go_param.cgo_expr = go_param.name;  // glue body: pass param name (unsafe.Pointer)
        go_param.needs_unsafe = false;
        go_param.glue_go_type = "unsafe.Pointer";
        go_param.glue_pass_expr = wx_var + ".Ptr()";
    }
    else if (IsWxStringOutParam(param))
    {
        // TClassOut(wxString): the callee writes into the caller's wxString.  Exposing the
        // WxString wrapper (rather than unsafe.Pointer) keeps the caller's ownership explicit:
        // it allocates one with NewWxString, passes it here, reads the text back with
        // WxStringToGo(ws.Ptr()) and frees it with Free().  No temporary is created and the
        // generated code never frees the buffer, so the value the callee wrote survives
        // (wxSecretStore_Load's username, wxSecretStore_IsOkWithError's text).
        go_param.go_type = "*WxString";
        go_param.needs_unsafe = false;
        go_param.cgo_expr = go_param.name;  // glue body: the raw pointer, unchanged
        go_param.glue_go_type = "unsafe.Pointer";
        go_param.glue_pass_expr = go_param.name + ".Ptr()";
    }
    else if (param.macro_name == "TClass" || param.macro_name == "TClassRef")
    {
        // A client-data object is the one class parameter the public layer passes as its wrapper
        // instead of the raw pointer: the caller has an object it created and needs its value and
        // ownership state, which a bare unsafe.Pointer cannot carry.  The glue layer keeps
        // unsafe.Pointer because the C wrapper declares void*.  See IsClientDataObjectClass() in
        // lang_common.h for why the family is this narrow.
        if (param.macro_name == "TClass" && layer == GoParamLayer::Public &&
            IsClientDataObjectClass(param.macro_arg))
        {
            go_param.go_type = "*" + StripPrefix(param.macro_arg);
            go_param.glue_go_type = "unsafe.Pointer";
            // clientDataPtr() (helpers_gen.go) accepts a nil wrapper, which is meaningful:
            // SetClientObject(index, nil) detaches the object attached to that item.
            go_param.glue_pass_expr = "clientDataPtr(" + go_param.name + ")";
            go_param.needs_unsafe = false;
        }
        else
        {
            go_param.go_type = "unsafe.Pointer";
            go_param.needs_unsafe = true;
            // TClass(Foo) * means void** — CGo sees *unsafe.Pointer, must cast
            if (!param.raw_type.empty() && param.raw_type.back() == '*')
            {
                go_param.cgo_expr = "(*unsafe.Pointer)(" + go_param.name + ")";
            }
            else
            {
                go_param.cgo_expr = go_param.name;
            }
        }
    }
    else if (param.macro_name == "TBool" || param.raw_type == "TBool")
    {
        go_param.go_type = "bool";
        go_param.cgo_expr = "boolToInt(" + go_param.name + ")";
    }
    else if (param.raw_type == "TBoolInt")
    {
        go_param.go_type = "int";
        go_param.cgo_expr = "C.int(" + go_param.name + ")";
    }
    else if (param.raw_type == "TBool*")
    {
        // Output bool pointer — pass as unsafe.Pointer, cast to *C.int
        go_param.go_type = "unsafe.Pointer";
        go_param.cgo_expr = "(*C.int)(" + go_param.name + ")";
        go_param.needs_unsafe = true;
    }
    else if (param.macro_name == "TClosureFun" || param.raw_type == "TClosureFun")
    {
        go_param.go_type = "unsafe.Pointer";
        go_param.cgo_expr = go_param.name;
        go_param.needs_unsafe = true;
    }
    else if (param.raw_type == "TStringVoid" || param.macro_name == "TStringVoid")
    {
        go_param.go_type = "unsafe.Pointer";
        go_param.cgo_expr = go_param.name;
        go_param.needs_unsafe = true;
    }
    else if (param.raw_type == "TByteStringOut" || param.raw_type == "TByteStringLazyOut")
    {
        // TByteData = char* — C function takes char*, must cast from unsafe.Pointer
        go_param.go_type = "unsafe.Pointer";
        go_param.cgo_expr = "(*C.char)(" + go_param.name + ")";
        go_param.needs_unsafe = true;
    }
    else if (param.raw_type == "TArrayIntOutVoid" || param.raw_type == "TArrayIntPtrOutVoid" ||
             param.raw_type == "TArrayStringOutVoid")
    {
        go_param.go_type = "unsafe.Pointer";
        go_param.cgo_expr = go_param.name;
        go_param.needs_unsafe = true;
    }
    else if (param.raw_type == "TChar")
    {
        go_param.go_type = "byte";
        go_param.cgo_expr = "C.char(" + go_param.name + ")";
    }
    else if (param.raw_type == "TUInt8")
    {
        go_param.go_type = "uint8";
        go_param.cgo_expr = "C.uchar(" + go_param.name + ")";
    }
    else if (param.raw_type == "TUInt16")
    {
        go_param.go_type = "uint16";
        go_param.cgo_expr = "C.uint16_t(" + go_param.name + ")";
    }
    else if (param.raw_type == "TUInt32" || param.raw_type == "TUInt")
    {
        go_param.go_type = "uint32";
        go_param.cgo_expr = "C.uint32_t(" + go_param.name + ")";
    }
    else if (param.raw_type == "TIntPtr")
    {
        go_param.go_type = "int64";
        go_param.cgo_expr = "C.intptr_t(" + go_param.name + ")";
    }
    else if (param.raw_type == "unsigned char")
    {
        go_param.go_type = "byte";
        go_param.cgo_expr = "C.uchar(" + go_param.name + ")";
    }
    else if (param.raw_type == "signed char")
    {
        go_param.go_type = "int8";
        go_param.cgo_expr = "C.schar(" + go_param.name + ")";
    }
    else if (param.raw_type == "char")
    {
        go_param.go_type = "byte";
        go_param.cgo_expr = "C.char(" + go_param.name + ")";
    }
    else if (param.raw_type == "void**")
    {
        // void** is represented by *unsafe.Pointer in cgo.
        go_param.go_type = "unsafe.Pointer";
        go_param.cgo_expr = "(*unsafe.Pointer)(" + go_param.name + ")";
        go_param.needs_unsafe = true;
    }
    else if (param.raw_type == "intptr_t")
    {
        go_param.go_type = "int64";
        go_param.cgo_expr = "C.intptr_t(" + go_param.name + ")";
    }
    else if (param.raw_type == "TString")
    {
        // char* input: glue function handles C.CString conversion internally.
        go_param.go_type = "string";
        const std::string cstr_var = "c" + Capitalize(go_param.name);
        go_param.cgo_expr = cstr_var;
        go_param.needs_unsafe = false;  // class file just passes a Go string
        go_param.glue_pre = cstr_var + " := C.CString(" + go_param.name + ")";
        go_param.glue_defer = "defer C.free(unsafe.Pointer(" + cstr_var + "))";
    }
    else if (param.raw_type == "TStringOut")
    {
        // char* output buffer: pass as unsafe.Pointer
        go_param.go_type = "unsafe.Pointer";
        go_param.cgo_expr = "(*C.char)(" + go_param.name + ")";
        go_param.needs_unsafe = true;
    }
    else if (param.raw_type == "TBytesIn" || param.raw_type == "TBytesOut" ||
             param.raw_type == "TByteOut")
    {
        go_param.go_type = "unsafe.Pointer";
        go_param.cgo_expr = "(*C.uchar)(" + go_param.name + ")";
        go_param.needs_unsafe = true;
    }
    else if (param.raw_type == "TCharOut")
    {
        go_param.go_type = "unsafe.Pointer";
        go_param.cgo_expr = "(*C.char)(" + go_param.name + ")";
        go_param.needs_unsafe = true;
    }
    else if (param.raw_type == "TIntArrayIn" || param.raw_type == "TIntArrayOut" ||
             param.raw_type == "TIntIn" || param.raw_type == "TBoolIn")
    {
        go_param.go_type = "unsafe.Pointer";
        go_param.cgo_expr = "(*C.int)(" + go_param.name + ")";
        go_param.needs_unsafe = true;
    }
    else if (param.raw_type == "TDoubleArrayOut")
    {
        go_param.go_type = "unsafe.Pointer";
        go_param.cgo_expr = "(*C.double)(" + go_param.name + ")";
        go_param.needs_unsafe = true;
    }
    else if (param.raw_type == "TCookie")
    {
        go_param.go_type = "unsafe.Pointer";
        go_param.cgo_expr = "(*unsafe.Pointer)(" + go_param.name + ")";
        go_param.needs_unsafe = true;
    }
    else
    {
        // Plain C types
        const std::string raw_type = param.raw_type;
        if (raw_type.empty() || raw_type == "int")
        {
            go_param.go_type = "int";
            go_param.cgo_expr = "C.int(" + go_param.name + ")";
        }
        else if (raw_type == "long")
        {
            go_param.go_type = "int";
            go_param.cgo_expr = "C.long(" + go_param.name + ")";
        }
        else if (raw_type == "unsigned" || raw_type == "unsigned int")
        {
            go_param.go_type = "uint";
            go_param.cgo_expr = "C.uint(" + go_param.name + ")";
        }
        else if (raw_type == "unsigned long")
        {
            go_param.go_type = "uint";
            go_param.cgo_expr = "C.ulong(" + go_param.name + ")";
        }
        else if (raw_type == "unsigned short")
        {
            go_param.go_type = "uint16";
            go_param.cgo_expr = "C.ushort(" + go_param.name + ")";
        }
        else if (raw_type == "wxUIntPtr")
        {
            go_param.go_type = "uintptr";
            go_param.cgo_expr = "C.uintptr_t(" + go_param.name + ")";
        }
        else if (raw_type == "uintptr_t")
        {
            go_param.go_type = "uintptr";
            go_param.cgo_expr = "C.uintptr_t(" + go_param.name + ")";
        }
        else if (raw_type == "TArrayLen" || raw_type == "TStringLen" ||
                 raw_type == "TByteStringLen")
        {
            // Array length: the C wrapper declares it as int, so both layers use C.int.
            go_param.go_type = "int";
            go_param.cgo_expr = "C.int(" + go_param.name + ")";
        }
        else if (raw_type == "double")
        {
            go_param.go_type = "float64";
            go_param.cgo_expr = "C.double(" + go_param.name + ")";
        }
        else if (raw_type == "float")
        {
            go_param.go_type = "float32";
            go_param.cgo_expr = "C.float(" + go_param.name + ")";
        }
        else if (raw_type == "size_t")
        {
            go_param.go_type = "int";
            go_param.cgo_expr = "C.size_t(" + go_param.name + ")";
        }
        else if (raw_type == "time_t")
        {
            go_param.go_type = "int64";
            go_param.cgo_expr = "C.time_t(" + go_param.name + ")";
        }
        else if (raw_type == "TInt64" || raw_type == "int64_t")
        {
            go_param.go_type = "int64";
            go_param.cgo_expr = "C.longlong(" + go_param.name + ")";
        }
        else if (raw_type == "uint64_t" || raw_type == "TUInt64")
        {
            go_param.go_type = "uint64";
            go_param.cgo_expr = "C.uint64_t(" + go_param.name + ")";
        }
        else if (raw_type == "ptrdiff_t")
        {
            go_param.go_type = "int64";
            go_param.cgo_expr = "C.ptrdiff_t(" + go_param.name + ")";
        }
        else if (raw_type == "TInt64*" || raw_type == "int64_t*" || raw_type == "const TInt64*" ||
                 raw_type == "const int64_t*")
        {
            go_param.go_type = "unsafe.Pointer";
            go_param.cgo_expr = "(*C.longlong)(" + go_param.name + ")";
            go_param.needs_unsafe = true;
        }
        else if (raw_type == "int*" || raw_type == "const int*")
        {
            go_param.go_type = "unsafe.Pointer";
            go_param.cgo_expr = "(*C.int)(" + go_param.name + ")";
            go_param.needs_unsafe = true;
        }
        else if (raw_type == "long*")
        {
            go_param.go_type = "unsafe.Pointer";
            go_param.cgo_expr = "(*C.long)(" + go_param.name + ")";
            go_param.needs_unsafe = true;
        }
        else if (raw_type == "double*")
        {
            go_param.go_type = "unsafe.Pointer";
            go_param.cgo_expr = "(*C.double)(" + go_param.name + ")";
            go_param.needs_unsafe = true;
        }
        else if (raw_type == "unsigned*")
        {
            go_param.go_type = "unsafe.Pointer";
            go_param.cgo_expr = "(*C.uint)(" + go_param.name + ")";
            go_param.needs_unsafe = true;
        }
        else if (raw_type.find('*') != std::string::npos)
        {
            // Pointer to a scalar: cgo requires an exact pointer type, so the
            // unsafe.Pointer has to be cast. void* (and any element type without a
            // known cgo name) is already represented by unsafe.Pointer.
            go_param.go_type = "unsafe.Pointer";
            const std::string struct_pointer =
                CgoCompleteStructPointerType(raw_type, complete_structs);
            const std::string cgo_scalar = CgoScalarNameFor(raw_type);
            if (!struct_pointer.empty())
            {
                // A complete struct is a real C type to cgo: the parameter is a struct
                // pointer, so a bare unsafe.Pointer does not convert.
                go_param.cgo_expr =
                    "(*" + struct_pointer + ")(unsafe.Pointer(" + go_param.name + "))";
            }
            else if (cgo_scalar.empty())
            {
                go_param.cgo_expr = go_param.name;
            }
            else
            {
                go_param.cgo_expr = "(*C." + cgo_scalar + ")(" + go_param.name + ")";
            }
            go_param.needs_unsafe = true;
        }
        else
        {
            // A type that reaches this fallback is always an error: the emitted signature no
            // longer matches the model.
            ReportUnmappedScalarType("go", raw_type, go_param.name + " parameter");
            go_param.go_type = "int";
            go_param.cgo_expr = "C.int(" + go_param.name + ")";
        }
    }

    result.push_back(std::move(go_param));
    return result;
}

// True when the declaration returns a freshly created wrapped wx class
// (TClassOwned(tp)) that the Go caller owns and must free.
[[nodiscard]] static bool
    IsOwnedWrappedReturn(const FunctionDecl& func_decl,
                         const std::unordered_set<std::string>& wrapped_classes)
{
    return func_decl.returns_owned && !func_decl.return_arg.empty() &&
           wrapped_classes.contains(func_decl.return_arg);
}

// True when a TClass(wxString) return can be NULL, so the Go wrapper must report "not found"
// instead of handing the pointer to WxStringToGoAndFree.  wxGetEnvValue() returns NULL when the
// variable is unset (src/wx_utils.cpp), and an environment variable may legally hold the empty
// string, so a plain string cannot carry the "not found" state -- the wrapper returns
// (value, ok) instead.  Every other TClass(wxString) return documents the empty string as its
// absent value, so the NULL guard in cgo_WxStringToGoAndFree is enough for those.
// Extend this list only for an export whose NULL result differs from an empty value.
[[nodiscard]] static bool IsNullableWxStringReturn(const FunctionDecl& func_decl)
{
    static constexpr std::string_view NULLABLE_WXSTRING_EXPORTS[] = { "wxGetEnvValue" };
    if (func_decl.return_macro != "TClass" || func_decl.return_arg != "wxString")
    {
        return false;
    }
    // Free functions parsed from the constants header leave c_func_name empty, so the symbol
    // has to come from CFuncName rather than read straight out of c_func_name.
    const std::string c_name = CFuncName(func_decl);
    for (const std::string_view name: NULLABLE_WXSTRING_EXPORTS)
    {
        if (c_name == name)
        {
            return true;
        }
    }
    return false;
}

// Get Go return type string for a function declaration.
static std::string GoReturnType(const FunctionDecl& func_decl, const std::string& go_class_name,
                                const std::unordered_set<std::string>& wrapped_classes,
                                const std::string& context = {})
{
    // True constructors (no self param) return *ClassName.  A classless declaration (a free
    // function marked is_constructor) has no wrapper type to name, so fall through to the
    // declared return type instead of emitting a bare "*".
    if (func_decl.is_constructor && !func_decl.has_self && func_decl.return_type != "TBool" &&
        !go_class_name.empty())
    {
        return "*" + go_class_name;
    }
    if (func_decl.is_constructor && !func_decl.has_self && go_class_name.empty())
    {
        ReportDiagnostic(DiagnosticSeverity::warning,
                         "constructor-shaped free function '" + CFuncName(func_decl) +
                             "' has no wrapper class — using its declared return type");
    }

    if (func_decl.return_type == "void" || func_decl.return_type.empty())
    {
        return "";
    }

    // TClass(wxString) that can be NULL → (value, ok), so "not found" survives the trip.
    if (IsNullableWxStringReturn(func_decl))
    {
        return "(string, bool)";
    }

    // TClass(wxString) → string
    if (func_decl.return_macro == "TClass" && func_decl.return_arg == "wxString")
    {
        return "string";
    }

    // TClass(wxSize|wxPoint|wxRect) → owning Go value types
    if (func_decl.return_macro == "TClass")
    {
        if (func_decl.return_arg == "wxSize")
        {
            return "Size";
        }
        if (func_decl.return_arg == "wxPoint")
        {
            return "Point";
        }
        if (func_decl.return_arg == "wxRect")
        {
            return "Rect";
        }
    }

    // TClassOwned(wxFoo) → owning Go wrapper (*Foo)
    if (IsOwnedWrappedReturn(func_decl, wrapped_classes))
    {
        return "*" + StripPrefix(func_decl.return_arg);
    }

    // TClass(client-data class) → borrowed wrapper.  The object belongs to the control, menu or
    // event that handed it back, so the wrapper must not own it: Delete() stays a no-op and the
    // port never frees an object wxWidgets destroys itself.
    if (func_decl.return_macro == "TClass" && IsClientDataObjectClass(func_decl.return_arg))
    {
        return "*" + StripPrefix(func_decl.return_arg);
    }

    // TClass(wxFoo) → unsafe.Pointer
    if (func_decl.return_macro == "TClass" || func_decl.return_macro == "TSelf")
    {
        return "unsafe.Pointer";
    }

    // String return types
    if (func_decl.return_type == "TString" || func_decl.return_type == "TStringOut")
    {
        return "string";
    }
    if (func_decl.return_type == "TChar")
    {
        return "byte";
    }

    if (func_decl.return_type == "TBool")
    {
        return "bool";
    }
    if (func_decl.return_type == "TInt64" || func_decl.return_type == "int64_t")
    {
        return "int64";
    }
    if (func_decl.return_type == "int" || func_decl.return_type == "long" ||
        func_decl.return_type == "TArrayLen" || func_decl.return_type == "TStringLen" ||
        func_decl.return_type == "TByteStringLen" || func_decl.return_type == "size_t" ||
        func_decl.return_type == "time_t")
    {
        return "int";
    }
    if (func_decl.return_type == "unsigned" || func_decl.return_type == "unsigned int" ||
        func_decl.return_type == "unsigned long")
    {
        return "uint";
    }
    if (func_decl.return_type == "wxUIntPtr")
    {
        return "uintptr";
    }
    if (func_decl.return_type == "uintptr_t")
    {
        return "uintptr";
    }
    if (func_decl.return_type == "double")
    {
        return "float64";
    }
    if (func_decl.return_type == "float")
    {
        return "float32";
    }
    if (func_decl.return_type == "TUInt8")
    {
        return "uint8";
    }
    if (func_decl.return_type == "TUInt16")
    {
        return "uint16";
    }
    if (func_decl.return_type == "TUInt32" || func_decl.return_type == "TUInt")
    {
        return "uint32";
    }
    if (func_decl.return_type == "unsigned short")
    {
        return "uint16";
    }
    if (func_decl.return_type == "unsigned char")
    {
        return "uint8";
    }
    if (func_decl.return_type == "signed char" || func_decl.return_type == "int8_t")
    {
        return "int8";
    }
    if (func_decl.return_type == "int16_t")
    {
        return "int16";
    }
    if (func_decl.return_type == "int32_t")
    {
        return "int32";
    }
    if (func_decl.return_type == "intptr_t" || func_decl.return_type == "TIntPtr")
    {
        return "int64";
    }
    if (func_decl.return_type == "char")
    {
        return "byte";
    }
    if (func_decl.return_type == "uint64_t" || func_decl.return_type == "TUInt64")
    {
        return "uint64";
    }
    if (func_decl.return_type == "ptrdiff_t")
    {
        return "int64";
    }
    if (func_decl.return_type == "void*")
    {
        return "unsafe.Pointer";
    }

    // Type information is lost, but the call is still valid: report it rather than let the run
    // look clean while the emitted signature is degraded.
    if (func_decl.return_type.find('*') != std::string::npos)
    {
        // A pointer to a known C scalar (TChar*, const int*, double*) is fully represented by
        // unsafe.Pointer: cgo has no Go slice type for a raw C buffer, and the declaration
        // carries no element count.  Only a pointer whose element type cannot be named is a
        // genuine type gap worth reporting.
        if (!CgoScalarNameFor(func_decl.return_type).empty())
        {
            return "unsafe.Pointer";
        }
        ReportDiagnostic(DiagnosticSeverity::warning,
                         "unknown pointer return type '" + func_decl.return_type + "' for " +
                             CFuncName(func_decl) + " — emitted as unsafe.Pointer");
        return "unsafe.Pointer";
    }

    ReportUnmappedScalarType("go", func_decl.return_type,
                             context.empty() ? CFuncName(func_decl) : context);
    return "int";
}

// Go converter for heap-allocated value-class returns. The C wrapper hands back a
// new wxSize/wxPoint/wxRect, so the converter copies the fields and frees it.
// Returns an empty string for every other return type.
[[nodiscard]] static std::string ValueClassFromPtrConverter(const FunctionDecl& func_decl)
{
    if (func_decl.return_macro != "TClass")
    {
        return "";
    }
    if (func_decl.return_arg == "wxSize")
    {
        return "sizeFromPtr";
    }
    if (func_decl.return_arg == "wxPoint")
    {
        return "pointFromPtr";
    }
    if (func_decl.return_arg == "wxRect")
    {
        return "rectFromPtr";
    }
    return "";
}

// Check if a return type needs the "unsafe" import
[[nodiscard]] static bool ReturnNeedsUnsafe(const FunctionDecl& func_decl,
                                            const std::unordered_set<std::string>& wrapped_classes)
{
    // TClass(wxString) → Go "string", not unsafe.Pointer
    if (func_decl.return_macro == "TClass" && func_decl.return_arg == "wxString")
    {
        return false;
    }
    // TClass(wxSize|wxPoint|wxRect) → Go value type, no unsafe.Pointer in the signature
    if (func_decl.return_macro == "TClass" &&
        (func_decl.return_arg == "wxSize" || func_decl.return_arg == "wxPoint" ||
         func_decl.return_arg == "wxRect"))
    {
        return false;
    }
    // TClassOwned(wxFoo) → owning Go wrapper; the glue still returns
    // unsafe.Pointer, but the inferred local never names the package.
    if (IsOwnedWrappedReturn(func_decl, wrapped_classes))
    {
        return false;
    }
    // TClass(client-data class) → borrowed wrapper type: the signature names the type, not
    // unsafe.Pointer.
    if (func_decl.return_macro == "TClass" && IsClientDataObjectClass(func_decl.return_arg))
    {
        return false;
    }
    if (func_decl.return_macro == "TClass" || func_decl.return_macro == "TSelf")
    {
        return true;
    }
    if (func_decl.return_type == "void*")
    {
        return true;
    }
    if (func_decl.return_type.find('*') != std::string::npos)
    {
        return true;
    }
    return false;
}

// Check if a single free function needs the "unsafe" import
[[nodiscard]] static bool
    FunctionNeedsUnsafe(const FunctionDecl& func_decl,
                        const std::unordered_set<std::string>& wrapped_classes)
{
    if (ReturnNeedsUnsafe(func_decl, wrapped_classes))
    {
        return true;
    }
    for (const auto& param: func_decl.params)
    {
        const std::vector<GoParam> go_params = ConvertParam(param);
        for (const auto& go_param: go_params)
        {
            if (go_param.needs_unsafe)
            {
                return true;
            }
        }
    }
    return false;
}

// Build call expression to a cgo_ glue function from a class file.
// Returns cgo_wxClassName_MethodName(passthrough_args...).
static std::string BuildGlueCall(const FunctionDecl& func_decl, const std::string& receiver_expr,
                                 const std::vector<std::vector<GoParam>>& param_groups)
{
    const std::string c_name = CFuncName(func_decl);
    std::string call = "cgo_" + c_name + "(";
    bool first = true;

    // A TSelf receiver or a mixin's TClass(OwnClass) receiver is passed first.
    if (func_decl.has_self || IsPseudoSelf(func_decl))
    {
        call += receiver_expr;
        first = false;
    }

    for (const auto& group: param_groups)
    {
        for (const auto& go_param: group)
        {
            if (!first)
            {
                call += ", ";
            }
            call += go_param.glue_pass_expr.empty() ? go_param.name : go_param.glue_pass_expr;
            first = false;
        }
    }

    call += ")";
    return call;
}

// Get the Go return type for a glue function.
// Differs from GoReturnType: constructors and string returns use unsafe.Pointer.
static std::string GlueReturnType(const FunctionDecl& func_decl)
{
    if (func_decl.is_constructor && !func_decl.has_self && func_decl.return_type != "TBool")
    {
        return "unsafe.Pointer";
    }

    if (func_decl.return_type == "void" || func_decl.return_type.empty())
    {
        return "";
    }

    if (func_decl.return_macro == "TClass" || func_decl.return_macro == "TSelf")
    {
        return "unsafe.Pointer";
    }

    if (func_decl.return_type == "TString" || func_decl.return_type == "TStringOut")
    {
        return "unsafe.Pointer";
    }
    if (func_decl.return_type == "TChar")
    {
        return "byte";
    }

    if (func_decl.return_type == "TBool")
    {
        return "bool";
    }
    if (func_decl.return_type == "TInt64" || func_decl.return_type == "int64_t")
    {
        return "int64";
    }
    if (func_decl.return_type == "int" || func_decl.return_type == "long" ||
        func_decl.return_type == "TArrayLen" || func_decl.return_type == "TStringLen" ||
        func_decl.return_type == "TByteStringLen" || func_decl.return_type == "size_t" ||
        func_decl.return_type == "time_t")
    {
        return "int";
    }
    if (func_decl.return_type == "unsigned" || func_decl.return_type == "unsigned int" ||
        func_decl.return_type == "unsigned long")
    {
        return "uint";
    }
    if (func_decl.return_type == "wxUIntPtr")
    {
        return "uintptr";
    }
    if (func_decl.return_type == "uintptr_t")
    {
        return "uintptr";
    }
    if (func_decl.return_type == "double")
    {
        return "float64";
    }
    if (func_decl.return_type == "float")
    {
        return "float32";
    }
    if (func_decl.return_type == "TUInt8")
    {
        return "uint8";
    }
    if (func_decl.return_type == "TUInt16")
    {
        return "uint16";
    }
    if (func_decl.return_type == "TUInt32" || func_decl.return_type == "TUInt")
    {
        return "uint32";
    }
    if (func_decl.return_type == "unsigned short")
    {
        return "uint16";
    }
    if (func_decl.return_type == "unsigned char")
    {
        return "uint8";
    }
    if (func_decl.return_type == "signed char" || func_decl.return_type == "int8_t")
    {
        return "int8";
    }
    if (func_decl.return_type == "int16_t")
    {
        return "int16";
    }
    if (func_decl.return_type == "int32_t")
    {
        return "int32";
    }
    if (func_decl.return_type == "intptr_t" || func_decl.return_type == "TIntPtr")
    {
        return "int64";
    }
    if (func_decl.return_type == "void*")
    {
        return "unsafe.Pointer";
    }
    if (func_decl.return_type.find('*') != std::string::npos)
    {
        return "unsafe.Pointer";
    }
    return "int";
}

// Wrap a C call expression with the appropriate Go return-type conversion.
static std::string GlueReturnExpr(const std::string& ret_type, const std::string& c_call_expr)
{
    if (ret_type.empty())
    {
        return c_call_expr;
    }
    if (ret_type == "bool")
    {
        return c_call_expr + " != 0";
    }
    if (ret_type == "unsafe.Pointer")
    {
        return "unsafe.Pointer(" + c_call_expr + ")";
    }
    // int, uint, float64, float32, uint8, uintptr — wrap with Go type cast
    return ret_type + "(" + c_call_expr + ")";
}

// Emit a single cgo_ glue function for a class method/constructor/destructor.
static void EmitGlueFunction(std::ostream& output, const FunctionDecl& func_decl,
                             const std::unordered_map<std::string, std::string>& complete_structs)
{
    const std::string c_name = CFuncName(func_decl);
    const std::string glue_ret = GlueReturnType(func_decl);

    output << "func cgo_" << c_name << "(";

    bool first_param = true;
    std::vector<std::string> c_call_args;
    std::vector<std::string> pre_lines;
    std::vector<std::string> defer_lines;

    // Self parameter (skipped by ConvertParam — handle explicitly). Mixin
    // methods declare their receiver as TClass(OwnClass) rather than TSelf.
    const bool pseudo_self = IsPseudoSelf(func_decl);
    if (func_decl.has_self || pseudo_self)
    {
        output << "self unsafe.Pointer";
        c_call_args.emplace_back("self");
        first_param = false;
    }

    bool first_tself = !pseudo_self;
    for (size_t param_index = 0; param_index < func_decl.params.size(); ++param_index)
    {
        const Param& param = func_decl.params[param_index];
        if (param_index == 0 && pseudo_self)
        {
            continue;  // receiver already emitted as 'self'
        }
        if (param.macro_name == "TSelf")
        {
            if (first_tself)
            {
                first_tself = false;
                continue;  // first TSelf handled as 'self' above
            }
            // Additional TSelf params (e.g. wxIcon_IsEqual second arg): emit as
            // unsafe.Pointer
            if (!first_param)
            {
                output << ", ";
            }
            const std::string name =
                ParamName(param.param_name.empty() ? "other" : param.param_name, "self");
            output << name << " unsafe.Pointer";
            c_call_args.push_back(name);
            first_param = false;
            continue;
        }
        for (const auto& go_param:
             ConvertParam(param, "self", GoParamLayer::Glue, &complete_structs))
        {
            if (!first_param)
            {
                output << ", ";
            }
            const std::string param_type =
                go_param.glue_go_type.empty() ? go_param.go_type : go_param.glue_go_type;
            output << go_param.name << " " << param_type;
            c_call_args.push_back(go_param.cgo_expr);
            if (!go_param.glue_pre.empty())
            {
                pre_lines.push_back(go_param.glue_pre);
            }
            if (!go_param.glue_defer.empty())
            {
                defer_lines.push_back(go_param.glue_defer);
            }
            first_param = false;
        }
    }

    output << ")";
    if (!glue_ret.empty())
    {
        output << " " << glue_ret;
    }
    output << " {\n";

    for (const auto& line: pre_lines)
    {
        output << "\t" << line << "\n";
    }
    for (const auto& line: defer_lines)
    {
        output << "\t" << line << "\n";
    }

    // Build C.<funcname>(args...) call
    std::string c_call = "C." + c_name + "(";
    for (size_t i = 0; i < c_call_args.size(); ++i)
    {
        if (i > 0)
        {
            c_call += ", ";
        }
        c_call += c_call_args[i];
    }
    c_call += ")";

    if (glue_ret.empty())
    {
        output << "\t" << c_call << "\n";
    }
    else
    {
        output << "\treturn " << GlueReturnExpr(glue_ret, c_call) << "\n";
    }

    output << "}\n\n";
}

// Build a disambiguated Go constructor name from the C method name.
// "Create" → "New" + goClassName, e.g. "NewBitmap"
// "CreateEmpty" → "New" + goClassName + "Empty", e.g. "NewBitmapEmpty"
// "CreateFromData" → "New" + goClassName + "FromData", e.g. "NewBitmapFromData"
static std::string GoConstructorName(const std::string& go_class_name,
                                     const std::string& method_name)
{
    constexpr std::string_view PREFIX = "Create";
    std::string suffix;
    if (method_name.size() > PREFIX.size() && method_name.starts_with(PREFIX))
    {
        suffix = method_name.substr(PREFIX.size());  // e.g., "Empty", "FromData", "Load"
    }
    // "Create" alone → empty suffix
    return "New" + go_class_name + suffix;
}

// Emit a constructor function: NewClassName(...) or NewClassNameSuffix(...)
static void EmitConstructor(std::ostream& output, const ClassInfo& /*class_info*/,
                            const FunctionDecl& func_decl, const std::string& go_class_name,
                            SurfaceRecorder* recorder = nullptr)
{
    // Collect Go params. A package-level constructor has no receiver: every parameter is a real
    // argument, including a TClass(OwnClass) copy/Clone source such as the `other` of
    // wxAffineMatrix2D_CreateCopy. The cgo glue takes that parameter as an operand, so dropping it
    // would leave the glue call one argument short.
    std::vector<std::vector<GoParam>> param_groups;
    for (const Param& param: func_decl.params)
    {
        if (param.macro_name == "TSelf")
        {
            continue;
        }
        param_groups.push_back(ConvertParam(param));
    }

    // Function signature — disambiguate overloaded Create* methods
    const std::string func_name = GoConstructorName(go_class_name, func_decl.method_name);
    output << "func " << func_name << "(";
    bool first = true;
    for (const auto& group: param_groups)
    {
        for (const auto& go_param: group)
        {
            if (go_param.signature_hidden)
            {
                continue;  // glue-only parameter (e.g. TArrayString count)
            }
            if (!first)
            {
                output << ", ";
            }
            output << go_param.name << " " << go_param.go_type;
            first = false;
        }
    }
    output << ") *" << go_class_name << " {\n";

    // Pre-call statements (e.g., NewWxString)
    for (const auto& group: param_groups)
    {
        for (const auto& go_param: group)
        {
            if (!go_param.pre_call.empty())
            {
                output << "\t" << go_param.pre_call << "\n";
            }
            if (!go_param.defer_call.empty())
            {
                output << "\t" << go_param.defer_call << "\n";
            }
        }
    }

    // Glue call
    const std::string glue_call = BuildGlueCall(func_decl, "", param_groups);
    output << "\tptr := " << glue_call << "\n";

    // Nil check
    output << "\tif ptr == nil {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";

    // Create and return Go object
    output << "\tobj := &" << go_class_name << "{}\n";
    output << "\tobj.SetPtr(ptr)\n";
    output << "\treturn obj\n";
    output << "}\n\n";

    if (recorder != nullptr)
    {
        SurfaceMethod record;
        record.name = func_name;
        record.kind = "function";
        for (const auto& group: param_groups)
        {
            for (const GoParam& go_param: group)
            {
                if (!go_param.signature_hidden)
                {
                    record.params.push_back(go_param.name + " " + go_param.go_type);
                }
            }
        }
        record.ret = "*" + go_class_name;
        record.anchor = "func " + func_name + "(";
        record.owned = true;
        recorder->AddCtor(go_class_name, std::move(record));
    }
}

// Emit a method: func (recv *ClassName) MethodName(...)
static void EmitMethod(std::ostream& output, const ClassInfo& /*class_info*/,
                       const FunctionDecl& func_decl, const std::string& go_class_name,
                       const std::unordered_set<std::string>& wrapped_classes,
                       const std::string& member_name, SurfaceRecorder* recorder = nullptr)
{
    const std::string recv(kReceiverVar);
    const std::string go_ret_type = GoReturnType(func_decl, go_class_name, wrapped_classes);

    // Collect non-self Go params; handle multiple TSelf (e.g. wxIcon_IsEqual)
    const bool pseudo_self = IsPseudoSelf(func_decl);
    std::vector<std::vector<GoParam>> param_groups;
    bool seen_self = false;  // track whether we've seen the receiver self
    for (size_t param_index = 0; param_index < func_decl.params.size(); ++param_index)
    {
        const Param& param = func_decl.params[param_index];
        if (param_index == 0 && pseudo_self)
        {
            seen_self = true;
            continue;  // TClass(OwnClass) receiver, already available as the Go receiver
        }
        if (param.macro_name == "TSelf")
        {
            if (!seen_self)
            {
                seen_self = true;
                continue;  // first TSelf already handled as receiver
            }
            // Additional TSelf — emit as unsafe.Pointer parameter
            const std::string name =
                ParamName(param.param_name.empty() ? "other" : param.param_name, kReceiverVar);
            GoParam go_param;
            go_param.name = name;
            go_param.go_type = "unsafe.Pointer";
            go_param.cgo_expr = name;
            go_param.glue_pass_expr = name;
            go_param.needs_unsafe = true;
            param_groups.push_back({ go_param });
            continue;
        }
        param_groups.push_back(ConvertParam(param, kReceiverVar));
    }

    // Method signature
    // member_name is the caller-resolved Go name (already SafeGoIdentifier-sanitised) and matches
    // record.anchor below; recomputing it from func_decl.method_name would break the anchor.
    output << "func (" << recv << " *" << go_class_name << ") " << member_name << "(";
    bool first = true;
    for (const auto& group: param_groups)
    {
        for (const auto& go_param: group)
        {
            if (go_param.signature_hidden)
            {
                continue;  // glue-only parameter (e.g. TArrayString count)
            }
            if (!first)
            {
                output << ", ";
            }
            output << go_param.name << " " << go_param.go_type;
            first = false;
        }
    }
    output << ")";
    if (!go_ret_type.empty())
    {
        output << " " << go_ret_type;
    }
    output << " {\n";

    // Pre-call statements
    for (const auto& group: param_groups)
    {
        for (const auto& go_param: group)
        {
            if (!go_param.pre_call.empty())
            {
                output << "\t" << go_param.pre_call << "\n";
            }
            if (!go_param.defer_call.empty())
            {
                output << "\t" << go_param.defer_call << "\n";
            }
        }
    }

    // Glue call
    const std::string recv_expr = recv + ".Ptr()";
    const std::string glue_call = BuildGlueCall(func_decl, recv_expr, param_groups);

    // Handle return type
    if (go_ret_type.empty())
    {
        // void return
        output << "\t" << glue_call << "\n";
    }
    else if (IsNullableWxStringReturn(func_decl))
    {
        // The C wrapper hands back NULL for its "not found" state, so report that instead of
        // dereferencing the pointer in WxStringToGoAndFree.
        output << "\tretPtr := " << glue_call << "\n";
        output << "\tif retPtr == nil {\n";
        output << "\t\treturn \"\", false\n";
        output << "\t}\n";
        output << "\treturn WxStringToGoAndFree(retPtr), true\n";
    }
    else if (go_ret_type == "string")
    {
        // The glue returns unsafe.Pointer: a wxString* for a TClass(wxString) return, a
        // strdup'ed char* for an owned bare TString (read + free), or a borrowed char* for one
        // of the accessors in IsBorrowedCStringReturn (read only). Use "retPtr" (not "wxStr")
        // to avoid collision with input WxString locals.
        output << "\tretPtr := " << glue_call << "\n";
        if (IsBareCStringReturn(func_decl))
        {
            output << "\treturn CStringToGoAndFree(retPtr)\n";
        }
        else if (IsBorrowedCStringReturn(func_decl))
        {
            output << "\treturn CStringToGo(retPtr)\n";
        }
        else
        {
            output << "\treturn WxStringToGoAndFree(retPtr)\n";
        }
    }
    else if (const std::string value_converter = ValueClassFromPtrConverter(func_decl);
             !value_converter.empty())
    {
        // Glue returns a heap-allocated wxSize/wxPoint/wxRect*; the converter
        // copies its fields and frees it, so no pointer escapes to Go.
        output << "\tretPtr := " << glue_call << "\n";
        output << "\treturn " << value_converter << "(retPtr)\n";
    }
    else if (go_ret_type.starts_with('*') && IsOwnedWrappedReturn(func_decl, wrapped_classes))
    {
        // TClassOwned(wxFoo): the native object is handed to the caller, so the
        // wrapper owns it and must NOT be marked borrowed.
        output << "\tptr := " << glue_call << "\n";
        output << "\tif ptr == nil {\n";
        output << "\t\treturn nil\n";
        output << "\t}\n";
        output << "\tobj := &" << go_ret_type.substr(1) << "{}\n";
        output << "\tobj.SetPtr(ptr)\n";
        output << "\treturn obj\n";
    }
    else if (func_decl.return_macro == "TClass" && IsClientDataObjectClass(func_decl.return_arg))
    {
        // Borrowed wrapper: the control keeps the object, so Delete() must not free it.
        output << "\treturn " << StripPrefix(func_decl.return_arg) << "FromPtr(" << glue_call
               << ")\n";
    }
    else
    {
        // Glue already returns the correct Go type
        output << "\treturn " << glue_call << "\n";
    }

    output << "}\n\n";

    if (recorder != nullptr)
    {
        SurfaceMethod record;
        record.name = member_name;
        if (func_decl.method_name != member_name)
        {
            record.cpp = func_decl.method_name;
        }
        for (const auto& group: param_groups)
        {
            for (const GoParam& go_param: group)
            {
                if (!go_param.signature_hidden)
                {
                    record.params.push_back(go_param.name + " " + go_param.go_type);
                }
            }
        }
        record.ret = go_ret_type.empty() ? "void" : go_ret_type;
        record.anchor = "func (" + recv + " *" + go_class_name + ") " + member_name + "(";
        record.owned = IsOwnedWrappedReturn(func_decl, wrapped_classes);
        if (go_ret_type.starts_with('*'))
        {
            record.failure = "nil";
        }
        recorder->AddMethod(go_class_name, std::move(record));
    }
}

// Emit a C free function (class_name empty, no TSelf) as a package-level Go function.
// kwxMessageBox → MessageBox, kwxFoo → Foo, wxFoo → Foo
//
// `emit_file` names the file the declaration is being written into.  A class static is bound
// here from inside `<class>_gen.go`, so the manifest must record that file rather than the
// `free` group's own file; when the two agree the recorder omits it.
static void EmitFreeFunction(std::ostream& output, const FunctionDecl& func_decl,
                             const std::string& go_name,
                             const std::unordered_set<std::string>& wrapped_classes,
                             SurfaceRecorder* recorder = nullptr, const std::string& emit_file = {})
{
    std::vector<std::vector<GoParam>> param_groups;
    param_groups.reserve(func_decl.params.size());
    for (const auto& param: func_decl.params)
    {
        param_groups.push_back(ConvertParam(param));
    }

    const std::string go_ret_type = GoReturnType(func_decl, "", wrapped_classes);

    output << "func " << SafeGoIdentifier(go_name) << "(";
    bool first = true;
    for (const auto& group: param_groups)
    {
        for (const auto& go_param: group)
        {
            if (go_param.signature_hidden)
            {
                continue;  // glue-only parameter (e.g. TArrayString count)
            }
            if (!first)
            {
                output << ", ";
            }
            output << go_param.name << " " << go_param.go_type;
            first = false;
        }
    }
    output << ")";
    if (!go_ret_type.empty())
    {
        output << " " << go_ret_type;
    }
    output << " {\n";

    for (const auto& group: param_groups)
    {
        for (const auto& go_param: group)
        {
            if (!go_param.pre_call.empty())
            {
                output << "\t" << go_param.pre_call << "\n";
            }
            if (!go_param.defer_call.empty())
            {
                output << "\t" << go_param.defer_call << "\n";
            }
        }
    }

    const std::string glue_call = BuildGlueCall(func_decl, "", param_groups);

    if (go_ret_type.empty())
    {
        output << "\t" << glue_call << "\n";
    }
    else if (IsNullableWxStringReturn(func_decl))
    {
        // The C wrapper hands back NULL for its "not found" state, so report that instead of
        // dereferencing the pointer in WxStringToGoAndFree.
        output << "\tretPtr := " << glue_call << "\n";
        output << "\tif retPtr == nil {\n";
        output << "\t\treturn \"\", false\n";
        output << "\t}\n";
        output << "\treturn WxStringToGoAndFree(retPtr), true\n";
    }
    else if (go_ret_type == "string")
    {
        // Same split as the class-method path: a bare TString is a strdup'ed char* when the
        // wrapper owns it, a borrowed char* when it does not.
        output << "\tretPtr := " << glue_call << "\n";
        if (IsBareCStringReturn(func_decl))
        {
            output << "\treturn CStringToGoAndFree(retPtr)\n";
        }
        else if (IsBorrowedCStringReturn(func_decl))
        {
            output << "\treturn CStringToGo(retPtr)\n";
        }
        else
        {
            output << "\treturn WxStringToGoAndFree(retPtr)\n";
        }
    }
    else if (const std::string value_converter = ValueClassFromPtrConverter(func_decl);
             !value_converter.empty())
    {
        // Glue returns a heap-allocated wxSize/wxPoint/wxRect*; the converter
        // copies its fields and frees it, so no pointer escapes to Go.
        output << "\tretPtr := " << glue_call << "\n";
        output << "\treturn " << value_converter << "(retPtr)\n";
    }
    else if (go_ret_type.starts_with('*') && IsOwnedWrappedReturn(func_decl, wrapped_classes))
    {
        // TClassOwned(wxFoo): the native object is handed to the caller, so the
        // wrapper owns it and must NOT be marked borrowed.
        output << "\tptr := " << glue_call << "\n";
        output << "\tif ptr == nil {\n";
        output << "\t\treturn nil\n";
        output << "\t}\n";
        output << "\tobj := &" << go_ret_type.substr(1) << "{}\n";
        output << "\tobj.SetPtr(ptr)\n";
        output << "\treturn obj\n";
    }
    else if (func_decl.return_macro == "TClass" && IsClientDataObjectClass(func_decl.return_arg))
    {
        // Borrowed wrapper: the control keeps the object, so Delete() must not free it.
        output << "\treturn " << StripPrefix(func_decl.return_arg) << "FromPtr(" << glue_call
               << ")\n";
    }
    else
    {
        output << "\treturn " << glue_call << "\n";
    }

    output << "}\n\n";

    if (recorder != nullptr && !emit_file.empty())
    {
        SurfaceFreeFunction record;
        record.name = SafeGoIdentifier(go_name);
        for (const auto& group: param_groups)
        {
            for (const GoParam& go_param: group)
            {
                if (!go_param.signature_hidden)
                {
                    record.params.push_back(go_param.name + " " + go_param.go_type);
                }
            }
        }
        record.ret = go_ret_type.empty() ? "void" : go_ret_type;
        record.file = emit_file;
        record.owned = IsOwnedWrappedReturn(func_decl, wrapped_classes);
        if (record.owned)
        {
            record.dispose = "Delete";
        }
        record.anchor = "func " + SafeGoIdentifier(go_name) + "(";
        record.failure = go_ret_type.starts_with('*') ? "nil" : "";
        recorder->AddFree(std::move(record));
    }
}

// Strip the kwx/wx prefix and capitalize for an exported Go identifier.
[[nodiscard]] static std::string GoFreeFunctionName(const FunctionDecl& func_decl)
{
    std::string name = func_decl.method_name;
    if (name.starts_with(KWX_PREFIX))
    {
        name = Capitalize(name.substr(KWX_PREFIX.length()));
    }
    else if (name.starts_with(WX_PREFIX))
    {
        name = Capitalize(name.substr(WX_PREFIX.length()));
    }
    else
    {
        name = Capitalize(name);
    }
    return name;
}

// Go type names emitted for the classes that produce their own file.
//
// The class set comes from the shared policy in lang_common.h so Go wraps exactly the
// classes every other backend wraps, including the zero-method direct wxEvent subclasses
// (wxPaintEvent) that need a wrapper to expose the inherited wxEvent accessors.
[[nodiscard]] static std::unordered_set<std::string>
    CollectClassTypeNames(const ParsedFFI& parsed_ffi)
{
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(parsed_ffi);
    std::unordered_set<std::string> names;
    names.reserve(wrapped_classes.size());
    for (const auto& class_decl: parsed_ffi.classes)
    {
        if (wrapped_classes.contains(class_decl.name) &&
            !kAppValueClasses.contains(class_decl.name))
        {
            names.insert(StripPrefix(class_decl.name));
        }
    }
    return names;
}

// A free function together with the package-level Go name it is emitted under.
struct GoFreeFunction
{
    const FunctionDecl* decl = nullptr;
    std::string go_name;
};

// Canonical package-level free functions for the Go backend.
//
// The same C function can be reached through more than one header (wxBell from
// kwx_constants.h and kwxBell from kwx_classes_sync.h).  Emitting one Go function per Go
// identifier here keeps functions_gen.go and the cgo glue consistent; a free
// function that would collide with a class type is suffixed with "Func".
[[nodiscard]] static std::vector<GoFreeFunction> CollectFreeFunctions(const ParsedFFI& parsed_ffi)
{
    const std::unordered_set<std::string> class_names = CollectClassTypeNames(parsed_ffi);
    std::vector<GoFreeFunction> result;
    std::unordered_set<std::string> emitted_names;
    for (const auto& func: parsed_ffi.free_functions)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        std::string go_name = GoFreeFunctionName(func);
        if (kAppLayerFreeFunctions.contains(go_name))
        {
            continue;  // wx/app.go declares this package-level function
        }
        if (class_names.contains(go_name))
        {
            go_name += "Func";
        }
        if (!emitted_names.insert(go_name).second)
        {
            continue;  // second declaration of the same Go identifier
        }
        result.push_back({ &func, std::move(go_name) });
    }
    return result;
}

// Names of free functions and class statics already emitted somewhere in package wx, so a C
// function reachable from two class blocks (or also from functions_gen.go) is declared once.
// Membership only — never iterated — so the emitted output stays deterministic.
static std::unordered_set<std::string>& EmittedFreeFunctionNames()
{
    static std::unordered_set<std::string> names;
    return names;
}

// Canonical constant list: drops entries that would declare the same Go name.
// Each ribbon constant is exported from both kwx_defs.cpp (expwx*) and
// kwx_constants.h (exp*); emitting both is a redeclaration in one const block.
[[nodiscard]] static std::vector<const ConstantDecl*> CollectConstants(const ParsedFFI& parsed_ffi)
{
    std::vector<const ConstantDecl*> result;
    std::unordered_set<std::string> emitted_names;
    result.reserve(parsed_ffi.constants.size());
    for (const auto& constant: parsed_ffi.constants)
    {
        if (emitted_names.insert(constant.constant_name).second)
        {
            result.push_back(&constant);
        }
    }
    return result;
}

// -------------------------------------------------------------------------
// Coverage report
// -------------------------------------------------------------------------

// True when EmitClassFile emits a Go member for this declaration: a free function is
// routed to functions_gen.go, a constructor becomes a factory, a class static becomes a
// package-level function, and everything else becomes a method on the wrapper type.
[[nodiscard]] static bool IsGoEmittedMember(const FunctionDecl& func)
{
    return IsValidFunction(func);
}

// The Go identifier EmitClassFile gives this declaration inside the class block.  Mirrors
// the classifier in EmitClassFile: a free function keeps its package-level name, a class
// static is prefixed with the class name, a true constructor becomes NewXxx, a destructor
// becomes Delete, and everything else is a plain method name.
[[nodiscard]] static std::string GoMemberName(const std::string& class_name,
                                              const FunctionDecl& func)
{
    const bool is_free_function = func.class_name.empty() && !func.has_self;
    const bool is_true_constructor =
        func.is_constructor && !func.has_self && func.return_type != "TBool";
    const bool is_class_static = !is_free_function && !is_true_constructor && !func.is_destructor &&
                                 !func.has_self && !IsPseudoSelf(func);

    if (is_free_function)
    {
        return GoFreeFunctionName(func);
    }
    if (is_class_static)
    {
        return StripPrefix(class_name) + "_" + SafeGoIdentifier(func.method_name);
    }
    if (is_true_constructor)
    {
        return GoConstructorName(StripPrefix(class_name), func.method_name);
    }
    if (func.is_destructor)
    {
        return "Delete";
    }
    return SafeGoIdentifier(func.method_name);
}

// Count the members a class block produces, collapsing a declaration whose member name is
// already taken.  A mixin's methods are counted for the consumer that uses the mixin: Go
// exposes them through the mixin's own wrapper type, and the parity gate compares the
// total against the consumer's model count plus its mixin methods.
static void CountGoClassMethods(
    const std::string& class_name, const ClassInfo& class_decl, const ParsedFFI& parsed_ffi,
    const std::unordered_map<std::string, const ClassInfo*>& class_index, CoverageInfo& report)
{
    std::unordered_set<std::string> emitted_member_names;
    size_t wrapped_count = 0;
    size_t collapsed_count = 0;

    const auto count_member =
        [&emitted_member_names, &wrapped_count, &collapsed_count](const std::string& member_name)
    {
        if (emitted_member_names.insert(member_name).second)
        {
            ++wrapped_count;
        }
        else
        {
            ++collapsed_count;
        }
    };

    for (const auto& func: class_decl.methods)
    {
        if (!IsGoEmittedMember(func))
        {
            continue;
        }
        const std::string member_name = GoMemberName(class_name, func);
        // wx/event.go hand-implements the idiomatic event API on EvtHandler.  EmitClassFile
        // drops those raw wrappers, so the consumer supplies the member instead.
        if (class_name == "wxEvtHandler" && (member_name == "Bind" || member_name == "Unbind"))
        {
            ++collapsed_count;
            continue;
        }
        count_member(member_name);
    }

    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        parsed_ffi.mixin_map.find(class_name);
    if (mixin_iter != parsed_ffi.mixin_map.end())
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
                if (!IsGoEmittedMember(func))
                {
                    continue;
                }
                count_member(GoMemberName(mixin_name, func));
            }
        }
    }

    report.method_counts_by_class[class_name] = wrapped_count;
    if (collapsed_count != 0)
    {
        report.deduplicated_method_counts_by_class[class_name] = collapsed_count;
        report.deduplicated_method_count += collapsed_count;
    }
}

CoverageInfo GoEmitter::Coverage(const ParsedFFI& parsed_ffi) const
{
    CoverageInfo report;
    // Every valid model free function reaches package wx by exactly one route: emitted by
    // GenerateFreeFunctions (CollectFreeFunctions), hand-written in wx/app.go
    // (kAppLayerFreeFunctions), or collapsed into an already-emitted Go identifier because the
    // same C function is reachable from a second header.  Reporting only the emitted subset
    // would make the parity gate see a permanent shortfall for declarations that are covered,
    // so each route is accounted for here instead of silently dropping the entries.
    for (const auto& free_func: parsed_ffi.free_functions)
    {
        if (IsValidFunction(free_func))
        {
            ++report.free_function_count;
        }
    }
    report.event_count = parsed_ffi.events.size();
    report.key_count = parsed_ffi.keys.size();
    report.constant_count = parsed_ffi.constants.size();

    std::unordered_map<std::string, const ClassInfo*> class_index;
    class_index.reserve(parsed_ffi.classes.size());
    for (const auto& class_decl: parsed_ffi.classes)
    {
        class_index.emplace(class_decl.name, &class_decl);
    }

    // wxPoint/wxSize/wxRect have no class file: GenerateApp writes their Go value types into
    // wx/types.go, and the generated glue supplies the raw accessors their converters call.
    // They are reported as supplied outside the class files (consumer_provided_classes), which
    // is what stops the sample gate from asserting a generated constructor such as NewPoint.
    for (const std::string& value_class: kAppValueClasses)
    {
        report.consumer_provided_classes.push_back(value_class);
        const std::unordered_map<std::string, const ClassInfo*>::const_iterator value_iter =
            class_index.find(value_class);
        if (value_iter == class_index.end())
        {
            continue;
        }
        std::size_t value_method_count = 0;
        for (const auto& func: value_iter->second->methods)
        {
            if (IsValidFunction(func))
            {
                ++value_method_count;
            }
        }
        report.method_counts_by_class[value_class] = value_method_count;
    }

    for (const auto& class_decl: parsed_ffi.classes)
    {
        if (kAppValueClasses.contains(class_decl.name))
        {
            continue;  // reported above as supplied outside the class files
        }
        if (!ShouldWrapClass(class_decl, parsed_ffi))
        {
            report.skipped_classes.push_back(class_decl.name);
            continue;
        }

        report.wrapped_classes.push_back(class_decl.name);
        CountGoClassMethods(class_decl.name, class_decl, parsed_ffi, class_index, report);
    }

    std::ranges::sort(report.wrapped_classes);
    std::ranges::sort(report.consumer_provided_classes);
    std::ranges::sort(report.skipped_classes);
    return report;
}

// -------------------------------------------------------------------------
// UI descriptor support (emit-ui / check-ui)
// -------------------------------------------------------------------------

// BaseObject.Ptr is emitted by GenerateHelpers into helpers_gen.go instead of by a class
// block, so the pointer accessor has no model declaration to derive its name from.
constexpr std::string_view kGoPointerAccessor = "Ptr";

// The idiomatic Go event handler type.  GenerateEvents emits the EVT_* constants; the handler
// type itself is generated app output in wx/event.go.
constexpr std::string_view kGoEventHandlerType = "EventHandler";

// The event surface is generated app output (wx/event.go):
//
//     func (o *EvtHandler) Bind(evtType int, fn EventHandler)
//     func (o *EvtHandler) BindId(evtType int, id int, fn EventHandler)
//
// No model declaration describes either call, so the descriptor spells them out here, and
// VerifyUiDescriptor checks them against the arities registered for that app-output file.
[[nodiscard]] static UiCallable GoUiBindCallable(bool by_id)
{
    UiCallable callable;
    callable.symbol = by_id ? "BindId" : "Bind";
    callable.idiom = "method-on-self";
    callable.params.push_back(UiParam { .name = "evtType", .type = "int" });
    if (by_id)
    {
        callable.params.push_back(UiParam { .name = "id", .type = "int" });
    }
    callable.params.push_back(UiParam { .name = "fn", .type = std::string(kGoEventHandlerType) });
    return callable;
}

// Go method names a UI role may map to, in priority order.  Every entry is resolved through
// UiFindMethod, so the symbol still comes from the model rather than from this table.
[[nodiscard]] static std::vector<std::string_view> GoUiRoleMethods(std::string_view role)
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
    // A container append.  wxMenu takes the pre-built item (which carries separator and check
    // kinds itself); a class without AppendItem falls back to its own Append overload.
    if (role == "append")
    {
        return { "AppendItem", "Append" };
    }
    // The id form of a menu append: wxMenu::AppendById, the shape all six ports prove. It
    // carries the item id without requiring a constructible wxMenuItem.
    if (role == "append_by_id")
    {
        return { "AppendById" };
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
    if (role == "delete")
    {
        return { "Delete" };
    }
    // The wxSizerFlags overloads are what the ports call: they take the built flags object,
    // which is the only way the C1 `flags` block can be used from a sizer item.
    if (role == "add_window")
    {
        return { "AddWindowFlags", "AddWindow" };
    }
    if (role == "add_sizer")
    {
        return { "AddSizerFlags", "AddSizer" };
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
        return { "Align", "CenterHorizontal" };
    }
    if (role == "align_v")
    {
        return { "Align", "CenterVertical" };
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
    // bind/bind_id are generated app output in wx/event.go (GoUiBindCallable); they have no
    // model declaration to resolve.
    return {};
}

// The Go identifier EmitClassFile gives a declaration inside `block_class`.  Mirrors the
// classifier in EmitClassFile so the descriptor never invents a name the emitter omits.
[[nodiscard]] static std::string GoUiMemberName(const FunctionDecl& func,
                                                const std::string& block_class)
{
    const std::string owner = func.class_name.empty() ? block_class : func.class_name;
    const bool is_free_function = func.class_name.empty() && !func.has_self;
    const bool is_true_constructor =
        func.is_constructor && !func.has_self && func.return_type != "TBool";
    const bool is_class_static = !is_free_function && !is_true_constructor && !func.is_destructor &&
                                 !func.has_self && !IsPseudoSelf(func);

    if (is_free_function)
    {
        return GoFreeFunctionName(func);
    }
    if (is_class_static)
    {
        return StripPrefix(owner) + "_" + SafeGoIdentifier(func.method_name);
    }
    if (is_true_constructor)
    {
        return GoConstructorName(StripPrefix(owner), func.method_name);
    }
    if (func.is_destructor)
    {
        return "Delete";
    }
    return SafeGoIdentifier(func.method_name);
}

[[nodiscard]] static std::string GoUiIdiom(const FunctionDecl& func)
{
    const bool is_free_function = func.class_name.empty() && !func.has_self;
    const bool is_true_constructor =
        func.is_constructor && !func.has_self && func.return_type != "TBool";
    if (is_free_function)
    {
        return "procedure";
    }
    if (is_true_constructor)
    {
        return "constructor";
    }
    const bool is_class_static = !func.is_destructor && !func.has_self && !IsPseudoSelf(func);
    return is_class_static ? "procedure" : "method-on-self";
}

// Call-site parameters for a method wrapper: the same receiver-skip rules EmitMethod applies,
// run through the same ConvertParam helper, so the arity matches the emitted signature.
[[nodiscard]] static std::vector<UiParam> GoUiMethodParams(const FunctionDecl& func)
{
    std::vector<UiParam> result;
    const bool pseudo_self = IsPseudoSelf(func);
    bool seen_self = false;
    for (std::size_t param_index = 0; param_index < func.params.size(); ++param_index)
    {
        const Param& param = func.params[param_index];
        if (param_index == 0 && pseudo_self)
        {
            seen_self = true;
            continue;
        }
        if (param.macro_name == "TSelf")
        {
            if (!seen_self)
            {
                seen_self = true;
                continue;
            }
            const std::string name =
                ParamName(param.param_name.empty() ? "other" : param.param_name, kReceiverVar);
            result.push_back(UiParam { .name = name, .type = "unsafe.Pointer" });
            continue;
        }
        for (const GoParam& go_param: ConvertParam(param, kReceiverVar))
        {
            if (go_param.signature_hidden)
            {
                continue;  // glue-only parameter (e.g. TArrayString count)
            }
            result.push_back(UiParam { .name = go_param.name, .type = go_param.go_type });
        }
    }
    return result;
}

// Constructor call-site parameters: EmitConstructor skips TSelf without the receiver rules.
[[nodiscard]] static std::vector<UiParam> GoUiConstructorParams(const FunctionDecl& func)
{
    std::vector<UiParam> result;
    for (const Param& param: func.params)
    {
        if (param.macro_name == "TSelf")
        {
            continue;
        }
        for (const GoParam& go_param: ConvertParam(param))
        {
            if (go_param.signature_hidden)
            {
                continue;  // glue-only parameter (e.g. TArrayString count)
            }
            result.push_back(UiParam { .name = go_param.name, .type = go_param.go_type });
        }
    }
    return result;
}

[[nodiscard]] static UiCallable GoUiCallable(const FunctionDecl& func,
                                             const std::string& block_class)
{
    UiCallable callable;
    callable.symbol = GoUiMemberName(func, block_class);
    callable.idiom = GoUiIdiom(func);
    const bool constructor_shape =
        func.is_constructor && !func.has_self && func.return_type != "TBool";
    callable.params = constructor_shape ? GoUiConstructorParams(func) : GoUiMethodParams(func);
    return callable;
}

// Resolve one role against the model.  An empty result means the backend emits no wrapper.
[[nodiscard]] static UiCallable GoUiRoleCallable(const ParsedFFI& parsed_ffi,
                                                 const std::string& class_name,
                                                 std::string_view role)
{
    for (const std::string_view method_name: GoUiRoleMethods(role))
    {
        if (const FunctionDecl* const func = UiFindMethod(parsed_ffi, class_name, method_name);
            func != nullptr)
        {
            return GoUiCallable(*func, class_name);
        }
    }
    return UiCallable {};
}

static void MarkUiUnavailable(UiCallable& callable, std::string_view reason)
{
    if (!callable.symbol.empty())
    {
        return;
    }
    callable.idiom = "unsupported";
    callable.reason = std::string(reason);
}

[[nodiscard]] static UiCallable GoUiClassCtor(const UiDescriptor& descriptor,
                                              const std::string& class_name)
{
    const std::map<std::string, UiClass>::const_iterator iter = descriptor.classes.find(class_name);
    return iter == descriptor.classes.end() ? UiCallable {} : iter->second.ctor;
}

[[nodiscard]] static UiCallable GoUiClassRole(const UiDescriptor& descriptor,
                                              const std::string& class_name,
                                              const std::string& role)
{
    const std::map<std::string, UiClass>::const_iterator iter = descriptor.classes.find(class_name);
    if (iter == descriptor.classes.end())
    {
        return UiCallable {};
    }
    const std::map<std::string, UiCallable>::const_iterator role_iter =
        iter->second.roles.find(role);
    return role_iter == iter->second.roles.end() ? UiCallable {} : role_iter->second;
}

UiDescriptor GoEmitter::BuildUiDescriptor(const ParsedFFI& parsed_ffi) const
{
    UiDescriptor descriptor;
    descriptor.schema = UI_SCHEMA_VERSION;
    descriptor.lang = std::string(Name());

    // emit-ui has already rejected unknown names in a --classes file, so the unresolved
    // remainder is deliberately ignored here.
    std::vector<std::string> missing;
    const std::vector<std::string> selected_classes =
        UiResolveClassSelection(parsed_ffi, ui_class_selection_, missing);

    // Factual naming rules, each naming the helper or file the Go backend actually uses.
    descriptor.naming["class_type"] =
        "exported struct StripPrefix(wxClass) embedding its wrapped parent, e.g. type Frame "
        "struct{ TopLevelWindow }";
    descriptor.naming["constructor"] =
        "package function New<Type><Suffix>(...) *Type (GoConstructorName) in <type>_gen.go";
    descriptor.naming["method"] =
        "method func (o *Type) Method(...) on the wrapper struct (SafeGoIdentifier)";
    descriptor.naming["constant"] =
        "package-level var in constants_gen.go, e.g. ID_ANY = cgo_expwxID_ANY()";
    descriptor.naming["module"] = "Go package wx (package wx)";
    descriptor.naming["event_bind"] = "Bind (generated app output, wx/event.go)";
    // Generated parameter types name wrapper objects; a wrapper becomes the handle the wrapper
    // function expects through its pointer accessor (BaseObject.Ptr, helpers_gen.go).
    descriptor.naming["pointer_accessor"] = "." + std::string(kGoPointerAccessor) + "()";

    // Constants the emitter really declares, through the same canonical list it uses.
    std::unordered_set<std::string> emitted_constants;
    for (const ConstantDecl* constant: CollectConstants(parsed_ffi))
    {
        emitted_constants.insert(constant->constant_name);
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

    // A generic ctor may only name a wrapper the backend actually generates, which is exactly
    // the set Coverage reports as wrapped: hand-maintained, skipped and consumer-provided
    // classes are reported there instead.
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

            const FunctionDecl* const ctor_func =
                UiFindCanonicalConstructor(parsed_ffi, class_name);
            if (ctor_func == nullptr)
            {
                descriptor.unsupported.push_back(
                    UiUnsupported { .class_name = class_name, .role = "", .reason = "no_method" });
                continue;
            }

            // EmitClassFile only emits a New<Type> function for a constructor of the class
            // block it writes (is_true_constructor in its classifier); an inherited Create is
            // emitted on the ancestor's wrapper, which cannot construct this class.
            const ClassInfo* const generic_class = UiFindClass(parsed_ffi, class_name);
            const FunctionDecl* emitted_ctor = nullptr;
            if (generic_class != nullptr)
            {
                for (const FunctionDecl& method: generic_class->methods)
                {
                    if (IsValidFunction(method) && method.is_constructor && !method.has_self &&
                        method.return_type != "TBool")
                    {
                        emitted_ctor = &method;
                        break;
                    }
                }
            }
            if (emitted_ctor == nullptr)
            {
                descriptor.unsupported.push_back(UiUnsupported {
                    .class_name = class_name, .role = "ctor", .reason = "no_naming" });
                continue;
            }

            UiClass generic_class_info;
            generic_class_info.type = StripPrefix(class_name);
            generic_class_info.idiom = "constructor";
            generic_class_info.ctor = GoUiCallable(*emitted_ctor, class_name);
            // EmitClassFile spells the constructor after the class block it emits
            // (GoConstructorName(go_class_name, ...)), not after the declaring class, so
            // wxMBConv_CreateUTF8 is emitted as NewMBConv even though its declaration belongs
            // to wxMBConvUTF8.
            generic_class_info.ctor.symbol =
                GoConstructorName(StripPrefix(class_name), emitted_ctor->method_name);
            generic_class_info.ctor.idiom = "constructor";
            generic_class_info.ctor.returns = class_name;

            // A class outside UiRequiredClasses() usually carries a constructor alone, but a
            // small set of them has a role contract (the menu tree's append).  Resolving it here
            // keeps the descriptor honest instead of dropping the role silently.
            for (const std::string_view optional_role_view: UiRequiredRolesForClass(class_name))
            {
                const std::string role(optional_role_view);
                if (role == "ctor")
                {
                    continue;
                }
                const UiCallable callable = GoUiRoleCallable(parsed_ffi, class_name, role);
                if (callable.symbol.empty())
                {
                    descriptor.unsupported.push_back(UiUnsupported {
                        .class_name = class_name, .role = role, .reason = "no_method" });
                    continue;
                }
                generic_class_info.roles[role] = callable;
            }

            if (generic_class_info.type.empty() || generic_class_info.ctor.symbol.empty())
            {
                descriptor.unsupported.push_back(UiUnsupported {
                    .class_name = class_name, .role = "ctor", .reason = "no_naming" });
                continue;
            }

            descriptor.classes.emplace(class_name, std::move(generic_class_info));
            continue;
        }

        UiClass class_info;
        class_info.type = StripPrefix(class_name);
        class_info.idiom = "constructor";

        if (class_name == "wxStdDialogButtonSizer")
        {
            // The class's own constructor is the wrapper this backend emits. wxDialog's
            // factory is the idiom a port calls; it is recorded in the std_buttons block as a
            // method-on-parent callable.
            if (const FunctionDecl* const func = UiFindConstructor(parsed_ffi, class_name);
                func != nullptr)
            {
                class_info.ctor = GoUiCallable(*func, class_name);
                class_info.ctor.idiom = "constructor";
                class_info.ctor.returns = class_name;
            }
        }
        else if (const FunctionDecl* const func = UiFindConstructor(parsed_ffi, class_name);
                 func != nullptr)
        {
            class_info.ctor = GoUiCallable(*func, class_name);
            class_info.ctor.idiom = "constructor";
            class_info.ctor.returns = class_name;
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

            UiCallable callable;
            if (role == "bind" || role == "bind_id")
            {
                callable = GoUiBindCallable(role == "bind_id");
            }
            else if (role == "ptr")
            {
                callable.symbol = std::string(kGoPointerAccessor);
                callable.idiom = "method-on-self";
            }
            else
            {
                callable = GoUiRoleCallable(parsed_ffi, class_name, role);
            }

            if (callable.symbol.empty())
            {
                descriptor.unsupported.push_back(UiUnsupported {
                    .class_name = class_name, .role = role, .reason = "no_method" });
                continue;
            }
            class_info.roles[role] = callable;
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

    // ---- sizers ----
    // Both blocks reuse the callables already resolved for the two sizer classes.
    descriptor.sizers.wx_box_sizer.ctor = GoUiClassCtor(descriptor, "wxBoxSizer");
    descriptor.sizers.wx_box_sizer.add_window =
        GoUiClassRole(descriptor, "wxBoxSizer", "add_window");
    descriptor.sizers.wx_box_sizer.add_sizer = GoUiClassRole(descriptor, "wxBoxSizer", "add_sizer");
    descriptor.sizers.wx_box_sizer.add_spacer =
        GoUiClassRole(descriptor, "wxBoxSizer", "add_spacer");
    MarkUiUnavailable(descriptor.sizers.wx_box_sizer.ctor, "no_method");
    MarkUiUnavailable(descriptor.sizers.wx_box_sizer.add_window, "no_method");
    MarkUiUnavailable(descriptor.sizers.wx_box_sizer.add_sizer, "no_method");
    MarkUiUnavailable(descriptor.sizers.wx_box_sizer.add_spacer, "no_method");

    descriptor.sizers.flags.ctor = GoUiClassCtor(descriptor, "wxSizerFlags");
    descriptor.sizers.flags.proportion = GoUiClassRole(descriptor, "wxSizerFlags", "proportion");
    descriptor.sizers.flags.expand = GoUiClassRole(descriptor, "wxSizerFlags", "expand");
    descriptor.sizers.flags.border = GoUiClassRole(descriptor, "wxSizerFlags", "border");
    descriptor.sizers.flags.left = GoUiClassRole(descriptor, "wxSizerFlags", "left");
    descriptor.sizers.flags.right = GoUiClassRole(descriptor, "wxSizerFlags", "right");
    descriptor.sizers.flags.top = GoUiClassRole(descriptor, "wxSizerFlags", "top");
    descriptor.sizers.flags.bottom = GoUiClassRole(descriptor, "wxSizerFlags", "bottom");
    descriptor.sizers.flags.align_h = GoUiClassRole(descriptor, "wxSizerFlags", "align_h");
    descriptor.sizers.flags.align_v = GoUiClassRole(descriptor, "wxSizerFlags", "align_v");
    MarkUiUnavailable(descriptor.sizers.flags.ctor, "no_method");
    MarkUiUnavailable(descriptor.sizers.flags.proportion, "no_method");
    MarkUiUnavailable(descriptor.sizers.flags.expand, "no_method");
    MarkUiUnavailable(descriptor.sizers.flags.border, "no_method");
    MarkUiUnavailable(descriptor.sizers.flags.left, "no_method");
    MarkUiUnavailable(descriptor.sizers.flags.right, "no_method");
    MarkUiUnavailable(descriptor.sizers.flags.top, "no_method");
    MarkUiUnavailable(descriptor.sizers.flags.bottom, "no_method");
    MarkUiUnavailable(descriptor.sizers.flags.align_h, "no_method");
    MarkUiUnavailable(descriptor.sizers.flags.align_v, "no_method");

    // ---- events ----
    descriptor.events.bind = GoUiBindCallable(false);
    descriptor.events.bind_id = GoUiBindCallable(true);
    descriptor.events.handler_type = std::string(kGoEventHandlerType);

    // ---- bitmap ----
    descriptor.bitmap.from_base64 = GoUiRoleCallable(parsed_ffi, "wxBitmap", "from_base64");
    descriptor.bitmap.get_bitmap = GoUiRoleCallable(parsed_ffi, "wxStaticBitmap", "get_bitmap");
    descriptor.bitmap.delete_fn = GoUiRoleCallable(parsed_ffi, "wxBitmap", "delete");
    MarkUiUnavailable(descriptor.bitmap.from_base64, "no_method");
    MarkUiUnavailable(descriptor.bitmap.get_bitmap, "no_method");
    MarkUiUnavailable(descriptor.bitmap.delete_fn, "no_method");

    // ---- font ----
    descriptor.font.create = GoUiRoleCallable(parsed_ffi, "wxFont", "create");
    descriptor.font.delete_fn = GoUiRoleCallable(parsed_ffi, "wxFont", "delete");
    MarkUiUnavailable(descriptor.font.create, "no_method");
    MarkUiUnavailable(descriptor.font.delete_fn, "no_method");

    // ---- std_buttons ----
    // wxDialog::CreateStdDialogButtonSizer(flags) is the shape the Go port calls: a
    // method-on-parent that returns the sizer handle, not a constructor (kwxGO/wx/dialog_gen.go).
    descriptor.std_buttons.create = UiCallable {};
    if (const FunctionDecl* const func =
            UiFindMethod(parsed_ffi, "wxDialog", "CreateStdDialogButtonSizer");
        func != nullptr)
    {
        descriptor.std_buttons.create = GoUiCallable(*func, "wxDialog");
        descriptor.std_buttons.create.idiom = "method-on-parent";
        descriptor.std_buttons.create.owner = "wxDialog";
        descriptor.std_buttons.create.returns = "sizer_handle";
    }
    descriptor.std_buttons.add_button =
        GoUiRoleCallable(parsed_ffi, "wxStdDialogButtonSizer", "add_button");
    descriptor.std_buttons.realize =
        GoUiRoleCallable(parsed_ffi, "wxStdDialogButtonSizer", "realize");
    MarkUiUnavailable(descriptor.std_buttons.create, "no_method");
    MarkUiUnavailable(descriptor.std_buttons.add_button, "no_method");
    MarkUiUnavailable(descriptor.std_buttons.realize, "no_method");

    // ---- app ----
    // GenerateAppFile emits both Run and SetTopWindow into wx/app.go, so the descriptor names
    // the symbols the generated output really contains.
    descriptor.app.entry = "Run";
    descriptor.app.entry_signature = "func Run(onInit func() bool)";
    descriptor.app.set_top_window.symbol = "SetTopWindow";
    descriptor.app.set_top_window.idiom = "procedure";
    descriptor.app.set_top_window.params.push_back(
        UiParam { .name = "win", .type = "unsafe.Pointer" });
    descriptor.app.emit_entry = true;

    return descriptor;
}

// Declared arities of every Go func/method indexed from the generated output.
using GoDeclarationArities = std::unordered_map<std::string, std::unordered_set<std::size_t>>;

// Index just past the ')' that closes the '(' at open_index, or npos when unbalanced.
[[nodiscard]] static std::size_t GoSkipParentheses(const std::string& source,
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
[[nodiscard]] static std::size_t GoCountParameters(const std::string& source,
                                                   std::size_t open_index, std::size_t close_index)
{
    std::size_t count = 0;
    bool has_content = false;
    int depth = 0;
    for (std::size_t index = open_index + 1; index < close_index; ++index)
    {
        const char character = source[index];
        if (character == '(' || character == '[' || character == '{')
        {
            ++depth;
            has_content = true;
            continue;
        }
        if (character == ')' || character == ']' || character == '}')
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

// Index every func/method declaration in one Go source file by its declared name.
static void CollectGoDeclarations(const std::string& source, GoDeclarationArities& arities)
{
    constexpr std::string_view FUNC_KEYWORD = "func ";
    std::size_t position = source.find(FUNC_KEYWORD);
    while (position != std::string::npos)
    {
        std::size_t cursor = position + FUNC_KEYWORD.size();
        if (cursor < source.size() && source[cursor] == '(')
        {
            // Receiver of a method: func (o *Type) Name(...)
            const std::size_t after_receiver = GoSkipParentheses(source, cursor);
            if (after_receiver == std::string::npos)
            {
                return;
            }
            cursor = after_receiver;
        }
        while (cursor < source.size() &&
               std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
        {
            ++cursor;
        }

        const std::size_t name_start = cursor;
        while (cursor < source.size() &&
               (std::isalnum(static_cast<unsigned char>(source[cursor])) != 0 ||
                source[cursor] == '_'))
        {
            ++cursor;
        }
        if (cursor == name_start)
        {
            position = source.find(FUNC_KEYWORD, position + 1);
            continue;
        }
        const std::string name = source.substr(name_start, cursor - name_start);

        while (cursor < source.size() &&
               std::isspace(static_cast<unsigned char>(source[cursor])) != 0)
        {
            ++cursor;
        }
        if (cursor >= source.size() || source[cursor] != '(')
        {
            position = source.find(FUNC_KEYWORD, position + 1);
            continue;
        }
        const std::size_t after_params = GoSkipParentheses(source, cursor);
        if (after_params == std::string::npos)
        {
            return;
        }
        arities[name].insert(GoCountParameters(source, cursor, after_params));
        position = source.find(FUNC_KEYWORD, after_params);
    }
}

// Every labelled callable a descriptor carries, using the same labels the check-ui command
// reports so a MISMATCH line is directly comparable.
static void CollectUiDescriptorCallables(
    const UiDescriptor& descriptor,
    std::vector<std::pair<std::string, const UiCallable*>>& callables_out)
{
    const auto add_callable = [&callables_out](const std::string& label, const UiCallable& callable)
    {
        callables_out.emplace_back(label, &callable);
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

std::vector<std::string> GoEmitter::VerifyUiDescriptor(const UiDescriptor& descriptor,
                                                       const fs::path& generated_dir) const
{
    GoDeclarationArities arities;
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
            const std::ifstream input(entry.path(), std::ios::binary);
            if (!input.is_open())
            {
                continue;
            }
            std::ostringstream buffer;
            buffer << input.rdbuf();
            CollectGoDeclarations(buffer.str(), arities);
        }
    }

    std::vector<std::pair<std::string, const UiCallable*>> callables;
    CollectUiDescriptorCallables(descriptor, callables);

    // The event-connection and app-lifecycle surface is generated app output (wx/event.go,
    // wx/app.go), which the API-tree scan above never sees, so its emitted arities are
    // registered here.  A symbol present in neither the scan nor this table is still a
    // mismatch; this is not a general "unknown symbol passes" escape.
    static const std::vector<std::pair<std::string_view, std::size_t>> APP_OUTPUT_ARITIES = {
        { "Bind", 2 },        { "BindId", 3 },        { "Unbind", 1 },       { "UnbindId", 2 },
        { "BindIdRange", 4 }, { "UnbindIdRange", 3 }, { "SetTopWindow", 1 },
    };
    for (const auto& [symbol_name, arity]: APP_OUTPUT_ARITIES)
    {
        arities[std::string(symbol_name)].insert(arity);
    }

    std::vector<std::string> mismatches;
    for (const auto& [label, callable]: callables)
    {
        if (callable->symbol.empty())
        {
            continue;
        }
        // Any generated declaration of the symbol with the recorded arity satisfies the
        // entry: the wrapper may live on a base type the class embeds.
        const GoDeclarationArities::const_iterator arity_iter = arities.find(callable->symbol);
        if (arity_iter != arities.end() && arity_iter->second.contains(callable->params.size()))
        {
            continue;
        }
        mismatches.push_back("MISMATCH " + label + " " + callable->symbol);
    }
    return mismatches;
}

// -------------------------------------------------------------------------
// GoEmitter public interface
// -------------------------------------------------------------------------

void GoEmitter::Generate(const ParsedFFI& parsed_ffi, const fs::path& out_dir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    if (!EnsureDirectory(out_dir))
    {
        return;
    }

    GenerateGlueFile(parsed_ffi, out_dir);
    GenerateHelpers(out_dir, surface_recorder());
    GenerateConstants(parsed_ffi, out_dir, surface_recorder());
    GenerateEvents(parsed_ffi, out_dir, surface_recorder());
    GenerateEventTypes(parsed_ffi, out_dir);
    GenerateKeys(parsed_ffi, out_dir, surface_recorder());
    GenerateFreeFunctions(parsed_ffi, out_dir, surface_recorder());
    GenerateModalHookFile(out_dir);
    // types.go and event.go are runtime support the generated class files call, not app-only
    // conveniences, so `generate` must emit them or its own output cannot compile:
    //   * types.go owns Point/Size/Rect, the three value classes whose class files are
    //     suppressed (kAppValueClasses) while other class files use them in signatures;
    //   * event.go owns the cgo.Handle registry and releaseEventBindings, called by the
    //     Delete() of every EvtHandler-derived class.  A tree once held regenerated class files
    //     referencing a releaseEventBindings that the stale event.go did not define.
    // GenerateApp writes the same two constants, so running both commands into one directory is
    // idempotent.
    GenerateTypesFile(out_dir);
    GenerateEventFile(out_dir);
    const size_t class_file_count = GenerateClassFiles(parsed_ffi, out_dir, surface_recorder());

    if (surface_recorder() != nullptr)
    {
        RecordSurfaceAppLayer();
    }

    std::println(stderr, "Go: checked {:L} files in {}", kFixedFileCount + class_file_count,
                 out_dir.string());
}

// -------------------------------------------------------------------------
// App output — independently selectable from the API tree
// -------------------------------------------------------------------------

void GoEmitter::GenerateApp([[maybe_unused]] const ParsedFFI& parsed_ffi, const fs::path& app_dir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    if (!EnsureDirectory(app_dir))
    {
        return;
    }

    GenerateAppFile(app_dir);
    GenerateXpmFile(app_dir);
    GenerateTypesFile(app_dir);
    GenerateEventFile(app_dir);

    std::println(stderr, "Go app: checked app.go, xpm.go, types.go, event.go in {}",
                 app_dir.string());
}

// -------------------------------------------------------------------------
// app.go — Run, ExitMainLoop and the app-wide accessors
// -------------------------------------------------------------------------

// Was hand-written as wx/app.go, in the same way xpm.go was hand-written runtime.  This is the
// app layer, and it owns Yield/SafeYield/InitAllImageHandlers/Bell on top of the kwxApp_*
// runtime.  functions_gen.go skips those four Go names (kAppLayerFreeFunctions) so the package
// declares each exactly once.  Hoisted to file scope so RecordSurfaceAppLayer rebuilds exactly
// the bytes GenerateAppFile writes.
static constexpr std::string_view kGoAppLifecycle =
    R"GO(// Package wx — app lifecycle wrappers for kwxGO.
//
// Calls the kwxApp_* bridge in libkwxFFI.
package wx

/*
#include <stdlib.h>

extern int  kwxApp_Initialize(int argc, char **argv);
extern int  kwxApp_MainLoop(void);
extern void kwxApp_ExitMainLoop(void);
extern void kwxApp_Shutdown(void);
extern void kwxApp_SetAppName(const char *name);
extern const char *kwxApp_GetAppName(void);
extern void kwxApp_SetVendorName(const char *name);
extern void kwxApp_SetTopWindow(void *window);
extern void *kwxApp_GetTopWindow(void);
extern void kwxApp_SetExitOnFrameDelete(int flag);
extern int  kwxApp_Yield(void);
extern int  kwxApp_SafeYield(void *window);
extern void kwxApp_InitAllImageHandlers(void);
extern void kwxApp_Bell(void);
*/
import "C"
import (
	"runtime"
	"unsafe"
)

// Run initialises wxWidgets, calls onInit (which should create the top-level
// frame and return true), then blocks in the wx main event loop.
// It is the idiomatic entry point for a kwxGO application.
func Run(onInit func() bool) {
	// wxWidgets requires every GUI call to happen on the OS thread that
	// initialised the toolkit (wxThread::IsMain()). Between cgo calls the Go
	// scheduler is free to move the main goroutine to another thread, which
	// makes wx assert ("only main thread may call
	// wxMutexGuiLeaveOrEnter()") or hang before the first window appears.
	// Pin the goroutine for the whole lifetime of the event loop.
	runtime.LockOSThread()
	defer runtime.UnlockOSThread()

	// Bootstrap wx with no real argc/argv — kwxApp_Initialize accepts 0/nil.
	if C.kwxApp_Initialize(0, nil) == 0 {
		panic("kwxGO: kwxApp_Initialize failed")
	}
	// Register the global Go event callback so Bind/BindId work.
	initEventCallback()

	if onInit != nil && !onInit() {
		C.kwxApp_Shutdown()
		return
	}
	C.kwxApp_MainLoop()
	clearEventCallback() // Stop dispatching events before cleanup
	C.kwxApp_Shutdown()
}

// ExitMainLoop exits the wx event loop. Call from an event handler to quit.
func ExitMainLoop() { C.kwxApp_ExitMainLoop() }

// SetAppName sets the application name (used in dialogs, config files, etc.).
func SetAppName(name string) {
	cs := C.CString(name)
	defer C.free(unsafe.Pointer(cs))
	C.kwxApp_SetAppName(cs)
}

// GetAppName returns the current application name.
func GetAppName() string { return C.GoString(C.kwxApp_GetAppName()) }

// SetVendorName sets the vendor / organisation name.
func SetVendorName(name string) {
	cs := C.CString(name)
	defer C.free(unsafe.Pointer(cs))
	C.kwxApp_SetVendorName(cs)
}

// SetTopWindow tells wx which window is the "main" window.
// Pass frame.Ptr() as the argument.
func SetTopWindow(win unsafe.Pointer) { C.kwxApp_SetTopWindow(win) }

// GetTopWindow returns the top-level window pointer set via SetTopWindow.
func GetTopWindow() unsafe.Pointer { return C.kwxApp_GetTopWindow() }

// SetExitOnFrameDelete controls whether the app exits when the last frame
// is deleted (default: true).
func SetExitOnFrameDelete(exit bool) {
	flag := 0
	if exit {
		flag = 1
	}
	C.kwxApp_SetExitOnFrameDelete(C.int(flag))
}

// Yield processes pending events. Safe to call from non-event context.
func Yield() bool { return C.kwxApp_Yield() != 0 }

// SafeYield processes pending events safely from within an event handler.
// Pass the window that should remain interactive, or nil for any window.
func SafeYield(win unsafe.Pointer) bool { return C.kwxApp_SafeYield(win) != 0 }

// InitAllImageHandlers initialises PNG, JPEG, GIF, and other image handlers.
func InitAllImageHandlers() { C.kwxApp_InitAllImageHandlers() }

// Bell sounds the system bell.
func Bell() { C.kwxApp_Bell() }
)GO";

// The one declaration prefix a Go module-level function uses; CheckLayerTable extracts each
// candidate declaration by dropping this prefix from the trimmed line, and skips a method
// receiver because the text after the prefix then begins with '('.
static constexpr std::array<std::string_view, 1> kGoLayerPrefixes = { "func " };

// One row per top-level function app.go declares, in emission order.  The anchor is the exact
// leading text of the declaration in the emitted module: CheckLayerTable claims declarations
// with it and EndFile resolves the same text to a 1-based line.
static const std::array<LayerFunctionSpec, 12> kGoAppLayer = { {
    { .name = "Run",
      .params = { "onInit func() bool" },
      .ret = "void",
      .summary = "Run initialises wxWidgets, calls onInit (which should create the top-level "
                 "frame and return true), then blocks in the wx main event loop.",
      .anchor = "func Run(" },
    { .name = "ExitMainLoop",
      .params = {},
      .ret = "void",
      .summary = "ExitMainLoop exits the wx event loop. Call from an event handler to quit.",
      .anchor = "func ExitMainLoop(" },
    { .name = "SetAppName",
      .params = { "name string" },
      .ret = "void",
      .summary = "SetAppName sets the application name (used in dialogs, config files, etc.).",
      .anchor = "func SetAppName(" },
    { .name = "GetAppName",
      .params = {},
      .ret = "string",
      .summary = "GetAppName returns the current application name.",
      .anchor = "func GetAppName(" },
    { .name = "SetVendorName",
      .params = { "name string" },
      .ret = "void",
      .summary = "SetVendorName sets the vendor / organisation name.",
      .anchor = "func SetVendorName(" },
    { .name = "SetTopWindow",
      .params = { "win unsafe.Pointer" },
      .ret = "void",
      .summary = "SetTopWindow tells wx which window is the \"main\" window.",
      .anchor = "func SetTopWindow(" },
    { .name = "GetTopWindow",
      .params = {},
      .ret = "unsafe.Pointer",
      .summary = "GetTopWindow returns the top-level window pointer set via SetTopWindow.",
      .anchor = "func GetTopWindow(" },
    { .name = "SetExitOnFrameDelete",
      .params = { "exit bool" },
      .ret = "void",
      .summary = "SetExitOnFrameDelete controls whether the app exits when the last frame is "
                 "deleted (default: true).",
      .anchor = "func SetExitOnFrameDelete(" },
    { .name = "Yield",
      .params = {},
      .ret = "bool",
      .summary = "Yield processes pending events. Safe to call from non-event context.",
      .anchor = "func Yield(" },
    { .name = "SafeYield",
      .params = { "win unsafe.Pointer" },
      .ret = "bool",
      .summary = "SafeYield processes pending events safely from within an event handler.",
      .anchor = "func SafeYield(" },
    { .name = "InitAllImageHandlers",
      .params = {},
      .ret = "void",
      .summary = "InitAllImageHandlers initialises PNG, JPEG, GIF, and other image handlers.",
      .anchor = "func InitAllImageHandlers(" },
    { .name = "Bell",
      .params = {},
      .ret = "void",
      .summary = "Bell sounds the system bell.",
      .anchor = "func Bell(" },
} };

void GoEmitter::GenerateAppFile(const fs::path& out_dir)
{
    const fs::path path = out_dir / "app.go";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer);
    writer << kGoAppLifecycle;
}

void GoEmitter::RecordSurfaceAppLayer() const
{
    SurfaceRecorder* const recorder = surface_recorder();
    if (recorder == nullptr)
    {
        return;
    }

    std::ostringstream buffer;
    WriteGeneratedAppHeader(buffer);
    buffer << kGoAppLifecycle;
    const std::string text = buffer.str();

    recorder->BeginFile("app.go");
    recorder->SetAppGroup("wx/app.go", { "App output: written by generate-app, not by generate." });
    std::ignore = CheckLayerTable(kGoAppLayer, text, kGoLayerPrefixes, "wx/app.go");
    for (const LayerFunctionSpec& row: kGoAppLayer)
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
    recorder->AddAppFile("wx/app.go");
    recorder->AddAppFile("wx/xpm.go");
}

// -------------------------------------------------------------------------
// xpm.go — NewIconFromXPM, the line-array to wxIcon helper
// -------------------------------------------------------------------------

void GoEmitter::GenerateXpmFile(const fs::path& out_dir)
{
    // Was hand-written as wx/xpm.go.  The emitted text is byte-identical to it
    // after the generation banner, so the two can be diffed directly.
    static constexpr std::string_view kXpmHelper = R"GO(package wx

import (
	"runtime"
	"unsafe"
)

// NewIconFromXPM creates a wxIcon from XPM data, given as the lines of an .xpm
// file (no terminating NULL entry needed). The lines are copied into a single
// NUL-terminated blob plus a NULL-terminated pointer table that is valid for the
// duration of the native call; wxWidgets copies the pixels.
func NewIconFromXPM(lines []string) *Icon {
	if len(lines) == 0 {
		return nil
	}

	total := 0
	for _, line := range lines {
		total += len(line) + 1
	}

	blob := make([]byte, 0, total)
	offsets := make([]int, len(lines))
	for i, line := range lines {
		offsets[i] = len(blob)
		blob = append(blob, line...)
		blob = append(blob, 0)
	}

	// NULL-terminated table of C string pointers, holding no Go pointers
	// (a []uintptr is safe to hand to cgo, unlike a []*byte).
	table := make([]uintptr, len(lines)+1)
	for i, offset := range offsets {
		table[i] = uintptr(unsafe.Pointer(&blob[offset]))
	}

	icon := NewIconFromXPMData(unsafe.Pointer(&table[0]))

	runtime.KeepAlive(blob)
	runtime.KeepAlive(table)

	return icon
}
)GO";

    const fs::path path = out_dir / "xpm.go";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer);
    writer << kXpmHelper;
}

// -------------------------------------------------------------------------
// types.go — the Go value types for wxPoint/wxSize/wxRect
// -------------------------------------------------------------------------

void GoEmitter::GenerateTypesFile(const fs::path& out_dir)
{
    // Also emitted by `generate`, not only `generate-app`: the class files of wxPoint/wxSize/
    // wxRect are suppressed because this file owns those types, and every other class file that
    // takes or returns one needs them, so the API tree is uncompilable without it.
    // Was hand-written as wx/types.go and still reproduces it, plus RectFromPtr: the hand file
    // could write a borrowed rect (RectApply) but never read one, so an owner-draw callback
    // holding the rect it was lent had no way to query x/y/width/height.  The x/y/width/height
    // accessors themselves are the existing kwxFFI exports (wxRect_GetX and friends).
    static constexpr std::string_view kValueTypes = R"GO(package wx

import "unsafe"

// Size is a wxSize value: a width and a height, in pixels.
type Size struct {
	Width  int
	Height int
}

// Point is a wxPoint value: a position in device coordinates.
type Point struct {
	X int
	Y int
}

// Rect is a wxRect value: the position and size of a rectangle.
type Rect struct {
	X      int
	Y      int
	Width  int
	Height int
}

// sizeFromPtr converts a heap-allocated wxSize returned by the C layer into a
// Size value and releases the native object.
func sizeFromPtr(ptr unsafe.Pointer) Size {
	if ptr == nil {
		return Size{}
	}
	size := Size{Width: cgo_wxSize_GetWidth(ptr), Height: cgo_wxSize_GetHeight(ptr)}
	cgo_wxSize_Delete(ptr)
	return size
}

// pointFromPtr converts a heap-allocated wxPoint returned by the C layer into a
// Point value and releases the native object.
func pointFromPtr(ptr unsafe.Pointer) Point {
	if ptr == nil {
		return Point{}
	}
	point := Point{X: cgo_wxPoint_GetX(ptr), Y: cgo_wxPoint_GetY(ptr)}
	cgo_wxPoint_Delete(ptr)
	return point
}

// RectApply writes r into a borrowed native wxRect* (e.g. the pointer an
// AccGetLocationFunc callback receives). It does not allocate or free anything.
func RectApply(ptr unsafe.Pointer, r Rect) {
	if ptr == nil {
		return
	}
	cgo_wxRect_SetX(ptr, r.X)
	cgo_wxRect_SetY(ptr, r.Y)
	cgo_wxRect_SetWidth(ptr, r.Width)
	cgo_wxRect_SetHeight(ptr, r.Height)
}

// rectFromPtr converts a heap-allocated wxRect returned by the C layer into a
// Rect value and releases the native object.
func rectFromPtr(ptr unsafe.Pointer) Rect {
	if ptr == nil {
		return Rect{}
	}
	rect := Rect{X: cgo_wxRect_GetX(ptr), Y: cgo_wxRect_GetY(ptr),
		Width: cgo_wxRect_GetWidth(ptr), Height: cgo_wxRect_GetHeight(ptr)}
	cgo_wxRect_Delete(ptr)
	return rect
}

// RectFromPtr reads a borrowed native wxRect* into a Rect value without
// releasing it. Owner-draw callbacks (OnDrawItem/OnDrawBackground) receive such
// a rect: the control owns it and lends it only for the duration of the call.
// rectFromPtr must not be used there because it frees the pointer it is given.
func RectFromPtr(ptr unsafe.Pointer) Rect {
	if ptr == nil {
		return Rect{}
	}
	return Rect{X: cgo_wxRect_GetX(ptr), Y: cgo_wxRect_GetY(ptr),
		Width: cgo_wxRect_GetWidth(ptr), Height: cgo_wxRect_GetHeight(ptr)}
}
)GO";

    const fs::path path = out_dir / "types.go";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer);
    writer << kValueTypes;
}

// -------------------------------------------------------------------------
// event.go — the event-connection surface (Bind/Unbind and the C dispatcher)
// -------------------------------------------------------------------------

void GoEmitter::GenerateEventFile(const fs::path& out_dir)
{
    // Was hand-written as wx/event.go.  The import "C" preamble is part of the file, so the
    // emitted text is byte-identical to it after the generation banner.
    //
    // Emitted by BOTH `generate` and `generate-app`: the API tree's class files call
    // releaseEventBindings from this file, so the API command must supply it, while the app tree
    // keeps owning the Bind/Unbind surface it always had.  The text is a single constant, and the
    // app-surface banner matches, so either command regenerates exactly the same bytes.
    static constexpr std::string_view kEventSurface = R"GO(// Package wx — event binding for kwxGO.
//
// Bridges Go closures to the wxWidgets event system via the C callback
// mechanism in src/go_events.cpp.
//
// Flow:
//  1. Run() calls initEventCallback() which registers goEventDispatch
//     as the global C event callback via kwxGO_SetEventCallback.
//  2. Bind/BindId/BindIdRange record the registration key and its
//     runtime/cgo.Handle in eventBindHandles, then call kwxGO_Connect with the
//     handle value.
//  3. When an event fires, C calls goEventDispatch(fun, data, evt).
//     We recover the handle from data and call the stored Go closure.
//
// Ownership: every registration owns exactly one cgo.Handle and that handle is
// released exactly once -- by a later Bind that replaces the same key, by
// Unbind / UnbindId / UnbindIdRange for that key, or by releaseEventBindings,
// which the generated Delete of every EvtHandler-derived class calls before it
// destroys the native object. Nothing is released while the native handler can
// still dispatch, and a destroyed handler cannot leak its handles. The
// Bind/BindId/BindIdRange signatures and the dispatch path are unchanged.
package wx

/*
#include <stdint.h>

// Callback type and registration (src/go_events.cpp)
typedef void (*GoEventCallbackFunc)(void*, void*, void*);
extern void kwxGO_SetEventCallback(GoEventCallbackFunc callback);
extern int  kwxGO_Connect(void *obj, int first, int last, int type, void *data);
extern int  kwxGO_Disconnect(void *obj, int first, int last, int type);

// Forward-declare the Go-exported dispatcher with matching export attributes
// so CGo's generated redeclaration in _cgo_export.c is identical and harmless.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) void goEventDispatch(void *fun, void *data, void *evt);
#else
extern void __attribute__((visibility("default"))) goEventDispatch(void *fun, void *data, void *evt);
#endif

// C-level trampoline so Go code never needs to form C.goEventDispatch.
static void initGoEventCallback(void) {
    kwxGO_SetEventCallback(goEventDispatch);
}

// Clear the callback so no events dispatch into Go during shutdown.
static void clearGoEventCallback(void) {
    kwxGO_SetEventCallback(NULL);
}
*/
import "C"
import (
	"runtime/cgo"
	"sync"
	"unsafe"
)

// EventHandler is the Go callback signature for wx events.
// The *Event is only valid for the duration of the handler call.
type EventHandler func(evt *Event)

// initEventCallback registers goEventDispatch with the C layer.
// Called once by Run() before the event loop starts.
func initEventCallback() {
	C.initGoEventCallback()
}

// clearEventCallback removes the Go dispatch function so no events
// are routed into Go during wxWidgets shutdown / cleanup.
func clearEventCallback() {
	C.clearGoEventCallback()
}

//export goEventDispatch
func goEventDispatch(_ unsafe.Pointer, data unsafe.Pointer, evt unsafe.Pointer) {
	h := cgo.Handle(uintptr(data))
	if fn, ok := h.Value().(EventHandler); ok {
		// Event embeds the wrapped wxEvent chain, not BaseObject directly, so set
		// the pointer through the promoted SetPtr method.
		goEvt := &Event{}
		goEvt.SetPtr(evt)
		goEvt.SetBorrowed(true)
		fn(goEvt)
	}
}

// Bind connects a Go handler to an event type on this window/control.
// The handler fires whenever an event of the given type originates from
// this object (any ID).
func (o *EvtHandler) Bind(evtType int, fn EventHandler) {
	bindEvent(o.Ptr(), evtType, -1, -1, fn)
}

// BindId connects a Go handler to an event type for a specific command ID.
// Used for menu items, buttons with known IDs, etc.
func (o *EvtHandler) BindId(evtType int, id int, fn EventHandler) {
	bindEvent(o.Ptr(), evtType, id, id, fn)
}

// BindIdRange connects a Go handler to evtType for every command id in
// [first, last] inclusive. This is the Go equivalent of EVT_MENU_RANGE and
// EVT_UPDATE_UI_RANGE.
func (o *EvtHandler) BindIdRange(evtType int, first int, last int, fn EventHandler) {
	bindEvent(o.Ptr(), evtType, first, last, fn)
}

// Unbind disconnects all handlers for the given event type on this object.
func (o *EvtHandler) Unbind(evtType int) {
	unbindEvent(o.Ptr(), evtType, -1, -1)
}

// UnbindId disconnects all handlers for the given event type and ID.
func (o *EvtHandler) UnbindId(evtType int, id int) {
	unbindEvent(o.Ptr(), evtType, id, id)
}

// UnbindIdRange disconnects all handlers for the given event type and id range.
func (o *EvtHandler) UnbindIdRange(evtType int, first int, last int) {
	unbindEvent(o.Ptr(), evtType, first, last)
}

// eventBindKey identifies one Bind registration: the object, the event type and the
// command-id range it was installed for. Re-binding the same key replaces the handler.
type eventBindKey struct {
	obj     unsafe.Pointer
	evtType int
	first   int
	last    int
}

// eventBindHandles owns the cgo.Handle behind every live Bind registration. It is the
// only record of what must be released, so each handle is deleted exactly once: when a
// Bind replaces the same key, on Unbind*, or by releaseEventBindings at teardown.
var (
	eventBindMu      sync.Mutex
	eventBindHandles = make(map[eventBindKey]cgo.Handle)
)

// bindEvent installs fn and keeps its handle so it can be released on Unbind or at
// teardown.
func bindEvent(obj unsafe.Pointer, evtType int, first int, last int, fn EventHandler) {
	key := eventBindKey{obj: obj, evtType: evtType, first: first, last: last}
	handle := cgo.NewHandle(fn)
	eventBindMu.Lock()
	previous, replaced := eventBindHandles[key]
	eventBindHandles[key] = handle
	eventBindMu.Unlock()
	if replaced {
		previous.Delete()
	}
	C.kwxGO_Connect(obj, C.int(first), C.int(last), C.int(evtType), unsafe.Pointer(uintptr(handle)))
}

// unbindEvent disconnects the key and frees the handle Bind stored for it.
func unbindEvent(obj unsafe.Pointer, evtType int, first int, last int) {
	key := eventBindKey{obj: obj, evtType: evtType, first: first, last: last}
	eventBindMu.Lock()
	handle, bound := eventBindHandles[key]
	delete(eventBindHandles, key)
	eventBindMu.Unlock()
	if bound {
		handle.Delete()
	}
	C.kwxGO_Disconnect(obj, C.int(first), C.int(last), C.int(evtType))
}

// releaseEventBindings releases every handle Bind left on obj. The generated Delete of
// each EvtHandler-derived class calls it immediately before destroying the native object,
// so no event can fire on it afterwards. kwxGO_Disconnect is deliberately not called
// here: the wxEvtHandler and its connection table are about to be freed, and touching
// them would dereference a dying object.
func releaseEventBindings(obj unsafe.Pointer) {
	var released []cgo.Handle
	eventBindMu.Lock()
	for key, handle := range eventBindHandles {
		if key.obj == obj {
			released = append(released, handle)
			delete(eventBindHandles, key)
		}
	}
	eventBindMu.Unlock()
	for _, handle := range released {
		handle.Delete()
	}
}
)GO";

    const fs::path path = out_dir / "event.go";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer);
    writer << kEventSurface;
}

// -------------------------------------------------------------------------
// modalhook.go — Go closures for the wxModalDialogHook Enter/Exit overrides
// -------------------------------------------------------------------------
// The kwxModalDialogHook subclass forwards Enter and Exit to the function pointers
// installed by kwxModalDialogHook_SetOnEnter/SetOnExit (src/kwx_hooks.cpp:1248-1278),
// and cgo cannot turn a Go closure into a C function pointer.  This file adds the
// bridge wx/event.go already uses for events:
//   * NewModalDialogHook stashes a cgo.Handle in the hook's opaque object pointer —
//     the pObject Enter/Exit receive — so each dispatcher recovers the Go closures,
//   * the function pointers come from the C preamble, so Go never forms one.
// It is a separate file because a //export dispatcher needs a cgo preamble, and the
// class file (kwxmodaldialoghook_gen.go) is pure Go.
constexpr std::string_view kModalHookSurface = R"GO(package wx

/*
#include <stdint.h>

// Forward-declare the Go-exported dispatchers with matching export attributes so
// CGo's generated redeclaration in _cgo_export.h is identical and harmless.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) int kwxGoDispatchModalDialogHookEnter(void *state, void *dialog);
extern __declspec(dllexport) void kwxGoDispatchModalDialogHookExit(void *state, void *dialog);
#else
extern int kwxGoDispatchModalDialogHookEnter(void *state, void *dialog) __attribute__((visibility("default")));
extern void kwxGoDispatchModalDialogHookExit(void *state, void *dialog) __attribute__((visibility("default")));
#endif

// C-level trampolines returning the address of a dispatcher as a void * the hook
// setters accept; Go itself never forms a C function pointer.
static void *kwxGoModalDialogHookEnterPointer(void) {
    return (void *) kwxGoDispatchModalDialogHookEnter;
}

static void *kwxGoModalDialogHookExitPointer(void) {
    return (void *) kwxGoDispatchModalDialogHookExit;
}
*/
import "C"
import (
	"runtime/cgo"
	"sync"
	"unsafe"
)

// ModalDialogEnterHandler runs when a modal dialog is about to be shown: the Go
// equivalent of overriding wxModalDialogHook::Enter. Return ID_NONE to let
// wxWidgets show the dialog; any other id skips it and is returned from
// ShowModal(). The *Dialog is borrowed and must not be deleted.
type ModalDialogEnterHandler func(dialog *Dialog) int

// ModalDialogExitHandler runs after a modal dialog has been dismissed: the Go
// equivalent of overriding wxModalDialogHook::Exit. The *Dialog is borrowed.
type ModalDialogExitHandler func(dialog *Dialog)

// modalDialogHookState is what the C dispatchers recover from the hook's opaque
// object pointer: the caller's two Go handlers.
type modalDialogHookState struct {
	mu    sync.Mutex
	enter ModalDialogEnterHandler
	exit  ModalDialogExitHandler
}

// setEnter and setExit guard the handler fields against the //export dispatchers, which run
// on the thread showing the dialog while the setter runs on the caller's goroutine.
func (state *modalDialogHookState) setEnter(fn ModalDialogEnterHandler) {
	state.mu.Lock()
	defer state.mu.Unlock()
	state.enter = fn
}

func (state *modalDialogHookState) setExit(fn ModalDialogExitHandler) {
	state.mu.Lock()
	defer state.mu.Unlock()
	state.exit = fn
}

func (state *modalDialogHookState) getEnter() ModalDialogEnterHandler {
	state.mu.Lock()
	defer state.mu.Unlock()
	return state.enter
}

func (state *modalDialogHookState) getExit() ModalDialogExitHandler {
	state.mu.Lock()
	defer state.mu.Unlock()
	return state.exit
}

// modalDialogHookStates maps a hook's native pointer to the cgo handle holding its
// modalDialogHookState. ReleaseModalDialogHook deletes the entry.
var modalDialogHookStates sync.Map

// NewModalDialogHook creates a modal dialog hook whose Enter and Exit run the Go
// handlers; either handler may be nil. The hook is not registered yet: call
// Register to install it, Unregister to remove it, then ReleaseModalDialogHook to
// free it.
func NewModalDialogHook(enter ModalDialogEnterHandler, exit ModalDialogExitHandler) *KwxModalDialogHook {
	handle := cgo.NewHandle(&modalDialogHookState{enter: enter, exit: exit})
	ptr := cgo_kwxModalDialogHook_Create(unsafe.Pointer(uintptr(handle)))
	if ptr == nil {
		handle.Delete()
		return nil
	}
	hook := &KwxModalDialogHook{}
	hook.SetPtr(ptr)
	modalDialogHookStates.Store(ptr, handle)
	// The C setters take a function pointer, so the dispatchers are installed once
	// here; SetEnterHandler/SetExitHandler only replace the Go state.
	cgo_kwxModalDialogHook_SetOnEnter(ptr, C.kwxGoModalDialogHookEnterPointer())
	cgo_kwxModalDialogHook_SetOnExit(ptr, C.kwxGoModalDialogHookExitPointer())
	return hook
}

// SetEnterHandler replaces the Enter handler: the Go equivalent of
// kwxModalDialogHook_SetOnEnter, which stores a raw C function pointer. Install it
// before Register, because the hook can call it on the thread showing the dialog.
// It is a no-op on a hook that did not come from NewModalDialogHook.
func (o *KwxModalDialogHook) SetEnterHandler(fn ModalDialogEnterHandler) {
	if value, ok := modalDialogHookStates.Load(o.Ptr()); ok {
		value.(cgo.Handle).Value().(*modalDialogHookState).setEnter(fn)
	}
}

// SetExitHandler replaces the Exit handler: the Go equivalent of
// kwxModalDialogHook_SetOnExit. Same rules as SetEnterHandler.
func (o *KwxModalDialogHook) SetExitHandler(fn ModalDialogExitHandler) {
	if value, ok := modalDialogHookStates.Load(o.Ptr()); ok {
		value.(cgo.Handle).Value().(*modalDialogHookState).setExit(fn)
	}
}

// ReleaseModalDialogHook clears the hook's callbacks, drops its Go state and
// deletes the native hook. Call it after Unregister. It is a no-op for a borrowed
// wrapper, whose Delete does nothing either.
func ReleaseModalDialogHook(hook *KwxModalDialogHook) {
	if hook == nil {
		return
	}
	if value, ok := modalDialogHookStates.LoadAndDelete(hook.Ptr()); ok {
		value.(cgo.Handle).Delete()
	}
	cgo_kwxModalDialogHook_SetOnEnter(hook.Ptr(), nil)
	cgo_kwxModalDialogHook_SetOnExit(hook.Ptr(), nil)
	hook.Delete()
}

//export kwxGoDispatchModalDialogHookEnter
func kwxGoDispatchModalDialogHookEnter(state unsafe.Pointer, dialog unsafe.Pointer) C.int {
	if state == nil {
		return C.int(ID_NONE)
	}
	registration, ok := cgo.Handle(uintptr(state)).Value().(*modalDialogHookState)
	if !ok {
		return C.int(ID_NONE)
	}
	enterHandler := registration.getEnter()
	if enterHandler == nil {
		return C.int(ID_NONE)
	}
	return C.int(enterHandler(DialogFromPtr(dialog)))
}

//export kwxGoDispatchModalDialogHookExit
func kwxGoDispatchModalDialogHookExit(state unsafe.Pointer, dialog unsafe.Pointer) {
	if state == nil {
		return
	}
	registration, ok := cgo.Handle(uintptr(state)).Value().(*modalDialogHookState)
	if !ok {
		return
	}
	exitHandler := registration.getExit()
	if exitHandler == nil {
		return
	}
	exitHandler(DialogFromPtr(dialog))
}
)GO";

void GoEmitter::GenerateModalHookFile(const fs::path& out_dir)
{
    const fs::path path = out_dir / "modalhook.go";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer);
    writer << kModalHookSurface;
}

VerifyResult GoEmitter::Verify(const ParsedFFI& /* parsed_ffi */, const fs::path& /* directory */)
{
    VerifyResult result;
    result.success = false;
    result.messages.emplace_back("Go verify: use 'kwxgen verify' command instead");
    return result;
}

// -------------------------------------------------------------------------
// helpers_gen.go — utility functions used by generated code
// -------------------------------------------------------------------------

// One row per top-level function helpers_gen.go declares, in emission order (EndFile resolves
// the anchors with a forward scan).  The anchor is the exact leading text of the declaration in
// the emitted module, which is what CheckLayerTable claims and what EndFile resolves to a line.
// The unexported clientDataPtr is listed too: it is part of the module's layer.
static const std::array<LayerFunctionSpec, 14> kGoHelpersLayer = { {
    { .name = "clientDataPtr",
      .params = { "obj *ClientData" },
      .ret = "unsafe.Pointer",
      .summary = "clientDataPtr returns the native pointer of a client-data wrapper, or nil for "
                 "a nil wrapper.",
      .anchor = "func clientDataPtr(" },
    { .name = "NewWxString",
      .params = { "s string" },
      .ret = "*WxString",
      .summary = "NewWxString creates a heap-allocated wxString from a Go string.",
      .anchor = "func NewWxString(" },
    { .name = "WithWxString",
      .params = { "s string", "fn func(ws *WxString) T" },
      .ret = "T",
      .summary = "WithWxString borrows a wxString for the duration of fn and frees it on every "
                 "return path.",
      .anchor = "func WithWxString[T any](" },
    { .name = "WxStringToGoAndFree",
      .params = { "ptr unsafe.Pointer" },
      .ret = "string",
      .summary = "WxStringToGoAndFree converts a wxString pointer returned by a C wrapper into "
                 "a Go string, then frees the wxString.",
      .anchor = "func WxStringToGoAndFree(" },
    { .name = "WxStringToGo",
      .params = { "ptr unsafe.Pointer" },
      .ret = "string",
      .summary = "WxStringToGo converts a borrowed wxString pointer into a Go string WITHOUT "
                 "freeing it.",
      .anchor = "func WxStringToGo(" },
    { .name = "CStringToGoAndFree",
      .params = { "ptr unsafe.Pointer" },
      .ret = "string",
      .summary = "CStringToGoAndFree converts a strdup'ed UTF-8 C string returned by a C wrapper "
                 "into a Go string, then frees it with the library allocator.",
      .anchor = "func CStringToGoAndFree(" },
    { .name = "CStringToGo",
      .params = { "ptr unsafe.Pointer" },
      .ret = "string",
      .summary = "CStringToGo converts a borrowed UTF-8 C string returned by a C wrapper into a "
                 "Go string WITHOUT freeing it.",
      .anchor = "func CStringToGo(" },
    { .name = "NewSizePtr",
      .params = { "width, height int" },
      .ret = "unsafe.Pointer",
      .summary = "wxPoint, wxSize and wxRect are hand-maintained Go value types, so the "
                 "generated class files carry no constructor for them. NewSizePtr allocates a "
                 "native wxSize.",
      .anchor = "func NewSizePtr(" },
    { .name = "FreeSizePtr",
      .params = { "ptr unsafe.Pointer" },
      .ret = "void",
      .summary = {},
      .anchor = "func FreeSizePtr(" },
    { .name = "NewPointPtr",
      .params = { "x, y int" },
      .ret = "unsafe.Pointer",
      .summary = {},
      .anchor = "func NewPointPtr(" },
    { .name = "FreePointPtr",
      .params = { "ptr unsafe.Pointer" },
      .ret = "void",
      .summary = {},
      .anchor = "func FreePointPtr(" },
    { .name = "NewRectPtr",
      .params = { "x, y, width, height int" },
      .ret = "unsafe.Pointer",
      .summary = {},
      .anchor = "func NewRectPtr(" },
    { .name = "FreeRectPtr",
      .params = { "ptr unsafe.Pointer" },
      .ret = "void",
      .summary = {},
      .anchor = "func FreeRectPtr(" },
    { .name = "wxStringTable",
      .params = { "items []string" },
      .ret = "(unsafe.Pointer, func())",
      .summary = "wxStringTable packs items into one NUL-terminated UTF-8 block and returns a "
                 "pointer to a table of char* entries into that block, plus a release function.",
      .anchor = "func wxStringTable(" },
} };

void GoEmitter::GenerateHelpers(const fs::path& out_dir, SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "helpers_gen.go";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    // Assembled in memory so the recorder resolves its anchors against exactly the bytes that
    // are written to disk; the stream contents are unchanged.
    std::ostringstream buffer;
    WriteGeneratedHeader(buffer);
    buffer << "package wx\n";
    buffer << "\n";
    buffer << "import (\n";
    buffer << "\t\"runtime\"\n";
    buffer << "\t\"unsafe\"\n";
    buffer << ")\n";
    buffer << "\n";
    buffer << "// BaseObject is the root type for all non-window wxWidgets objects.\n";
    buffer << "// All generated non-window class structs embed this type directly or "
              "indirectly.\n";
    buffer << "type BaseObject struct {\n";
    buffer << "\tptr      unsafe.Pointer\n";
    buffer << "\tborrowed bool\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "// Ptr returns the underlying wxWidgets object pointer.\n";
    buffer << "func (o *BaseObject) Ptr() unsafe.Pointer { return o.ptr }\n";
    buffer << "\n";
    buffer << "// SetPtr sets the underlying wxWidgets object pointer.\n";
    buffer << "func (o *BaseObject) SetPtr(p unsafe.Pointer) { o.ptr = p }\n";
    buffer << "\n";
    buffer << "// Borrowed reports whether this wrapper is a non-owning view of a native "
              "object.\n";
    buffer << "func (o *BaseObject) Borrowed() bool { return o.borrowed }\n";
    buffer << "\n";
    buffer << "// SetBorrowed marks the wrapper as non-owning, so Delete() does not free it.\n";
    buffer << "func (o *BaseObject) SetBorrowed(b bool) { o.borrowed = b }\n";
    buffer << "\n";
    buffer << "// clientDataPtr returns the native pointer of a client-data wrapper, or nil for a "
              "nil\n";
    buffer << "// wrapper. A nil client data object is a legal argument: "
              "SetClientObject(index, nil)\n";
    buffer << "// detaches and deletes the object attached to that item.\n";
    buffer << "func clientDataPtr(obj *ClientData) unsafe.Pointer {\n";
    buffer << "\tif obj == nil {\n";
    buffer << "\t\treturn nil\n";
    buffer << "\t}\n";
    buffer << "\treturn obj.Ptr()\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "// BaseWindow is the root type for all window-derived wxWidgets objects.\n";
    buffer << "// All generated window class structs embed this type directly or "
              "indirectly.\n";
    buffer << "type BaseWindow struct{ BaseObject }\n";
    buffer << "\n";
    buffer << "// WxString wraps a heap-allocated wxString for bridging Go strings to the C++ "
              "API.\n";
    buffer << "// Create with NewWxString and always call Free() when done (typically via "
              "defer).\n";
    buffer << "type WxString struct {\n";
    buffer << "\tptr unsafe.Pointer\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "// NewWxString creates a heap-allocated wxString from a Go string.\n";
    buffer << "// The caller must call Free() when the wxString is no longer needed.\n";
    buffer << "func NewWxString(s string) *WxString { return &WxString{ptr: "
              "cgo_NewWxString(s)} "
              "}\n";
    buffer << "\n";
    buffer << "// Ptr returns the opaque wxString pointer for passing to generated C "
              "wrappers.\n";
    buffer << "func (w *WxString) Ptr() unsafe.Pointer { return w.ptr }\n";
    buffer << "\n";
    buffer << "// Free releases the underlying wxString. Safe to call multiple times.\n";
    buffer << "func (w *WxString) Free() {\n";
    buffer << "\tif w.ptr != nil {\n";
    buffer << "\t\tcgo_FreeWxString(w.ptr)\n";
    buffer << "\t\tw.ptr = nil\n";
    buffer << "\t}\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "// WithWxString borrows a wxString for the duration of fn and frees it on "
              "every\n";
    buffer << "// return path, including a panic. Do not store the pointer after fn "
              "returns.\n";
    buffer << "func WithWxString[T any](s string, fn func(ws *WxString) T) T {\n";
    buffer << "\tws := NewWxString(s)\n";
    buffer << "\tdefer ws.Free()\n";
    buffer << "\treturn fn(ws)\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "// WxStringToGoAndFree converts a wxString pointer returned by a C wrapper "
              "into a "
              "Go\n";
    buffer << "// string, then frees the wxString. The pointer must not be used after this "
              "call.\n";
    buffer << "// A NULL pointer is a wrapper's absent result and yields the empty string.\n";
    buffer << "func WxStringToGoAndFree(ptr unsafe.Pointer) string {\n";
    buffer << "\treturn cgo_WxStringToGoAndFree(ptr)\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "// WxStringToGo converts a borrowed wxString pointer into a Go string WITHOUT\n";
    buffer << "// freeing it. Use it for the `const wxString*` a callback receives as an\n";
    buffer << "// argument (for example the serializer/deserializer notebook name); that\n";
    buffer << "// string belongs to wxWidgets. Convert only a wxString allocated for you by a\n";
    buffer << "// wrapper with WxStringToGoAndFree.\n";
    buffer << "func WxStringToGo(ptr unsafe.Pointer) string {\n";
    buffer << "\treturn cgo_WxStringToGo(ptr)\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "// CStringToGoAndFree converts a strdup'ed UTF-8 C string returned by a C "
              "wrapper into a\n";
    buffer << "// Go string, then frees it with the library allocator. The pointer must not be "
              "used\n";
    buffer << "// after this call.\n";
    buffer << "func CStringToGoAndFree(ptr unsafe.Pointer) string {\n";
    buffer << "\treturn cgo_CStringToGoAndFree(ptr)\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "// CStringToGo converts a borrowed UTF-8 C string returned by a C wrapper into "
              "a Go\n";
    buffer << "// string WITHOUT freeing it. The buffer belongs to another object (or is one of "
              "the\n";
    buffer << "// call's own arguments), so it must not be released with wxCFree.\n";
    buffer << "func CStringToGo(ptr unsafe.Pointer) string {\n";
    buffer << "\treturn cgo_CStringToGo(ptr)\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "// wxPoint, wxSize and wxRect are hand-maintained Go value types, so the\n";
    buffer << "// generated class files carry no constructor for them. These helpers allocate a\n";
    buffer << "// native object for a C parameter that takes a TClass(wxPoint), TClass(wxSize)\n";
    buffer << "// or TClass(wxRect) pointer; wxWidgets copies the value during the call, so\n";
    buffer << "// release the handle with the matching Free* as soon as the call returns.\n";
    buffer << "func NewSizePtr(width, height int) unsafe.Pointer { return cgo_wxSize_Create(width, "
              "height) }\n";
    buffer << "\n";
    buffer << "func FreeSizePtr(ptr unsafe.Pointer) {\n";
    buffer << "\tif ptr != nil {\n";
    buffer << "\t\tcgo_wxSize_Delete(ptr)\n";
    buffer << "\t}\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "func NewPointPtr(x, y int) unsafe.Pointer { return cgo_wxPoint_Create(x, y) }\n";
    buffer << "\n";
    buffer << "func FreePointPtr(ptr unsafe.Pointer) {\n";
    buffer << "\tif ptr != nil {\n";
    buffer << "\t\tcgo_wxPoint_Delete(ptr)\n";
    buffer << "\t}\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "func NewRectPtr(x, y, width, height int) unsafe.Pointer {\n";
    buffer << "\treturn cgo_wxRect_Create(x, y, width, height)\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "func FreeRectPtr(ptr unsafe.Pointer) {\n";
    buffer << "\tif ptr != nil {\n";
    buffer << "\t\tcgo_wxRect_Delete(ptr)\n";
    buffer << "\t}\n";
    buffer << "}\n";
    buffer << "\n";
    buffer << "// wxStringTable packs items into one NUL-terminated UTF-8 block and returns\n";
    buffer << "// a pointer to a table of char* entries into that block, plus a release\n";
    buffer << "// function. wxRadioBox and similar constructors take `int count, char**\n";
    buffer << "// strings` rather than a wxArrayString, so the count must be len(items) and\n";
    buffer << "// the entries must be real char pointers. wxWidgets copies the strings\n";
    buffer << "// during the call, so the caller only has to keep the block alive until\n";
    buffer << "// the call returns: `defer release()`.\n";
    buffer << "func wxStringTable(items []string) (unsafe.Pointer, func()) {\n";
    buffer << "\tif len(items) == 0 {\n";
    buffer << "\t\treturn nil, func() {}\n";
    buffer << "\t}\n";
    buffer << "\n";
    buffer << "\ttotal := 0\n";
    buffer << "\tfor _, item := range items {\n";
    buffer << "\t\ttotal += len(item) + 1\n";
    buffer << "\t}\n";
    buffer << "\n";
    buffer << "\tblob := make([]byte, 0, total)\n";
    buffer << "\toffsets := make([]int, len(items))\n";
    buffer << "\tfor i, item := range items {\n";
    buffer << "\t\toffsets[i] = len(blob)\n";
    buffer << "\t\tblob = append(blob, item...)\n";
    buffer << "\t\tblob = append(blob, 0)\n";
    buffer << "\t}\n";
    buffer << "\n";
    buffer << "\t// The table stores char pointers into blob, not Go pointers, so the\n";
    buffer << "\t// memory handed to C passes the cgo pointer checks.\n";
    buffer << "\ttable := make([]uintptr, len(items))\n";
    buffer << "\tfor i, offset := range offsets {\n";
    buffer << "\t\ttable[i] = uintptr(unsafe.Pointer(&blob[offset]))\n";
    buffer << "\t}\n";
    buffer << "\n";
    buffer << "\treturn unsafe.Pointer(&table[0]), func() {\n";
    buffer << "\t\truntime.KeepAlive(blob)\n";
    buffer << "\t\truntime.KeepAlive(table)\n";
    buffer << "\t}\n";
    buffer << "}\n";

    const std::string text = buffer.str();
    writer << text;
    std::ignore = writer.Flush();

    if (recorder != nullptr)
    {
        recorder->BeginFile("helpers_gen.go");
        recorder->SetHelperGroup(
            "wx/helpers_gen.go",
            { "No helper outside this file; the Go runtime the generated package needs (app.go, "
              "types.go, event.go, xpm.go) is emitted by generate-app." });
        std::ignore = CheckLayerTable(kGoHelpersLayer, text, kGoLayerPrefixes, "wx/helpers_gen.go");
        for (const LayerFunctionSpec& row: kGoHelpersLayer)
        {
            recorder->AddHelper(SurfaceLayerItem { .name = std::string(row.name),
                                                   .params = row.params,
                                                   .ret = row.ret,
                                                   .summary = row.summary,
                                                   .anchor = std::string(row.anchor),
                                                   .owned = row.owned,
                                                   .dispose = row.dispose });
        }
        recorder->EndFile(text);
    }

    std::print(stderr,
               "  helpers_gen.go:   BaseObject + BaseWindow + WxString + wxStringTable helpers");
    if (!writer.WasWritten())
    {
        std::print(stderr, " (unchanged)");
    }
    std::println(stderr, "");
}

// -------------------------------------------------------------------------
// functions_gen.go — package-level free functions (e.g. kwxMessageBox → MessageBox)
// -------------------------------------------------------------------------

void GoEmitter::GenerateFreeFunctions(const ParsedFFI& parsed_ffi, const fs::path& out_dir,
                                      SurfaceRecorder* recorder)
{
    const std::vector<GoFreeFunction> free_functions = CollectFreeFunctions(parsed_ffi);

    // Always rewrite the file, even when the list is empty: a previous run's file may still
    // reference cgo_ glue for functions that no longer exist, which breaks the package.
    const fs::path path = out_dir / "functions_gen.go";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer);
    writer << "package wx\n\n";

    // Only wrapped classes produce a Go type that an owned return can name, so the
    // set is built exactly as GenerateClassFiles builds it.
    const std::unordered_set<std::string> policy_classes = CollectWrappedClasses(parsed_ffi);
    std::unordered_set<std::string> wrapped_classes;
    wrapped_classes.reserve(policy_classes.size());
    for (const std::string& wrapped_name: policy_classes)
    {
        if (!kAppValueClasses.contains(wrapped_name))
        {
            wrapped_classes.insert(wrapped_name);
        }
    }

    // Check if any emitted free function needs the "unsafe" import
    bool needs_unsafe = false;
    for (const auto& func: free_functions)
    {
        if (FunctionNeedsUnsafe(*func.decl, wrapped_classes))
        {
            needs_unsafe = true;
            break;
        }
    }
    if (needs_unsafe)
    {
        writer << "import \"unsafe\"\n\n";
    }

    if (recorder != nullptr)
    {
        recorder->BeginFile("functions_gen.go");
        recorder->SetFreeFile("functions_gen.go");
    }
    for (const auto& func: free_functions)
    {
        EmitFreeFunction(writer, *func.decl, func.go_name, wrapped_classes, recorder,
                         "functions_gen.go");
    }
    const size_t count = free_functions.size();

    if (recorder != nullptr)
    {
        recorder->EndFile(writer.str());
    }
    std::ignore = writer.Flush();
    std::println(stderr, "  functions_gen.go: {:L} free functions{}", count,
                 writer.WasWritten() ? "" : " (unchanged)");
}

// -------------------------------------------------------------------------
// constants_gen.go
// -------------------------------------------------------------------------

void GoEmitter::GenerateConstants(const ParsedFFI& parsed_ffi, const fs::path& out_dir,
                                  SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "constants_gen.go";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer);
    writer << "package wx\n\n";

    // One Go name per constant, sorted for stable output.
    std::vector<const ConstantDecl*> sorted = CollectConstants(parsed_ffi);
    std::ranges::sort(sorted,
                      [](const ConstantDecl* left, const ConstantDecl* right)
                      {
                          return left->constant_name < right->constant_name;
                      });

    // Enumeration values the C surface takes as a plain integer and exports no accessor for.
    const std::vector<EnumConstant> enum_constants = CollectEnumConstants(parsed_ffi);

    if (recorder != nullptr)
    {
        recorder->BeginFile("constants_gen.go");
        recorder->SetGroupFile("constants", "constants_gen.go");
    }
    writer << "var (\n";
    for (const ConstantDecl* constant: sorted)
    {
        writer << "\t" << constant->constant_name << " = " << GoConstantExpr(*constant) << "\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = constant->constant_name;
            item.usage = constant->constant_name;
            item.form = "const";
            item.anchor = "\t" + constant->constant_name + " =";
            const std::unordered_map<std::string, long long>::const_iterator value_iter =
                parsed_ffi.constant_values.find(constant->constant_name);
            if (value_iter != parsed_ffi.constant_values.end())
            {
                item.value = value_iter->second;
            }
            recorder->AddConstant(std::move(item));
        }
    }
    // Close the variable declaration group before opening the next one: a Go declaration group
    // runs to its own matching `)`, so a `const (` inside an unterminated `var (` is a parse error.
    writer << ")\n";

    if (!enum_constants.empty())
    {
        writer << "\n// Enumeration values accepted as plain integers by the C surface.\n";
        writer << "const (\n";
        for (const EnumConstant& enum_constant: enum_constants)
        {
            const std::string enum_name(enum_constant.name);
            writer << "\t" << enum_name << " int32 = " << enum_constant.value << "\n";
            if (recorder != nullptr)
            {
                SurfaceItem item;
                item.name = enum_name;
                item.usage = enum_name;
                item.form = "const";
                item.type = "int32";
                item.value = enum_constant.value;
                item.anchor = "\t" + enum_name + " int32 =";
                recorder->AddConstant(std::move(item));
            }
        }
        writer << ")\n";
    }

    if (recorder != nullptr)
    {
        recorder->EndFile(writer.str());
    }
    std::ignore = writer.Flush();
    std::println(stderr, "  constants_gen.go: {:L} constants{}",
                 sorted.size() + enum_constants.size(), writer.WasWritten() ? "" : " (unchanged)");
}

// -------------------------------------------------------------------------
// events_gen.go
// -------------------------------------------------------------------------

void GoEmitter::GenerateEvents(const ParsedFFI& parsed_ffi, const fs::path& out_dir,
                               SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "events_gen.go";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    if (recorder != nullptr)
    {
        recorder->BeginFile("events_gen.go");
    }

    WriteGeneratedHeader(writer);
    writer << "package wx\n\n";

    // Sort events by name for stable output
    std::vector<EventDecl> sorted = parsed_ffi.events;
    std::ranges::sort(sorted,
                      [](const EventDecl& left, const EventDecl& right)
                      {
                          return left.event_name < right.event_name;
                      });

    writer << "var (\n";
    for (const auto& event: sorted)
    {
        writer << "\t" << event.event_name << " = cgo_" << event.export_name << "()\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = event.event_name;
            item.usage = event.event_name;
            item.form = "const";
            item.type = "int";
            item.anchor = "\t" + event.event_name + " = cgo_";
            recorder->AddEvent(std::move(item));
        }
    }
    writer << ")\n";

    if (recorder != nullptr)
    {
        recorder->SetGroupFile("events", "events_gen.go");
        recorder->EndFile(writer.str());
    }
    std::ignore = writer.Flush();
    std::println(stderr, "  events_gen.go:    {:L} events{}", parsed_ffi.events.size(),
                 writer.WasWritten() ? "" : " (unchanged)");
}

// -------------------------------------------------------------------------
// event_types_gen.go — downcast helpers from *Event to a concrete event type
// -------------------------------------------------------------------------

// True when walking parent_map from `class_name` reaches "wxEvent".
[[nodiscard]] static bool
    IsEventDerived(const std::string& class_name,
                   const std::unordered_map<std::string, std::string>& parent_map)
{
    std::unordered_set<std::string> visited;
    std::string current = class_name;
    while (visited.insert(current).second)
    {
        const std::unordered_map<std::string, std::string>::const_iterator iter =
            parent_map.find(current);
        if (iter == parent_map.end())
        {
            return false;
        }
        if (iter->second == "wxEvent")
        {
            return true;
        }
        current = iter->second;
    }
    return false;
}

void GoEmitter::GenerateEventTypes(const ParsedFFI& parsed_ffi, const fs::path& out_dir)
{
    const fs::path path = out_dir / "event_types_gen.go";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    const std::unordered_set<std::string> class_types = CollectClassTypeNames(parsed_ffi);

    // Keep the C++ class name alongside the Go type name: the generated
    // downcast helper passes the class name to wxEvent_IsOfClass so the cast is
    // verified at runtime instead of being a blind reinterpretation.
    struct EventTypeName
    {
        std::string c_name;
        std::string go_name;
    };

    std::vector<EventTypeName> event_types;
    for (const auto& class_decl: parsed_ffi.classes)
    {
        const std::string& c_name = class_decl.name;
        if (c_name == "wxEvent" || kAppValueClasses.contains(c_name))
        {
            continue;
        }
        if (!IsEventDerived(c_name, parsed_ffi.parent_map))
        {
            continue;
        }
        if (!class_types.contains(StripPrefix(c_name)))
        {
            continue;
        }
        event_types.push_back({ c_name, StripPrefix(c_name) });
    }

    std::ranges::sort(event_types,
                      [](const EventTypeName& left, const EventTypeName& right)
                      {
                          return left.go_name < right.go_name;
                      });
    event_types.erase(std::unique(event_types.begin(), event_types.end(),
                                  [](const EventTypeName& left, const EventTypeName& right)
                                  {
                                      return left.go_name == right.go_name;
                                  }),
                      event_types.end());

    WriteGeneratedHeader(writer);
    writer << "package wx\n";

    for (const auto& event_type: event_types)
    {
        const std::string& c_name = event_type.c_name;
        const std::string& go_name = event_type.go_name;

        writer << "\n";
        writer << "// As" << go_name << " reinterprets evt as a *" << go_name
               << " without taking ownership.\n";
        writer << "// Returns nil when evt is not a " << c_name << " (runtime class check).\n";
        writer << "func As" << go_name << "(evt *Event) *" << go_name << " {\n";
        writer << "\tif evt == nil || !cgo_wxEvent_IsOfClass(evt.Ptr(), \"" << c_name << "\") {\n";
        writer << "\t\treturn nil\n";
        writer << "\t}\n";
        writer << "\tobj := &" << go_name << "{}\n";
        writer << "\tobj.SetPtr(evt.Ptr())\n";
        writer << "\tobj.SetBorrowed(true)\n";
        writer << "\treturn obj\n";
        writer << "}\n";
    }

    std::ignore = writer.Flush();
    std::print(stderr, "  event_types_gen.go: {:L} event classes", event_types.size());
    if (!writer.WasWritten())
    {
        std::print(stderr, " (unchanged)");
    }
    std::println(stderr, "");
}

// -------------------------------------------------------------------------
// keys_gen.go
// -------------------------------------------------------------------------

void GoEmitter::GenerateKeys(const ParsedFFI& parsed_ffi, const fs::path& out_dir,
                             SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "keys_gen.go";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    if (recorder != nullptr)
    {
        recorder->BeginFile("keys_gen.go");
    }

    WriteGeneratedHeader(writer);
    writer << "package wx\n\n";

    // Sort keys by name for stable output
    std::vector<KeyDecl> sorted = parsed_ffi.keys;
    std::ranges::sort(sorted,
                      [](const KeyDecl& left, const KeyDecl& right)
                      {
                          return left.key_name < right.key_name;
                      });

    writer << "var (\n";
    for (const auto& k: sorted)
    {
        writer << "\t" << k.key_name << " = cgo_" << k.export_name << "()\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = k.key_name;
            item.usage = k.key_name;
            item.form = "const";
            item.type = "int";
            item.anchor = "\t" + k.key_name + " = cgo_";
            recorder->AddKey(std::move(item));
        }
    }
    writer << ")\n";

    if (recorder != nullptr)
    {
        recorder->SetGroupFile("keys", "keys_gen.go");
        recorder->EndFile(writer.str());
    }
    std::ignore = writer.Flush();
    std::println(stderr, "  keys_gen.go:      {:L} keys{}", parsed_ffi.keys.size(),
                 writer.WasWritten() ? "" : " (unchanged)");
}

// -------------------------------------------------------------------------
// Class files: one file per class
// -------------------------------------------------------------------------

size_t GoEmitter::GenerateClassFiles(const ParsedFFI& parsed_ffi, const fs::path& out_dir,
                                     SurfaceRecorder* recorder)
{
    size_t file_count = 0;
    size_t written_count = 0;
    size_t method_count = 0;
    size_t skipped_methods = 0;

    // The app value types (wxPoint/wxSize/wxRect) are emitted by GenerateApp into wx/types.go,
    // so no <class>_gen.go wrapper is emitted for them.  kAppValueClasses is shared with the
    // free-function collision check and the event-type list.

    // Only include classes that will actually be generated.  The set comes from the shared
    // policy so a class is wrapped in Go exactly when it is wrapped everywhere.  This also
    // keeps parent-embed resolution from referencing a type that is never emitted — e.g.
    // wxObject has no wrapped methods, so "Object" is never defined, yet child classes would
    // try to embed it.  Those classes fall back to BaseObject instead.
    const std::unordered_set<std::string> policy_classes = CollectWrappedClasses(parsed_ffi);
    std::unordered_set<std::string> wrapped_classes;
    wrapped_classes.reserve(policy_classes.size());
    for (const std::string& wrapped_name: policy_classes)
    {
        if (!kAppValueClasses.contains(wrapped_name))
        {
            wrapped_classes.insert(wrapped_name);
        }
    }

    // Seed the package-wide emitted-name set with the canonical free functions so a class-block
    // declaration of one functions_gen.go already emits is skipped.
    std::unordered_set<std::string>& emitted_free_functions = EmittedFreeFunctionNames();
    emitted_free_functions.clear();
    for (const GoFreeFunction& free_func: CollectFreeFunctions(parsed_ffi))
    {
        emitted_free_functions.insert(free_func.go_name);
    }

    std::unordered_set<std::string> expected_class_files;
    expected_class_files.reserve(wrapped_classes.size());

    for (const auto& class_decl: parsed_ffi.classes)
    {
        if (!wrapped_classes.contains(class_decl.name))
        {
            continue;  // not in the shared policy, or defined in types.go
        }

        const std::string file_name = GoFileName(class_decl.name);
        expected_class_files.insert(file_name);

        const fs::path path = out_dir / file_name;
        ConditionalFileWriter writer(path);
        if (!writer.is_open())
        {
            ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
            continue;
        }

        if (recorder != nullptr)
        {
            recorder->BeginFile(file_name);
        }
        EmitClassFile(writer, class_decl, parsed_ffi, wrapped_classes, recorder);
        if (recorder != nullptr)
        {
            recorder->EndFile(writer.str());
        }
        if (writer.Flush())
        {
            ++written_count;
        }
        ++file_count;

        for (const auto& method: class_decl.methods)
        {
            if (IsValidFunction(method))
            {
                ++method_count;
            }
            else
            {
                ++skipped_methods;
            }
        }
    }

    const size_t removed_stale = RemoveStaleGoClassFiles(out_dir, expected_class_files);

    std::print(stderr, "  class files:      {:L} files, {:L} methods", file_count, method_count);
    if (skipped_methods > 0)
    {
        std::print(stderr, " ({:L} skipped)", skipped_methods);
    }
    std::print(stderr, " [{:L} written, {:L} unchanged", written_count, file_count - written_count);
    if (removed_stale > 0)
    {
        std::print(stderr, ", {:L} stale removed", removed_stale);
    }
    std::println(stderr, "]");

    return file_count;
}

// -------------------------------------------------------------------------
// wxDebugReportUpload server-reply hook
// -------------------------------------------------------------------------
// The wxDebugReportUpload OnServerReply override is reachable only through
// kwxDebugReportUpload_SetOnOnServerReply(self, void* pFunction), which stores a C
// function pointer.  cgo cannot convert a Go closure to one, and an //export shim in the
// sample would defeat the binding, so the raw setter is replaced by a registration that
// takes a plain Go closure:
//   * the C function pointer is a package-level //export dispatcher (declared in this
//     class file's cgo preamble, which is why the file has a preamble at all),
//   * the caller's closure and its native instance live in a cgo.Handle that is stashed in
//     the hook's opaque object pointer at construction time, so the dispatcher can find
//     them from the (state, reply) it receives.
// That is the same cgo.Handle + //export dispatch wx/event.go uses for event handlers.
constexpr std::string_view kServerReplyHookClass = "kwxDebugReportUpload";

[[nodiscard]] static bool IsServerReplyHookSetter(const FunctionDecl& func)
{
    return func.class_name == kServerReplyHookClass && func.method_name == "SetOnOnServerReply";
}

// cgo preamble + imports for the class file that carries the dispatcher.
constexpr std::string_view kServerReplyHookPreamble = R"GO(/*
// Forward-declare the Go-exported dispatcher with the matching export attributes so CGo's
// generated redeclaration in _cgo_export.h is identical and harmless.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) void kwxGoDispatchDebugReportUploadServerReply(void *state, void *reply);
#else
extern void __attribute__((visibility("default"))) kwxGoDispatchDebugReportUploadServerReply(void *state, void *reply);
#endif

// Address of the dispatcher as a C function pointer for the hook setter; Go itself never
// forms a C function pointer.
static void *kwxGoServerReplyDispatchPointer(void)
{
    return (void *) kwxGoDispatchDebugReportUploadServerReply;
}
*/
import "C"
import (
	"runtime/cgo"
	"sync"
	"unsafe"
)

)GO";

// Emit the closure registration that replaces the raw function-pointer setter, plus the
// constructor that creates the hook subclass so its opaque object pointer can carry the
// cgo.Handle the dispatcher recovers.
static void EmitServerReplyHookRegistration(std::ostream& output, const std::string& go_class_name,
                                            SurfaceRecorder* recorder)
{
    const std::string ctor_name = GoConstructorName(go_class_name, "Create");

    output << "// ServerReplyHandler receives the lines the server returned for an uploaded\n";
    output << "// report and reports whether the upload succeeded. Returning false fails the\n";
    output << "// upload, exactly as returning false from a wxDebugReportUpload::OnServerReply\n";
    output << "// override does.\n";
    output << "type ServerReplyHandler func(reply []string) bool\n\n";

    output << "// serverReplyState is what the C hook dispatcher recovers from the upload's\n";
    output << "// opaque hook object pointer: the caller's closure and its native instance.\n";
    output << "type serverReplyState struct {\n";
    output << "\tmu       sync.Mutex\n";
    output << "\thandler  ServerReplyHandler\n";
    output << "\tinstance unsafe.Pointer\n";
    output << "}\n\n";
    output << "// setHandler and getHandler guard handler against the //export dispatcher, which\n";
    output << "// reads it on the thread that finished the upload.\n";
    output << "func (state *serverReplyState) setHandler(fn ServerReplyHandler) {\n";
    output << "\tstate.mu.Lock()\n";
    output << "\tdefer state.mu.Unlock()\n";
    output << "\tstate.handler = fn\n";
    output << "}\n\n";
    output << "func (state *serverReplyState) getHandler() ServerReplyHandler {\n";
    output << "\tstate.mu.Lock()\n";
    output << "\tdefer state.mu.Unlock()\n";
    output << "\treturn state.handler\n";
    output << "}\n\n";

    output << "// serverReplyHandles maps an upload's native pointer to the cgo handle whose\n";
    output << "// value is its serverReplyState. Delete drops both.\n";
    output << "var serverReplyHandles sync.Map\n\n";

    output << "// " << ctor_name << " creates the upload through the " << kServerReplyHookClass
           << "\n";
    output << "// subclass, the only object that carries the OnServerReply hook. The hook's\n";
    output << "// opaque object pointer holds a cgo.Handle, so this constructor takes no pObject\n";
    output << "// argument.\n";
    output << "func " << ctor_name << "(url string, input string, action string) *" << go_class_name
           << " {\n";
    output << "\tstate := &serverReplyState{}\n";
    output << "\thandle := cgo.NewHandle(state)\n";
    output << "\twxUrl := NewWxString(url)\n";
    output << "\tdefer wxUrl.Free()\n";
    output << "\twxInput := NewWxString(input)\n";
    output << "\tdefer wxInput.Free()\n";
    output << "\twxAction := NewWxString(action)\n";
    output << "\tdefer wxAction.Free()\n";
    output << "\tptr := cgo_" << kServerReplyHookClass
           << "_Create(unsafe.Pointer(uintptr(handle)), wxUrl.Ptr(), wxInput.Ptr(), "
              "wxAction.Ptr())\n";
    output << "\tif ptr == nil {\n";
    output << "\t\thandle.Delete()\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tstate.instance = ptr\n";
    output << "\tserverReplyHandles.Store(ptr, handle)\n";
    output << "\tobj := &" << go_class_name << "{}\n";
    output << "\tobj.SetPtr(ptr)\n";
    output << "\treturn obj\n";
    output << "}\n\n";

    output << "// SetOnServerReply installs fn as this upload's OnServerReply callback. fn runs\n";
    output << "// on the thread that finished the upload and receives the server's reply lines.\n";
    output << "// It is a no-op on a wrapper that did not come from " << ctor_name << ".\n";
    output << "func (" << kReceiverVar << " *" << go_class_name
           << ") SetOnServerReply(fn ServerReplyHandler) {\n";
    output << "\tvalue, ok := serverReplyHandles.Load(" << kReceiverVar << ".Ptr())\n";
    output << "\tif !ok {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tvalue.(cgo.Handle).Value().(*serverReplyState).setHandler(fn)\n";
    output << "\tcgo_" << kServerReplyHookClass << "_SetOnOnServerReply(" << kReceiverVar
           << ".Ptr(), C.kwxGoServerReplyDispatchPointer())\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchDebugReportUploadServerReply\n";
    output << "func kwxGoDispatchDebugReportUploadServerReply(state unsafe.Pointer, reply "
              "unsafe.Pointer) {\n";
    output << "\tif state == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tregistration, ok := cgo.Handle(uintptr(state)).Value().(*serverReplyState)\n";
    output << "\tif !ok || reply == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\thandler := registration.getHandler()\n";
    output << "\tif handler == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tcount := cgo_wxArrayString_GetCount(reply)\n";
    output << "\tlines := make([]string, 0, count)\n";
    output << "\tfor index := 0; index < count; index++ {\n";
    output << "\t\tlines = append(lines, WxStringToGo(cgo_wxArrayString_Item(reply, "
              "index)))\n";
    output << "\t}\n";
    output << "\tif !handler(lines) {\n";
    output << "\t\tcgo_" << kServerReplyHookClass
           << "_SetOnServerReplyResult(registration.instance, false)\n";
    output << "\t}\n";
    output << "}\n\n";

    if (recorder != nullptr)
    {
        SurfaceMethod ctor_record;
        ctor_record.name = ctor_name;
        ctor_record.kind = "function";
        ctor_record.params = { "url string", "input string", "action string" };
        ctor_record.ret = "*" + go_class_name;
        ctor_record.anchor = "func " + ctor_name + "(";
        ctor_record.owned = true;
        recorder->AddCtor(go_class_name, std::move(ctor_record));

        SurfaceMethod hook_record;
        hook_record.name = "SetOnServerReply";
        hook_record.cpp = "SetOnOnServerReply";
        hook_record.params = { "fn ServerReplyHandler" };
        hook_record.ret = "void";
        hook_record.anchor =
            "func (" + std::string(kReceiverVar) + " *" + go_class_name + ") SetOnServerReply(";
        hook_record.failure = "none";
        hook_record.notes.emplace_back(
            "Go closure registration; the C hook dispatcher passes the reply lines");
        recorder->AddMethod(go_class_name, std::move(hook_record));
    }
}

// -------------------------------------------------------------------------
// wxFileDialogCustomizeHook hook callbacks
// -------------------------------------------------------------------------
// wxFileDialogCustomizeHook_Create() takes three raw C function pointers, which cgo cannot
// form from a Go closure.  The class is emitted the same way as the wxDebugReportUpload
// hook above: one //export dispatcher per virtual override, declared in this class file's
// cgo preamble, plus a cgo.Handle stashed in the hook's opaque object pointer so each
// dispatcher recovers the caller's Go callbacks.
constexpr std::string_view kFileDialogCustomizeHookClass = "wxFileDialogCustomizeHook";

// cgo preamble + imports for the class file that carries the three dispatchers.
constexpr std::string_view kFileDialogCustomizeHookPreamble = R"GO(/*
// Forward-declare the Go-exported dispatchers with the matching export attributes so CGo's
// generated redeclaration in _cgo_export.h is identical and harmless.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) void kwxGoDispatchFileDialogCustomizeAdd(void *state, void *customizer);
extern __declspec(dllexport) void kwxGoDispatchFileDialogCustomizeUpdate(void *state);
extern __declspec(dllexport) void kwxGoDispatchFileDialogCustomizeTransfer(void *state);
#else
extern void __attribute__((visibility("default"))) kwxGoDispatchFileDialogCustomizeAdd(void *state, void *customizer);
extern void __attribute__((visibility("default"))) kwxGoDispatchFileDialogCustomizeUpdate(void *state);
extern void __attribute__((visibility("default"))) kwxGoDispatchFileDialogCustomizeTransfer(void *state);
#endif

// Addresses of the dispatchers as the C function pointers wxFileDialogCustomizeHook_Create()
// expects; Go itself never forms a C function pointer.
static void *kwxGoFileDialogCustomizeAddPointer(void)
{
    return (void *) kwxGoDispatchFileDialogCustomizeAdd;
}

static void *kwxGoFileDialogCustomizeUpdatePointer(void)
{
    return (void *) kwxGoDispatchFileDialogCustomizeUpdate;
}

static void *kwxGoFileDialogCustomizeTransferPointer(void)
{
    return (void *) kwxGoDispatchFileDialogCustomizeTransfer;
}
*/
import "C"
import (
	"runtime/cgo"
	"sync"
	"unsafe"
)

)GO";

// Emit the Go-callable hook: the callback types, the handle table, the constructor that
// installs them through wxFileDialogCustomizeHook_Create(), and the three //export
// dispatchers that forward each override to the Go callbacks it recovered.
static void EmitFileDialogCustomizeHookRegistration(std::ostream& output,
                                                    const std::string& go_class_name,
                                                    SurfaceRecorder* recorder)
{
    const std::string ctor_name = GoConstructorName(go_class_name, "Create");

    output << "// FileDialogCustomizeAddHandler adds the hook's controls to the dialog. The\n";
    output << "// customizer, and every control it returns, is only valid for the duration of\n";
    output << "// the call, so keep the control pointers and never the customizer.\n";
    output << "type FileDialogCustomizeAddHandler func(customizer *FileDialogCustomize)\n\n";

    output << "// FileDialogCustomizeUpdateHandler is called when the dialog re-lays out the\n";
    output << "// custom controls and, on accept, when their data has to be read back.\n";
    output << "type FileDialogCustomizeUpdateHandler func()\n\n";

    output << "// fileDialogCustomizeHookState is what a dispatcher recovers from the hook's\n";
    output << "// opaque object pointer: the caller's Go callbacks.\n";
    output << "type fileDialogCustomizeHookState struct {\n";
    output << "\taddControls    FileDialogCustomizeAddHandler\n";
    output << "\tupdateControls FileDialogCustomizeUpdateHandler\n";
    output << "\ttransferData   FileDialogCustomizeUpdateHandler\n";
    output << "}\n\n";

    output << "// fileDialogCustomizeHookHandles maps a hook's native pointer to the cgo handle\n";
    output << "// whose value is its fileDialogCustomizeHookState. Delete drops both.\n";
    output << "var fileDialogCustomizeHookHandles sync.Map\n\n";

    output << "// " << ctor_name
           << " creates a hook that calls the given Go functions: addControls\n";
    output << "// when the dialog asks the hook to add its controls, updateControls when it\n";
    output << "// re-lays them out, and transferData when the dialog is accepted. A nil function\n";
    output
        << "// is skipped. Pass the hook to SetCustomizeHook; Delete() releases the native hook\n";
    output << "// and this registration.\n";
    output << "func " << ctor_name
           << "(addControls FileDialogCustomizeAddHandler, updateControls "
              "FileDialogCustomizeUpdateHandler, transferData "
              "FileDialogCustomizeUpdateHandler) *"
           << go_class_name << " {\n";
    output << "\tstate := &fileDialogCustomizeHookState{addControls: addControls, "
              "updateControls: updateControls, transferData: transferData}\n";
    output << "\thandle := cgo.NewHandle(state)\n";
    output << "\tptr := cgo_" << kFileDialogCustomizeHookClass
           << "_Create(unsafe.Pointer(uintptr(handle)), "
              "C.kwxGoFileDialogCustomizeAddPointer(), "
              "C.kwxGoFileDialogCustomizeUpdatePointer(), "
              "C.kwxGoFileDialogCustomizeTransferPointer())\n";
    output << "\tif ptr == nil {\n";
    output << "\t\thandle.Delete()\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tfileDialogCustomizeHookHandles.Store(ptr, handle)\n";
    output << "\tobj := &" << go_class_name << "{}\n";
    output << "\tobj.SetPtr(ptr)\n";
    output << "\treturn obj\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchFileDialogCustomizeAdd\n";
    output << "func kwxGoDispatchFileDialogCustomizeAdd(state unsafe.Pointer, customizer "
              "unsafe.Pointer) {\n";
    output << "\tif state == nil || customizer == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tregistration, ok := cgo.Handle(uintptr(state)).Value().(*"
              "fileDialogCustomizeHookState)\n";
    output << "\tif !ok || registration.addControls == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tregistration.addControls(FileDialogCustomizeFromPtr(customizer))\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchFileDialogCustomizeUpdate\n";
    output << "func kwxGoDispatchFileDialogCustomizeUpdate(state unsafe.Pointer) {\n";
    output << "\tif state == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tregistration, ok := cgo.Handle(uintptr(state)).Value().(*"
              "fileDialogCustomizeHookState)\n";
    output << "\tif !ok || registration.updateControls == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tregistration.updateControls()\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchFileDialogCustomizeTransfer\n";
    output << "func kwxGoDispatchFileDialogCustomizeTransfer(state unsafe.Pointer) {\n";
    output << "\tif state == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tregistration, ok := cgo.Handle(uintptr(state)).Value().(*"
              "fileDialogCustomizeHookState)\n";
    output << "\tif !ok || registration.transferData == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tregistration.transferData()\n";
    output << "}\n\n";

    if (recorder != nullptr)
    {
        SurfaceMethod ctor_record;
        ctor_record.name = ctor_name;
        ctor_record.kind = "function";
        ctor_record.params = { "addControls FileDialogCustomizeAddHandler",
                               "updateControls FileDialogCustomizeUpdateHandler",
                               "transferData FileDialogCustomizeUpdateHandler" };
        ctor_record.ret = "*" + go_class_name;
        ctor_record.anchor = "func " + ctor_name + "(";
        ctor_record.owned = true;
        recorder->AddCtor(go_class_name, std::move(ctor_record));
    }
}

// -------------------------------------------------------------------------
// wxFileDialog extra-control creator
// -------------------------------------------------------------------------
// wxFileDialog_SetExtraControlCreator(self, void* pFunction) stores a raw
// kwxFileDialogExtraControlCallback (src/wx_filedialog.cpp) that builds and returns the extra
// control, which cgo cannot form from a Go closure.  The raw setter is replaced by a closure
// setter built on the same //export dispatcher mechanism as the hooks above.  That callback has
// no state argument: the C wrapper passes the dialog it is building for as the callback's first
// argument, and a throwaway parent window on MSW's measuring call.  The dispatcher therefore
// looks the creator up by the dialog pointer it was registered for and falls back to the most
// recent registration when that pointer names no dialog.
constexpr std::string_view kFileDialogExtraControlClass = "wxFileDialog";

// True for the raw setter whose parameter is a C function pointer.
[[nodiscard]] static bool IsFileDialogExtraControlSetter(const FunctionDecl& func)
{
    return func.class_name == kFileDialogExtraControlClass &&
           func.method_name == "SetExtraControlCreator";
}

// cgo preamble + imports for the class file that carries the dispatcher.
constexpr std::string_view kFileDialogExtraControlPreamble = R"GO(/*
// Forward-declare the Go-exported dispatcher with the matching export attributes so CGo's
// generated redeclaration in _cgo_export.h is identical and harmless.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) void kwxGoDispatchFileDialogExtraControl(void *parent, void *arg1, void *arg2);
#else
extern void __attribute__((visibility("default"))) kwxGoDispatchFileDialogExtraControl(void *parent, void *arg1, void *arg2);
#endif

// Address of the dispatcher as the C function pointer wxFileDialog_SetExtraControlCreator()
// stores; Go itself never forms a C function pointer.
static void *kwxGoFileDialogExtraControlPointer(void)
{
    return (void *) kwxGoDispatchFileDialogExtraControl;
}
*/
import "C"
import (
	"sync"
	"unsafe"
)

)GO";

// Emit the creator type, the per-dialog registration table, the closure setter and the
// //export dispatcher its C function pointer resolves to.
static void EmitFileDialogExtraControlCreator(std::ostream& output,
                                              const std::string& go_class_name,
                                              SurfaceRecorder* recorder)
{
    const std::string setter_name = "SetExtraControlCreator";

    output << "// FileDialogExtraControlCreator builds the dialog's extra control panel. It\n";
    output << "// receives the window the panel must be created in and must add the panel to\n";
    output << "// it; the first child it adds becomes the dialog's extra control.\n";
    output << "type FileDialogExtraControlCreator func(parent *Window) *Window\n\n";

    output << "// fileDialogExtraControlCreators maps a dialog's native pointer to the creator\n";
    output << "// registered for it. The nil key holds the most recent registration, because the\n";
    output << "// MSW measuring call passes a throwaway parent that names no dialog.\n";
    output << "var fileDialogExtraControlCreators sync.Map\n\n";

    output << "// " << setter_name
           << " installs creator as the dialog's old-style extra control.\n";
    output << "// A nil creator clears the registration. The result reports whether the dialog\n";
    output << "// supports extra controls.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name << ") " << setter_name
           << "(creator FileDialogExtraControlCreator) bool {\n";
    output << "\tif creator == nil {\n";
    output << "\t\tfileDialogExtraControlCreators.Delete(" << kReceiverVar << ".Ptr())\n";
    output << "\t\tfileDialogExtraControlCreators.Delete(unsafe.Pointer(nil))\n";
    output << "\t\tcgo_" << kFileDialogExtraControlClass << "_SetExtraControlCreator("
           << kReceiverVar << ".Ptr(), nil)\n";
    output << "\t\treturn false\n";
    output << "\t}\n";
    output << "\tfileDialogExtraControlCreators.Store(" << kReceiverVar << ".Ptr(), creator)\n";
    output << "\tfileDialogExtraControlCreators.Store(unsafe.Pointer(nil), creator)\n";
    output << "\tinstalled := cgo_" << kFileDialogExtraControlClass << "_" << setter_name << "("
           << kReceiverVar << ".Ptr(), C.kwxGoFileDialogExtraControlPointer())\n";
    output << "\tif !installed {\n";
    output << "\t\tfileDialogExtraControlCreators.Delete(" << kReceiverVar << ".Ptr())\n";
    output << "\t}\n";
    output << "\treturn installed\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchFileDialogExtraControl\n";
    output << "func kwxGoDispatchFileDialogExtraControl(parent unsafe.Pointer, arg1 "
              "unsafe.Pointer, arg2 unsafe.Pointer) {\n";
    output << "\tif parent == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tvalue, ok := fileDialogExtraControlCreators.Load(parent)\n";
    output << "\tif !ok {\n";
    output << "\t\tvalue, ok = fileDialogExtraControlCreators.Load(unsafe.Pointer(nil))\n";
    output << "\t\tif !ok {\n";
    output << "\t\t\treturn\n";
    output << "\t\t}\n";
    output << "\t}\n";
    output << "\tcreator, ok := value.(FileDialogExtraControlCreator)\n";
    output << "\tif !ok || creator == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tcreator(WindowFromPtr(parent))\n";
    output << "}\n\n";

    if (recorder != nullptr)
    {
        SurfaceMethod setter_record;
        setter_record.name = setter_name;
        setter_record.params = { "creator FileDialogExtraControlCreator" };
        setter_record.ret = "bool";
        setter_record.anchor =
            "func (" + std::string(kReceiverVar) + " *" + go_class_name + ") " + setter_name + "(";
        setter_record.failure = "none";
        setter_record.notes.emplace_back(
            "Go closure registration; the C wrapper builds the panel from the closure");
        recorder->AddMethod(go_class_name, std::move(setter_record));
    }
}

// -------------------------------------------------------------------------
// kwxAddRemoveAdaptor action and predicate callbacks
// -------------------------------------------------------------------------
// kwxAddRemoveAdaptor overrides OnAdd, OnRemove, CanAdd and CanRemove, and the only
// way to set those overrides is kwxAddRemoveAdaptor_SetOnAdd & siblings, which cast
// their pointer argument to kwxAddRemoveVoidFn / kwxAddRemoveBoolFn
// (kxFFI/include/kwx_helper_hooks.h).  cgo cannot turn a Go closure into a C function
// pointer, so the four raw setters are replaced by closure setters built on the same
// cgo.Handle + //export dispatcher mechanism as the two hooks above.  The C helper
// passes its own opaque m_object pointer back as the first argument of every callback,
// so the constructor seeds that pointer with a cgo.Handle.  CanAdd/CanRemove run on
// every button-state refresh and return the bool the Go predicate decides.
constexpr std::string_view kAddRemoveHookClass = "kwxAddRemoveAdaptor";

// True for the four raw setters whose parameter is a C function pointer.
[[nodiscard]] static bool IsAddRemoveHookSetter(const FunctionDecl& func)
{
    if (func.class_name != kAddRemoveHookClass)
    {
        return false;
    }
    return func.method_name == "SetOnAdd" || func.method_name == "SetOnRemove" ||
           func.method_name == "SetOnCanAdd" || func.method_name == "SetOnCanRemove";
}

// cgo preamble + imports for the class file that carries the four dispatchers.
constexpr std::string_view kAddRemoveHookPreamble = R"GO(/*
// Forward-declare the Go-exported dispatchers with the matching export attributes so CGo's
// generated redeclaration in _cgo_export.h is identical and harmless.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) void kwxGoDispatchAddRemoveOnAdd(void *state, void *arg1, void *arg2);
extern __declspec(dllexport) void kwxGoDispatchAddRemoveOnRemove(void *state, void *arg1, void *arg2);
extern __declspec(dllexport) int kwxGoDispatchAddRemoveCanAdd(void *state, void *arg1, void *arg2);
extern __declspec(dllexport) int kwxGoDispatchAddRemoveCanRemove(void *state, void *arg1, void *arg2);
#else
extern void __attribute__((visibility("default"))) kwxGoDispatchAddRemoveOnAdd(void *state, void *arg1, void *arg2);
extern void __attribute__((visibility("default"))) kwxGoDispatchAddRemoveOnRemove(void *state, void *arg1, void *arg2);
extern int __attribute__((visibility("default"))) kwxGoDispatchAddRemoveCanAdd(void *state, void *arg1, void *arg2);
extern int __attribute__((visibility("default"))) kwxGoDispatchAddRemoveCanRemove(void *state, void *arg1, void *arg2);
#endif

// Address of each dispatcher as the C function pointer its setter stores; Go itself never
// forms a C function pointer.
static void *kwxGoAddRemoveOnAddPointer(void)
{
    return (void *) kwxGoDispatchAddRemoveOnAdd;
}

static void *kwxGoAddRemoveOnRemovePointer(void)
{
    return (void *) kwxGoDispatchAddRemoveOnRemove;
}

static void *kwxGoAddRemoveCanAddPointer(void)
{
    return (void *) kwxGoDispatchAddRemoveCanAdd;
}

static void *kwxGoAddRemoveCanRemovePointer(void)
{
    return (void *) kwxGoDispatchAddRemoveCanRemove;
}
*/
import "C"
import (
	"runtime/cgo"
	"sync"
	"unsafe"
)

)GO";

// Emit one closure setter plus the //export dispatcher its C function pointer resolves
// to.  `returns_bool` selects the kwxAddRemoveBoolFn shape (CanAdd/CanRemove) instead of
// the kwxAddRemoveVoidFn shape (OnAdd/OnRemove).
static void EmitAddRemoveHookCallback(std::ostream& output, const std::string& go_class_name,
                                      std::string_view method, std::string_view dispatcher,
                                      std::string_view pointer_fn, std::string_view field,
                                      std::string_view handler_type, std::string_view summary,
                                      bool returns_bool)
{
    output << "// " << method << " installs fn as this adaptor's " << summary
           << ". It is a no-op\n";
    output << "// on an adaptor created with a non-nil opaque object pointer.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name << ") " << method << "(fn "
           << handler_type << ") {\n";
    output << "\tstate := " << kReceiverVar << ".hookState()\n";
    output << "\tif state == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tstate.mu.Lock()\n";
    output << "\tstate." << field << " = fn\n";
    output << "\tstate.mu.Unlock()\n";
    output << "\tcgo_" << kAddRemoveHookClass << "_" << method << "(" << kReceiverVar
           << ".Ptr(), C." << pointer_fn << "())\n";
    output << "}\n\n";

    output << "//export " << dispatcher << "\n";
    output << "func " << dispatcher
           << "(state unsafe.Pointer, arg1 unsafe.Pointer, arg2 unsafe.Pointer)";
    output << (returns_bool ? " C.int {\n" : " {\n");
    output << "\tif state == nil {\n";
    output << (returns_bool ? "\t\treturn 0\n" : "\t\treturn\n");
    output << "\t}\n";
    output << "\tregistration, ok := cgo.Handle(uintptr(state)).Value().(*addRemoveHookState)\n";
    output << "\tif !ok {\n";
    output << (returns_bool ? "\t\treturn 0\n" : "\t\treturn\n");
    output << "\t}\n";
    output << "\tregistration.mu.Lock()\n";
    output << "\tcallback := registration." << field << "\n";
    output << "\tregistration.mu.Unlock()\n";
    output << "\tif callback == nil {\n";
    output << (returns_bool ? "\t\treturn 0\n" : "\t\treturn\n");
    output << "\t}\n";
    if (returns_bool)
    {
        output << "\tif callback() {\n";
        output << "\t\treturn 1\n";
        output << "\t}\n";
        output << "\treturn 0\n";
    }
    else
    {
        output << "\tcallback()\n";
    }
    output << "}\n\n";
}

// Emit the callback types, the handle table, the constructor that seeds the subclass's
// opaque object pointer with a cgo.Handle, the four closure setters and the four //export
// dispatchers that forward each override to the Go callback it recovered.
static void EmitAddRemoveHookRegistration(std::ostream& output, const std::string& go_class_name,
                                          SurfaceRecorder* recorder)
{
    const std::string ctor_name = GoConstructorName(go_class_name, "Create");

    output << "// AddRemoveAction is the adaptor's OnAdd or OnRemove action. It runs on the\n";
    output << "// UI thread when the user presses the corresponding button.\n";
    output << "type AddRemoveAction func()\n\n";

    output << "// AddRemoveCan decides whether the adaptor's add or remove action is currently\n";
    output << "// allowed. It runs on the UI thread every time the control refreshes the button\n";
    output << "// state, so it must be cheap and must not modify the control.\n";
    output << "type AddRemoveCan func() bool\n\n";

    output << "// addRemoveHookState is what the C hook dispatchers recover from the adaptor's\n";
    output << "// opaque object pointer: the caller's callbacks.\n";
    output << "type addRemoveHookState struct {\n";
    output << "\tmu        sync.Mutex\n";
    output << "\tonAdd     AddRemoveAction\n";
    output << "\tonRemove  AddRemoveAction\n";
    output << "\tcanAdd    AddRemoveCan\n";
    output << "\tcanRemove AddRemoveCan\n";
    output << "}\n\n";

    output
        << "// addRemoveHandles maps an adaptor's native pointer to the cgo handle whose value\n";
    output << "// is its addRemoveHookState. Delete drops both.\n";
    output << "var addRemoveHandles sync.Map\n\n";

    output << "// " << ctor_name << " creates the adaptor through the " << kAddRemoveHookClass
           << "\n";
    output << "// subclass. A nil pObject seeds the subclass's opaque object pointer with a\n";
    output << "// cgo.Handle so the OnAdd/OnRemove/CanAdd/CanRemove callbacks can reach Go; pass\n";
    output << "// nil unless the C++ side expects an opaque pointer of its own.\n";
    output << "func " << ctor_name << "(pObject unsafe.Pointer) *" << go_class_name << " {\n";
    output << "\tvar handle cgo.Handle\n";
    output << "\tif pObject == nil {\n";
    output << "\t\thandle = cgo.NewHandle(&addRemoveHookState{})\n";
    output << "\t\tpObject = unsafe.Pointer(uintptr(handle))\n";
    output << "\t}\n";
    output << "\tptr := cgo_" << kAddRemoveHookClass << "_Create(pObject)\n";
    output << "\tif ptr == nil {\n";
    output << "\t\tif handle != 0 {\n";
    output << "\t\t\thandle.Delete()\n";
    output << "\t\t}\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tif handle != 0 {\n";
    output << "\t\taddRemoveHandles.Store(ptr, handle)\n";
    output << "\t}\n";
    output << "\tobj := &" << go_class_name << "{}\n";
    output << "\tobj.SetPtr(ptr)\n";
    output << "\treturn obj\n";
    output << "}\n\n";

    output << "// hookState returns the callbacks registered for this adaptor, or nil when its\n";
    output << "// opaque object pointer was supplied by the caller instead of seeded here.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name
           << ") hookState() *addRemoveHookState {\n";
    output << "\tvalue, ok := addRemoveHandles.Load(" << kReceiverVar << ".Ptr())\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tstate, ok := value.(cgo.Handle).Value().(*addRemoveHookState)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\treturn state\n";
    output << "}\n\n";

    EmitAddRemoveHookCallback(output, go_class_name, "SetOnAdd", "kwxGoDispatchAddRemoveOnAdd",
                              "kwxGoAddRemoveOnAddPointer", "onAdd", "AddRemoveAction",
                              "OnAdd action", false);
    EmitAddRemoveHookCallback(output, go_class_name, "SetOnRemove",
                              "kwxGoDispatchAddRemoveOnRemove", "kwxGoAddRemoveOnRemovePointer",
                              "onRemove", "AddRemoveAction", "OnRemove action", false);
    EmitAddRemoveHookCallback(output, go_class_name, "SetOnCanAdd", "kwxGoDispatchAddRemoveCanAdd",
                              "kwxGoAddRemoveCanAddPointer", "canAdd", "AddRemoveCan",
                              "CanAdd predicate", true);
    EmitAddRemoveHookCallback(output, go_class_name, "SetOnCanRemove",
                              "kwxGoDispatchAddRemoveCanRemove", "kwxGoAddRemoveCanRemovePointer",
                              "canRemove", "AddRemoveCan", "CanRemove predicate", true);

    if (recorder != nullptr)
    {
        SurfaceMethod ctor_record;
        ctor_record.name = ctor_name;
        ctor_record.kind = "function";
        ctor_record.params = { "pObject unsafe.Pointer" };
        ctor_record.ret = "*" + go_class_name;
        ctor_record.anchor = "func " + ctor_name + "(";
        ctor_record.owned = true;
        recorder->AddCtor(go_class_name, std::move(ctor_record));

        const auto add_hook_record =
            [recorder, &go_class_name](const std::string& hook_name, const std::string& hook_params)
        {
            SurfaceMethod hook_record;
            hook_record.name = hook_name;
            hook_record.params = { hook_params };
            hook_record.ret = "void";
            hook_record.anchor = "func (" + std::string(kReceiverVar) + " *" + go_class_name +
                                 ") " + hook_name + "(";
            hook_record.failure = "none";
            hook_record.notes.emplace_back(
                "Go closure registration; the C hook dispatcher calls the closure");
            recorder->AddMethod(go_class_name, std::move(hook_record));
        };
        add_hook_record("SetOnAdd", "fn AddRemoveAction");
        add_hook_record("SetOnRemove", "fn AddRemoveAction");
        add_hook_record("SetOnCanAdd", "fn AddRemoveCan");
        add_hook_record("SetOnCanRemove", "fn AddRemoveCan");
    }
}

// -------------------------------------------------------------------------
// wxHtmlTagHandler / wxHtmlTagsModule callbacks
// -------------------------------------------------------------------------
// Both classes override a pure virtual whose only C setter takes a raw C function
// pointer, which cgo cannot form from a Go closure.  Each therefore gets the same
// cgo.Handle + //export dispatcher bridge as kwxAddRemoveAdaptor above.
//
// kwxHtmlTagHandler is driven through SetOnHandleTagWithData: kwx_hooks.cpp invokes that
// thunk as (data, &tag, nullptr), so the tag is the second argument and the result is
// published with SetHandleTagResult because a void thunk cannot return a value.
//
// kwxHtmlTagsModule has no with-data setter, so its constructor seeds the helper's opaque
// object pointer with the handle, exactly as NewKwxAddRemoveAdaptor does.
constexpr std::string_view kHtmlTagHandlerHookClass = "kwxHtmlTagHandler";
constexpr std::string_view kHtmlTagsModuleHookClass = "kwxHtmlTagsModule";

// True for the raw `SetOnHandleTag(void* pFunction)` setter, which the closure setter
// below replaces.
[[nodiscard]] static bool IsHtmlTagHandlerHookSetter(const FunctionDecl& func)
{
    return func.class_name == kHtmlTagHandlerHookClass && func.method_name == "SetOnHandleTag";
}

// SetHandleTagResult is emitted as a bool setter by EmitHtmlTagHandlerHookRegistration:
// the C side takes an int, but the Go caller is publishing a TAG_HANDLER_PROC result.
[[nodiscard]] static bool IsHtmlTagHandlerResultSetter(const FunctionDecl& func)
{
    return func.class_name == kHtmlTagHandlerHookClass && func.method_name == "SetHandleTagResult";
}

// True for the raw `SetOnFillHandlersTable(void* pFunction)` setter, which the closure
// setter below replaces.
[[nodiscard]] static bool IsHtmlTagsModuleHookSetter(const FunctionDecl& func)
{
    return func.class_name == kHtmlTagsModuleHookClass &&
           func.method_name == "SetOnFillHandlersTable";
}

// cgo preamble + imports for kwxHtmlTagHandler's file, which carries the //export
// dispatcher its with-data thunk resolves to.
constexpr std::string_view kHtmlTagHandlerHookPreamble = R"GO(/*
// Forward-declare the Go-exported dispatcher with the matching export attributes so CGo's
// generated redeclaration in _cgo_export.h is identical and harmless.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) void kwxGoDispatchHtmlTagHandlerHandleTag(void *data, void *tag, void *unused);
#else
extern void __attribute__((visibility("default"))) kwxGoDispatchHtmlTagHandlerHandleTag(void *data, void *tag, void *unused);
#endif

// Address of the dispatcher as the C function pointer the with-data setter stores; Go
// itself never forms a C function pointer.
static void *kwxGoHtmlTagHandlerHandleTagPointer(void)
{
    return (void *) kwxGoDispatchHtmlTagHandlerHandleTag;
}
*/
import "C"
import (
	"runtime/cgo"
	"sync"
	"unsafe"
)

)GO";

// cgo preamble + imports for kwxHtmlTagsModule's file, which carries the //export
// dispatcher its seeded opaque object pointer leads to.
constexpr std::string_view kHtmlTagsModuleHookPreamble = R"GO(/*
// Forward-declare the Go-exported dispatcher with the matching export attributes so CGo's
// generated redeclaration in _cgo_export.h is identical and harmless.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) void kwxGoDispatchHtmlTagsModuleFillHandlersTable(void *state, void *parser);
#else
extern void __attribute__((visibility("default"))) kwxGoDispatchHtmlTagsModuleFillHandlersTable(void *state, void *parser);
#endif

// Address of the dispatcher as the C function pointer its setter stores; Go itself never
// forms a C function pointer.
static void *kwxGoHtmlTagsModuleFillHandlersTablePointer(void)
{
    return (void *) kwxGoDispatchHtmlTagsModuleFillHandlersTable;
}
*/
import "C"
import (
	"runtime/cgo"
	"sync"
	"unsafe"
)

)GO";

// Emit the callback type, the handle table, the closure setter that installs the
// dispatcher through SetOnHandleTagWithData, the bool result setter and the //export
// dispatcher that forwards HandleTag to the Go callback it recovered.
static void EmitHtmlTagHandlerHookRegistration(std::ostream& output,
                                               const std::string& go_class_name,
                                               SurfaceRecorder* recorder)
{
    output << "// HtmlTagHook is the tag handler's HandleTag callback. tag is only valid for\n";
    output << "// the duration of the call; call SetHandleTagResult from inside it to publish\n";
    output << "// the bool HandleTag returns.\n";
    output << "type HtmlTagHook func(tag *HtmlTag)\n\n";

    output << "// htmlTagHandlerState is what the C with-data thunk recovers from its data\n";
    output << "// pointer: the caller's callback.\n";
    output << "type htmlTagHandlerState struct {\n";
    output << "\tmu      sync.Mutex\n";
    output << "\thandler HtmlTagHook\n";
    output << "}\n\n";

    output << "// htmlTagHandlerHandles maps a tag handler's native pointer to the cgo handle\n";
    output << "// whose value is its htmlTagHandlerState. Delete drops both.\n";
    output << "var htmlTagHandlerHandles sync.Map\n\n";

    output
        << "// hookHandle returns the cgo handle carrying this handler's callback, creating it\n";
    output << "// on first use so a handler that never installs one allocates nothing.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name << ") hookHandle() cgo.Handle {\n";
    output << "\tif value, ok := htmlTagHandlerHandles.Load(" << kReceiverVar << ".Ptr()); ok {\n";
    output << "\t\treturn value.(cgo.Handle)\n";
    output << "\t}\n";
    output << "\thandle := cgo.NewHandle(&htmlTagHandlerState{})\n";
    output << "\tif actual, loaded := htmlTagHandlerHandles.LoadOrStore(" << kReceiverVar
           << ".Ptr(), handle); loaded {\n";
    output << "\t\thandle.Delete()\n";
    output << "\t\treturn actual.(cgo.Handle)\n";
    output << "\t}\n";
    output << "\treturn handle\n";
    output << "}\n\n";

    output << "// SetOnHandleTag installs fn as this handler's HandleTag callback.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name
           << ") SetOnHandleTag(fn HtmlTagHook) {\n";
    output << "\thandle := " << kReceiverVar << ".hookHandle()\n";
    output << "\tstate, ok := handle.Value().(*htmlTagHandlerState)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tstate.mu.Lock()\n";
    output << "\tstate.handler = fn\n";
    output << "\tstate.mu.Unlock()\n";
    output << "\tcgo_" << kHtmlTagHandlerHookClass << "_SetOnHandleTagWithData(" << kReceiverVar
           << ".Ptr(), C.kwxGoHtmlTagHandlerHandleTagPointer(), unsafe.Pointer(uintptr(handle)))\n";
    output << "}\n\n";

    output << "// SetHandleTagResult publishes what HandleTag returns; call it from inside the\n";
    output << "// SetOnHandleTag callback.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name
           << ") SetHandleTagResult(result bool) {\n";
    output << "\tif result {\n";
    output << "\t\tcgo_" << kHtmlTagHandlerHookClass << "_SetHandleTagResult(" << kReceiverVar
           << ".Ptr(), 1)\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tcgo_" << kHtmlTagHandlerHookClass << "_SetHandleTagResult(" << kReceiverVar
           << ".Ptr(), 0)\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchHtmlTagHandlerHandleTag\n";
    output << "func kwxGoDispatchHtmlTagHandlerHandleTag(data unsafe.Pointer, tag unsafe.Pointer, "
              "unused unsafe.Pointer) {\n";
    output << "\tif data == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tstate, ok := cgo.Handle(uintptr(data)).Value().(*htmlTagHandlerState)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tstate.mu.Lock()\n";
    output << "\tcallback := state.handler\n";
    output << "\tstate.mu.Unlock()\n";
    output << "\tif callback == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tcallback(HtmlTagFromPtr(tag))\n";
    output << "}\n\n";

    if (recorder != nullptr)
    {
        SurfaceMethod setter_record;
        setter_record.name = "SetOnHandleTag";
        setter_record.params = { "fn HtmlTagHook" };
        setter_record.ret = "void";
        setter_record.anchor =
            "func (" + std::string(kReceiverVar) + " *" + go_class_name + ") SetOnHandleTag(";
        setter_record.failure = "none";
        setter_record.notes.emplace_back(
            "Go closure registration; the C with-data thunk calls the closure");
        recorder->AddMethod(go_class_name, std::move(setter_record));

        SurfaceMethod result_record;
        result_record.name = "SetHandleTagResult";
        result_record.params = { "result bool" };
        result_record.ret = "void";
        result_record.anchor =
            "func (" + std::string(kReceiverVar) + " *" + go_class_name + ") SetHandleTagResult(";
        result_record.failure = "none";
        result_record.notes.emplace_back("Publishes the bool HandleTag returns to the C thunk");
        recorder->AddMethod(go_class_name, std::move(result_record));
    }
}

// Emit the callback type, the handle table, the constructor that seeds the helper's
// opaque object pointer with a cgo.Handle, the closure setter and the //export dispatcher.
static void EmitHtmlTagsModuleHookRegistration(std::ostream& output,
                                               const std::string& go_class_name,
                                               SurfaceRecorder* recorder)
{
    const std::string ctor_name = GoConstructorName(go_class_name, "Create");

    output << "// HtmlTagsModuleFill is the module's FillHandlersTable callback. parser is only\n";
    output << "// valid for the duration of the call.\n";
    output << "type HtmlTagsModuleFill func(parser *HtmlWinParser)\n\n";

    output << "// htmlTagsModuleState is what the C hook dispatcher recovers from the module's\n";
    output << "// opaque object pointer: the caller's callback.\n";
    output << "type htmlTagsModuleState struct {\n";
    output << "\tmu   sync.Mutex\n";
    output << "\tfill HtmlTagsModuleFill\n";
    output << "}\n\n";

    output << "// htmlTagsModuleHandles maps a module's native pointer to the cgo handle whose\n";
    output << "// value is its htmlTagsModuleState. Delete drops both.\n";
    output << "var htmlTagsModuleHandles sync.Map\n\n";

    output << "// " << ctor_name << " creates the module through the " << kHtmlTagsModuleHookClass
           << "\n";
    output << "// subclass. A nil pObject seeds the subclass's opaque object pointer with a\n";
    output << "// cgo.Handle so the FillHandlersTable callback can reach Go; pass nil unless the\n";
    output << "// C++ side expects an opaque pointer of its own.\n";
    output << "func " << ctor_name << "(pObject unsafe.Pointer) *" << go_class_name << " {\n";
    output << "\tvar handle cgo.Handle\n";
    output << "\tif pObject == nil {\n";
    output << "\t\thandle = cgo.NewHandle(&htmlTagsModuleState{})\n";
    output << "\t\tpObject = unsafe.Pointer(uintptr(handle))\n";
    output << "\t}\n";
    output << "\tptr := cgo_" << kHtmlTagsModuleHookClass << "_Create(pObject)\n";
    output << "\tif ptr == nil {\n";
    output << "\t\tif handle != 0 {\n";
    output << "\t\t\thandle.Delete()\n";
    output << "\t\t}\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tif handle != 0 {\n";
    output << "\t\thtmlTagsModuleHandles.Store(ptr, handle)\n";
    output << "\t}\n";
    output << "\tobj := &" << go_class_name << "{}\n";
    output << "\tobj.SetPtr(ptr)\n";
    output << "\treturn obj\n";
    output << "}\n\n";

    output << "// hookState returns the callback registered for this module, or nil when its\n";
    output << "// opaque object pointer was supplied by the caller instead of seeded here.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name
           << ") hookState() *htmlTagsModuleState {\n";
    output << "\tvalue, ok := htmlTagsModuleHandles.Load(" << kReceiverVar << ".Ptr())\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tstate, ok := value.(cgo.Handle).Value().(*htmlTagsModuleState)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\treturn state\n";
    output << "}\n\n";

    output << "// SetOnFillHandlersTable installs fn as this module's FillHandlersTable\n";
    output << "// callback. It is a no-op on a module created with a non-nil opaque object\n";
    output << "// pointer.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name
           << ") SetOnFillHandlersTable(fn HtmlTagsModuleFill) {\n";
    output << "\tstate := " << kReceiverVar << ".hookState()\n";
    output << "\tif state == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tstate.mu.Lock()\n";
    output << "\tstate.fill = fn\n";
    output << "\tstate.mu.Unlock()\n";
    output << "\tcgo_" << kHtmlTagsModuleHookClass << "_SetOnFillHandlersTable(" << kReceiverVar
           << ".Ptr(), C.kwxGoHtmlTagsModuleFillHandlersTablePointer())\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchHtmlTagsModuleFillHandlersTable\n";
    output << "func kwxGoDispatchHtmlTagsModuleFillHandlersTable(state unsafe.Pointer, parser "
              "unsafe.Pointer) {\n";
    output << "\tif state == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tregistration, ok := cgo.Handle(uintptr(state)).Value().(*htmlTagsModuleState)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tregistration.mu.Lock()\n";
    output << "\tcallback := registration.fill\n";
    output << "\tregistration.mu.Unlock()\n";
    output << "\tif callback == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tcallback(HtmlWinParserFromPtr(parser))\n";
    output << "}\n\n";

    if (recorder != nullptr)
    {
        SurfaceMethod ctor_record;
        ctor_record.name = ctor_name;
        ctor_record.kind = "function";
        ctor_record.params = { "pObject unsafe.Pointer" };
        ctor_record.ret = "*" + go_class_name;
        ctor_record.anchor = "func " + ctor_name + "(";
        ctor_record.owned = true;
        recorder->AddCtor(go_class_name, std::move(ctor_record));

        SurfaceMethod setter_record;
        setter_record.name = "SetOnFillHandlersTable";
        setter_record.params = { "fn HtmlTagsModuleFill" };
        setter_record.ret = "void";
        setter_record.anchor = "func (" + std::string(kReceiverVar) + " *" + go_class_name +
                               ") SetOnFillHandlersTable(";
        setter_record.failure = "none";
        setter_record.notes.emplace_back(
            "Go closure registration; the C hook dispatcher calls the closure");
        recorder->AddMethod(go_class_name, std::move(setter_record));
    }
}

// -------------------------------------------------------------------------
// kwxNativeWindow MSW notification hook
// -------------------------------------------------------------------------
// wxNativeWindow::MSWOnNotify is MSW-only, so the only way a port can observe a
// native notification is kwxNativeWindow_SetOnMSWNotify, which stores a C function
// pointer.  cgo cannot form one from a Go closure, so the raw setter is replaced by
// a registration that takes a plain Go closure -- the same cgo.Handle + //export
// dispatcher bridge as the hooks above.  This is what makes the split button's
// BCN_DROPDOWN notification reachable: C hands the language only the opaque NMHDR*,
// so the dispatcher decodes it with kwxNativeWindow_GetNotifyCode /
// ..._GetNotifyButtonRect into the code and rectangle the handler receives -- the two
// facts wxSamples/src/widgets/native.cpp reads straight from the native
// NMBCDROPDOWN in its MSWOnNotify override.
constexpr std::string_view kNativeNotifyHookClass = "kwxNativeWindow";

// True for the raw `SetOnMSWNotify(void* pFunction)` setter, whose parameter is a C
// function pointer.
[[nodiscard]] static bool IsNativeNotifyHookSetter(const FunctionDecl& func)
{
    return func.class_name == kNativeNotifyHookClass && func.method_name == "SetOnMSWNotify";
}

// cgo preamble + imports for the class file that carries the dispatcher.
constexpr std::string_view kNativeNotifyHookPreamble = R"GO(/*
// Forward-declare the Go-exported dispatcher with the matching export attributes so CGo's
// generated redeclaration in _cgo_export.h is identical and harmless.  The callback shape is
// kwxNativeWindowNotifyFunc (kwx_helper_hooks.h): non-zero means the notification was handled.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) int kwxGoDispatchNativeNotify(void *state, int idCtrl, void *lParam, void *result);
#else
extern int __attribute__((visibility("default"))) kwxGoDispatchNativeNotify(void *state, int idCtrl, void *lParam, void *result);
#endif

// Address of the dispatcher as the C function pointer kwxNativeWindow_SetOnMSWNotify stores;
// Go itself never forms a C function pointer.
static void *kwxGoNativeNotifyDispatchPointer(void)
{
    return (void *) kwxGoDispatchNativeNotify;
}
*/
import "C"
import (
	"runtime/cgo"
	"sync"
	"unsafe"
)

)GO";

// Emit the handler types, the handle table, the constructors that seed the subclass's
// opaque object pointer with a cgo.Handle, the closure setter and the //export
// dispatcher that forwards each notification to the Go handler it recovered.
static void EmitNativeNotifyHookRegistration(std::ostream& output, const std::string& go_class_name,
                                             SurfaceRecorder* recorder)
{
    const std::string ctor_name = GoConstructorName(go_class_name, "Create");
    const std::string split_ctor_name = GoConstructorName(go_class_name, "CreateWithSplitButton");

    output << "// NativeNotifyHandler receives one native MSW notification for the window it is\n";
    output << "// installed on: the Go equivalent of overriding wxNativeWindow::MSWOnNotify.\n";
    output << "// Returning non-zero reports the notification as handled, which stops\n";
    output << "// wxWidgets from processing it; returning 0 lets the base class run. The\n";
    output << "// notification's LRESULT is never read: returning non-zero suppresses it, and\n";
    output << "// wxWidgets starts the value at 0.\n";
    output << "type NativeNotifyHandler func(evt NativeNotifyEvent) int\n\n";

    output << "// NativeNotifyEvent is the notification a NativeNotifyHandler receives.\n";
    output << "type NativeNotifyEvent struct {\n";
    output << "\t// Window is the native window the notification arrived on: the same\n";
    output << "\t// wrapper SetOnMSWNotify was called on.\n";
    output << "\tWindow *" << go_class_name << "\n";
    output << "\t// IdCtrl is the id of the control that raised the notification.\n";
    output << "\tIdCtrl int\n";
    output << "\t// Code is the NMHDR notification code. BCNDropdown (-1248) is the arrow\n";
    output << "\t// of a split button; other controls raise the NM_*/LVN_*/... codes.\n";
    output << "\tCode int\n";
    output << "\t// Button is the drop-down rectangle in this window's client coordinates.\n";
    output << "\t// It is decoded only for BCNDropdown: every other notification carries a\n";
    output << "\t// bare NMHDR with no such field, and reading it would run past the\n";
    output << "\t// struct.\n";
    output << "\tButton Rect\n";
    output << "}\n\n";

    output << "// BCNDropdown is the NMHDR code a split button raises when its arrow is\n";
    output << "// clicked (BCN_DROPDOWN, native -1248). It is the notification the widgets\n";
    output << "// sample answers by popping a menu.\n";
    output << "const BCNDropdown = -1248\n\n";

    output << "// nativeNotifyState is what the C hook dispatcher recovers from the window's\n";
    output << "// opaque hook object pointer: the caller's closure, its native instance and\n";
    output << "// the wrapper the handler sees as NativeNotifyEvent.Window.\n";
    output << "type nativeNotifyState struct {\n";
    output << "\tmu       sync.Mutex\n";
    output << "\thandler  NativeNotifyHandler\n";
    output << "\tinstance unsafe.Pointer\n";
    output << "\twrapper  *" << go_class_name << "\n";
    output << "}\n\n";

    output << "// nativeNotifyHandles maps a window's native pointer to the cgo handle whose\n";
    output << "// value is its nativeNotifyState. Delete drops both.\n";
    output << "var nativeNotifyHandles sync.Map\n\n";

    output << "// notifyState returns the handler slot registered for this window, or nil when\n";
    output << "// its opaque object pointer was supplied by the caller instead of seeded here.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name
           << ") notifyState() *nativeNotifyState {\n";
    output << "\tvalue, ok := nativeNotifyHandles.Load(" << kReceiverVar << ".Ptr())\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tstate, ok := value.(cgo.Handle).Value().(*nativeNotifyState)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\treturn state\n";
    output << "}\n\n";

    const auto emit_constructor_epilogue =
        [&output, &go_class_name](std::string_view create_call, bool owns_string)
    {
        if (owns_string)
        {
            output << "\twxText := NewWxString(text)\n";
            output << "\tdefer wxText.Free()\n";
        }
        output << "\tptr := cgo_" << kNativeNotifyHookClass << create_call << "\n";
        output << "\tif ptr == nil {\n";
        output << "\t\tif hookHandle != 0 {\n";
        output << "\t\t\thookHandle.Delete()\n";
        output << "\t\t}\n";
        output << "\t\treturn nil\n";
        output << "\t}\n";
        output << "\tobj := &" << go_class_name << "{}\n";
        output << "\tobj.SetPtr(ptr)\n";
        output << "\tif hookHandle != 0 {\n";
        output << "\t\tstate.instance = ptr\n";
        output << "\t\tstate.wrapper = obj\n";
        output << "\t\tnativeNotifyHandles.Store(ptr, hookHandle)\n";
        output << "\t}\n";
        output << "\treturn obj\n";
        output << "}\n\n";
    };

    output << "// " << ctor_name << " creates the window through the " << kNativeNotifyHookClass
           << "\n";
    output << "// subclass, the only object that carries the MSWOnNotify hook. A nil pObject\n";
    output << "// seeds the subclass's opaque object pointer with a cgo.Handle so\n";
    output << "// SetOnMSWNotify can reach Go; pass nil unless the C++ side expects an\n";
    output << "// opaque pointer of its own.\n";
    output << "func " << ctor_name
           << "(pObject unsafe.Pointer, parent unsafe.Pointer, id int, handle unsafe.Pointer) *"
           << go_class_name << " {\n";
    output << "\tvar hookHandle cgo.Handle\n";
    output << "\tstate := &nativeNotifyState{}\n";
    output << "\tif pObject == nil {\n";
    output << "\t\thookHandle = cgo.NewHandle(state)\n";
    output << "\t\tpObject = unsafe.Pointer(uintptr(hookHandle))\n";
    output << "\t}\n";
    emit_constructor_epilogue("_Create(pObject, parent, id, handle)", false);

    output << "// " << split_ctor_name << " creates the platform split button and wraps it\n";
    output << "// (wxSamples/src/widgets/native.cpp:84-107). The same pObject rule as " << ctor_name
           << "\n";
    output << "// applies.\n";
    output << "func " << split_ctor_name
           << "(pObject unsafe.Pointer, parent unsafe.Pointer, id int, text string, width int, "
              "height int) *"
           << go_class_name << " {\n";
    output << "\tvar hookHandle cgo.Handle\n";
    output << "\tstate := &nativeNotifyState{}\n";
    output << "\tif pObject == nil {\n";
    output << "\t\thookHandle = cgo.NewHandle(state)\n";
    output << "\t\tpObject = unsafe.Pointer(uintptr(hookHandle))\n";
    output << "\t}\n";
    emit_constructor_epilogue("_CreateWithSplitButton(pObject, parent, id, wxText.Ptr(), width, "
                              "height)",
                              true);

    output << "// SetOnMSWNotify installs fn as this window's native-notification handler.\n";
    output << "// The callback is MSW-only: it never fires on another platform. It is a\n";
    output << "// no-op on a window created with a non-nil pObject, which leaves no handle\n";
    output << "// for the dispatcher to recover.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name
           << ") SetOnMSWNotify(fn NativeNotifyHandler) {\n";
    output << "\tstate := " << kReceiverVar << ".notifyState()\n";
    output << "\tif state == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tstate.mu.Lock()\n";
    output << "\tstate.handler = fn\n";
    output << "\tstate.mu.Unlock()\n";
    output << "\tcgo_" << kNativeNotifyHookClass << "_SetOnMSWNotify(" << kReceiverVar
           << ".Ptr(), C.kwxGoNativeNotifyDispatchPointer())\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchNativeNotify\n";
    output << "func kwxGoDispatchNativeNotify(state unsafe.Pointer, idCtrl C.int, lParam "
              "unsafe.Pointer, _ unsafe.Pointer) C.int {\n";
    output << "\tif state == nil {\n";
    output << "\t\treturn 0\n";
    output << "\t}\n";
    output << "\tregistration, ok := cgo.Handle(uintptr(state)).Value().(*nativeNotifyState)\n";
    output << "\tif !ok || lParam == nil {\n";
    output << "\t\treturn 0\n";
    output << "\t}\n";
    output << "\tregistration.mu.Lock()\n";
    output << "\thandler := registration.handler\n";
    output << "\tregistration.mu.Unlock()\n";
    output << "\tif handler == nil {\n";
    output << "\t\treturn 0\n";
    output << "\t}\n";
    output << "\tevent := NativeNotifyEvent{\n";
    output << "\t\tWindow: registration.wrapper,\n";
    output << "\t\tIdCtrl: int(idCtrl),\n";
    output << "\t\tCode:   cgo_" << kNativeNotifyHookClass
           << "_GetNotifyCode(registration.instance, lParam),\n";
    output << "\t}\n";
    output << "\tif event.Code == BCNDropdown {\n";
    output << "\t\t// The rectangle is in NMBCDROPDOWN, which only this notification\n";
    output << "\t\t// carries; the decoder writes the four fields as C ints.\n";
    output << "\t\tvar x, y, width, height int32\n";
    output << "\t\tcgo_" << kNativeNotifyHookClass
           << "_GetNotifyButtonRect(registration.instance, lParam, unsafe.Pointer(&x), "
              "unsafe.Pointer(&y), unsafe.Pointer(&width), unsafe.Pointer(&height))\n";
    output << "\t\tevent.Button = Rect{X: int(x), Y: int(y), Width: int(width), Height: "
              "int(height)}\n";
    output << "\t}\n";
    output << "\tif handler(event) != 0 {\n";
    output << "\t\treturn 1\n";
    output << "\t}\n";
    output << "\treturn 0\n";
    output << "}\n\n";

    if (recorder != nullptr)
    {
        // Anchors resolve in emission order, so the constructor recorded first must be the one
        // written first: NewKwxNativeWindow precedes NewKwxNativeWindowWithSplitButton.
        SurfaceMethod ctor_record;
        ctor_record.name = ctor_name;
        ctor_record.kind = "function";
        ctor_record.params = { "pObject unsafe.Pointer", "parent unsafe.Pointer", "id int",
                               "handle unsafe.Pointer" };
        ctor_record.ret = "*" + go_class_name;
        ctor_record.anchor = "func " + ctor_name + "(";
        ctor_record.owned = true;
        recorder->AddCtor(go_class_name, std::move(ctor_record));

        SurfaceMethod split_ctor_record;
        split_ctor_record.name = split_ctor_name;
        split_ctor_record.kind = "function";
        split_ctor_record.params = { "pObject unsafe.Pointer",
                                     "parent unsafe.Pointer",
                                     "id int",
                                     "text string",
                                     "width int",
                                     "height int" };
        split_ctor_record.ret = "*" + go_class_name;
        split_ctor_record.anchor = "func " + split_ctor_name + "(";
        split_ctor_record.owned = true;
        recorder->AddCtor(go_class_name, std::move(split_ctor_record));

        SurfaceMethod setter_record;
        setter_record.name = "SetOnMSWNotify";
        setter_record.params = { "fn NativeNotifyHandler" };
        setter_record.ret = "void";
        setter_record.anchor =
            "func (" + std::string(kReceiverVar) + " *" + go_class_name + ") SetOnMSWNotify(";
        setter_record.failure = "none";
        setter_record.notes.emplace_back(
            "Go closure registration; the C MSWOnNotify dispatcher decodes the NMHDR into "
            "NativeNotifyEvent (code, idCtrl, drop-down rect)");
        recorder->AddMethod(go_class_name, std::move(setter_record));
    }
}

// -------------------------------------------------------------------------
// kwxTextCompleterSimple GetCompletions callback
// -------------------------------------------------------------------------
// The only way to install a custom completer is
// kwxTextCompleterSimple_SetOnGetCompletions, whose parameter is a C function pointer
// (kwxTextCompleterFunc in kwx_helper_hooks.h: void (*)(void* pObject, void* prefix,
// void* result), where result is the wxArrayString the callback appends to).  cgo cannot
// form one from a Go closure, so the raw setter is replaced by a closure setter built on
// the same cgo.Handle + //export dispatcher mechanism as the hooks above.  The helper
// passes its own opaque m_object pointer back as the first callback argument, so the
// constructor seeds that pointer with a cgo.Handle.  wxWidgets asks for completions from
// IAutoComplete's thread, but kwxTextCompleterSimple::GetCompletions marshals the dispatch
// to the main thread and waits (src/kwx_hooks.cpp), so the Go runtime is only ever entered
// from the main thread.
constexpr std::string_view kTextCompleterHookClass = "kwxTextCompleterSimple";

// True for the raw `SetOnGetCompletions(void* pFunction)` setter, whose parameter is a C
// function pointer.
[[nodiscard]] static bool IsTextCompleterHookSetter(const FunctionDecl& func)
{
    return func.class_name == kTextCompleterHookClass && func.method_name == "SetOnGetCompletions";
}

// cgo preamble + imports for the class file that carries the dispatcher.
constexpr std::string_view kTextCompleterHookPreamble = R"GO(/*
// Forward-declare the Go-exported dispatcher with the matching export attributes so CGo's
// generated redeclaration in _cgo_export.h is identical and harmless.  The callback shape is
// kwxTextCompleterFunc (kwx_helper_hooks.h): it appends its completions to the wxArrayString.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) void kwxGoDispatchTextCompleter(void *state, void *prefix, void *result);
#else
extern void __attribute__((visibility("default"))) kwxGoDispatchTextCompleter(void *state, void *prefix, void *result);
#endif

// Address of the dispatcher as the C function pointer
// kwxTextCompleterSimple_SetOnGetCompletions stores; Go itself never forms a C function pointer.
static void *kwxGoTextCompleterDispatchPointer(void)
{
    return (void *) kwxGoDispatchTextCompleter;
}
*/
import "C"
import (
	"runtime/cgo"
	"sync"
	"unsafe"
)

)GO";

// Emit the handler type, the handle table, the constructor that seeds the helper's opaque
// object pointer with a cgo.Handle, the closure setter and the //export dispatcher that
// forwards each GetCompletions() call to the Go handler it recovered.
static void EmitTextCompleterHookRegistration(std::ostream& output,
                                              const std::string& go_class_name,
                                              SurfaceRecorder* recorder)
{
    const std::string ctor_name = GoConstructorName(go_class_name, "Create");

    output << "// TextCompleterHandler produces the completions for one prefix: it appends\n";
    output << "// them to res, the wxArrayString wxWidgets then offers. It runs on the main\n";
    output << "// thread: the C helper marshals IAutoComplete's request there, so the handler\n";
    output << "// may touch UI state. Neither prefix nor res outlives the call.\n";
    output << "type TextCompleterHandler func(prefix string, res *ArrayString)\n\n";

    output << "// textCompleterState is what the C hook dispatcher recovers from the\n";
    output << "// completer's opaque object pointer: the caller's handler.\n";
    output << "type textCompleterState struct {\n";
    output << "\tmu      sync.Mutex\n";
    output << "\thandler TextCompleterHandler\n";
    output << "}\n\n";

    output << "// textCompleterHandles maps a completer's native pointer to the cgo handle\n";
    output << "// whose value is its textCompleterState. Delete drops both.\n";
    output << "var textCompleterHandles sync.Map\n\n";

    output << "// " << ctor_name << " creates the completer through the " << kTextCompleterHookClass
           << "\n";
    output << "// subclass. A nil pObject seeds the subclass's opaque object pointer with a\n";
    output << "// cgo.Handle so SetOnGetCompletions can reach Go; pass nil unless the C++\n";
    output << "// side expects an opaque pointer of its own.\n";
    output << "func " << ctor_name << "(pObject unsafe.Pointer) *" << go_class_name << " {\n";
    output << "\tvar hookHandle cgo.Handle\n";
    output << "\tif pObject == nil {\n";
    output << "\t\thookHandle = cgo.NewHandle(&textCompleterState{})\n";
    output << "\t\tpObject = unsafe.Pointer(uintptr(hookHandle))\n";
    output << "\t}\n";
    output << "\tptr := cgo_" << kTextCompleterHookClass << "_Create(pObject)\n";
    output << "\tif ptr == nil {\n";
    output << "\t\tif hookHandle != 0 {\n";
    output << "\t\t\thookHandle.Delete()\n";
    output << "\t\t}\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tif hookHandle != 0 {\n";
    output << "\t\ttextCompleterHandles.Store(ptr, hookHandle)\n";
    output << "\t}\n";
    output << "\tobj := &" << go_class_name << "{}\n";
    output << "\tobj.SetPtr(ptr)\n";
    output << "\treturn obj\n";
    output << "}\n\n";

    output << "// completerState returns the handler slot registered for this completer, or\n";
    output << "// nil when its opaque object pointer was supplied by the caller instead of\n";
    output << "// seeded here.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name
           << ") completerState() *textCompleterState {\n";
    output << "\tvalue, ok := textCompleterHandles.Load(" << kReceiverVar << ".Ptr())\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tstate, ok := value.(cgo.Handle).Value().(*textCompleterState)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\treturn state\n";
    output << "}\n\n";

    output << "// SetOnGetCompletions installs fn as this completer's completion source. It\n";
    output << "// is a no-op on a completer created with a non-nil opaque object pointer,\n";
    output << "// which leaves no handle for the dispatcher to recover.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name
           << ") SetOnGetCompletions(fn TextCompleterHandler) {\n";
    output << "\tstate := " << kReceiverVar << ".completerState()\n";
    output << "\tif state == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tstate.mu.Lock()\n";
    output << "\tstate.handler = fn\n";
    output << "\tstate.mu.Unlock()\n";
    output << "\tcgo_" << kTextCompleterHookClass << "_SetOnGetCompletions(" << kReceiverVar
           << ".Ptr(), C.kwxGoTextCompleterDispatchPointer())\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchTextCompleter\n";
    output << "func kwxGoDispatchTextCompleter(state unsafe.Pointer, prefix unsafe.Pointer, "
              "result unsafe.Pointer) {\n";
    output << "\tif state == nil || prefix == nil || result == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tregistration, ok := cgo.Handle(uintptr(state)).Value().(*textCompleterState)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tregistration.mu.Lock()\n";
    output << "\thandler := registration.handler\n";
    output << "\tregistration.mu.Unlock()\n";
    output << "\tif handler == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\thandler(WxStringToGo(prefix), ArrayStringFromPtr(result))\n";
    output << "}\n\n";

    if (recorder != nullptr)
    {
        SurfaceMethod ctor_record;
        ctor_record.name = ctor_name;
        ctor_record.kind = "function";
        ctor_record.params = { "pObject unsafe.Pointer" };
        ctor_record.ret = "*" + go_class_name;
        ctor_record.anchor = "func " + ctor_name + "(";
        ctor_record.owned = true;
        recorder->AddCtor(go_class_name, std::move(ctor_record));

        SurfaceMethod setter_record;
        setter_record.name = "SetOnGetCompletions";
        setter_record.params = { "fn TextCompleterHandler" };
        setter_record.ret = "void";
        setter_record.anchor =
            "func (" + std::string(kReceiverVar) + " *" + go_class_name + ") SetOnGetCompletions(";
        setter_record.failure = "none";
        setter_record.notes.emplace_back(
            "Go closure registration; the C hook dispatcher calls the closure on the main "
            "thread with the prefix and the wxArrayString to fill");
        recorder->AddMethod(go_class_name, std::move(setter_record));
    }
}
// -------------------------------------------------------------------------
// kwxListCtrl per-item callbacks (virtual list controls)
// -------------------------------------------------------------------------
// A wxLC_VIRTUAL list control asks OnGetItemText and its three siblings for every cell it
// paints, and they are protected virtuals of wxListCtrlBase, so the only way a Go program
// can answer them is kwxListCtrl's ...WithData setters.  Those take a C function pointer,
// which cgo cannot form from a Go closure, so each raw setter is replaced by a closure
// setter built on the same cgo.Handle + //export dispatcher mechanism as the hooks above.
// The handle travels in the setter's `data` argument, so unlike kwxAddRemoveAdaptor the
// constructor takes no part.
//
// The thunk passes the item index as arg1 and the column index as arg2, each as
// (void*)(intptr_t)value, so item 0 arrives as a NULL pointer.  The dispatchers therefore
// convert instead of nil-checking: a nil argument is index 0, never "absent".  A callback
// that returns ok false publishes nothing, which leaves that cell to the base wxListCtrl
// answer.
constexpr std::string_view kListCtrlHookClass = "kwxListCtrl";

// True for the four raw `SetOnGetItem*WithData(void* pFunction, void* data)` setters, whose
// first parameter is a C function pointer the closure setters below replace.
[[nodiscard]] static bool IsListCtrlItemHookSetter(const FunctionDecl& func)
{
    if (func.class_name != kListCtrlHookClass)
    {
        return false;
    }
    return func.method_name == "SetOnGetItemTextWithData" ||
           func.method_name == "SetOnGetItemIsCheckedWithData" ||
           func.method_name == "SetOnGetItemColumnImageWithData" ||
           func.method_name == "SetOnGetItemAttrWithData";
}

// cgo preamble + imports for the class file that carries the four dispatchers.
constexpr std::string_view kListCtrlHookPreamble = R"GO(/*
// Forward-declare the Go-exported dispatchers with the matching export attributes so CGo's
// generated redeclaration in _cgo_export.h is identical and harmless.  The callback shape is
// kwxListCtrlHookFn (kwx_helper_hooks.h): void(void* data, void* arg1, void* arg2), where the
// item and column indices travel as (void*)(intptr_t)value.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) void kwxGoDispatchListCtrlItemText(void *data, void *item, void *column);
extern __declspec(dllexport) void kwxGoDispatchListCtrlItemChecked(void *data, void *item, void *column);
extern __declspec(dllexport) void kwxGoDispatchListCtrlItemColumnImage(void *data, void *item, void *column);
extern __declspec(dllexport) void kwxGoDispatchListCtrlItemAttr(void *data, void *item, void *column);
#else
extern void __attribute__((visibility("default"))) kwxGoDispatchListCtrlItemText(void *data, void *item, void *column);
extern void __attribute__((visibility("default"))) kwxGoDispatchListCtrlItemChecked(void *data, void *item, void *column);
extern void __attribute__((visibility("default"))) kwxGoDispatchListCtrlItemColumnImage(void *data, void *item, void *column);
extern void __attribute__((visibility("default"))) kwxGoDispatchListCtrlItemAttr(void *data, void *item, void *column);
#endif

// Address of each dispatcher as the C function pointer its with-data setter stores; Go
// itself never forms a C function pointer.
static void *kwxGoListCtrlItemTextPointer(void)
{
    return (void *) kwxGoDispatchListCtrlItemText;
}

static void *kwxGoListCtrlItemCheckedPointer(void)
{
    return (void *) kwxGoDispatchListCtrlItemChecked;
}

static void *kwxGoListCtrlItemColumnImagePointer(void)
{
    return (void *) kwxGoDispatchListCtrlItemColumnImage;
}

static void *kwxGoListCtrlItemAttrPointer(void)
{
    return (void *) kwxGoDispatchListCtrlItemAttr;
}
*/
import "C"
import (
	"runtime/cgo"
	"sync"
	"unsafe"
)

)GO";

// Emit one closure setter plus the //export dispatcher its C function pointer resolves to.
// `symbol` is the raw setter the wrapper calls once the pointer is installed, `parameters`
// the dispatcher's Go parameter list, `arguments` the callback's argument list, and
// `publish` the Go block that forwards a published answer to the C result setter.
static void EmitListCtrlHookCallback(std::ostream& output, const std::string& go_class_name,
                                     std::string_view method, std::string_view symbol,
                                     std::string_view dispatcher, std::string_view pointer_fn,
                                     std::string_view field, std::string_view handler_type,
                                     std::string_view summary, std::string_view parameters,
                                     std::string_view arguments, std::string_view publish)
{
    output << "// " << method << " installs fn as this control's " << summary << " handler.\n";
    output << "// The control asks for it only when it was created with wxLC_VIRTUAL.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name << ") " << method << "(fn "
           << handler_type << ") {\n";
    output << "\thandle := " << kReceiverVar << ".hookHandle()\n";
    output << "\tstate, ok := handle.Value().(*listCtrlHookState)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tstate.mu.Lock()\n";
    output << "\tstate." << field << " = fn\n";
    output << "\tstate.instance = " << kReceiverVar << ".Ptr()\n";
    output << "\tstate.mu.Unlock()\n";
    output << "\tcgo_" << kListCtrlHookClass << "_" << symbol << "(" << kReceiverVar << ".Ptr(), C."
           << pointer_fn << "(), unsafe.Pointer(uintptr(handle)))\n";
    output << "}\n\n";

    output << "//export " << dispatcher << "\n";
    output << "func " << dispatcher << "(" << parameters << ") {\n";
    output << "\tstate, ok := listCtrlHookStateFromData(data)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tstate.mu.Lock()\n";
    output << "\tcallback := state." << field << "\n";
    output << "\tinstance := state.instance\n";
    output << "\tstate.mu.Unlock()\n";
    output << "\tif callback == nil || instance == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tvalue, published := callback(" << arguments << ")\n";
    output << "\tif !published {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << publish;
    output << "}\n\n";
}

// Emit the four handler types, the handle table, the lazy handle accessor and the four
// closure setters with their dispatchers.
static void EmitListCtrlHookRegistration(std::ostream& output, const std::string& go_class_name,
                                         SurfaceRecorder* recorder)
{
    output << "// ListCtrlItemText answers OnGetItemText for one cell of a virtual list\n";
    output << "// control: column 0 is the item's label. Return ok false to leave the cell to\n";
    output << "// the base wxListCtrl answer, which is an empty string.\n";
    output << "type ListCtrlItemText func(item, column int) (text string, ok bool)\n\n";

    output << "// ListCtrlItemChecked answers OnGetItemIsChecked for one item of a virtual\n";
    output << "// list control with check boxes. Return ok false to leave the item to the base\n";
    output << "// wxListCtrl answer, which is unchecked.\n";
    output << "type ListCtrlItemChecked func(item int) (checked bool, ok bool)\n\n";

    output << "// ListCtrlItemColumnImage answers OnGetItemColumnImage: the index of the\n";
    output << "// image-list entry a cell shows, or -1 for none. Return ok false to leave the\n";
    output << "// cell to the base wxListCtrl answer.\n";
    output << "type ListCtrlItemColumnImage func(item, column int) (image int, ok bool)\n\n";

    output << "// ListCtrlItemAttr answers OnGetItemAttr: the colours and font one item is\n";
    output << "// drawn with, or nil for the control's own. The attribute is borrowed, so return\n";
    output << "// one the caller keeps alive (an ItemAttr it created with NewItemAttr) rather\n";
    output << "// than one it frees as soon as the callback returns. Return ok false to leave\n";
    output << "// the item to the base wxListCtrl answer.\n";
    output << "type ListCtrlItemAttr func(item int) (attr *ItemAttr, ok bool)\n\n";

    output << "// listCtrlHookState is what the C with-data thunks recover from their data\n";
    output << "// pointer: the caller's callbacks and the control they answer for.\n";
    output << "type listCtrlHookState struct {\n";
    output << "\tmu          sync.Mutex\n";
    output << "\ttext        ListCtrlItemText\n";
    output << "\tchecked     ListCtrlItemChecked\n";
    output << "\tcolumnImage ListCtrlItemColumnImage\n";
    output << "\tattr        ListCtrlItemAttr\n";
    output << "\tinstance    unsafe.Pointer\n";
    output << "}\n\n";

    output << "// listCtrlHandles maps a list control's native pointer to the cgo handle whose\n";
    output << "// value is its listCtrlHookState. Delete drops both.\n";
    output << "var listCtrlHandles sync.Map\n\n";

    output << "// listCtrlHookStateFromData recovers the state a with-data setter stored in\n";
    output << "// the hook's data argument.\n";
    output << "func listCtrlHookStateFromData(data unsafe.Pointer) (*listCtrlHookState, bool) {\n";
    output << "\tif data == nil {\n";
    output << "\t\treturn nil, false\n";
    output << "\t}\n";
    output << "\tstate, ok := cgo.Handle(uintptr(data)).Value().(*listCtrlHookState)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil, false\n";
    output << "\t}\n";
    output << "\treturn state, true\n";
    output << "}\n\n";

    output << "// hookHandle returns the cgo handle carrying this control's callbacks,\n";
    output << "// creating it on first use so a control that installs none allocates nothing.\n";
    output << "func (" << kReceiverVar << " *" << go_class_name << ") hookHandle() cgo.Handle {\n";
    output << "\tif value, ok := listCtrlHandles.Load(" << kReceiverVar << ".Ptr()); ok {\n";
    output << "\t\treturn value.(cgo.Handle)\n";
    output << "\t}\n";
    output << "\thandle := cgo.NewHandle(&listCtrlHookState{})\n";
    output << "\tif actual, loaded := listCtrlHandles.LoadOrStore(" << kReceiverVar
           << ".Ptr(), handle); loaded {\n";
    output << "\t\thandle.Delete()\n";
    output << "\t\treturn actual.(cgo.Handle)\n";
    output << "\t}\n";
    output << "\treturn handle\n";
    output << "}\n\n";

    constexpr std::string_view both_indices = "int(uintptr(item)), int(uintptr(column))";
    constexpr std::string_view item_only = "int(uintptr(item))";
    constexpr std::string_view two_pointer_params =
        "data unsafe.Pointer, item unsafe.Pointer, column unsafe.Pointer";
    constexpr std::string_view one_pointer_params =
        "data unsafe.Pointer, item unsafe.Pointer, _ unsafe.Pointer";

    // SetGetItemTextResult copies the text, so the temporary string is released right away.
    constexpr std::string_view publish_text =
        "\twxText := NewWxString(value)\n"
        "\tcgo_kwxListCtrl_SetGetItemTextResult(instance, wxText.Ptr())\n"
        "\twxText.Free()\n";
    constexpr std::string_view publish_checked =
        "\tcgo_kwxListCtrl_SetGetItemIsCheckedResult(instance, value)\n";
    constexpr std::string_view publish_image =
        "\tcgo_kwxListCtrl_SetGetItemColumnImageResult(instance, value)\n";
    constexpr std::string_view publish_attr =
        "\tvar attrPtr unsafe.Pointer\n"
        "\tif value != nil {\n"
        "\t\tattrPtr = value.Ptr()\n"
        "\t}\n"
        "\tcgo_kwxListCtrl_SetGetItemAttrResult(instance, attrPtr)\n";

    EmitListCtrlHookCallback(output, go_class_name, "SetOnGetItemText", "SetOnGetItemTextWithData",
                             "kwxGoDispatchListCtrlItemText", "kwxGoListCtrlItemTextPointer",
                             "text", "ListCtrlItemText", "OnGetItemText", two_pointer_params,
                             both_indices, publish_text);
    EmitListCtrlHookCallback(output, go_class_name, "SetOnGetItemIsChecked",
                             "SetOnGetItemIsCheckedWithData", "kwxGoDispatchListCtrlItemChecked",
                             "kwxGoListCtrlItemCheckedPointer", "checked", "ListCtrlItemChecked",
                             "OnGetItemIsChecked", one_pointer_params, item_only, publish_checked);
    EmitListCtrlHookCallback(
        output, go_class_name, "SetOnGetItemColumnImage", "SetOnGetItemColumnImageWithData",
        "kwxGoDispatchListCtrlItemColumnImage", "kwxGoListCtrlItemColumnImagePointer",
        "columnImage", "ListCtrlItemColumnImage", "OnGetItemColumnImage", two_pointer_params,
        both_indices, publish_image);
    EmitListCtrlHookCallback(output, go_class_name, "SetOnGetItemAttr", "SetOnGetItemAttrWithData",
                             "kwxGoDispatchListCtrlItemAttr", "kwxGoListCtrlItemAttrPointer",
                             "attr", "ListCtrlItemAttr", "OnGetItemAttr", one_pointer_params,
                             item_only, publish_attr);

    if (recorder != nullptr)
    {
        const auto record_hook =
            [recorder, &go_class_name](const std::string& hook_name, const std::string& handler)
        {
            SurfaceMethod hook_record;
            hook_record.name = hook_name;
            hook_record.params = { "fn " + handler };
            hook_record.ret = "void";
            hook_record.anchor = "func (" + std::string(kReceiverVar) + " *" + go_class_name +
                                 ") " + hook_name + "(";
            hook_record.failure = "none";
            hook_record.notes.emplace_back(
                "Go closure registration; the C with-data thunk calls the closure for every "
                "cell a wxLC_VIRTUAL control paints");
            recorder->AddMethod(go_class_name, std::move(hook_record));
        };
        record_hook("SetOnGetItemText", "ListCtrlItemText");
        record_hook("SetOnGetItemIsChecked", "ListCtrlItemChecked");
        record_hook("SetOnGetItemColumnImage", "ListCtrlItemColumnImage");
        record_hook("SetOnGetItemAttr", "ListCtrlItemAttr");
    }
}

// -------------------------------------------------------------------------
// kwxPrintout hook callbacks
// -------------------------------------------------------------------------
// kwxPrintout_Create() takes eight raw C function pointers (the wxPrintout virtuals a
// print job calls), which cgo cannot form from a Go closure.  This is the same
// //export dispatcher bridge as kwxAddRemoveAdaptor above: the helper's opaque object
// pointer (its `self` argument) carries a token, and one dispatcher per virtual recovers
// the caller's Go functions through it.  The token is a counter value rather than a
// cgo.Handle because a printout outlives its Go wrapper during a print job -- see
// printoutStates in the emitted code.
//
// Unlike the other hook families, an unset callback is NOT free: include/kwx_wrapper.h
// calls every stored pointer without a null guard, and wxPrintout::OnPrintPage is pure
// virtual besides.  All eight dispatchers are therefore always installed, and each one
// reproduces the wxPrintout default (OnBeginDocument succeeds, HasPage is page 1,
// GetPageInfo reports 1..32000, OnPrintPage cancels) when the caller passed a nil
// function.  That makes a Go printout behave exactly like a C++ wxPrintout that
// overrides nothing.
constexpr std::string_view kPrintoutHookClass = "kwxPrintout";

// True for the raw constructor, which EmitPrintoutHookRegistration replaces.
[[nodiscard]] static bool IsPrintoutHookConstructor(const FunctionDecl& func)
{
    return func.class_name == kPrintoutHookClass && func.is_constructor;
}

// cgo preamble + imports for the class file that carries the eight dispatchers.
constexpr std::string_view kPrintoutHookPreamble = R"GO(/*
// Forward-declare the Go-exported dispatchers with the matching export attributes so CGo's
// generated redeclaration in _cgo_export.h is identical and harmless.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) int kwxGoDispatchPrintoutBeginDocument(void *state, int startPage, int endPage);
extern __declspec(dllexport) void kwxGoDispatchPrintoutEndDocument(void *state);
extern __declspec(dllexport) void kwxGoDispatchPrintoutBeginPrinting(void *state);
extern __declspec(dllexport) void kwxGoDispatchPrintoutEndPrinting(void *state);
extern __declspec(dllexport) void kwxGoDispatchPrintoutPreparePrinting(void *state);
extern __declspec(dllexport) int kwxGoDispatchPrintoutPrintPage(void *state, int page);
extern __declspec(dllexport) int kwxGoDispatchPrintoutHasPage(void *state, int page);
extern __declspec(dllexport) void kwxGoDispatchPrintoutPageInfo(void *state, int *minPage, int *maxPage, int *fromPage, int *toPage);
#else
extern int __attribute__((visibility("default"))) kwxGoDispatchPrintoutBeginDocument(void *state, int startPage, int endPage);
extern void __attribute__((visibility("default"))) kwxGoDispatchPrintoutEndDocument(void *state);
extern void __attribute__((visibility("default"))) kwxGoDispatchPrintoutBeginPrinting(void *state);
extern void __attribute__((visibility("default"))) kwxGoDispatchPrintoutEndPrinting(void *state);
extern void __attribute__((visibility("default"))) kwxGoDispatchPrintoutPreparePrinting(void *state);
extern int __attribute__((visibility("default"))) kwxGoDispatchPrintoutPrintPage(void *state, int page);
extern int __attribute__((visibility("default"))) kwxGoDispatchPrintoutHasPage(void *state, int page);
extern void __attribute__((visibility("default"))) kwxGoDispatchPrintoutPageInfo(void *state, int *minPage, int *maxPage, int *fromPage, int *toPage);
#endif

// Address of each dispatcher as the C function pointer kwxPrintout_Create() expects; Go
// itself never forms a C function pointer.
static void *kwxGoPrintoutBeginDocumentPointer(void)
{
    return (void *) kwxGoDispatchPrintoutBeginDocument;
}

static void *kwxGoPrintoutEndDocumentPointer(void)
{
    return (void *) kwxGoDispatchPrintoutEndDocument;
}

static void *kwxGoPrintoutBeginPrintingPointer(void)
{
    return (void *) kwxGoDispatchPrintoutBeginPrinting;
}

static void *kwxGoPrintoutEndPrintingPointer(void)
{
    return (void *) kwxGoDispatchPrintoutEndPrinting;
}

static void *kwxGoPrintoutPreparePrintingPointer(void)
{
    return (void *) kwxGoDispatchPrintoutPreparePrinting;
}

static void *kwxGoPrintoutPrintPagePointer(void)
{
    return (void *) kwxGoDispatchPrintoutPrintPage;
}

static void *kwxGoPrintoutHasPagePointer(void)
{
    return (void *) kwxGoDispatchPrintoutHasPage;
}

static void *kwxGoPrintoutPageInfoPointer(void)
{
    return (void *) kwxGoDispatchPrintoutPageInfo;
}
*/
import "C"
import (
	"sync"
	"sync/atomic"
	"unsafe"
)

)GO";

// Emit the Go-callable printout: the callback types, the handle table, the constructor that
// installs them through kwxPrintout_Create(), and the eight //export dispatchers that
// forward each virtual to the Go function it recovered.
static void EmitPrintoutHookRegistration(std::ostream& output, const std::string& go_class_name,
                                         SurfaceRecorder* recorder)
{
    const std::string ctor_name = GoConstructorName(go_class_name, "Create");

    output << "// PrintoutBeginDocument answers wxPrintout::OnBeginDocument. Returning false\n";
    output << "// cancels the print job, and the base call that starts the document has\n";
    output << "// already run by the time it is asked. A nil function keeps the wxWidgets\n";
    output << "// answer, which only fails when the device context cannot start a document.\n";
    output << "type PrintoutBeginDocument func(startPage, endPage int) bool\n\n";

    output << "// PrintoutCommon is one of the parameterless wxPrintout callbacks:\n";
    output << "// OnEndDocument, OnBeginPrinting, OnEndPrinting and OnPreparePrinting.\n";
    output << "type PrintoutCommon func()\n\n";

    output << "// PrintoutPrintPage draws one page onto the device context GetDC returns\n";
    output << "// (a printer context when printing, a memory context when previewing).\n";
    output << "// Returning false cancels the print job, and so does a nil function: a printout\n";
    output << "// with no page renderer cannot produce a page.\n";
    output << "type PrintoutPrintPage func(page int) bool\n\n";

    output << "// PrintoutHasPage reports whether the document has the given page, which is\n";
    output << "// how the framework finds the last page. A nil function keeps the wxWidgets\n";
    output << "// answer: only page 1 exists.\n";
    output << "type PrintoutHasPage func(page int) bool\n\n";

    output << "// PrintoutPageInfo reports the page range the document offers. A nil function\n";
    output << "// keeps the wxWidgets defaults (1 to 32000, printing page 1).\n";
    output << "type PrintoutPageInfo func() (minPage, maxPage, fromPage, toPage int)\n\n";

    output << "// printoutHookState is what a dispatcher recovers from the printout's opaque\n";
    output << "// object pointer: the caller's Go callbacks.\n";
    output << "type printoutHookState struct {\n";
    output << "\tmu              sync.Mutex\n";
    output << "\tbeginDocument   PrintoutBeginDocument\n";
    output << "\tendDocument     PrintoutCommon\n";
    output << "\tbeginPrinting   PrintoutCommon\n";
    output << "\tendPrinting     PrintoutCommon\n";
    output << "\tpreparePrinting PrintoutCommon\n";
    output << "\tprintPage       PrintoutPrintPage\n";
    output << "\thasPage         PrintoutHasPage\n";
    output << "\tpageInfo        PrintoutPageInfo\n";
    output << "}\n\n";

    output << "// printoutHandles maps a printout's native pointer to the token its dispatchers\n";
    output << "// receive, and printoutStates maps that token to the caller's callbacks. A token\n";
    output << "// is a counter value rather than a cgo.Handle because a dispatcher may still be\n";
    output << "// invoked after Delete released the printout: cgo.Handle.Value panics on a dead\n";
    output << "// handle, while a missing map entry simply falls back to the wxPrintout default.\n";
    output << "var (\n";
    output << "\tprintoutHandles sync.Map // unsafe.Pointer -> uintptr token\n";
    output << "\tprintoutStates  sync.Map // uintptr token -> *printoutHookState\n";
    output << "\tprintoutTokens  atomic.Uintptr\n";
    output << ")\n\n";

    output << "// printoutStateFromHandle recovers the callbacks a dispatcher received, or nil\n";
    output << "// when the token is unknown because Delete already released it.\n";
    output << "func printoutStateFromHandle(state unsafe.Pointer) *printoutHookState {\n";
    output << "\tif state == nil {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tvalue, ok := printoutStates.Load(uintptr(state))\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tregistration, ok := value.(*printoutHookState)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\treturn registration\n";
    output << "}\n\n";

    output << "// releasePrintoutHandles drops the token and the callback state a printout's\n";
    output << "// Delete() releases. It is safe on a wrapper this package did not create.\n";
    output << "func releasePrintoutHandles(ptr unsafe.Pointer) {\n";
    output << "\tvalue, ok := printoutHandles.LoadAndDelete(ptr)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\ttoken, ok := value.(uintptr)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tprintoutStates.Delete(token)\n";
    output << "}\n\n";

    output << "// printoutWriteInt stores value through a C int* that wxWidgets owns and that is\n";
    output << "// valid only for the duration of the call; a null pointer is ignored.\n";
    output << "func printoutWriteInt(target *C.int, value int) {\n";
    output << "\tif target == nil {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\t*target = C.int(value)\n";
    output << "}\n\n";

    output << "// PrintoutHandlers are the wxPrintout virtuals a print job calls. Every field\n";
    output << "// may be nil, and a nil field keeps the wxWidgets default for that virtual, so\n";
    output << "// only the callbacks a document actually needs have to be filled in.\n";
    output << "type PrintoutHandlers struct {\n";
    output << "\tOnBeginDocument   PrintoutBeginDocument\n";
    output << "\tOnEndDocument     PrintoutCommon\n";
    output << "\tOnBeginPrinting   PrintoutCommon\n";
    output << "\tOnEndPrinting     PrintoutCommon\n";
    output << "\tOnPreparePrinting PrintoutCommon\n";
    output << "\tOnPrintPage       PrintoutPrintPage\n";
    output << "\tHasPage           PrintoutHasPage\n";
    output << "\tGetPageInfo       PrintoutPageInfo\n";
    output << "}\n\n";

    output << "// " << ctor_name << " creates the printout through the " << kPrintoutHookClass
           << "\n";
    output << "// subclass, the only object that carries the wxPrintout hook slots. Pass the\n";
    output << "// result to Printer.Print or NewPrintPreviewFromData, one printout for the\n";
    output << "// preview and a second one for printing. Delete releases the native object and\n";
    output << "// this registration.\n";
    output << "func " << ctor_name << "(title string, handlers PrintoutHandlers) *" << go_class_name
           << " {\n";
    output << "\tstate := &printoutHookState{beginDocument: handlers.OnBeginDocument, "
              "endDocument: handlers.OnEndDocument, beginPrinting: handlers.OnBeginPrinting, "
              "endPrinting: handlers.OnEndPrinting, preparePrinting: "
              "handlers.OnPreparePrinting, printPage: handlers.OnPrintPage, hasPage: "
              "handlers.HasPage, pageInfo: handlers.GetPageInfo}\n";
    output << "\ttoken := printoutTokens.Add(1)\n";
    output << "\twxTitle := NewWxString(title)\n";
    output << "\tdefer wxTitle.Free()\n";
    output << "\tptr := cgo_" << kPrintoutHookClass
           << "_Create(wxTitle.Ptr(), unsafe.Pointer(token),\n";
    output << "\t\tC.kwxGoPrintoutBeginDocumentPointer(), C.kwxGoPrintoutEndDocumentPointer(),\n";
    output << "\t\tC.kwxGoPrintoutBeginPrintingPointer(), C.kwxGoPrintoutEndPrintingPointer(),\n";
    output << "\t\tC.kwxGoPrintoutPreparePrintingPointer(), C.kwxGoPrintoutPrintPagePointer(),\n";
    output << "\t\tC.kwxGoPrintoutHasPagePointer(), C.kwxGoPrintoutPageInfoPointer())\n";
    output << "\tif ptr == nil {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tprintoutHandles.Store(ptr, token)\n";
    output << "\tprintoutStates.Store(token, state)\n";
    output << "\tobj := &" << go_class_name << "{}\n";
    output << "\tobj.SetPtr(ptr)\n";
    output << "\treturn obj\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchPrintoutBeginDocument\n";
    output << "func kwxGoDispatchPrintoutBeginDocument(state unsafe.Pointer, startPage C.int, "
              "endPage C.int) C.int {\n";
    output << "\tregistration := printoutStateFromHandle(state)\n";
    output << "\tif registration == nil {\n";
    output << "\t\treturn 1\n";
    output << "\t}\n";
    output << "\tregistration.mu.Lock()\n";
    output << "\tcallback := registration.beginDocument\n";
    output << "\tregistration.mu.Unlock()\n";
    output << "\tif callback == nil {\n";
    output << "\t\treturn 1\n";
    output << "\t}\n";
    output << "\tif callback(int(startPage), int(endPage)) {\n";
    output << "\t\treturn 1\n";
    output << "\t}\n";
    output << "\treturn 0\n";
    output << "}\n\n";

    for (const std::string_view field:
         { "endDocument", "beginPrinting", "endPrinting", "preparePrinting" })
    {
        std::string dispatcher = "kwxGoDispatchPrintout";
        dispatcher += static_cast<char>(std::toupper(static_cast<unsigned char>(field[0])));
        dispatcher += field.substr(1);
        output << "//export " << dispatcher << "\n";
        output << "func " << dispatcher << "(state unsafe.Pointer) {\n";
        output << "\tregistration := printoutStateFromHandle(state)\n";
        output << "\tif registration == nil {\n";
        output << "\t\treturn\n";
        output << "\t}\n";
        output << "\tregistration.mu.Lock()\n";
        output << "\tcallback := registration." << field << "\n";
        output << "\tregistration.mu.Unlock()\n";
        output << "\tif callback == nil {\n";
        output << "\t\treturn\n";
        output << "\t}\n";
        output << "\tcallback()\n";
        output << "}\n\n";
    }

    output << "//export kwxGoDispatchPrintoutPrintPage\n";
    output << "func kwxGoDispatchPrintoutPrintPage(state unsafe.Pointer, page C.int) C.int {\n";
    output << "\tregistration := printoutStateFromHandle(state)\n";
    output << "\tif registration == nil {\n";
    output << "\t\treturn 0\n";
    output << "\t}\n";
    output << "\tregistration.mu.Lock()\n";
    output << "\tcallback := registration.printPage\n";
    output << "\tregistration.mu.Unlock()\n";
    output << "\tif callback == nil {\n";
    output << "\t\treturn 0\n";
    output << "\t}\n";
    output << "\tif callback(int(page)) {\n";
    output << "\t\treturn 1\n";
    output << "\t}\n";
    output << "\treturn 0\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchPrintoutHasPage\n";
    output << "func kwxGoDispatchPrintoutHasPage(state unsafe.Pointer, page C.int) C.int {\n";
    output << "\tregistration := printoutStateFromHandle(state)\n";
    output << "\tvar callback PrintoutHasPage\n";
    output << "\tif registration != nil {\n";
    output << "\t\tregistration.mu.Lock()\n";
    output << "\t\tcallback = registration.hasPage\n";
    output << "\t\tregistration.mu.Unlock()\n";
    output << "\t}\n";
    output << "\tif callback == nil {\n";
    output << "\t\tif int(page) == 1 {\n";
    output << "\t\t\treturn 1\n";
    output << "\t\t}\n";
    output << "\t\treturn 0\n";
    output << "\t}\n";
    output << "\tif callback(int(page)) {\n";
    output << "\t\treturn 1\n";
    output << "\t}\n";
    output << "\treturn 0\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchPrintoutPageInfo\n";
    output << "func kwxGoDispatchPrintoutPageInfo(state unsafe.Pointer, minPage *C.int, "
              "maxPage *C.int, fromPage *C.int, toPage *C.int) {\n";
    output << "\tregistration := printoutStateFromHandle(state)\n";
    output << "\tvar callback PrintoutPageInfo\n";
    output << "\tif registration != nil {\n";
    output << "\t\tregistration.mu.Lock()\n";
    output << "\t\tcallback = registration.pageInfo\n";
    output << "\t\tregistration.mu.Unlock()\n";
    output << "\t}\n";
    output << "\tif callback == nil {\n";
    output << "\t\tprintoutWriteInt(minPage, 1)\n";
    output << "\t\tprintoutWriteInt(maxPage, 32000)\n";
    output << "\t\tprintoutWriteInt(fromPage, 1)\n";
    output << "\t\tprintoutWriteInt(toPage, 1)\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tminVal, maxVal, fromVal, toVal := callback()\n";
    output << "\tprintoutWriteInt(minPage, minVal)\n";
    output << "\tprintoutWriteInt(maxPage, maxVal)\n";
    output << "\tprintoutWriteInt(fromPage, fromVal)\n";
    output << "\tprintoutWriteInt(toPage, toVal)\n";
    output << "}\n\n";

    if (recorder != nullptr)
    {
        SurfaceMethod ctor_record;
        ctor_record.name = ctor_name;
        ctor_record.kind = "function";
        ctor_record.params = { "title string", "handlers PrintoutHandlers" };
        ctor_record.ret = "*" + go_class_name;
        ctor_record.anchor = "func " + ctor_name + "(";
        ctor_record.owned = true;
        recorder->AddCtor(go_class_name, std::move(ctor_record));
    }
}

// -------------------------------------------------------------------------
// wxThread entry-body trampoline
// -------------------------------------------------------------------------
// wxThread_Create(pObject, entryFunc, flags) takes the thread body as a C function pointer
// of type kwxThreadEntryFunc (kwx_helper_thread.h: void* (*)(void*)), which cgo cannot form
// from a Go closure.  This is the same //export dispatcher bridge as kwxListCtrl: the
// opaque object pointer wxThread_Create() stores is a token the dispatcher resolves back to
// the caller's body, and one dispatcher receives that body when the new OS thread starts.
//
// The token is a counter value rather than a cgo.Handle for the reason printoutStates gives:
// the dispatcher and Delete() can race, and cgo.Handle.Value() panics on a handle that was
// already deleted, while a missing map entry simply yields a nil body.
//
// This dispatcher is the only generated callback that runs on a thread the Go runtime did
// not create, which is by design: a thread body is the point of the class.  The body must
// not touch the Go wrapper of the thread that created it without its own synchronization.
constexpr std::string_view kThreadHookClass = "wxThread";

// True for the raw `wxThread_Create(pObject, entryFunc, flags)` constructor, whose second
// parameter is a C function pointer.
[[nodiscard]] static bool IsThreadHookConstructor(const FunctionDecl& func)
{
    return func.class_name == kThreadHookClass && func.is_constructor && !func.has_self;
}

// cgo preamble + imports for the class file that carries the dispatcher.
constexpr std::string_view kThreadHookPreamble = R"GO(/*
// Forward-declare the Go-exported entry dispatcher with the matching export attributes so
// CGo's generated redeclaration in _cgo_export.h is identical and harmless.  The callback
// shape is kwxThreadEntryFunc (kwx_helper_thread.h): void* (*)(void*), where the argument
// is the opaque object pointer wxThread_Create() stored and the result is the exit code.
#if defined(_WIN32) || defined(__CYGWIN__)
extern __declspec(dllexport) void *kwxGoDispatchThreadEntry(void *state);
#else
extern void __attribute__((visibility("default"))) kwxGoDispatchThreadEntry(void *state);
#endif

// Address of the dispatcher as the C function pointer wxThread_Create() expects; Go itself
// never forms a C function pointer.
static void *kwxGoThreadEntryPointer(void)
{
    return (void *) kwxGoDispatchThreadEntry;
}
*/
import "C"
import (
	"sync"
	"sync/atomic"
	"unsafe"
)

)GO";

// Emit the body type, the token table, the closure-based constructor and the //export
// dispatcher that runs the caller's body on the new thread.
static void EmitThreadHookRegistration(std::ostream& output, const std::string& go_class_name,
                                       SurfaceRecorder* recorder)
{
    const std::string ctor_name = GoConstructorName(go_class_name, "Create");

    output << "// ThreadEntry is the body of a thread built by " << ctor_name
           << ". It runs on the new\n";
    output << "// operating-system thread, not the one that created it, and its result is the\n";
    output << "// thread exit code: nil is the usual answer, and a joinable thread returns the\n";
    output << "// value Wait() reports. The thread it is handed is a borrowed wrapper: do not\n";
    output << "// Delete() it, and do not use the wrapper the creating thread kept after a\n";
    output << "// detached thread's Run().\n";
    output << "type ThreadEntry func(thread *" << go_class_name << ") unsafe.Pointer\n\n";

    output << "// threadEntryState is what the entry dispatcher resolves its token to: the\n";
    output << "// caller's body and the native pointer of the thread it runs on.\n";
    output << "type threadEntryState struct {\n";
    output << "\tentry ThreadEntry\n";
    output << "\tptr   unsafe.Pointer\n";
    output << "}\n\n";

    output << "// threadEntryHandles maps a thread's native pointer to its token, and\n";
    output << "// threadEntryStates maps that token to the body, so a thread that never ran\n";
    output << "// still releases both in Delete(). A token (not a cgo.Handle) is used because\n";
    output << "// the dispatcher and Delete() race: cgo.Handle.Value panics on a dead handle,\n";
    output << "// while a missing map entry is simply a nil body.\n";
    output << "var (\n";
    output << "\tthreadEntryHandles sync.Map    // unsafe.Pointer -> uintptr token\n";
    output << "\tthreadEntryStates  sync.Map    // uintptr token -> *threadEntryState\n";
    output << "\tthreadEntryTokens  atomic.Uintptr\n";
    output << ")\n\n";

    output << "// threadEntryStateFromToken resolves the token a dispatcher received, or nil\n";
    output << "// when Delete() already released it.\n";
    output << "func threadEntryStateFromToken(token unsafe.Pointer) *threadEntryState {\n";
    output << "\tif token == nil {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tvalue, ok := threadEntryStates.Load(uintptr(token))\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tstate, ok := value.(*threadEntryState)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\treturn state\n";
    output << "}\n\n";

    output << "// releaseThreadEntry drops the token and the body a thread no longer needs. It\n";
    output << "// is safe on a wrapper this package did not create and on a detached thread\n";
    output << "// whose body already released them, because each step is a single-owner map\n";
    output << "// removal.\n";
    output << "func releaseThreadEntry(ptr unsafe.Pointer) {\n";
    output << "\tvalue, ok := threadEntryHandles.LoadAndDelete(ptr)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\ttoken, ok := value.(uintptr)\n";
    output << "\tif !ok {\n";
    output << "\t\treturn\n";
    output << "\t}\n";
    output << "\tthreadEntryStates.Delete(token)\n";
    output << "}\n\n";

    output << "// " << ctor_name
           << " creates a thread whose body is entry, and does not start it:\n";
    output << "// flags is wxTHREAD_DETACHED (0) or wxTHREAD_JOINABLE (1). A detached thread\n";
    output << "// deletes itself as soon as the body returns, so the wrapper must not be used\n";
    output << "// after Run(); a joinable thread stays owned by the wrapper, which Wait() and\n";
    output << "// Delete() then operate on. Call Run() to start it.\n";
    output << "func " << ctor_name << "(entry ThreadEntry, flags int) *" << go_class_name << " {\n";
    output << "\tstate := &threadEntryState{entry: entry}\n";
    output << "\ttoken := threadEntryTokens.Add(1)\n";
    output << "\tptr := cgo_" << kThreadHookClass
           << "_Create(unsafe.Pointer(token), C.kwxGoThreadEntryPointer(), flags)\n";
    output << "\tif ptr == nil {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tstate.ptr = ptr\n";
    output << "\tthreadEntryHandles.Store(ptr, token)\n";
    output << "\tthreadEntryStates.Store(token, state)\n";
    output << "\tobj := &" << go_class_name << "{}\n";
    output << "\tobj.SetPtr(ptr)\n";
    output << "\treturn obj\n";
    output << "}\n\n";

    output << "//export kwxGoDispatchThreadEntry\n";
    output << "func kwxGoDispatchThreadEntry(state unsafe.Pointer) unsafe.Pointer {\n";
    output << "\tregistration := threadEntryStateFromToken(state)\n";
    output << "\tif registration == nil {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\t// A body runs once, so the registration is released here: a detached thread\n";
    output << "\t// deletes itself when the body returns and never reaches Delete().\n";
    output << "\treleaseThreadEntry(registration.ptr)\n";
    output << "\tentry := registration.entry\n";
    output << "\tif entry == nil {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\treturn entry(" << go_class_name << "FromPtr(registration.ptr))\n";
    output << "}\n\n";

    if (recorder != nullptr)
    {
        SurfaceMethod ctor_record;
        ctor_record.name = ctor_name;
        ctor_record.kind = "function";
        ctor_record.params = { "entry ThreadEntry", "flags int" };
        ctor_record.ret = "*" + go_class_name;
        ctor_record.anchor = "func " + ctor_name + "(";
        ctor_record.owned = true;
        recorder->AddCtor(go_class_name, std::move(ctor_record));
    }
}

void GoEmitter::EmitClassFile(std::ostream& output, const ClassInfo& class_info,
                              const ParsedFFI& parsed_ffi,
                              const std::unordered_set<std::string>& wrapped_classes,
                              SurfaceRecorder* recorder)
{
    const std::string go_class_name = StripPrefix(class_info.name);
    const bool is_window_derived = class_info.is_window_derived;
    const std::unordered_set<std::string> class_type_names = CollectClassTypeNames(parsed_ffi);
    std::string dispose_name;

    // Header
    WriteGeneratedHeader(output);
    output << "package wx\n\n";

    // The wxDebugReportUpload class file carries the OnServerReply //export dispatcher,
    // and //export is only recognised in a cgo file, so that one class gets a preamble.
    bool has_server_reply_hook = false;
    for (const auto& func: class_info.methods)
    {
        if (IsServerReplyHookSetter(func))
        {
            has_server_reply_hook = true;
        }
    }

    // kwxPrintout carries the eight wxPrintout-virtual //export dispatchers, so it needs a
    // cgo preamble, and its constructor is replaced by the closure-based one below.
    const bool has_printout_hook = class_info.name == kPrintoutHookClass;

    // The wxFileDialogCustomizeHook class file carries the three customize-hook //export
    // dispatchers, so it needs a cgo preamble as well.
    const bool has_file_dialog_customize_hook = class_info.name == kFileDialogCustomizeHookClass;

    // kwxAddRemoveAdaptor carries the four action/predicate //export dispatchers, so it
    // needs a cgo preamble as well.
    bool has_add_remove_hook = false;
    for (const auto& func: class_info.methods)
    {
        if (IsAddRemoveHookSetter(func))
        {
            has_add_remove_hook = true;
        }
    }

    // wxFileDialog's raw SetExtraControlCreator(void* pFunction) setter is replaced by a closure
    // setter, and that class file carries the creator's //export dispatcher.
    bool has_extra_control_creator = false;
    for (const auto& func: class_info.methods)
    {
        if (IsFileDialogExtraControlSetter(func))
        {
            has_extra_control_creator = true;
        }
    }

    // kwxHtmlTagHandler carries the HandleTag //export dispatcher, so it needs a cgo
    // preamble as well.
    bool has_html_tag_handler_hook = false;
    for (const auto& func: class_info.methods)
    {
        if (IsHtmlTagHandlerHookSetter(func))
        {
            has_html_tag_handler_hook = true;
        }
    }

    // kwxHtmlTagsModule carries the FillHandlersTable //export dispatcher for the same
    // reason, and its constructor has to seed the helper's opaque object pointer.
    bool has_html_tags_module_hook = false;
    for (const auto& func: class_info.methods)
    {
        if (IsHtmlTagsModuleHookSetter(func))
        {
            has_html_tags_module_hook = true;
        }
    }

    // kwxNativeWindow carries the MSW-notification //export dispatcher, and its
    // constructors have to seed the subclass's opaque object pointer.
    bool has_native_notify_hook = false;
    for (const auto& func: class_info.methods)
    {
        if (IsNativeNotifyHookSetter(func))
        {
            has_native_notify_hook = true;
        }
    }

    // kwxThread carries the entry-body //export dispatcher, and its constructor is
    // replaced by the closure-based one below.
    const bool has_thread_hook = class_info.name == kThreadHookClass;

    // kwxTextCompleterSimple carries the GetCompletions //export dispatcher, and its
    // constructor has to seed the helper's opaque object pointer.
    bool has_text_completer_hook = false;
    for (const auto& func: class_info.methods)
    {
        if (IsTextCompleterHookSetter(func))
        {
            has_text_completer_hook = true;
        }
    }

    // Bind/BindId/BindIdRange keep one cgo.Handle per registration keyed by the owning
    // object's native pointer (wx/event.go). Every EvtHandler-derived class can create
    // them, so its Delete has to release them when the native handler is torn down.
    // kwxListCtrl carries the four per-item //export dispatchers a wxLC_VIRTUAL control
    // needs, so it gets a cgo preamble as well.
    bool has_list_ctrl_item_hook = false;
    for (const auto& func: class_info.methods)
    {
        if (IsListCtrlItemHookSetter(func))
        {
            has_list_ctrl_item_hook = true;
        }
    }

    bool releases_event_bindings = false;
    {
        std::string ancestor = class_info.name;
        for (int depth = 0; depth < 64 && !ancestor.empty(); ++depth)
        {
            if (ancestor == "wxEvtHandler")
            {
                releases_event_bindings = true;
                break;
            }
            const std::unordered_map<std::string, std::string>::const_iterator parent_iter =
                parsed_ffi.parent_map.find(ancestor);
            if (parent_iter == parsed_ffi.parent_map.end())
            {
                break;
            }
            ancestor = parent_iter->second;
        }
    }

    if (has_printout_hook)
    {
        output << kPrintoutHookPreamble;
    }
    else if (has_server_reply_hook)
    {
        output << kServerReplyHookPreamble;
    }
    else if (has_file_dialog_customize_hook)
    {
        output << kFileDialogCustomizeHookPreamble;
    }
    else if (has_add_remove_hook)
    {
        output << kAddRemoveHookPreamble;
    }
    else if (has_extra_control_creator)
    {
        output << kFileDialogExtraControlPreamble;
    }
    else if (has_html_tag_handler_hook)
    {
        output << kHtmlTagHandlerHookPreamble;
    }
    else if (has_html_tags_module_hook)
    {
        output << kHtmlTagsModuleHookPreamble;
    }
    else if (has_native_notify_hook)
    {
        output << kNativeNotifyHookPreamble;
    }
    else if (has_text_completer_hook)
    {
        output << kTextCompleterHookPreamble;
    }
    else if (has_thread_hook)
    {
        output << kThreadHookPreamble;
    }
    else if (has_list_ctrl_item_hook)
    {
        output << kListCtrlHookPreamble;
    }
    else
    {
        // Pure Go — no CGo preamble (all C calls go through cgo_glue_gen.go)
        output << "import \"unsafe\"\n\n";
    }

    // Type definition — embed actual parent type from class hierarchy.
    // Both window-derived and non-window classes use the same logic: prefer the
    // wrapped parent class so Go embedding gives full method inheritance; fall back
    // to BaseWindow (window hierarchy) or BaseObject (non-window hierarchy).
    {
        std::string embed_type = is_window_derived ? "BaseWindow" : "BaseObject";
        if (!class_info.parent.empty() && wrapped_classes.contains(class_info.parent))
        {
            embed_type = StripPrefix(class_info.parent);
        }
        output << "type " << go_class_name << " struct{ " << embed_type << " }\n\n";
    }

    // Non-owning factory: a pointer returned by e.g. wxBookCtrlBase_GetPage() is
    // borrowed, so wrapping it with the owning Delete() would double-free.
    output << "// " << go_class_name
           << "FromPtr wraps ptr without taking ownership of the "
              "native object:\n";
    output << "// Delete() is a no-op for the returned wrapper.\n";
    output << "func " << go_class_name << "FromPtr(ptr unsafe.Pointer) *" << go_class_name
           << " {\n";
    output << "\tif ptr == nil {\n";
    output << "\t\treturn nil\n";
    output << "\t}\n";
    output << "\tobj := &" << go_class_name << "{}\n";
    output << "\tobj.SetPtr(ptr)\n";
    output << "\tobj.SetBorrowed(true)\n";
    output << "\treturn obj\n";
    output << "}\n\n";

    // Emit methods. The public headers sometimes declare the same operation twice
    // under two C symbols (wxTextDataObject_GetText and TextDataObject_GetText);
    // only the first Go member of a given name can exist on the type.
    std::unordered_set<std::string> emitted_member_names;
    for (const auto& func: class_info.methods)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }

        // The raw `kwxPrintout_Create(title, self, eight function pointers)` constructor is not
        // callable from Go; EmitPrintoutHookRegistration writes the closure-based replacement.
        if (IsPrintoutHookConstructor(func))
        {
            continue;
        }

        // The raw `SetOnOnServerReply(void* pFunction)` setter is not callable from Go;
        // EmitServerReplyHookRegistration writes the closure-based replacement instead.
        if (IsServerReplyHookSetter(func))
        {
            continue;
        }

        // The four raw `SetOnAdd(void* pFunction)` style setters are replaced the same way;
        // EmitAddRemoveHookRegistration writes the closure setters instead.
        if (IsAddRemoveHookSetter(func))
        {
            continue;
        }

        // The raw `SetOnHandleTag(void* pFunction)` setter and its int result setter are
        // replaced by the closure setter and bool result setter below.
        if (IsHtmlTagHandlerHookSetter(func) || IsHtmlTagHandlerResultSetter(func))
        {
            continue;
        }

        // The raw `SetOnFillHandlersTable(void* pFunction)` setter is replaced the same way.
        if (IsHtmlTagsModuleHookSetter(func))
        {
            continue;
        }

        // The raw `SetOnMSWNotify(void* pFunction)` setter takes a C function pointer;
        // EmitNativeNotifyHookRegistration writes the closure-based replacement instead.
        if (IsNativeNotifyHookSetter(func))
        {
            continue;
        }

        // The raw `SetOnGetItem*WithData(void* pFunction, void* data)` setters take a C
        // function pointer; EmitListCtrlHookRegistration writes the closure-based
        // replacements instead.
        if (IsListCtrlItemHookSetter(func))
        {
            continue;
        }

        // The raw `wxThread_Create(pObject, entryFunc, flags)` constructor takes a C function
        // pointer as the thread body; EmitThreadHookRegistration writes the closure-based
        // replacement instead.
        if (IsThreadHookConstructor(func))
        {
            continue;
        }

        // The raw `SetOnGetCompletions(void* pFunction)` setter takes a C function pointer;
        // EmitTextCompleterHookRegistration writes the closure-based replacement instead.
        if (IsTextCompleterHookSetter(func))
        {
            continue;
        }

        // The raw `SetExtraControlCreator(void* pFunction)` setter takes a C function pointer;
        // EmitFileDialogExtraControlCreator writes the closure-based replacement instead.
        if (IsFileDialogExtraControlSetter(func))
        {
            continue;
        }

        // Free functions (class_name empty, no TSelf) — emit as package-level Go functions.
        // These are bare C functions (e.g. kwxMessageBox) that appear inside a class block
        // in the header but have no class prefix; route them out as free functions.
        const bool is_free_function = func.class_name.empty() && !func.has_self;
        const bool is_true_constructor =
            func.is_constructor && !func.has_self && func.return_type != "TBool";

        // The hook classes' constructors have to stash the hook state in the object's opaque
        // pointer, so EmitServerReplyHookRegistration,
        // EmitFileDialogCustomizeHookRegistration, EmitAddRemoveHookRegistration and
        // EmitTextCompleterHookRegistration write them instead.
        if (is_true_constructor &&
            (has_server_reply_hook || has_file_dialog_customize_hook || has_add_remove_hook ||
             has_html_tags_module_hook || has_native_notify_hook || has_text_completer_hook))
        {
            continue;
        }

        // wxWidgets statics (e.g. ArtProvider_GetBitmap) live in the class block but
        // take no receiver.  Emitting them as methods would force callers to fabricate
        // a zero-value wrapper, so they become package-level Class_Method functions.
        const bool is_class_static = !is_free_function && !is_true_constructor &&
                                     !func.is_destructor && !func.has_self && !IsPseudoSelf(func);

        std::string member_name;
        if (is_free_function)
        {
            member_name = GoFreeFunctionName(func);
            if (kAppLayerFreeFunctions.contains(member_name))
            {
                continue;  // wx/app.go declares this package-level function
            }
            if (class_type_names.contains(member_name))
            {
                member_name += "Func";  // same collision suffix CollectFreeFunctions applies
            }
            if (EmittedFreeFunctionNames().contains(member_name))
            {
                continue;  // functions_gen.go or another class block already emits it
            }
        }
        else if (is_class_static)
        {
            member_name = StripPrefix(class_info.name) + "_" + SafeGoIdentifier(func.method_name);
        }
        else if (is_true_constructor)
        {
            member_name = GoConstructorName(go_class_name, func.method_name);
        }
        else
        {
            member_name = SafeGoIdentifier(func.method_name);
            // A destructor that also takes parameters (e.g. wxChoice_Delete(self, index)) is a
            // list-item method, not the class destructor. Give it its own Go name so it cannot
            // consume the zero-arg Delete() slot that dispose relies on.
            if (func.is_destructor)
            {
                const bool destructor_pseudo_self = IsPseudoSelf(func);
                bool destructor_has_params = false;
                for (size_t param_index = 0; param_index < func.params.size(); ++param_index)
                {
                    const Param& param = func.params[param_index];
                    if (param_index == 0 && destructor_pseudo_self)
                    {
                        continue;
                    }
                    if (param.macro_name != "TSelf")
                    {
                        destructor_has_params = true;
                    }
                }
                if (destructor_has_params)
                {
                    member_name = "DeleteItem";
                }
            }
        }

        // wx/event.go hand-implements the idiomatic Go event API on EvtHandler.
        // Emitting the raw C-shaped wrappers for these would redeclare the same
        // method on the same receiver type and break the package.
        if (class_info.name == "wxEvtHandler" && (member_name == "Bind" || member_name == "Unbind"))
        {
            continue;
        }

        if (!emitted_member_names.insert(member_name).second)
        {
            continue;  // second C wrapper for the same Go member name
        }

        if (is_free_function || is_class_static)
        {
            if (!EmittedFreeFunctionNames().insert(member_name).second)
            {
                continue;  // package-wide dedupe of free functions and class statics
            }
            if (recorder != nullptr)
            {
                recorder->AddRaw(go_class_name, CFuncName(func));
            }
            EmitFreeFunction(output, func, member_name, wrapped_classes, recorder,
                             GoFileName(class_info.name));
            continue;
        }

        if (is_true_constructor)
        {
            EmitConstructor(output, class_info, func, go_class_name, recorder);
        }
        else if (func.is_destructor)
        {
            // Only treat as a true class destructor if there are no non-self parameters.
            // e.g. wxChoice_Delete(self, int index) is a list-item method, not a
            // destructor.
            // A TClass(OwnClass) receiver (e.g. wxDataViewItem_Delete) is the receiver,
            // not a parameter, so it does not turn Delete into a list-item method.
            const bool pseudo_self = IsPseudoSelf(func);
            bool has_non_self_params = false;
            for (size_t param_index = 0; param_index < func.params.size(); ++param_index)
            {
                const Param& param = func.params[param_index];
                if (param_index == 0 && pseudo_self)
                {
                    continue;
                }
                if (param.macro_name != "TSelf")
                {
                    has_non_self_params = true;
                }
            }

            if (has_non_self_params)
            {
                EmitMethod(output, class_info, func, go_class_name, wrapped_classes, member_name,
                           recorder);
            }
            else
            {
                const std::string recv(kReceiverVar);
                dispose_name = "Delete";
                output << "func (" << recv << " *" << go_class_name << ") Delete() {\n";
                output << "\tif " << recv << ".Borrowed() {\n";
                output << "\t\treturn\n";
                output << "\t}\n";
                if (releases_event_bindings)
                {
                    // Bind/BindId/BindIdRange own one cgo.Handle per registration keyed by
                    // this object's native pointer (wx/event.go). Delete is the only teardown
                    // path, and the native object is destroyed at the end of this method, so
                    // the handles are released here -- after that point no event can fire.
                    output << "\treleaseEventBindings(" << recv << ".Ptr())\n";
                }
                if (has_printout_hook)
                {
                    // The printout callbacks are keyed by the native pointer and are only
                    // reachable through it, so Delete is where they are released.
                    output << "\treleasePrintoutHandles(" << recv << ".Ptr())\n";
                }
                if (has_server_reply_hook)
                {
                    // The hook state lives in a cgo.Handle keyed by the native pointer, so
                    // Delete is the only place that can release it.
                    output << "\tif value, ok := serverReplyHandles.Load(" << recv
                           << ".Ptr()); ok {\n";
                    output << "\t\tserverReplyHandles.Delete(" << recv << ".Ptr())\n";
                    output << "\t\tvalue.(cgo.Handle).Delete()\n";
                    output << "\t}\n";
                }
                if (has_file_dialog_customize_hook)
                {
                    // Same for the customize-hook callbacks: the cgo.Handle that carries them
                    // is keyed by the native pointer, so only Delete can release it.
                    output << "\tif value, ok := fileDialogCustomizeHookHandles.Load(" << recv
                           << ".Ptr()); ok {\n";
                    output << "\t\tfileDialogCustomizeHookHandles.Delete(" << recv << ".Ptr())\n";
                    output << "\t\tvalue.(cgo.Handle).Delete()\n";
                    output << "\t}\n";
                }
                if (has_add_remove_hook)
                {
                    // The add/remove callbacks live in a cgo.Handle keyed by the native
                    // pointer, so Delete is the only place that can release it. An adaptor
                    // handed to wxAddRemoveCtrl is deleted by the control and never reaches
                    // here, so its handle stays alive with the C++ object.
                    output << "\tif value, ok := addRemoveHandles.Load(" << recv
                           << ".Ptr()); ok {\n";
                    output << "\t\taddRemoveHandles.Delete(" << recv << ".Ptr())\n";
                    output << "\t\tvalue.(cgo.Handle).Delete()\n";
                    output << "\t}\n";
                }
                if (has_html_tag_handler_hook)
                {
                    // The HandleTag callback lives in a cgo.Handle keyed by the native
                    // pointer, so Delete is the only place that can release it.
                    output << "\tif value, ok := htmlTagHandlerHandles.Load(" << recv
                           << ".Ptr()); ok {\n";
                    output << "\t\thtmlTagHandlerHandles.Delete(" << recv << ".Ptr())\n";
                    output << "\t\tvalue.(cgo.Handle).Delete()\n";
                    output << "\t}\n";
                }
                if (has_html_tags_module_hook)
                {
                    // Same for the FillHandlersTable callback: only Delete can release the
                    // handle seeded into the helper's opaque object pointer.
                    output << "\tif value, ok := htmlTagsModuleHandles.Load(" << recv
                           << ".Ptr()); ok {\n";
                    output << "\t\thtmlTagsModuleHandles.Delete(" << recv << ".Ptr())\n";
                    output << "\t\tvalue.(cgo.Handle).Delete()\n";
                    output << "\t}\n";
                }
                if (has_native_notify_hook)
                {
                    // The notification handler lives in a cgo.Handle keyed by the native
                    // pointer, so Delete is the only place that can release it.
                    output << "\tif value, ok := nativeNotifyHandles.Load(" << recv
                           << ".Ptr()); ok {\n";
                    output << "\t\tnativeNotifyHandles.Delete(" << recv << ".Ptr())\n";
                    output << "\t\tvalue.(cgo.Handle).Delete()\n";
                    output << "\t}\n";
                }
                if (has_list_ctrl_item_hook)
                {
                    // The per-item callbacks live in a cgo.Handle keyed by the native
                    // pointer, so Delete is the only place that can release it.
                    output << "\tif value, ok := listCtrlHandles.Load(" << recv
                           << ".Ptr()); ok {\n";
                    output << "\t\tlistCtrlHandles.Delete(" << recv << ".Ptr())\n";
                    output << "\t\tvalue.(cgo.Handle).Delete()\n";
                    output << "\t}\n";
                }
                if (has_text_completer_hook)
                {
                    // Same for the GetCompletions handler: it lives in a cgo.Handle keyed
                    // by the completer's native pointer. A completer handed to a text
                    // control is deleted by wxWidgets and never reaches here, so its
                    // handle stays alive with the C++ object.
                    output << "\tif value, ok := textCompleterHandles.Load(" << recv
                           << ".Ptr()); ok {\n";
                    output << "\t\ttextCompleterHandles.Delete(" << recv << ".Ptr())\n";
                    output << "\t\tvalue.(cgo.Handle).Delete()\n";
                    output << "\t}\n";
                }
                if (has_thread_hook)
                {
                    // The body registration is normally released by the dispatcher once the
                    // body runs. A thread created but never started still holds its token,
                    // so Delete is the other release point; the removal is single-owner, so
                    // racing a running body is safe.
                    output << "\treleaseThreadEntry(" << recv << ".Ptr())\n";
                }
                if (has_extra_control_creator)
                {
                    // The extra-control creator is keyed by the dialog's native pointer and
                    // wxFileDialog::Delete cannot reach back into Go, so release it here.
                    output << "\tfileDialogExtraControlCreators.Delete(" << recv << ".Ptr())\n";
                }
                output << "\tcgo_" << CFuncName(func) << "(" << recv << ".Ptr())\n";
                output << "}\n\n";
            }
        }
        else
        {
            EmitMethod(output, class_info, func, go_class_name, wrapped_classes, member_name,
                       recorder);
        }
    }

    // A class that reaches an interface through a base the model flattens away (wxTextCtrl,
    // wxComboBox and wxSearchCtrl reaching wxTextEntry, wxListBox reaching wxItemContainer) is not
    // a Go subtype of that interface's wrapper type, so TextEntryFromPtr on the consumer's pointer
    // would ask the FFI for a C++ downcast the consumer never performs.  Re-declare the interface's
    // receiver methods on the consumer wrapper instead: mixin_map is the model's authority for who
    // implements which interface, and the consumer's pointer exercises the derived-class path with
    // no Go-side cast.  A name the class's own methods already emit wins, and the interface's
    // statics stay package-level functions in the interface's own file rather than being repeated
    // per consumer.  Whether a consumer may be handed to the interface's C wrappers at all is the
    // mixin table's call, not this loop's.
    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        parsed_ffi.mixin_map.find(class_info.name);
    if (mixin_iter != parsed_ffi.mixin_map.end())
    {
        for (const std::string& mixin_name: mixin_iter->second)
        {
            const std::vector<ClassInfo>::const_iterator mixin_pos =
                std::ranges::find_if(parsed_ffi.classes,
                                     [&mixin_name](const ClassInfo& class_entry)
                                     {
                                         return class_entry.name == mixin_name;
                                     });
            if (mixin_pos == parsed_ffi.classes.end())
            {
                continue;  // mixin-table entry outside the parse set
            }
            for (const auto& func: mixin_pos->methods)
            {
                // Only an explicit-receiver method belongs on the consumer.  Anything else in the
                // interface's block is a static or a free function, emitted once at package scope.
                if (!IsGoEmittedMember(func) || !IsPseudoSelf(func))
                {
                    continue;
                }
                const std::string member_name = GoMemberName(mixin_name, func);
                if (!emitted_member_names.insert(member_name).second)
                {
                    continue;  // the class's own method (or an earlier interface) owns this name
                }
                EmitMethod(output, *mixin_pos, func, go_class_name, wrapped_classes, member_name,
                           recorder);
            }
        }
    }

    if (has_printout_hook)
    {
        EmitPrintoutHookRegistration(output, go_class_name, recorder);
    }
    if (has_server_reply_hook)
    {
        EmitServerReplyHookRegistration(output, go_class_name, recorder);
    }
    if (has_file_dialog_customize_hook)
    {
        EmitFileDialogCustomizeHookRegistration(output, go_class_name, recorder);
    }
    if (has_add_remove_hook)
    {
        EmitAddRemoveHookRegistration(output, go_class_name, recorder);
    }
    if (has_extra_control_creator)
    {
        EmitFileDialogExtraControlCreator(output, go_class_name, recorder);
    }
    if (has_html_tag_handler_hook)
    {
        EmitHtmlTagHandlerHookRegistration(output, go_class_name, recorder);
    }
    if (has_html_tags_module_hook)
    {
        EmitHtmlTagsModuleHookRegistration(output, go_class_name, recorder);
    }
    if (has_native_notify_hook)
    {
        EmitNativeNotifyHookRegistration(output, go_class_name, recorder);
    }
    if (has_list_ctrl_item_hook)
    {
        EmitListCtrlHookRegistration(output, go_class_name, recorder);
    }
    if (has_text_completer_hook)
    {
        EmitTextCompleterHookRegistration(output, go_class_name, recorder);
    }
    if (has_thread_hook)
    {
        EmitThreadHookRegistration(output, go_class_name, recorder);
    }

    if (recorder != nullptr)
    {
        SurfaceClass record;
        record.name = go_class_name;
        if (class_info.name != go_class_name)
        {
            record.cpp = class_info.name;
        }
        record.file = GoFileName(class_info.name);
        if (!class_info.parent.empty() && wrapped_classes.contains(class_info.parent))
        {
            record.parent = StripPrefix(class_info.parent);
        }
        record.dispose = dispose_name;
        recorder->AddClass(std::move(record));
    }
}

// -------------------------------------------------------------------------
// cgo_glue_gen.go — single CGo file consolidating all C function calls
// -------------------------------------------------------------------------

void GoEmitter::GenerateGlueFile(const ParsedFFI& parsed_ffi, const fs::path& out_dir)
{
    const fs::path path = out_dir / "cgo_glue_gen.go";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer);
    writer << "package wx\n\n";

    // CGo preamble — all includes and extern declarations
    writer << "/*\n";
    writer << "#include \"kwx_classes.h\"\n";
    writer << "#include \"kwx_events.h\"\n";
    writer << "#include \"kwx_keys.h\"\n";
    writer << "#include \"kwx_constants.h\"\n";
    writer << "#include <stdlib.h>\n";

    // Extern declarations only for constants the included headers do NOT declare: the
    // expwx* defs exports live in kwx_defs.cpp, which has no header, while kwx_constants.h
    // already declares the exp* constants (redeclaring them conflicts).
    bool wrote_constant_externs = false;
    for (const ConstantDecl* constant: CollectConstants(parsed_ffi))
    {
        if (!constant->export_name.starts_with("expwx"))
        {
            continue;
        }
        if (!wrote_constant_externs)
        {
            writer << "\n// extern declarations for defs constants (from kwx_defs.cpp)\n";
            wrote_constant_externs = true;
        }
        if (constant->return_type == "int")
        {
            writer << "extern int " << constant->export_name << "(void);\n";
        }
        else if (constant->return_type.find('*') != std::string::npos)
        {
            writer << "extern void* " << constant->export_name << "(void);\n";
        }
        else
        {
            writer << "extern " << constant->return_type << " " << constant->export_name
                   << "(void);\n";
        }
    }

    writer << "*/\n";
    writer << "import \"C\"\n\n";
    writer << "import \"unsafe\"\n\n";

    // boolToInt helper — used by glue functions for TBool parameters
    writer << "// boolToInt converts a Go bool to C.int for use in CGo calls.\n";
    writer << "func boolToInt(b bool) C.int {\n";
    writer << "\tif b {\n";
    writer << "\t\treturn 1\n";
    writer << "\t}\n";
    writer << "\treturn 0\n";
    writer << "}\n\n";

    // wxString utility glue — bridging Go strings to wxWidgets C++ strings.
    // Called from helpers_gen.go (pure Go) to keep class files CGo-free.
    writer << "// cgo_NewWxString creates a heap-allocated wxString from a Go string.\n";
    writer << "func cgo_NewWxString(s string) unsafe.Pointer {\n";
    writer << "\tcs := C.CString(s)\n";
    writer << "\tdefer C.free(unsafe.Pointer(cs))\n";
    writer << "\treturn C.wxString_CreateUTF8(cs)\n";
    writer << "}\n\n";
    writer << "// cgo_FreeWxString deletes a wxString allocated by the C++ side.\n";
    writer << "func cgo_FreeWxString(ptr unsafe.Pointer) { C.wxString_Delete(ptr) }\n\n";
    writer << "// cgo_WxStringToGoAndFree extracts a Go string from a wxString pointer\n";
    writer << "// via a transient UTF-8 buffer, then frees both objects. A NULL pointer is\n";
    writer << "// a C wrapper's absent result and becomes the empty string.\n";
    writer << "func cgo_WxStringToGoAndFree(ptr unsafe.Pointer) string {\n";
    writer << "\tif ptr == nil {\n";
    writer << "\t\treturn \"\"\n";
    writer << "\t}\n";
    writer << "\tbuf := C.kwxUtf8Buffer_Create(ptr)\n";
    writer << "\ts := C.GoString(C.kwxUtf8Buffer_Data(buf))\n";
    writer << "\tC.kwxUtf8Buffer_Delete(buf)\n";
    writer << "\tC.wxString_Delete(ptr)\n";
    writer << "\treturn s\n";
    writer << "}\n\n";
    writer << "// cgo_WxStringToGo reads a borrowed wxString without freeing it.\n";
    writer << "func cgo_WxStringToGo(ptr unsafe.Pointer) string {\n";
    writer << "\tif ptr == nil {\n";
    writer << "\t\treturn \"\"\n";
    writer << "\t}\n";
    writer << "\tbuf := C.kwxUtf8Buffer_Create(ptr)\n";
    writer << "\ts := C.GoString(C.kwxUtf8Buffer_Data(buf))\n";
    writer << "\tC.kwxUtf8Buffer_Delete(buf)\n";
    writer << "\treturn s\n";
    writer << "}\n\n";
    writer << "// cgo_CStringToGoAndFree converts a strdup'ed UTF-8 C string into a Go string,\n";
    writer << "// then frees it with the library allocator.\n";
    writer << "func cgo_CStringToGoAndFree(ptr unsafe.Pointer) string {\n";
    writer << "\tif ptr == nil {\n";
    writer << "\t\treturn \"\"\n";
    writer << "\t}\n";
    writer << "\ts := C.GoString((*C.char)(ptr))\n";
    writer << "\tC.wxCFree(ptr)\n";
    writer << "\treturn s\n";
    writer << "}\n\n";
    writer << "// cgo_CStringToGo reads a borrowed UTF-8 C string without freeing it.\n";
    writer << "func cgo_CStringToGo(ptr unsafe.Pointer) string {\n";
    writer << "\tif ptr == nil {\n";
    writer << "\t\treturn \"\"\n";
    writer << "\t}\n";
    writer << "\treturn C.GoString((*C.char)(ptr))\n";
    writer << "}\n\n";

    size_t glue_count = 0;
    // One glue function per C symbol: a symbol declared in a class header and again
    // in a standalone header must not produce two cgo_ wrappers.
    std::unordered_set<std::string> emitted_symbols;

    // --- Class method glue functions ---
    writer << "// " << std::string(COMMENT_BANNER_WIDTH, '-') << "\n";
    writer << "// Class method glue functions\n";
    writer << "// " << std::string(COMMENT_BANNER_WIDTH, '-') << "\n\n";

    for (const auto& class_decl: parsed_ffi.classes)
    {
        for (const auto& func: class_decl.methods)
        {
            if (!IsValidFunction(func))
            {
                continue;
            }
            if (!emitted_symbols.insert(CFuncName(func)).second)
            {
                continue;
            }
            EmitGlueFunction(writer, func, parsed_ffi.complete_structs);
            ++glue_count;
        }
    }

    // --- Free function glue ---
    const std::vector<GoFreeFunction> free_functions = CollectFreeFunctions(parsed_ffi);
    if (!free_functions.empty())
    {
        writer << "// " << std::string(COMMENT_BANNER_WIDTH, '-') << "\n";
        writer << "// Free function glue\n";
        writer << "// " << std::string(COMMENT_BANNER_WIDTH, '-') << "\n\n";

        for (const auto& func: free_functions)
        {
            if (!emitted_symbols.insert(CFuncName(*func.decl)).second)
            {
                continue;
            }
            EmitGlueFunction(writer, *func.decl, parsed_ffi.complete_structs);
            ++glue_count;
        }
    }
    // --- Event glue functions ---
    if (!parsed_ffi.events.empty())
    {
        writer << "// " << std::string(COMMENT_BANNER_WIDTH, '-') << "\n";
        writer << "// Event glue functions\n";
        writer << "// " << std::string(COMMENT_BANNER_WIDTH, '-') << "\n\n";

        for (const auto& event: parsed_ffi.events)
        {
            writer << "func cgo_" << event.export_name << "() int { return int(C."
                   << event.export_name << "()) }\n";
            ++glue_count;
        }
        writer << "\n";
    }

    // --- Key glue functions ---
    if (!parsed_ffi.keys.empty())
    {
        writer << "// " << std::string(COMMENT_BANNER_WIDTH, '-') << "\n";
        writer << "// Key glue functions\n";
        writer << "// " << std::string(COMMENT_BANNER_WIDTH, '-') << "\n\n";

        for (const auto& key_decl: parsed_ffi.keys)
        {
            writer << "func cgo_" << key_decl.export_name << "() int { return int(C."
                   << key_decl.export_name << "()) }\n";
            ++glue_count;
        }
        writer << "\n";
    }

    // --- Constant glue functions ---
    if (!parsed_ffi.constants.empty())
    {
        writer << "// " << std::string(COMMENT_BANNER_WIDTH, '-') << "\n";
        writer << "// Constant glue functions\n";
        writer << "// " << std::string(COMMENT_BANNER_WIDTH, '-') << "\n\n";

        for (const ConstantDecl* constant: CollectConstants(parsed_ffi))
        {
            if (constant->return_type == "int")
            {
                writer << "func cgo_" << constant->export_name << "() int { return int(C."
                       << constant->export_name << "()) }\n";
            }
            else
            {
                writer << "func cgo_" << constant->export_name
                       << "() unsafe.Pointer { return unsafe.Pointer(C." << constant->export_name
                       << "()) }\n";
            }
            ++glue_count;
        }
        writer << "\n";
    }

    std::ignore = writer.Flush();
    std::println(stderr, "  cgo_glue_gen.go:  {:L} glue functions{}", glue_count,
                 writer.WasWritten() ? "" : " (unchanged)");
}

// NOLINTEND(readability-magic-string)
