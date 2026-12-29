/////////////////////////////////////////////////////////////////////////////
// Purpose:   Julia FFI code generator using ccall bindings
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////
// CR: [12-04-2026]

#include "lang_julia.h"

#include "../file_writer.h"
#include "julia_type_map.h"
#include "lang_common.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <print>
#include <set>
#include <sstream>
#include <system_error>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// NOLINTBEGIN(readability-magic-string)

namespace fs = std::filesystem;

// Classes whose concrete struct is skipped: they are declared abstractly in types_gen.jl, which
// defines both the fixed roots and wxEvent.  Their methods are still emitted so they dispatch
// polymorphically, which is why the names are not wrapped classes but consumer-provided types.  A
// class listed here still gets a constructor when the C surface exports a Create* factory for it.
static const std::unordered_set<std::string> kSkipStruct = { "wxObject",         "wxEvtHandler",
                                                             "wxWindow",         "wxControl",
                                                             "wxNonOwnedWindow", "wxTopLevelWindow",
                                                             "wxSizer" };

// Classes excluded from idiomatic generation entirely.  Only the string helper type is
// excluded, because core/strings.jl manages its lifecycle.
static const std::unordered_set<std::string> kSkipClass = {
    "wxString"  // lifecycle managed by core/strings.jl
};

// Method names that already exist in Base.  A plain `function length(obj::wxTempFile)` in a
// module creates a new module-local `length` that shadows Base.length inside the module; the
// same name must be qualified as Base.length so it extends the generic function instead.
// A missing entry does not merely shadow: the module also exports the name, which makes it
// ambiguous with the Base generic function in the consumer's Main -- `push!` (from
// kwxArtProv_Push) broke every generated constructor and the event bridge for exactly that reason.
// Membership is decided by Base's exports alone: a merely `public` Base name such as `release`
// raises no ambiguity in the consumer's Main, so it stays module-local and is deliberately absent.
static const std::unordered_set<std::string> kBaseMethodNames = {
    "abs",      "abs2",     "append!",       "bind",       "broadcast!", "close",  "compile",
    "contains", "copy",     "copy!",         "count",      "delete!",    "detach", "display",
    "dump",     "empty!",   "eof",           "error",      "fd",         "float",  "flush",
    "get",      "get!",     "get_extension", "get_offset", "insert!",    "kill",   "last",
    "length",   "lock",     "mkdir",         "open",       "parse",      "pause",  "peek",
    "position", "prepend!", "print",         "push!",      "pwd",        "read",   "read!",
    "rename",   "replace",  "replace!",      "resize!",    "run",        "seek",   "show",
    "size",     "sort",     "sort!",         "time",       "touch",      "unlock", "wait",
    "write",    "yield"
};

// A Base export whose documented contract the wxWidgets method cannot honour, so the method must
// not extend it either: Base.empty(x) returns an empty collection of x's type, while
// wxRegion::Empty is a bool predicate that duplicates the is_empty wrapper.  The method keeps its
// module-local name (WxWidgets.empty stays callable) but is withheld from the export list, so
// `using WxWidgets` leaves Base's `empty` resolvable in the consumer's Main.
static const std::unordered_set<std::string> kUnexportedBaseCollisions = { "empty" };
// One entry in a class file's duplicate-dispatch guard: the C symbol that claimed a Julia dispatch
// signature, and the Julia name the wrapper was emitted under.
struct JuliaEmittedSignature
{
    std::string c_name;
    std::string julia_name;
};

// Run-wide tallies for the two duplicate-dispatch populations.  Each collision is detected by a
// per-class-file map; these counters exist so GenerateIdiomaticClasses can report all of them in
// one aggregate line instead of one line per case.
struct JuliaDuplicateTally
{
    size_t inherent_mixin_duplicates { 0 };
    size_t recovered_methods { 0 };
    size_t recovered_factories { 0 };
};

static JuliaDuplicateTally s_duplicate_tally;

// Every module-local binding the idiomatic layer defines and can therefore export.  Julia is the
// only backend that needs the list spelled out (Go exports by capitalization, TypeScript by
// `export`, Fortran by module, Lua by table, Rust by `pub`).  Cleared at the start of
// GenerateInto and consumed by GenerateIdiomaticExports.
static std::unordered_set<std::string> s_idiomatic_exports;

// Build a C function name from a FunctionDecl.

// Groups the three string identifiers needed by EmitCCallWrapper.
struct CCallInfo
{
    std::string julia_name;
    std::string c_name;
    std::string return_type;
};

// Emit a Julia ccall wrapper for a function.
// Output format:
//   function name(param::Type, ...)
//       ccall((:c_name, libkwxFFI), RetType, (ParamTypes...), params...)
//   end
static void EmitCCallWrapper(std::ostream& output, const CCallInfo& info,
                             const std::vector<JuliaParam>& params)
{
    if (params.empty())
    {
        // Zero-argument function: use compact form
        output << info.julia_name << "() = ccall((:" << info.c_name << ", libkwxFFI), "
               << info.return_type << ", ())\n";
        return;
    }

    // Multi-argument function
    output << "function " << info.julia_name << "(";
    for (size_t i = 0; i < params.size(); ++i)
    {
        if (i > 0)
        {
            output << ", ";
        }
        output << params[i].name << "::" << params[i].julia_type;
    }
    output << ")\n";

    // ccall line
    output << "    ccall((:" << info.c_name << ", libkwxFFI), " << info.return_type << ",\n";

    // Type tuple
    output << "        (";
    for (size_t i = 0; i < params.size(); ++i)
    {
        if (i > 0)
        {
            output << ", ";
        }
        output << params[i].julia_type;
    }
    // Julia requires trailing comma for single-element tuples
    if (params.size() == 1)
    {
        output << ",";
    }
    output << "),\n";

    // Argument names
    output << "        ";
    for (size_t i = 0; i < params.size(); ++i)
    {
        if (i > 0)
        {
            output << ", ";
        }
        output << params[i].name;
    }
    output << ")\n";

    output << "end\n";
}

// Emit a ccall wrapper from a FunctionDecl.
static void EmitFunctionWrapper(std::ostream& output, const FunctionDecl& func)
{
    const std::string cName = CFuncName(func);
    const std::string retType = JuliaReturnType(func.return_type, func.return_macro, cName);

    std::vector<JuliaParam> jParams;
    for (const auto& param: func.params)
    {
        std::vector<JuliaParam> expanded = ExpandParamToJulia(param, cName);
        for (auto& julia_param: expanded)
        {
            julia_param.name = JuliaEscapeName(julia_param.name);
            // TBool is a C int, so a TBool* argument is a Cint pointer.  The idiomatic layer hands
            // it over as Ptr{Cint} (see ConvertToIdiomParams), so the ccall tuple must declare the
            // same pointer type instead of the bare Cint ExpandParamToJulia leaves here.
            if (param.raw_type == "TBool*")
            {
                julia_param.julia_type = "Ptr{Cint}";
            }
            jParams.push_back(std::move(julia_param));
        }
    }

    EmitCCallWrapper(output, { .julia_name = cName, .c_name = cName, .return_type = retType },
                     jParams);
}

// Check if a function declaration looks valid (skip malformed ones).

// -------------------------------------------------------------------------
// Idiomatic-layer helpers
// -------------------------------------------------------------------------

// CamelCase → snake_case (matches Rust/Go helper).

// True if the function return type is void.
[[nodiscard]] static bool IsVoidReturn(const std::string& return_type,
                                       const std::string& return_macro)
{
    std::ignore = return_macro;
    return return_type.empty() || return_type == "void";
}

// True when a non-constructor method's first parameter is TClass(ClassName) for the method's
// own class.  A mixin (wxTextEntry, wxItemContainer, wxComboPopup) declares its receiver this
// way instead of TSelf, so the parameter is the receiver and must not be emitted as an
// argument.  The parser sets has_self for genuine TSelf receivers, so a real method's first
// parameter is never mistaken for the receiver.
[[nodiscard]] static bool IsJuliaPseudoSelf(const FunctionDecl& func)
{
    if (func.is_constructor || func.has_self || func.class_name.empty() || func.params.empty())
    {
        return false;
    }
    const Param& first_param = func.params.front();
    return first_param.macro_name == "TClass" && first_param.macro_arg == func.class_name;
}

// True when a class passes its object through an explicit TClass(OwnClass) first parameter
// instead of TSelf for most of its methods (the mixin shape: wxTextEntry, wxItemContainer,
// wxComboPopup).  Only for such a class does a leading TClass(own class) parameter denote the
// receiver; elsewhere it is an ordinary argument (wxLog_SetActiveTarget takes the new target).
[[nodiscard]] static bool JuliaUsesExplicitReceiver(const ClassInfo& class_info)
{
    size_t receiver_count = 0;
    size_t method_count = 0;
    for (const auto& method: class_info.methods)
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
        if (IsJuliaPseudoSelf(method))
        {
            ++receiver_count;
        }
    }
    return receiver_count != 0 && (receiver_count * 2U) > method_count;
}

// True when a destructor's receiver is spelled as a raw opaque pointer instead of TSelf.
// The value structs (wxRect, wxVariantVector) declare their whole surface that way: the C
// wrapper new/delete's a plain C++ value type, so there is no TSelf marker to recognise.  The
// parameter must still be treated as the receiver, otherwise the destructor is emitted as a
// free `wxRect_Delete(ptr)` and the only delete! in scope for the wrapper is the generic
// Base.delete!(obj::wxObject) -- which sends a non-polymorphic value struct to wxObject_Delete
// and corrupts the heap.
[[nodiscard]] static bool IsJuliaOpaqueReceiverParam(const Param& param)
{
    return param.macro_name.empty() && (param.raw_type == "void*" || param.raw_type == "void *");
}

// True when a destructor's only parameter is the receiver (TSelf, TClass of its own class, or
// the raw opaque pointer a value struct declares).  A method merely named "Delete" that takes
// an index (wxItemContainer_Delete) is an ordinary method, so it is re-emitted on a mixin's
// consumers like any other.
[[nodiscard]] static bool IsJuliaTrueDestructor(const FunctionDecl& func)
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
        if (param.macro_name == "TClass" && param.macro_arg == func.class_name)
        {
            continue;
        }
        if (IsJuliaOpaqueReceiverParam(param))
        {
            continue;
        }
        return false;
    }
    return true;
}

// True when a class's destructor takes the object itself as TClass(own class) while the class does
// not otherwise use that receiver shape.  That is the malformed case: wxDataViewItem_Delete takes
// the handle by value (kwx_classes.h:5070), so the receiver must be consumed by the delete! wrapper
// or the wrapper forwards two arguments to a one-argument C export.  kwxFFI declares no wxObject
// base for such a class (kwx_methods_window.h:1344 is a bare TClassDef), so subtyping the wxObject
// root is wrong twice over: a plain Base.delete!(handle) binds the generic
// Base.delete!(obj::wxObject) and runs wxObject_Delete on a handle that is not a wxObject.
// A class whose methods all name the receiver that way (wxDataViewItemArray, wxDataViewItemAttr)
// already gets a correct one-argument delete!, so its hierarchy is left alone.
[[nodiscard]] static bool JuliaIsByValueHandle(const ClassInfo& class_info)
{
    if (JuliaUsesExplicitReceiver(class_info))
    {
        return false;
    }
    return std::ranges::any_of(
        class_info.methods,
        [&class_info](const FunctionDecl& func)
        {
            if (!IsValidFunction(func) || !func.is_destructor || !IsJuliaTrueDestructor(func))
            {
                return false;
            }
            return std::ranges::any_of(func.params,
                                       [&class_info](const Param& param)
                                       {
                                           return param.macro_name == "TClass" &&
                                                  param.macro_arg == class_info.name;
                                       });
        });
}

// True for a method that destroys its own receiver.  wxWindow::Close runs the window's
// wxEVT_CLOSE_WINDOW handler, and the default handler of a top-level window calls Destroy(),
// which queues the deletion: by the time Close returns, the C++ object is gone or going.  An
// owned wrapper (a constructor result, or a TClassOwned return) still carries the finalizer
// _wx_attach_finalizer installed, so a frame closed through the binding was deleted a second
// time when that finalizer ran, killing the process with EXCEPTION_ILLEGAL_INSTRUCTION after
// the frame had closed.  Clearing ptr on success is how the wrapper drops ownership it no
// longer has: the finalizer's `o.ptr == C_NULL` guard then makes it a no-op.
// Destroy() queues the same deletion but is left unchanged -- the reported defect is Close.
[[nodiscard]] static bool JuliaConsumesReceiver(const FunctionDecl& func)
{
    return func.class_name == "wxWindow" && func.method_name == "Close";
}

// Abstract roots declared unconditionally in types_gen.jl.  A generated struct's supertype is
// either one of these or the dispatch base of a wrapped ancestor class.  wxEvent is a root because
// every event class must be dispatchable as one: the wxEvent methods take ::wxEvent, so each event
// struct's inheritance chain has to end at that same abstract type.
static const std::unordered_set<std::string> kFixedAbstractRoots = {
    "wxObject",         "wxEvtHandler",     "wxWindow", "wxControl",
    "wxNonOwnedWindow", "wxTopLevelWindow", "wxSizer",  "wxEvent"
};

// A pointer whose declared type is one of the abstract roots has no constructible Julia struct:
// the root name belongs to an abstract type, so _wx_wrap cannot build it.  Each root therefore
// gets an opaque reference type that subtypes it, which is enough to carry the pointer and to
// satisfy any "obj::<root>" receiver or "Union{<root>, Nothing}" parameter.  _wx_ref maps a null
// pointer to nothing: an absent parent/sizer/handler is the normal answer, not an error.
struct JuliaRootRef
{
    const char* root;
    const char* ref_type;
    bool window_derived;
};

static constexpr JuliaRootRef kRootRefs[] = {
    { "wxObject", "wxObjectRef", false },
    { "wxEvtHandler", "wxEvtHandlerRef", false },
    { "wxWindow", "wxWindowRef", true },                  // the wxWindow-derived roots carry the
    { "wxControl", "wxControlRef", true },                // children/closures fields that every
    { "wxNonOwnedWindow", "wxNonOwnedWindowRef", true },  // window wrapper struct has
    { "wxTopLevelWindow", "wxTopLevelWindowRef", true },
    { "wxSizer", "wxSizerRef", false },
    { "wxEvent", "wxEventRef", false },
};

[[nodiscard]] static const JuliaRootRef* FindJuliaRootRef(const std::string& type_name)
{
    for (const JuliaRootRef& root_ref: kRootRefs)
    {
        if (type_name == root_ref.root)
        {
            return &root_ref;
        }
    }
    return nullptr;
}

// class name -> name of the abstract "dispatch base" declared for it.  Populated once per
// generation by ComputePolymorphicBases() and consumed by both types_gen.jl and the per-class
// idiomatic files, which is why it is file state rather than a parameter (neither emitter can
// take a new argument without changing the shared header).
static std::unordered_map<std::string, std::string> s_polymorphic_bases;

// Julia forbids a concrete struct from being another struct's supertype, so the C++ inheritance
// chain cannot be expressed with the structs themselves.  Every class that is a transitive
// ancestor of another wrapped class therefore gets an abstract <ClassName>Base: the ancestor's
// own instance methods are emitted against that base and the descendant structs derive from it,
// which restores the callable inheritance chain.
[[nodiscard]] static std::unordered_map<std::string, std::string>
    ComputePolymorphicBases(const ParsedFFI& parsed_ffi)
{
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(parsed_ffi);

    // Every transitive ancestor of every wrapped class.
    std::unordered_set<std::string> ancestors;
    for (const std::string& class_name: wrapped_classes)
    {
        std::string current = class_name;
        std::set<std::string> visited;
        while (true)
        {
            const std::unordered_map<std::string, std::string>::const_iterator iter =
                parsed_ffi.parent_map.find(current);
            if (iter == parsed_ffi.parent_map.end())
            {
                break;
            }
            const std::string& parent = iter->second;
            if (!visited.insert(parent).second)
            {
                break;  // cycle guard
            }
            ancestors.insert(parent);
            current = parent;
        }
    }

    std::unordered_set<std::string> class_names;
    for (const auto& class_info: parsed_ffi.classes)
    {
        class_names.insert(class_info.name);
    }

    // A candidate name is unavailable when a concrete type already owns it.
    std::unordered_set<std::string> unavailable = class_names;
    unavailable.insert(kFixedAbstractRoots.begin(), kFixedAbstractRoots.end());

    std::vector<std::string> candidates;
    for (const std::string& ancestor: ancestors)
    {
        // Only a wrapped ancestor ever gets a struct, so only a wrapped ancestor needs a
        // dispatch base.  An unwrapped ancestor has no methods to inherit and is walked past.
        if (kSkipStruct.contains(ancestor) || kSkipClass.contains(ancestor) ||
            kFixedAbstractRoots.contains(ancestor) || !wrapped_classes.contains(ancestor))
        {
            continue;
        }
        candidates.push_back(ancestor);
    }
    // Sorted so base-name allocation is identical on every run.
    std::sort(candidates.begin(), candidates.end());

    std::unordered_map<std::string, std::string> base_names;
    for (const std::string& candidate: candidates)
    {
        // wxTimerBase is a real parsed class, so wxTimer's base needs a second suffix.
        std::string base_name = candidate + "Base";
        while (unavailable.contains(base_name))
        {
            base_name += "Base";
        }
        unavailable.insert(base_name);
        base_names.emplace(candidate, base_name);
    }
    return base_names;
}

// Nearest abstract type reachable from class_name by walking parent_map: the dispatch base of a
// polymorphic-base ancestor, else one of the fixed abstract roots, else wxObject.
[[nodiscard]] static std::string
    JuliaNearestAbstractAncestor(const std::string& class_name,
                                 const std::unordered_map<std::string, std::string>& parent_map)
{
    std::string current = class_name;
    std::set<std::string> visited;
    while (true)
    {
        const std::unordered_map<std::string, std::string>::const_iterator iter =
            parent_map.find(current);
        if (iter == parent_map.end())
        {
            break;
        }
        const std::string& parent = iter->second;
        if (!visited.insert(parent).second)
        {
            break;  // cycle guard
        }
        const std::unordered_map<std::string, std::string>::const_iterator base_iter =
            s_polymorphic_bases.find(parent);
        if (base_iter != s_polymorphic_bases.end())
        {
            return base_iter->second;
        }
        if (kFixedAbstractRoots.contains(parent))
        {
            return parent;
        }
        current = parent;
    }
    return "wxObject";  // fallback
}

// Supertype of a generated struct.  A polymorphic base derives from its OWN dispatch base,
// because its instance methods live there and a subtype is required for them to be callable.
[[nodiscard]] static std::string
    JuliaAbstractParent(const std::string& class_name,
                        const std::unordered_map<std::string, std::string>& parent_map)
{
    const std::unordered_map<std::string, std::string>::const_iterator iter =
        s_polymorphic_bases.find(class_name);
    if (iter != s_polymorphic_bases.end())
    {
        return iter->second;
    }
    return JuliaNearestAbstractAncestor(class_name, parent_map);
}

// Emit the abstract declaration for one dispatch base, after the declaration of the base it
// derives from so no Super is referenced before it exists.
static void EmitJuliaAbstractBase(std::ostream& output, const std::string& class_name,
                                  const std::unordered_map<std::string, std::string>& parent_map,
                                  std::unordered_set<std::string>& emitted_bases)
{
    if (!emitted_bases.insert(class_name).second)
    {
        return;
    }

    std::string current = class_name;
    std::set<std::string> visited;
    while (true)
    {
        const std::unordered_map<std::string, std::string>::const_iterator iter =
            parent_map.find(current);
        if (iter == parent_map.end())
        {
            break;
        }
        const std::string& parent = iter->second;
        if (!visited.insert(parent).second)
        {
            break;  // cycle guard
        }
        if (s_polymorphic_bases.contains(parent))
        {
            EmitJuliaAbstractBase(output, parent, parent_map, emitted_bases);
            break;
        }
        if (kFixedAbstractRoots.contains(parent))
        {
            break;
        }
        current = parent;
    }

    const std::unordered_map<std::string, std::string>::const_iterator base_iter =
        s_polymorphic_bases.find(class_name);
    if (base_iter == s_polymorphic_bases.end())
    {
        return;
    }
    // Each declaration is guarded on its own name: the root block above may be skipped by a
    // consumer that already defined the roots, but these bases are always emitted or already
    // present, never dangling.
    output << "if !@isdefined(" << base_iter->second << ")\n";
    output << "    abstract type " << base_iter->second
           << " <: " << JuliaNearestAbstractAncestor(class_name, parent_map) << " end\n";
    output << "end\n";
}

// Output filename for a class: "wxButton" → "wxbutton_gen.jl"
static std::string JuliaClassFileName(const std::string& class_name)
{
    std::string lower_name;
    for (const char char_val: class_name)
    {
        lower_name += static_cast<char>(std::tolower(static_cast<unsigned char>(char_val)));
    }
    return lower_name + "_gen.jl";
}

// -------------------------------------------------------------------------
// Idiomatic parameter conversion
// -------------------------------------------------------------------------

// A single idiomatic Julia parameter and its call expression.
struct JuliaIdiomParam
{
    std::string decl;       // "name::Type" — empty for skipped params
    std::string call_expr;  // expression passed to KwxFFI call
    std::string pre_call;   // statement(s) emitted before the call
    std::string post_call;  // statement(s) emitted in the call's finally block
    std::string preserve;   // variable kept alive across the call with GC.@preserve
};

// The opaque output-array macros.  TArrayObjectOutVoid(tp) is function-like and carries a
// macro_name; every other one is object-like (#define TByteStringOut void*), so the parser leaves
// Param::macro_name empty and records the spelling in Param::raw_type instead.  Both spellings are
// tested so either form is recognised (see lang_common.h:156-158).
static bool IsOpaqueOutputArrayMacro(const Param& param)
{
    static constexpr std::string_view OPAQUE_OUTPUT_ARRAYS[] = {
        "TArrayObjectOutVoid", "TArrayIntOutVoid", "TArrayIntPtrOutVoid",
        "TArrayStringOutVoid", "TByteStringOut",   "TByteStringLazyOut",
    };
    for (const std::string_view macro: OPAQUE_OUTPUT_ARRAYS)
    {
        if (param.macro_name == macro || param.raw_type == macro)
        {
            return true;
        }
    }
    return false;
}

// Retained scalar pointers: the callee reads the incoming value and writes the transferred value
// back, so the caller must own the storage rather than pass the value.
static bool IsRetainedScalarInMacro(const Param& param)
{
    return param.raw_type == "TIntIn" || param.raw_type == "TBoolIn" ||
           param.macro_name == "TIntIn" || param.macro_name == "TBoolIn";
}

// Convert one Param to zero or more idiomatic Julia parameters.  wrapped_classes holds every
// class with a generated struct, so a class-typed argument becomes a typed nullable wrapper
// instead of an untyped pointer.
static std::vector<JuliaIdiomParam>
    ConvertToIdiomParams(const Param& param, const std::unordered_set<std::string>& wrapped_classes,
                         bool nullable_class_params = true)
{
    std::vector<JuliaIdiomParam> result;

    // Self param → handled by typed receiver; skip.
    if (param.macro_name == "TSelf")
    {
        return result;
    }

    // Geometry expansion macros → multiple Cint params.
    if (param.macro_name == "TPoint" || param.macro_name == "TSize" ||
        param.macro_name == "TRect" || param.macro_name == "TVector")
    {
        for (auto& n: JuliaSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = JuliaEscapeName(n);
            result.push_back({ escaped + "::Integer", "Cint(" + escaped + ")", "", "" });
        }
        return result;
    }

    if (param.macro_name == "TPointLong" || param.macro_name == "TSizeLong" ||
        param.macro_name == "TRectLong" || param.macro_name == "TVectorLong")
    {
        for (auto& n: JuliaSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = JuliaEscapeName(n);
            result.push_back({ escaped + "::Integer", "Clong(" + escaped + ")", "", "" });
        }
        return result;
    }

    // The low-level layer declares every output scalar as Ptr{T}, so an idiomatic Ref{T} must be
    // converted with Base.unsafe_convert inside GC.@preserve -- never passed through unconverted.
    // Output geometry → pass through as Ref{Int32}.
    if (param.macro_name == "TPointOut" || param.macro_name == "TSizeOut" ||
        param.macro_name == "TRectOut" || param.macro_name == "TVectorOut")
    {
        for (auto& n: JuliaSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = JuliaEscapeName(n);
            result.push_back({ escaped + "::Ref{Int32}",
                               "Base.unsafe_convert(Ptr{Int32}, " + escaped + ")", "", "",
                               escaped });
        }
        return result;
    }

    // Opaque output geometry → the macro spells the pointee void*, but every C declaration is an
    // int, so the idiom and the raw layer both use Int32/Cint.
    if (param.macro_name == "TPointOutVoid" || param.macro_name == "TSizeOutVoid" ||
        param.macro_name == "TRectOutVoid" || param.macro_name == "TVectorOutVoid")
    {
        for (auto& n: JuliaSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = JuliaEscapeName(n);
            result.push_back({ escaped + "::Ref{Int32}",
                               "Base.unsafe_convert(Ptr{Cint}, " + escaped + ")", "", "",
                               escaped });
        }
        return result;
    }

    // Output double geometry → pass through as Ref{Float64}.
    if (param.macro_name == "TSizeOutDouble" || param.macro_name == "TPointOutDouble")
    {
        for (auto& n: JuliaSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = JuliaEscapeName(n);
            result.push_back({ escaped + "::Ref{Float64}",
                               "Base.unsafe_convert(Ptr{Cdouble}, " + escaped + ")", "", "",
                               escaped });
        }
        return result;
    }

    // Output long geometry → pass through as Ref{Clong}.
    if (param.macro_name == "TPointOutLong" || param.macro_name == "TSizeOutLong")
    {
        for (auto& n: JuliaSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = JuliaEscapeName(n);
            result.push_back({ escaped + "::Ref{Clong}",
                               "Base.unsafe_convert(Ptr{Clong}, " + escaped + ")", "", "",
                               escaped });
        }
        return result;
    }

    if (param.macro_name == "TColorRGB")
    {
        for (auto& n: JuliaSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = JuliaEscapeName(n);
            result.push_back({ escaped + "::Integer", "Cuchar(" + escaped + ")", "", "" });
        }
        return result;
    }

    // Array types: count + pointer.
    if (param.macro_name == "TArrayString" || param.macro_name == "TArrayInt" ||
        param.macro_name == "TByteString" || param.macro_name == "TByteStringLazy")
    {
        const std::vector<std::string> names = JuliaSplitMacroArg(param.macro_arg);
        if (names.size() < 2)
        {
            ReportDiagnostic(DiagnosticSeverity::warning, param.macro_name + "(" + param.macro_arg +
                                                              ") expected 2 names, got " +
                                                              std::to_string(names.size()));
            return result;
        }
        std::string count_name = JuliaEscapeName(names[0]);
        std::string data_name = JuliaEscapeName(names[1]);
        if (count_name == "obj")
        {
            count_name = "arg";
        }
        if (data_name == "obj" || data_name == count_name)
        {
            data_name = "arg2";
        }
        result.push_back({ count_name + "::Integer", "Cint(" + count_name + ")", "", "" });
        result.push_back({ data_name + "::Ptr{Cvoid}", data_name, "", "" });
        return result;
    }

    // Opaque output arrays → Ptr{Cvoid}, passed through unconverted.
    if (IsOpaqueOutputArrayMacro(param))
    {
        std::string name = param.param_name.empty() ? "arr" : param.param_name;
        name = JuliaEscapeName(name);
        result.push_back({ name + "::Ptr{Cvoid}", name, "", "" });
        return result;
    }

    // Retained scalar pointer (TIntIn, TBoolIn): the callee reads the incoming value and writes the
    // transferred value back (a wxGenericValidator writes through it).  A Cint(name) conversion
    // would pass the value instead of an address, so the caller owns a Ref{Cint} and the pointer is
    // taken from it inside GC.@preserve.
    if (IsRetainedScalarInMacro(param))
    {
        std::string name = param.param_name.empty() ? "arg" : param.param_name;
        name = JuliaEscapeName(name);
        result.push_back(
            { name + "::Ref{Cint}", "Base.unsafe_convert(Ptr{Cint}, " + name + ")", "", "", name });
        return result;
    }

    // Remaining descriptive pointer macros (TBytesIn, TByteOut, TCharOut, TIntArrayOut, TCookie,
    // ...) are buffers and arrays the caller builds and owns, so they pass through unconverted.
    if (IsTypedPointerMacro(param.raw_type))
    {
        std::string name = param.param_name.empty() ? "arg" : param.param_name;
        name = JuliaEscapeName(name);
        result.push_back({ name + "::Ptr{Cvoid}", name, "", "" });
        return result;
    }

    // Class pointer params.
    if (param.macro_name == "TClass" || param.macro_name == "TClassRef")
    {
        // TClass(wxString): the callee takes an owned wxString*.  The temporary is not a
        // conversion — the bytes are already UTF-8 — it is the object's lifetime, so it is
        // created here and released in the call's finally block.
        //
        // A TClassOut(wxString) is the opposite direction: the callee writes into the caller's
        // wxString, so no temporary may be created (its contents would be discarded) and the
        // caller's handle is passed straight through by the handle path below.
        if (param.macro_arg == "wxString" && !param.is_class_out)
        {
            std::string name = param.param_name.empty() ? "str" : param.param_name;
            name = JuliaEscapeName(name);
            // Avoid the clash with the method receiver, which is always named "obj".
            if (name == "obj")
            {
                name = "arg";
            }
            const std::string wx_str = name + "_ws";
            result.push_back({ name + "::AbstractString", wx_str + ".ptr",
                               wx_str + " = wxString(" + name + ")", "Base.delete!(" + wx_str + ")",
                               "" });
            return result;
        }

        std::string name = param.param_name.empty() ? "arg" : param.param_name;
        name = JuliaEscapeName(name);
        // Avoid clash with the method receiver which is always named "obj".
        if (name == "obj")
        {
            name = "arg";
        }
        // A class with a generated struct is a typed, nullable argument.  kSkipStruct classes are
        // included: they are declared abstractly in types_gen.jl, and `.ptr` resolves on the
        // concrete value the caller passes.  The pointer conversion is a pre-call local, never an
        // expression inside the ccall.
        if (!param.macro_arg.empty() && wrapped_classes.contains(param.macro_arg))
        {
            // A C++ class-pointer parameter accepts every derived object (a buffer where a
            // layout box is declared, a field-type standard where a field type is declared, a
            // string-output stream where an output stream is declared).  The concrete Julia
            // structs are siblings under the abstract <Class>Base, so the parameter must be
            // typed with that base -- exactly the set of the declared class and its descendants.
            // The resolved base is a supertype of the concrete value, so `.ptr` still resolves.
            std::string declared = param.macro_arg;
            const std::unordered_map<std::string, std::string>::const_iterator base_iter =
                s_polymorphic_bases.find(declared);
            if (base_iter != s_polymorphic_bases.end())
            {
                declared = base_iter->second;
            }
            // A class-typed argument is normally nullable, so `nothing` can clear the parameter.
            // The flattened-base re-emission turns that off: two nullable class-typed overloads on
            // overlapping receivers are ambiguous on a `nothing` argument.
            const std::string declared_param = nullable_class_params ?
                                                   name + "::Union{" + declared + ", Nothing}" :
                                                   name + "::" + declared;
            const std::string pointer = name + "_ptr";
            result.push_back({ declared_param, pointer,
                               pointer + " = isnothing(" + name + ") ? C_NULL : " + name + ".ptr",
                               "" });
            return result;
        }
        result.push_back({ name + "::Ptr{Cvoid}", name, "", "" });
        return result;
    }

    // TString is TChar* (kwx_types.h:160) — raw UTF-8 bytes needing no wrapper, no allocation
    // and no conversion.  The string stays alive across the ccall via GC.@preserve.
    if (param.raw_type == "TString" || param.macro_name == "TString")
    {
        std::string name = param.param_name.empty() ? "str" : param.param_name;
        name = JuliaEscapeName(name);
        result.push_back({ name + "::AbstractString", "Base.unsafe_convert(Cstring, " + name + ")",
                           "", "", name });
        return result;
    }

    // Opaque string void pointer.
    if (param.raw_type == "TStringVoid" || param.macro_name == "TStringVoid")
    {
        std::string name = param.param_name.empty() ? "str" : param.param_name;
        name = JuliaEscapeName(name);
        result.push_back({ name + "::Ptr{Cvoid}", name, "", "" });
        return result;
    }

    // String output buffer: a byte vector the callee writes into.
    if (param.raw_type == "TStringOut")
    {
        std::string name = param.param_name.empty() ? "buf" : param.param_name;
        name = JuliaEscapeName(name);
        result.push_back({ name + "::AbstractVector{UInt8}",
                           "Base.unsafe_convert(Ptr{UInt8}, " + name + ")", "", "", name });
        return result;
    }

    // Scalar output / in-out pointer.
    if (ScalarPointerInfo scalar_pointer; LookupScalarPointer(param, scalar_pointer))
    {
        std::string name = param.param_name.empty() ? "arg" : param.param_name;
        name = JuliaEscapeName(name);
        result.push_back({ name + "::" + JuliaScalarRefType(scalar_pointer.c_type),
                           "Base.unsafe_convert(" + JuliaScalarPointerType(scalar_pointer.c_type) +
                               ", " + name + ")",
                           "", "", name });
        return result;
    }

    // Bool pointer (output parameter).  TBool is a C int, not a C bool, so the pointee is a Cint.
    if (param.raw_type == "TBool*")
    {
        std::string name = param.param_name.empty() ? "flag" : param.param_name;
        name = JuliaEscapeName(name);
        result.push_back({ name + "::Ref{Int32}", "Base.unsafe_convert(Ptr{Cint}, " + name + ")",
                           "", "", name });
        return result;
    }

    // Bool.
    if (param.macro_name == "TBool" || param.raw_type == "TBool" || param.raw_type == "TBoolInt")
    {
        std::string name = param.param_name.empty() ? "flag" : param.param_name;
        name = JuliaEscapeName(name);
        result.push_back({ name + "::Bool", "Cint(" + name + ")", "", "" });
        return result;
    }

    // Closure/callback function pointer.
    if (param.macro_name == "TClosureFun" || param.raw_type == "TClosureFun")
    {
        std::string name = param.param_name.empty() ? "fn" : param.param_name;
        name = JuliaEscapeName(name);
        result.push_back({ name + "::Ptr{Cvoid}", name, "", "" });
        return result;
    }

    // Plain C types.
    std::string name = param.param_name.empty() ? "arg" : param.param_name;
    name = JuliaEscapeName(name);
    if (name == "obj")
    {
        name = "arg";  // avoid clash with method receiver
    }
    const std::string& raw_type = param.raw_type;

    if (raw_type == "double")
    {
        result.push_back({ name + "::Float64", "Cdouble(" + name + ")", "", "" });
    }
    else if (raw_type == "float")
    {
        result.push_back({ name + "::Float32", "Cfloat(" + name + ")", "", "" });
    }
    else if (raw_type == "TInt64" || raw_type == "int64_t")
    {
        result.push_back({ name + "::Int64", "Clonglong(" + name + ")", "", "" });
    }
    else if (raw_type == "long")
    {
        result.push_back({ name + "::Integer", "Clong(" + name + ")", "", "" });
    }
    else if (raw_type == "time_t")
    {
        result.push_back({ name + "::Integer", "Clonglong(" + name + ")", "", "" });
    }
    else if (raw_type == "unsigned" || raw_type == "unsigned int")
    {
        result.push_back({ name + "::Integer", "Cuint(" + name + ")", "", "" });
    }
    else if (raw_type == "unsigned long")
    {
        result.push_back({ name + "::Integer", "Culong(" + name + ")", "", "" });
    }
    // A 64-bit unsigned scalar must not fall through to the Cint fallback: Culong is 32 bits on
    // Windows, so a wide initial value would raise InexactError instead of being carried whole.
    // The raw layer already declares this parameter Culonglong (see JuliaReturnType).
    else if (raw_type == "uint64_t" || raw_type == "TUInt64")
    {
        result.push_back({ name + "::Integer", "Culonglong(" + name + ")", "", "" });
    }
    else if (raw_type == "wxUIntPtr" || raw_type == "uintptr_t")
    {
        result.push_back({ name + "::Integer", "Csize_t(" + name + ")", "", "" });
    }
    else if (raw_type == "TChar")
    {
        result.push_back({ name + "::Integer", "Cchar(" + name + ")", "", "" });
    }
    else if (raw_type == "TUInt8")
    {
        result.push_back({ name + "::Integer", "Cuchar(" + name + ")", "", "" });
    }
    else if (raw_type == "size_t")
    {
        result.push_back({ name + "::Integer", "Csize_t(" + name + ")", "", "" });
    }
    else if (raw_type.find('*') != std::string::npos)
    {
        result.push_back({ name + "::Ptr{Cvoid}", name, "", "" });
    }
    else
    {
        result.push_back({ name + "::Integer", "Cint(" + name + ")", "", "" });  // int + fallback
    }

    return result;
}

// The type half of a Julia parameter declaration ("x::Integer" → "Integer").  Parameter
// names are irrelevant to dispatch, so this is what duplicate-signature detection compares.
[[nodiscard]] static std::string JuliaParamType(const std::string& decl)
{
    const std::size_t separator = decl.find("::");
    return separator == std::string::npos ? decl : decl.substr(separator + 2);
}

// Build the KwxFFI return expression for a function call string.
static std::string JuliaReturnExpr(const FunctionDecl& func, const std::string& call,
                                   const std::unordered_set<std::string>& wrapped_classes)
{
    if (func.return_type == "TBool" || func.return_type == "TBoolInt")
    {
        return call + " != 0";
    }
    if (func.return_macro == "TClass" || func.return_macro == "TSelf" ||
        func.return_macro == "TClassRef")
    {
        const std::string type_name = func.return_arg.empty() ? func.class_name : func.return_arg;
        if (type_name == "wxString")
        {
            // Owned refcounted buffer: copy the text, then release the C++ object.
            return "_wx_take_wxstring(" + call + ")";
        }
        if (type_name == "wxEvent")
        {
            // wxEvent is an abstract root: wxEvent(ptr) is the compatibility method types_gen.jl
            // defines to carry the pointer in a wxEventRef.
            return "wxEvent(" + call + ")";
        }
        if (const JuliaRootRef* root_ref = FindJuliaRootRef(type_name))
        {
            // Borrowed: the C side never transfers ownership of an abstract root.
            std::ignore = root_ref;
            return "_wx_ref(" + type_name + ", " + call + ")";
        }
        // A wrapped class gets a typed wrapper; anything else (wxPoint, wxArrayInt) stays a raw
        // pointer because no struct exists to construct.
        if (!type_name.empty() && !kSkipStruct.contains(type_name) &&
            wrapped_classes.contains(type_name))
        {
            return "_wx_wrap(" + type_name + ", " + call +
                   (func.returns_owned ? "; owned = true)" : ")");
        }
        return call;  // Ptr{Cvoid}
    }
    if (func.return_type == "TString" || func.return_type == "TStringOut")
    {
        // Ownership is keyed on the shared predicates: only a bare owned C string is strdup'ed
        // and freed, and only a known borrowed accessor is copied without freeing.  Anything else
        // is copied without freeing and reported, so an unknown contract can never become an
        // invalid free.
        if (IsBareCStringReturn(func))
        {
            return "_wx_take_cstring(" + call + ")";
        }
        if (IsBorrowedCStringReturn(func))
        {
            return "_wx_borrow_cstring(" + call + ")";
        }
        ReportDiagnostic(DiagnosticSeverity::warning,
                         CFuncName(func) +
                             ": unknown TString ownership; copying without freeing the buffer");
        return "_wx_borrow_cstring(" + call + ")";
    }
    if (func.return_type == "TStringVoid")
    {
        return call;  // opaque void*, no ownership contract
    }
    if (func.return_type == "int" || func.return_type == "TArrayLen" ||
        func.return_type == "TByteStringLen")
    {
        return "Int(" + call + ")";
    }
    if (func.return_type == "double")
    {
        return "Float64(" + call + ")";
    }
    if (func.return_type == "float")
    {
        return "Float32(" + call + ")";
    }
    if (func.return_type == "long")
    {
        return "Int(" + call + ")";
    }
    if (func.return_type == "time_t")
    {
        return "Int64(" + call + ")";
    }
    if (func.return_type == "wxUIntPtr" || func.return_type == "uintptr_t")
    {
        return "UInt(" + call + ")";
    }
    if (func.return_type == "TInt64" || func.return_type == "int64_t")
    {
        return "Int64(" + call + ")";
    }
    // Pointers, void*, and anything else: return as-is.
    return call;
}

// Return type as the surface manifest reports it.  Julia declares no return annotation, so this
// mirrors the value class JuliaReturnExpr actually returns.
[[nodiscard]] static std::string
    JuliaSurfaceReturnType(const FunctionDecl& func,
                           const std::unordered_set<std::string>& wrapped_classes)
{
    if (IsVoidReturn(func.return_type, func.return_macro))
    {
        return "nothing";
    }
    if (func.return_type == "TBool" || func.return_type == "TBoolInt")
    {
        return "Bool";
    }
    if (func.return_macro == "TClass" || func.return_macro == "TSelf" ||
        func.return_macro == "TClassRef")
    {
        const std::string type_name = func.return_arg.empty() ? func.class_name : func.return_arg;
        if (type_name == "wxString" || type_name.empty())
        {
            return type_name.empty() ? "Ptr{Cvoid}" : "String";
        }
        if (type_name == "wxEvent")
        {
            // JuliaReturnExpr emits wxEvent(call), which yields a wxEventRef.
            return "wxEventRef";
        }
        if (FindJuliaRootRef(type_name) != nullptr)
        {
            // JuliaReturnExpr emits _wx_ref(type, call): a <Root>Ref (or nothing).
            return type_name + "Ref";
        }
        if (!kSkipStruct.contains(type_name) && wrapped_classes.contains(type_name))
        {
            // JuliaReturnExpr emits _wx_wrap(type, call): the concrete struct.
            return type_name;
        }
        return "Ptr{Cvoid}";
    }
    if (func.return_type == "TString" || func.return_type == "TStringOut")
    {
        return "String";
    }
    if (func.return_type == "TStringVoid")
    {
        return "Ptr{Cvoid}";
    }
    if (func.return_type == "int" || func.return_type == "TArrayLen" ||
        func.return_type == "TByteStringLen" || func.return_type == "long")
    {
        return "Int";
    }
    if (func.return_type == "double")
    {
        return "Float64";
    }
    if (func.return_type == "float")
    {
        return "Float32";
    }
    if (func.return_type == "time_t" || func.return_type == "TInt64" ||
        func.return_type == "int64_t")
    {
        return "Int64";
    }
    if (func.return_type == "wxUIntPtr" || func.return_type == "uintptr_t")
    {
        return "UInt";
    }
    // JuliaReturnExpr leaves these ccall results unwrapped, so the surface type is the raw ccall
    // type rather than Ptr{Cvoid}.
    if (func.return_type == "unsigned" || func.return_type == "unsigned int")
    {
        return "Cuint";
    }
    if (func.return_type == "TChar")
    {
        return "Cchar";
    }
    if (func.return_type == "size_t")
    {
        return "Csize_t";
    }
    // The raw ccall layer hands these back unwrapped, so the manifest reports the ccall type
    // JuliaReturnType emits for them rather than the Ptr{Cvoid} fallback.
    if (func.return_type == "int8_t")
    {
        return "Cchar";
    }
    if (func.return_type == "int16_t")
    {
        return "Cshort";
    }
    if (func.return_type == "int32_t")
    {
        return "Cint";
    }
    if (func.return_type == "uint8_t")
    {
        return "Cuchar";
    }
    if (func.return_type == "uint16_t")
    {
        return "Cushort";
    }
    if (func.return_type == "uint32_t")
    {
        return "Cuint";
    }
    return "Ptr{Cvoid}";
}

// One shared naming decision for the idiomatic method layer.  EmitIdiomaticMethod writes with
// it and BuildUiDescriptor declares the same spelling, so a descriptor symbol can never drift
// from the emitted text.
struct JuliaMethodNaming
{
    std::string name;           // emitted Julia name, possibly Base.-qualified
    bool has_receiver = false;  // the wrapper takes the object as its first argument
    bool is_void = false;       // the wrapper returns nothing
    bool is_true_destructor = false;
    bool pseudo_self = false;  // the receiver is a leading TClass(own class) parameter
};

// Snake-case method name with a trailing ! for a void (mutating) method.  A destructor extends
// Base.delete! so a caller in Main reaches it; a receiver-less function keeps its C symbol name
// because the snake-case name would collide across classes (get(), find(), ...) and a
// module-wide duplicate method fails precompilation.
[[nodiscard]] static JuliaMethodNaming JuliaDeriveMethodNaming(const FunctionDecl& func,
                                                               bool explicit_receiver)
{
    JuliaMethodNaming naming;
    naming.pseudo_self = explicit_receiver && IsJuliaPseudoSelf(func);
    naming.is_true_destructor = func.is_destructor && IsJuliaTrueDestructor(func);
    naming.is_void = IsVoidReturn(func.return_type, func.return_macro);

    const bool has_self_param = std::ranges::any_of(func.params,
                                                    [](const Param& param)
                                                    {
                                                        return param.macro_name == "TSelf";
                                                    });
    naming.has_receiver = has_self_param || naming.pseudo_self || naming.is_true_destructor;

    if (naming.is_true_destructor)
    {
        naming.name = "Base.delete!";
        naming.is_void = true;
        return naming;
    }
    if (!naming.has_receiver)
    {
        naming.name = CFuncName(func);
        return naming;
    }

    const std::string snake = JuliaEscapeName(ToSnakeCase(func.method_name));
    naming.name = snake + (naming.is_void ? "!" : "");
    // Extend the existing Base function rather than shadowing it inside the module.
    if (kBaseMethodNames.contains(naming.name))
    {
        naming.name = "Base." + naming.name;
    }
    return naming;
}

// What a dispatch signature position already carries: the wrapper receiver the method dispatches
// on (empty for a constructor or a free function) and the class its parameter names.
struct JuliaUnionPosition
{
    std::string receiver;
    std::string class_name;
};

// A class-typed parameter declares "name::Union{ClassName, Nothing}".  Two methods of one name
// that name different wrapper types at the same position overlap on Nothing, which makes dispatch
// ambiguous.  The later method widens that position back to Ptr{Cvoid} — but only when the two
// wrappers can actually meet: two unrelated concrete structs are disjoint receivers, so their
// methods never clash.  Keyed by "name/arity/position" because a method name is shared across
// every class that declares it.
// Every signature position already claimed, so a conflict can be found against any of them and not
// just the first: most claimants of one name are mutually unrelated, but a later pair may still be.
static std::unordered_map<std::string, std::vector<JuliaUnionPosition>> s_union_positions;

// The class hierarchy, so a receiver pair can be tested for a subtype relation.
static std::unordered_map<std::string, std::string> s_parent_map;

[[nodiscard]] static std::string JuliaReceiverType(const std::string& class_name)
{
    const std::unordered_map<std::string, std::string>::const_iterator iter =
        s_polymorphic_bases.find(class_name);
    return iter == s_polymorphic_bases.end() ? class_name : iter->second;
}

// A receiver type is either a class name or the abstract dispatch base generated for one; the
// hierarchy is keyed by class name, so a base has to be mapped back before it can be walked.
[[nodiscard]] static std::string JuliaReceiverClass(const std::string& receiver_type)
{
    if (s_polymorphic_bases.contains(receiver_type))
    {
        return receiver_type;
    }
    for (const auto& [class_name, base_name]: s_polymorphic_bases)
    {
        if (base_name == receiver_type)
        {
            return class_name;
        }
    }
    return receiver_type;
}

// The receiver type a class's methods dispatch on, plus the receiver type of every ancestor.
[[nodiscard]] static std::unordered_set<std::string>
    JuliaReceiverChain(const std::string& class_name)
{
    std::unordered_set<std::string> chain;
    std::string current = JuliaReceiverClass(class_name);
    while (!current.empty() && chain.insert(JuliaReceiverType(current)).second)
    {
        const std::unordered_map<std::string, std::string>::const_iterator iter =
            s_parent_map.find(current);
        if (iter == s_parent_map.end())
        {
            break;
        }
        current = iter->second;
    }
    return chain;
}

[[nodiscard]] static bool JuliaReceiversOverlap(const std::string& lhs, const std::string& rhs)
{
    if (lhs.empty() || rhs.empty())
    {
        return true;  // no receiver: the parameter positions alone decide the dispatch
    }
    if (lhs == rhs)
    {
        return true;
    }
    return JuliaReceiverChain(lhs).contains(rhs) || JuliaReceiverChain(rhs).contains(lhs);
}

[[nodiscard]] static bool IsJuliaClassUnion(const std::string& decl)
{
    return decl.contains("::Union{");
}

[[nodiscard]] static std::string JuliaClassUnionName(const std::string& decl)
{
    constexpr std::string_view UNION_PREFIX = "::Union{";
    const std::size_t open = decl.find(UNION_PREFIX);
    if (open == std::string::npos)
    {
        return {};
    }
    const std::size_t first = open + UNION_PREFIX.size();
    const std::size_t last = decl.find(',', first);
    if (last == std::string::npos)
    {
        return {};
    }
    return decl.substr(first, last - first);
}

// Widen every conflicting class-typed parameter in place.  Returns true when at least one
// parameter was widened, so the caller rebuilds its cached declaration and signature text.
static bool WidenConflictingUnions(const std::string& method_name, const std::string& receiver_type,
                                   std::vector<std::vector<JuliaIdiomParam>>& param_groups)
{
    std::size_t arity = 0;
    for (const auto& group: param_groups)
    {
        for (const auto& julia_param: group)
        {
            if (!julia_param.decl.empty())
            {
                ++arity;
            }
        }
    }

    bool widened = false;
    std::size_t position = 0;
    for (auto& group: param_groups)
    {
        for (auto& julia_param: group)
        {
            if (julia_param.decl.empty())
            {
                continue;
            }
            const std::size_t index = position++;
            if (!IsJuliaClassUnion(julia_param.decl))
            {
                continue;
            }
            const std::string class_name = JuliaClassUnionName(julia_param.decl);
            const std::string key =
                method_name + "/" + std::to_string(arity) + "/" + std::to_string(index);
            std::vector<JuliaUnionPosition>& claims = s_union_positions[key];
            const bool conflict =
                std::ranges::any_of(claims,
                                    [&class_name, &receiver_type](const JuliaUnionPosition& claim)
                                    {
                                        return claim.class_name != class_name &&
                                               JuliaReceiversOverlap(claim.receiver, receiver_type);
                                    });
            if (!conflict)
            {
                claims.push_back(JuliaUnionPosition { receiver_type, class_name });
                continue;
            }
            const std::size_t separator = julia_param.decl.find("::");
            const std::string param_name = julia_param.decl.substr(0, separator);
            julia_param.decl = param_name + "::Ptr{Cvoid}";
            julia_param.call_expr = param_name;
            julia_param.pre_call.clear();
            widened = true;
        }
    }
    return widened;
}

// A dispatch signature with the nullable arm of every class-typed argument removed.  A method
// declared only on a flattened base compares equal to the class's own nullable overload of it, so
// the re-emission can skip a wrapper this class already provides with a more precise signature.
[[nodiscard]] static std::string
    JuliaNormalizedSignature(const FunctionDecl& func, bool explicit_receiver,
                             const std::unordered_set<std::string>& wrapped_classes)
{
    const JuliaMethodNaming naming = JuliaDeriveMethodNaming(func, explicit_receiver);
    std::string signature = naming.name + "(";
    bool first_param = true;
    bool skipped_receiver = !naming.pseudo_self;
    for (const auto& param: func.params)
    {
        if (param.macro_name == "TSelf")
        {
            continue;
        }
        if (naming.is_true_destructor && IsJuliaOpaqueReceiverParam(param))
        {
            continue;  // a value struct's raw pointer receiver
        }
        if ((!skipped_receiver || naming.is_true_destructor) && param.macro_name == "TClass" &&
            param.macro_arg == func.class_name)
        {
            skipped_receiver = true;
            continue;
        }
        for (const JuliaIdiomParam& julia_param:
             ConvertToIdiomParams(param, wrapped_classes, false))
        {
            if (julia_param.decl.empty())
            {
                continue;
            }
            if (!first_param)
            {
                signature += ", ";
            }
            signature += JuliaParamType(julia_param.decl);
            first_param = false;
        }
    }
    signature += ")";
    return signature;
}

// Emit one idiomatic Julia method (non-constructor, non-duplicate-name guard
// is the caller's responsibility).
//
// julia_cls is the type the receiver is annotated with: the method's own class normally, or the
// consumer class when a mixin method is re-emitted through a class that consumes it.
// explicit_receiver is true when the defining class names its receiver with a leading
// TClass(own class) parameter instead of TSelf (the mixin shape).
// wrapped_classes holds every type with a generated struct, so a class return can be wrapped.
// emitted maps each Julia dispatch signature already written in this file to the C symbol and
// Julia name that produced it; a repeated signature must be skipped or renamed because method
// overwriting is a hard error during precompilation.
static bool EmitIdiomaticMethod(std::ostream& output, const FunctionDecl& func,
                                const std::string& julia_cls, bool explicit_receiver,
                                const std::unordered_set<std::string>& wrapped_classes,
                                std::unordered_map<std::string, JuliaEmittedSignature>& emitted,
                                SurfaceRecorder* recorder = nullptr,
                                const std::string& emitted_class = {},
                                bool nullable_class_params = true)
{
    if (!IsValidFunction(func) || (func.is_constructor && !func.has_self))
    {
        return false;
    }

    // The receiver shape and the emitted name both come from the shared naming helper, which
    // BuildUiDescriptor also calls so a descriptor symbol cannot drift from the emitted text.
    const JuliaMethodNaming naming = JuliaDeriveMethodNaming(func, explicit_receiver);

    // A mixin declares its receiver as TClass(own class); it is the receiver, not an argument.
    const bool pseudo_self = naming.pseudo_self;

    // Only a method that takes nothing but its receiver is a real destructor; Delete(index) on
    // wxItemContainer is an ordinary method and must keep its argument.
    const bool is_true_destructor = naming.is_true_destructor;
    const bool is_void = naming.is_void;
    const bool has_receiver = naming.has_receiver;
    const bool consumes_receiver = has_receiver && JuliaConsumesReceiver(func);

    std::string method_name = naming.name;
    if (method_name.empty())
    {
        ReportDiagnostic(DiagnosticSeverity::warning,
                         func.class_name + "_" + func.method_name +
                             " produced an empty Julia method name; skipped");
        return false;
    }

    // Build idiomatic param list (skip the receiver parameter).
    std::vector<std::vector<JuliaIdiomParam>> param_groups;
    bool has_post_calls = false;
    std::string preserve_names;
    bool skipped_receiver = !pseudo_self;
    for (const auto& param: func.params)
    {
        if (param.macro_name == "TSelf")
        {
            continue;
        }
        if (is_true_destructor && IsJuliaOpaqueReceiverParam(param))
        {
            continue;  // a value struct's raw pointer receiver
        }
        if ((!skipped_receiver || is_true_destructor) && param.macro_name == "TClass" &&
            param.macro_arg == func.class_name)
        {
            // The mixin's TClass(own class) receiver, or the receiver of a by-value handle
            // destructor (wxDataViewItem_Delete takes the handle itself, not a TSelf pointer).
            // Skipping it whatever the receiver shape keeps the delete! wrapper one-argument;
            // emitting it as an argument forwarded two arguments to a one-argument C export.
            skipped_receiver = true;
            continue;
        }
        std::vector<JuliaIdiomParam> group =
            ConvertToIdiomParams(param, wrapped_classes, nullable_class_params);
        for (const auto& julia_param: group)
        {
            if (!julia_param.post_call.empty())
            {
                has_post_calls = true;
            }
            if (!julia_param.preserve.empty())
            {
                preserve_names += " " + julia_param.preserve;
            }
        }
        param_groups.push_back(std::move(group));
    }
    WidenConflictingUnions(method_name, has_receiver ? julia_cls : std::string(), param_groups);

    std::string signature = method_name + "(";
    bool first_signature_param = true;
    if (has_receiver)
    {
        signature += julia_cls;
        first_signature_param = false;
    }
    for (const auto& group: param_groups)
    {
        for (const auto& julia_param: group)
        {
            if (julia_param.decl.empty())
            {
                continue;
            }
            if (!first_signature_param)
            {
                signature += ", ";
            }
            signature += JuliaParamType(julia_param.decl);
            first_signature_param = false;
        }
    }
    signature += ")";

    const auto [existing, was_inserted] =
        emitted.try_emplace(signature, JuliaEmittedSignature { CFuncName(func), method_name });
    if (!was_inserted)
    {
        // A consumer re-emits its mixins' methods on its own type, so the same Julia name and
        // parameter types can be reached again.  Both wrappers call the same C symbol and
        // dispatch virtually to the same wxWidgets method, so the repeat is inherent and
        // dropping it loses nothing.
        if (existing->second.julia_name == method_name)
        {
            ++s_duplicate_tally.inherent_mixin_duplicates;
            return false;
        }
        // Distinct Julia names sharing one dispatch signature (two mixins exposing clear! for the
        // same receiver type) would be a method overwrite, which fails precompilation.  Keep the
        // binding by emitting it under its C symbol instead.
        const std::string fallback_signature =
            CFuncName(func) + signature.substr(method_name.size());
        if (!emitted
                 .try_emplace(fallback_signature,
                              JuliaEmittedSignature { CFuncName(func), CFuncName(func) })
                 .second)
        {
            ++s_duplicate_tally.inherent_mixin_duplicates;
            return false;
        }
        method_name = CFuncName(func);
        ++s_duplicate_tally.recovered_methods;
    }

    // Module-local bindings only: a Base.-qualified name extends an existing generic function and
    // is not something the module can export.  A name that shadows a Base export without extending
    // it (kUnexportedBaseCollisions) is withheld too, so `using WxWidgets` leaves the Base binding
    // resolvable in the consumer's Main.
    const bool base_qualified = method_name.starts_with("Base.");
    if (!base_qualified && !kUnexportedBaseCollisions.contains(method_name))
    {
        s_idiomatic_exports.insert(method_name);
    }

    // Signature line.  A Base.-qualified name must exist in Base or the whole module fails to
    // load, so the definition is guarded on isdefined(Base, :name).
    if (base_qualified)
    {
        output << "if isdefined(Base, :" << method_name.substr(std::string("Base.").size())
               << ")\n";
    }
    output << "function " << method_name << "(";
    bool first_output_param = true;
    if (has_receiver)
    {
        output << "obj::" << julia_cls;
        first_output_param = false;
    }
    for (const auto& group: param_groups)
    {
        for (const auto& julia_param: group)
        {
            if (!julia_param.decl.empty())
            {
                if (!first_output_param)
                {
                    output << ", ";
                }
                output << julia_param.decl;
                first_output_param = false;
            }
        }
    }
    output << ")\n";

    // A method invoked on an object whose receiver was released (Close/delete! cleared the
    // pointer) must fail here instead of passing C_NULL into the C++ object.
    if (has_receiver)
    {
        output << "    obj.ptr == C_NULL && error(\"" << method_name
               << " called on a released object\")\n";
    }

    // Pre-call statements.
    for (const auto& group: param_groups)
    {
        for (const auto& julia_param: group)
        {
            if (!julia_param.pre_call.empty())
            {
                output << "    " << julia_param.pre_call << "\n";
            }
        }
    }

    // Build the KwxFFI call expression.  GC.@preserve keeps every AbstractString and byte
    // vector argument alive until the ccall has returned.
    std::string call = "KwxFFI." + CFuncName(func) + "(";
    bool first_call_arg = true;
    if (has_receiver)
    {
        call += "obj.ptr";
        first_call_arg = false;
    }
    for (const auto& group: param_groups)
    {
        for (const auto& julia_param: group)
        {
            if (!julia_param.call_expr.empty())
            {
                if (!first_call_arg)
                {
                    call += ", ";
                }
                call += julia_param.call_expr;
                first_call_arg = false;
            }
        }
    }
    call += ")";
    if (!preserve_names.empty())
    {
        call = "GC.@preserve" + preserve_names + " " + call;
    }

    // Emit call + return value.  A wxString temporary must be released even when the call
    // throws, so cleanup runs in a finally block instead of after the call.
    if (is_void)
    {
        if (has_post_calls)
        {
            output << "    try\n        " << call << "\n    finally\n";
            for (const auto& group: param_groups)
            {
                for (const auto& julia_param: group)
                {
                    if (!julia_param.post_call.empty())
                    {
                        output << "        " << julia_param.post_call << "\n";
                    }
                }
            }
            output << "    end\n";
        }
        else
        {
            output << "    " << call << "\n";
        }
        if (is_true_destructor)
        {
            output << "    obj.ptr = C_NULL\n";
        }
        output << "    nothing\n";
    }
    else if (has_post_calls)
    {
        // Capture the result inside try so the finally block still runs on a throw.
        output << "    _result = try\n        " << JuliaReturnExpr(func, call, wrapped_classes)
               << "\n    finally\n";
        for (const auto& group: param_groups)
        {
            for (const auto& julia_param: group)
            {
                if (!julia_param.post_call.empty())
                {
                    output << "        " << julia_param.post_call << "\n";
                }
            }
        }
        output << "    end\n";
        if (consumes_receiver)
        {
            output << "    if _result\n";
            output << "        obj.ptr = C_NULL\n";
            output << "    end\n";
        }
        output << "    return _result\n";
    }
    else if (consumes_receiver)
    {
        // The call may already have destroyed the receiver, so the result is captured first and
        // the pointer cleared before the wrapper hands the value back.
        output << "    _result = " << JuliaReturnExpr(func, call, wrapped_classes) << "\n";
        output << "    if _result\n";
        output << "        obj.ptr = C_NULL\n";
        output << "    end\n";
        output << "    return _result\n";
    }
    else
    {
        output << "    return " << JuliaReturnExpr(func, call, wrapped_classes) << "\n";
    }

    output << "end\n\n";

    if (base_qualified)
    {
        output << "end\n\n";
    }

    if (recorder != nullptr)
    {
        std::vector<std::string> surface_params;
        for (const auto& group: param_groups)
        {
            for (const auto& julia_param: group)
            {
                if (!julia_param.decl.empty())
                {
                    surface_params.push_back(julia_param.decl);
                }
            }
        }
        const std::string surface_ret = JuliaSurfaceReturnType(func, wrapped_classes);
        if (julia_cls.empty() && !has_receiver)
        {
            SurfaceFreeFunction free_record;
            free_record.name = method_name;
            free_record.params = std::move(surface_params);
            free_record.ret = surface_ret;
            free_record.anchor = "function " + method_name + "(";
            // Only the _wx_wrap branch of JuliaReturnExpr hands the caller an object to release;
            // every other shape converts to a host value (or borrows) and leaves nothing.
            if (func.returns_owned && !func.return_arg.empty() &&
                wrapped_classes.contains(func.return_arg) && func.return_arg != "wxString" &&
                !kSkipStruct.contains(func.return_arg))
            {
                free_record.owned = true;
                free_record.dispose = "Base.delete!";
            }
            recorder->AddFree(std::move(free_record));
        }
        else
        {
            SurfaceMethod record;
            record.name = method_name;
            if (func.method_name != method_name)
            {
                record.cpp = func.method_name;
            }
            record.params = std::move(surface_params);
            record.ret = surface_ret;
            if (!emitted_class.empty() && julia_cls != emitted_class)
            {
                record.from = julia_cls;
            }
            record.anchor = "function " + method_name + "(";
            recorder->AddMethod(emitted_class.empty() ? julia_cls : emitted_class,
                                std::move(record));
        }
    }
    return true;
}

// end of static helpers

// -------------------------------------------------------------------------
// JuliaEmitter public interface
// -------------------------------------------------------------------------

void JuliaEmitter::Generate(const ParsedFFI& parsed_ffi, const fs::path& outDir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    GenerateInto(parsed_ffi, outDir, surface_recorder());
    if (surface_recorder() != nullptr)
    {
        RecordSurfaceAppLayer();
    }
    // Do not claim the tree was generated after an error: the run is about to fail.
    if (ErrorCount() == 0)
    {
        std::println(stderr, "Julia: generated files in {}", outDir.string());
    }
}

// -------------------------------------------------------------------------
// App output - the application lifecycle and the wxClosure event bridge
// -------------------------------------------------------------------------

void JuliaEmitter::GenerateApp([[maybe_unused]] const ParsedFFI& parsed_ffi,
                               const fs::path& app_dir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    // Was hand-written as the event-bridge half of src/core/kwxapp.jl (the lifecycle half is
    // emitted into wx_app_gen.jl by GenerateAppFile).  The emitted text is byte-identical to
    // that range after the generation banner, so the two can be diffed.
    static constexpr std::string_view kEventBridge =
        R"JL(# ── Event bridge ─────────────────────────────────────────────────
# kwxgen emits `wxClosure_CreateOwned(fun, data)` and
# `bind_owned(obj, first, last, type, closure)`.  The C++ side wraps the closure
# in a wxCallback that owns it; the owned closure frees itself after its
# null-event notification when the last binding is dropped.  Julia only has to
# keep the @cfunction pointer reachable, which is what the generated `closures`
# field on each window is for.

"""
    wx_connect!(window, event_type, handler; id=-1, last_id=id)
    wx_connect!(handler, window, event_type; id=-1, last_id=id)

Bind a Julia `handler(event::wxEvent)` to `event_type` on `window`.  Both
argument orders are accepted so `wx_connect!(window, type) do event ... end`
works.  Exceptions are caught and logged so they never cross into C++.
"""
function wx_connect!(window::wxWindow, event_type::Integer, handler::Function;
                     id::Integer = -1, last_id::Integer = id)
    function trampoline(::Ptr{Cvoid}, ::Ptr{Cvoid}, evt::Ptr{Cvoid})::Cvoid
        try
            # A null event is the wxClosure cleanup signal; there is no event
            # to deliver and no Julia state to release.
            evt == C_NULL || handler(wxEvent(evt))
        catch e
            @error "Exception in event handler" exception = (e, catch_backtrace())
        end
        return nothing
    end

    cfun = @cfunction($trampoline, Cvoid, (Ptr{Cvoid}, Ptr{Cvoid}, Ptr{Cvoid}))
    # Owned closure: it delivers the null-event notification and then frees
    # itself when the last binding is dropped, so it does not outlive the
    # connection.
    closure = wxClosure_CreateOwned(Base.unsafe_convert(Ptr{Cvoid}, cfun), C_NULL)
    bind_owned(window, id, last_id, event_type, closure)

    # wxWidgets keeps only the native closure alive; the Julia C function is
    # invisible to it, so root it on the window for the rest of the run.
    push!(window.closures, cfun)
    return nothing
end

wx_connect!(handler::Function, window::wxWindow, event_type::Integer;
            id::Integer = -1, last_id::Integer = id) =
    wx_connect!(window, event_type, handler; id = id, last_id = last_id)

"""
    wx_disconnect!(window, event_type; id=-1, last_id=id) -> Bool

Remove the handlers `wx_connect!` installed for this id range and event type.
Returns `true` when at least one handler was removed.
"""
function wx_disconnect!(window::wxWindow, event_type::Integer;
                        id::Integer = -1, last_id::Integer = id)
    return unbind(window, id, last_id, event_type) > 0
end
)JL";

    if (!EnsureDirectory(app_dir))
    {
        return;
    }

    GenerateAppFile(app_dir);

    const fs::path path = app_dir / "wx_events_gen.jl";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer, "#");
    writer << kEventBridge;

    std::println(stderr, "Julia app: wrote wx_app_gen.jl and wx_events_gen.jl in {}",
                 app_dir.string());
}

// -------------------------------------------------------------------------
// wx_app_gen.jl - the kwxApp lifecycle
// -------------------------------------------------------------------------

// Was the lifecycle half of the hand-written src/core/kwxapp.jl.  The event bridge that
// followed it is emitted into wx_events_gen.jl by GenerateApp instead: wx_connect! and
// wx_disconnect! are already defined there, and a second definition of the same method
// makes the module fail to precompile ("Method overwriting is not permitted during Module
// precompilation").  That hand-written copy predates generation; this emitted text is now
// the authoritative lifecycle.  Hoisted to file scope so RecordSurfaceAppLayer rebuilds exactly
// the bytes GenerateAppFile writes.
static constexpr std::string_view kJuliaAppLifecycle =
    R"JL(# Application layer for the GUI samples.
#
# kwxgen generates the complete widget surface into wx/: every class, its
# constructor, its accessors, the sizer operations, the constants, and the
# event primitives (`wxClosure` and `Base.bind`).  Samples call that surface
# directly.
#
# This file is the generated application lifecycle, emitted by
# `kwxgen generate-app` (`generate` owns the API tree).  It declares the
# kwxApp_* functions implemented by the kwxFFI bridge
# (include/kwxapp_host.h), provides run_app/exit_app, and holds the
# wxEntryCleanup shutdown the lifecycle must run.  The event bridge lives in
# wx_events_gen.jl.

using ..KwxFFI: libkwxFFI

# ── kwxApp lifecycle (kwxFFI bridge, include/kwxapp_host.h) ───────
function kwxapp_initialize()
    ccall((:kwxApp_Initialize, libkwxFFI), Cint,
          (Cint, Ptr{Ptr{Cchar}}), 0, C_NULL)
end

function kwxapp_mainloop()
    ccall((:kwxApp_MainLoop, libkwxFFI), Cint, ())
end

function kwxapp_exit()
    ccall((:kwxApp_ExitMainLoop, libkwxFFI), Cvoid, ())
end

function kwxapp_shutdown()
    ccall((:kwxApp_Shutdown, libkwxFFI), Cvoid, ())
end

# ── kwxApp configuration ─────────────────────────────────────────
function kwxapp_setappname(name::String)
    ccall((:kwxApp_SetAppName, libkwxFFI), Cvoid, (Cstring,), name)
end

function kwxapp_settopwindow(window::Ptr{Cvoid})
    ccall((:kwxApp_SetTopWindow, libkwxFFI), Cvoid, (Ptr{Cvoid},), window)
end

function kwxapp_setexitonframedelete(flag::Bool)
    ccall((:kwxApp_SetExitOnFrameDelete, libkwxFFI), Cint, (Cint,), Cint(flag))
end

function kwxapp_initallimagehandlers()
    ccall((:kwxApp_InitAllImageHandlers, libkwxFFI), Cvoid, ())
end

# ── Application entry point ──────────────────────────────────────
"""
    run_app(setup::Function; app_name::String="wxApp")

Initialize wxWidgets, call `setup()` (where the windows are created), then
enter the event loop.  `run_app` owns initialisation, the loop, and shutdown;
never call the loop functions yourself.
"""
function run_app(setup::Function; app_name::String="wxApp")
    result = kwxapp_initialize()
    result == 0 && error("Failed to initialize wxWidgets")

    kwxapp_setappname(app_name)
    kwxapp_initallimagehandlers()

    try
        setup()
        return kwxapp_mainloop()
    finally
        kwxapp_shutdown()
    end
end

"""
    exit_app()

Signal the event loop to exit.
"""
exit_app() = kwxapp_exit()

"""
    set_top_window(window)

Set the top-level window.  The event loop exits when this window closes.
"""
function set_top_window(window)
    kwxapp_settopwindow(window.ptr)
end

"""
    set_exit_on_frame_delete(flag::Bool)

Control whether the app exits when the top window is deleted.  Default is true.
"""
set_exit_on_frame_delete(flag::Bool) = kwxapp_setexitonframedelete(flag)

)JL";

void JuliaEmitter::GenerateAppFile(const fs::path& app_dir)
{
    if (!EnsureDirectory(app_dir))
    {
        return;
    }

    const fs::path path = app_dir / "wx_app_gen.jl";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer, "#");
    writer << kJuliaAppLifecycle;
}

// The one declaration prefix a Julia module-level function uses.  Four leading spaces: the
// inner constructors of the guarded `mutable struct wxString` are indented one level deeper and
// are therefore not candidates, and a nested block's helper is never mistaken for a top-level
// function.
static constexpr std::array<std::string_view, 1> kJuliaLayerPrefixes = { "    function " };

// One row per function wx_app_gen.jl declares, in emission order.  The two one-line aliases
// (`exit_app()` and `set_exit_on_frame_delete(...)`) are anchored on their whole emitted form
// rather than on `function `, which is all EndFile needs to resolve them to a line.
static const std::array<LayerFunctionSpec, 12> kJuliaAppLayer = { {
    { .name = "kwxapp_initialize",
      .params = {},
      .ret = "nothing",
      .anchor = "function kwxapp_initialize()" },
    { .name = "kwxapp_mainloop",
      .params = {},
      .ret = "nothing",
      .anchor = "function kwxapp_mainloop()" },
    { .name = "kwxapp_exit", .params = {}, .ret = "nothing", .anchor = "function kwxapp_exit()" },
    { .name = "kwxapp_shutdown",
      .params = {},
      .ret = "nothing",
      .anchor = "function kwxapp_shutdown()" },
    { .name = "kwxapp_setappname",
      .params = { "name::String" },
      .ret = "nothing",
      .anchor = "function kwxapp_setappname(name::String)" },
    { .name = "kwxapp_settopwindow",
      .params = { "window::Ptr{Cvoid}" },
      .ret = "nothing",
      .anchor = "function kwxapp_settopwindow(window::Ptr{Cvoid})" },
    { .name = "kwxapp_setexitonframedelete",
      .params = { "flag::Bool" },
      .ret = "nothing",
      .anchor = "function kwxapp_setexitonframedelete(flag::Bool)" },
    { .name = "kwxapp_initallimagehandlers",
      .params = {},
      .ret = "nothing",
      .anchor = "function kwxapp_initallimagehandlers()" },
    { .name = "run_app",
      .params = { "setup::Function" },
      .ret = "nothing",
      .summary = "Initialize wxWidgets, call `setup()` (where the windows are created), then",
      .anchor = "function run_app(setup::Function; app_name::String=\"wxApp\")" },
    { .name = "exit_app",
      .params = {},
      .ret = "nothing",
      .summary = "Signal the event loop to exit.",
      .anchor = "exit_app() =" },
    { .name = "set_top_window",
      .params = { "window" },
      .ret = "nothing",
      .summary = "Set the top-level window.  The event loop exits when this window closes.",
      .anchor = "function set_top_window(window)" },
    { .name = "set_exit_on_frame_delete",
      .params = { "flag::Bool" },
      .ret = "nothing",
      .summary = "Control whether the app exits when the top window is deleted.  Default is true.",
      .anchor = "set_exit_on_frame_delete(flag::Bool) =" },
} };

void JuliaEmitter::RecordSurfaceAppLayer() const
{
    SurfaceRecorder* const recorder = surface_recorder();
    if (recorder == nullptr)
    {
        return;
    }

    std::ostringstream buffer;
    WriteGeneratedAppHeader(buffer, "#");
    buffer << kJuliaAppLifecycle;
    const std::string text = buffer.str();

    recorder->BeginFile("wx_app_gen.jl");
    recorder->SetAppGroup("wx/wx_app_gen.jl",
                          { "App output: written by generate-app, not by generate. "
                            "src/core/kwxapp.jl is repo-side and not kwxgen output." });
    std::ignore = CheckLayerTable(kJuliaAppLayer, text, kJuliaLayerPrefixes, "wx/wx_app_gen.jl");
    for (const LayerFunctionSpec& row: kJuliaAppLayer)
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
    recorder->AddAppFile("wx/wx_app_gen.jl");
    recorder->AddAppFile("wx/wx_events_gen.jl");
}

// The generation sequence without the summary line, so VerifyUiDescriptor can rebuild the tree
// from the model the descriptor was built from.
void JuliaEmitter::GenerateInto(const ParsedFFI& parsed_ffi, const fs::path& outDir,
                                SurfaceRecorder* recorder)
{
    if (!EnsureDirectory(outDir))
    {
        return;
    }

    s_polymorphic_bases = ComputePolymorphicBases(parsed_ffi);
    s_parent_map = parsed_ffi.parent_map;
    s_idiomatic_exports.clear();
    s_union_positions.clear();

    GenerateEvents(parsed_ffi, outDir, recorder);
    GenerateKeys(parsed_ffi, outDir, recorder);
    GenerateConstants(parsed_ffi, outDir, recorder);
    GenerateClasses(parsed_ffi, outDir);  // raw ccall layer (KwxFFI module)
    GenerateFreeFunctions(parsed_ffi, outDir);
    GenerateModule(outDir, parsed_ffi.lib_name);
    GenerateTypePreamble(parsed_ffi, outDir);                // abstract roots + _wx_wrap
    GenerateStringRuntime(outDir, recorder);                 // wxString + C string helpers
    GenerateIdiomaticStructs(parsed_ffi, outDir);            // every wrapper struct, ahead of use
    GenerateIdiomaticClasses(parsed_ffi, outDir, recorder);  // idiomatic Julia wrappers
    GenerateIdiomaticFreeFunctions(parsed_ffi, outDir, recorder);  // idiomatic top-level wrappers
    GenerateIdiomaticExports(outDir);  // export lines for everything above
}

// -------------------------------------------------------------------------
// types_gen.jl — abstract roots and the class-return wrapper
// -------------------------------------------------------------------------

// The same policy list JuliaAbstractParent() uses.  Emitting the roots here means the
// idiomatic tree no longer depends on a hand-written core/types.jl.
void JuliaEmitter::GenerateTypePreamble(const ParsedFFI& parsed_ffi, const fs::path& outDir)
{
    const fs::path path = outDir / "types_gen.jl";
    ConditionalFileWriter output(path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(output, "#");

    // Guarded so a consumer that already includes core/types.jl (or includes this file twice)
    // does not hit "invalid redefinition of constant".
    output << "if !@isdefined(wxObject)\n";
    output << "    abstract type wxObject end\n";
    output << "    abstract type wxEvtHandler <: wxObject end\n";
    output << "    abstract type wxWindow <: wxEvtHandler end\n";
    output << "    abstract type wxControl <: wxWindow end\n";
    output << "    abstract type wxNonOwnedWindow <: wxWindow end\n";
    output << "    abstract type wxTopLevelWindow <: wxNonOwnedWindow end\n";
    output << "    abstract type wxSizer <: wxObject end\n";
    output << "    abstract type wxEvent <: wxObject end\n";
    // Inside the guard: at top level a second include redefined this method (see the note below).
    output << "    wxEvent(ptr::Ptr{Cvoid}) = wxEventRef(ptr)\n";
    output << "end\n\n";

    // A method whose declared return is an abstract root cannot build a wrapper, so it returns a
    // per-root reference type that subtypes the root: a receiver typed `obj::wxWindow` and a
    // parameter typed `Union{wxSizer, Nothing}` accept the ref unchanged.  These pointers are
    // borrowed, exactly like the ones _wx_wrap receives with owned = false, so no finalizer.
    for (const JuliaRootRef& root_ref: kRootRefs)
    {
        output << "if !@isdefined(" << root_ref.ref_type << ")\n";
        output << "    mutable struct " << root_ref.ref_type << " <: " << root_ref.root << "\n";
        output << "        ptr::Ptr{Cvoid}\n";
        if (root_ref.window_derived)
        {
            output << "        children::Vector{Any}\n";
            output << "        closures::Vector{Any}\n";
        }
        output << "    end\n";
        output << "end\n\n";
    }

    output << "if !@isdefined(_wx_ref)\n";
    for (const JuliaRootRef& root_ref: kRootRefs)
    {
        output << "    function _wx_ref(::Type{" << root_ref.root << "}, ptr::Ptr{Cvoid})\n";
        output << "        ptr == C_NULL && return nothing\n";
        if (root_ref.window_derived)
        {
            output << "        return " << root_ref.ref_type << "(ptr, Any[], Any[])\n";
        }
        else
        {
            output << "        return " << root_ref.ref_type << "(ptr)\n";
        }
        output << "    end\n\n";
    }
    output << "end\n\n";

    // Compatibility: JuliaReturnExpr still converts a TClass(wxEvent) return with wxEvent(call),
    // and the documented consumer pattern is wxEvent(ptr), so that carrier method must exist.  It
    // is emitted inside the `if !@isdefined(wxObject)` guard above: at top level a second include
    // of this file (a package that includes types_gen.jl itself and then wx_idiomatic_gen.jl,
    // which includes it again) redefined the method, and Julia refuses method overwriting during
    // module precompilation.

    // One abstract dispatch base per class that is an ancestor of another wrapped class, in
    // dependency order.  Declared outside the wxObject guard and guarded individually so a
    // consumer that pre-defines the roots still gets a consistent chain.
    if (!s_polymorphic_bases.empty())
    {
        std::vector<std::string> base_classes;
        base_classes.reserve(s_polymorphic_bases.size());
        for (const auto& entry: s_polymorphic_bases)
        {
            base_classes.push_back(entry.first);
        }
        std::sort(base_classes.begin(), base_classes.end());

        std::unordered_set<std::string> emitted_bases;
        for (const std::string& class_name: base_classes)
        {
            EmitJuliaAbstractBase(output, class_name, parsed_ffi.parent_map, emitted_bases);
        }
        output << "\n";
    }

    // A borrowed class pointer never gets a finalizer; only a caller-owned (TClassOwned)
    // pointer may.  A type with no destructor binding simply stays unfinalized.
    output << "if !@isdefined(_wx_wrap)\n";
    output << "    function _wx_attach_finalizer(obj, owned::Bool)\n";
    output << "        if owned && hasmethod(Base.delete!, Tuple{typeof(obj)})\n";
    output << "            finalizer(o -> (o.ptr == C_NULL || Base.delete!(o); nothing), obj)\n";
    output << "        end\n";
    output << "        return obj\n";
    output << "    end\n\n";
    output << "    function _wx_wrap(::Type{T}, ptr::Ptr{Cvoid}; owned::Bool = false) where {T}\n";
    output << "        return _wx_attach_finalizer(T(ptr), owned)\n";
    output << "    end\n\n";
    output << "    function _wx_wrap(::Type{T}, ptr::Ptr{Cvoid}; owned::Bool = false) where {T <: "
              "wxWindow}\n";
    output << "        return _wx_attach_finalizer(T(ptr, Any[], Any[]), owned)\n";
    output << "    end\n";
    output << "end\n";

    std::println(stderr, "  types_gen.jl:        type preamble");
}

// -------------------------------------------------------------------------
// wxstring_gen.jl — wxString lifecycle and free-standing C string helpers
// -------------------------------------------------------------------------

// One row per function wxstring_gen.jl declares.  The anchor is the exact leading text of the
// declaration in the emitted module, which is what CheckLayerTable claims and what EndFile
// resolves to a 1-based line.
static const std::array<LayerFunctionSpec, 7> kJuliaHelpersLayer = { {
    { .name = "wxString",
      .params = { "s::AbstractString" },
      .ret = "wxString",
      .summary = "construct a wxString from a Julia string (allocates; finalizer frees it)",
      .anchor = "    function wxString(s::AbstractString)" },
    { .name = "wxString",
      .params = { "ptr::Ptr{Cvoid}", "own::Bool = false" },
      .ret = "wxString",
      .summary = "wrap an existing wxString*; frees it only when own is true",
      .anchor = "    function wxString(ptr::Ptr{Cvoid}, own::Bool = false)" },
    { .name = "Base.delete!",
      .params = { "ws::wxString" },
      .ret = "nothing",
      .summary = "release the wxString and clear its pointer",
      .anchor = "    function Base.delete!(ws::wxString)" },
    { .name = "Base.String",
      .params = { "ws::wxString" },
      .ret = "String",
      .summary = "copy the wxString's UTF-8 text into a Julia String",
      .anchor = "    function Base.String(ws::wxString)" },
    { .name = "_wx_take_cstring",
      .params = { "ptr::Ptr{Cchar}" },
      .ret = "String",
      .summary = "copy a caller-owned UTF-8 C string, then free it with wxCFree",
      .anchor = "    function _wx_take_cstring(ptr::Ptr{Cchar})" },
    { .name = "_wx_borrow_cstring",
      .params = { "ptr::Ptr{Cchar}" },
      .ret = "String",
      .summary = "copy a borrowed UTF-8 C string; the buffer is never freed",
      .anchor = "    function _wx_borrow_cstring(ptr::Ptr{Cchar})" },
    { .name = "_wx_take_wxstring",
      .params = { "ptr::Ptr{Cvoid}" },
      .ret = "String",
      .summary = "copy a caller-owned wxString* into a String, then delete it",
      .anchor = "    function _wx_take_wxstring(ptr::Ptr{Cvoid})" },
} };

// Ported from the consumer's core/strings.jl, which was correct apart from relying on a
// hand-written file.  TString parameters never need this type; only TClass(wxString)
// parameters and TClass(wxString) returns do.
void JuliaEmitter::GenerateStringRuntime(const fs::path& outDir, SurfaceRecorder* recorder)
{
    const fs::path path = outDir / "wxstring_gen.jl";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    // The text is buffered so the same bytes reach the file and the manifest recorder.
    std::ostringstream buffer;
    std::ostream& output = buffer;

    WriteGeneratedHeader(output, "#");

    output << "if !@isdefined(wxString)\n";
    output << "    mutable struct wxString\n";
    output << "        ptr::Ptr{Cvoid}\n\n";
    output << "        function wxString(s::AbstractString)\n";
    output << "            ptr = GC.@preserve s "
              "KwxFFI.wxString_CreateUTF8(Base.unsafe_convert(Cstring, s))\n";
    output << "            obj = new(ptr)\n";
    output << "            finalizer(Base.delete!, obj)\n";
    output << "            return obj\n";
    output << "        end\n\n";
    output << "        function wxString(ptr::Ptr{Cvoid}, own::Bool = false)\n";
    output << "            obj = new(ptr)\n";
    output << "            own && finalizer(Base.delete!, obj)\n";
    output << "            return obj\n";
    output << "        end\n";
    output << "    end\n\n";
    output << "    function Base.delete!(ws::wxString)\n";
    output << "        if ws.ptr != C_NULL\n";
    output << "            KwxFFI.wxString_Delete(ws.ptr)\n";
    output << "            ws.ptr = C_NULL\n";
    output << "        end\n";
    output << "        return nothing\n";
    output << "    end\n\n";
    output << "    function Base.String(ws::wxString)\n";
    output << "        ws.ptr == C_NULL && return \"\"\n";
    output << "        buf = KwxFFI.kwxUtf8Buffer_Create(ws.ptr)\n";
    output << "        buf == C_NULL && return \"\"\n";
    output << "        try\n";
    output << "            return unsafe_string(KwxFFI.kwxUtf8Buffer_Data(buf))\n";
    output << "        finally\n";
    output << "            KwxFFI.kwxUtf8Buffer_Delete(buf)\n";
    output << "        end\n";
    output << "    end\n\n";
    output << "    Base.convert(::Type{wxString}, s::AbstractString) = wxString(s)\n";
    output << "    Base.convert(::Type{String}, ws::wxString) = String(ws)\n";
    output << "end\n\n";

    // TString returns are the strdup'ed byte buffer owned by the caller.  The buffer is freed
    // by the library's own wxCFree, not Libc.free: on Windows the DLL and Julia use different
    // C runtimes, and freeing across them corrupts the heap.
    output << "if !@isdefined(_wx_take_cstring)\n";
    output << "    function _wx_take_cstring(ptr::Ptr{Cchar})\n";
    output << "        ptr == C_NULL && return \"\"\n";
    output << "        try\n";
    output << "            return unsafe_string(ptr)\n";
    output << "        finally\n";
    output << "            KwxFFI.wxCFree(Ptr{Cvoid}(ptr))\n";
    output << "        end\n";
    output << "    end\n";
    output << "end\n\n";

    // A borrowed TString return (see IsBorrowedCStringReturn) points into memory the caller does
    // not own -- an argument it passed in, or a buffer owned by another object -- so the bytes
    // are copied and the pointer is never released.
    output << "if !@isdefined(_wx_borrow_cstring)\n";
    output << "    function _wx_borrow_cstring(ptr::Ptr{Cchar})\n";
    output << "        ptr == C_NULL && return \"\"\n";
    output << "        return unsafe_string(ptr)\n";
    output << "    end\n";
    output << "end\n\n";

    // TClass(wxString) returns a refcounted object that the caller must delete.
    output << "if !@isdefined(_wx_take_wxstring)\n";
    output << "    function _wx_take_wxstring(ptr::Ptr{Cvoid})\n";
    output << "        ptr == C_NULL && return \"\"\n";
    output << "        ws = wxString(ptr, false)\n";
    output << "        try\n";
    output << "            return String(ws)\n";
    output << "        finally\n";
    output << "            Base.delete!(ws)\n";
    output << "        end\n";
    output << "    end\n";
    output << "end\n";

    const std::string text = buffer.str();
    writer << text;

    if (recorder != nullptr)
    {
        recorder->BeginFile("wxstring_gen.jl");
        recorder->SetHelperGroup("wx/wxstring_gen.jl",
                                 { "src/core/kwxapp.jl and src/WxWidgets.jl are repo-side; they "
                                   "are not kwxgen output." });
        std::ignore =
            CheckLayerTable(kJuliaHelpersLayer, text, kJuliaLayerPrefixes, "wx/wxstring_gen.jl");
        for (const LayerFunctionSpec& row: kJuliaHelpersLayer)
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

    std::println(stderr, "  wxstring_gen.jl:     wxString runtime");
}

// -------------------------------------------------------------------------
// Verify
// -------------------------------------------------------------------------

// True when a `julia` executable answers on PATH.  The parse check is optional: a consumer
// that builds bindings without a Julia toolchain still gets the static checks below.
[[nodiscard]] static bool JuliaInterpreterAvailable()
{
#if defined(_WIN32)
    return std::system("julia --version > NUL 2>&1") == 0;
#else
    return std::system("julia --version > /dev/null 2>&1") == 0;
#endif
}

// Quote one command-line argument for the shell that std::system() actually uses.
// POSIX /bin/sh: single quotes make `$(...)`, backticks and backslashes expand to nothing, and
// an embedded quote is wrapped in the close/escape/reopen sequence.
// Windows: std::system() routes through cmd.exe, which does not recognise single quotes at all
// -- they reach the child process as literal characters and the argument never matches a file.
// cmd.exe needs double quotes, with an embedded double quote doubled so it cannot terminate the
// quoted run early.  Both arguments of the parse-check command go through this one helper, so a
// path containing a space stays a single argument on either platform.
[[nodiscard]] static std::string QuoteForShell(const std::string& text)
{
#if defined(_WIN32)
    std::string quoted = "\"";
    for (const char character: text)
    {
        if (character == '"')
        {
            quoted += "\"\"";
        }
        else
        {
            quoted += character;
        }
    }
    quoted += '"';
    return quoted;
#else
    std::string quoted = "'";
    for (const char character: text)
    {
        if (character == '\'')
        {
            quoted += "'\\''";
        }
        else
        {
            quoted += character;
        }
    }
    quoted += "'";
    return quoted;
#endif
}

[[nodiscard]] static std::string TrimEdges(const std::string& text)
{
    const std::size_t first = text.find_first_not_of(" \t\r");
    if (first == std::string::npos)
    {
        return {};
    }
    const std::size_t last = text.find_last_not_of(" \t\r");
    return text.substr(first, last - first + 1);
}

// Julia dispatch signature of a "function ..." line: the name plus parameter types only,
// so two declarations that differ only in parameter names compare equal.
[[nodiscard]] static std::string DeclarationSignature(const std::string& line)
{
    const std::size_t open = line.find('(');
    if (open == std::string::npos)
    {
        return TrimEdges(line);
    }
    std::string signature = TrimEdges(line.substr(0, open)) + "(";
    std::string params = line.substr(open + 1);
    const std::size_t close = params.rfind(')');
    if (close != std::string::npos)
    {
        params = params.substr(0, close);
    }

    bool first = true;
    std::size_t start = 0;
    int depth = 0;
    for (std::size_t index = 0; index <= params.size(); ++index)
    {
        if (index < params.size())
        {
            const char character = params[index];
            if (character == '{' || character == '(' || character == '[')
            {
                ++depth;
            }
            else if (character == '}' || character == ')' || character == ']')
            {
                --depth;
            }
            if (character != ',' || depth != 0)
            {
                continue;
            }
        }

        std::string decl = TrimEdges(params.substr(start, index - start));
        start = index + 1;
        const std::size_t separator = decl.find("::");
        if (separator != std::string::npos)
        {
            decl = TrimEdges(decl.substr(separator + 2));
        }
        if (!first)
        {
            signature += ", ";
        }
        signature += decl;
        first = false;
    }
    return signature + ")";
}

VerifyResult JuliaEmitter::Verify(const ParsedFFI& parsed_ffi, const fs::path& directory)
{
    std::ignore = parsed_ffi;
    VerifyResult result;

    if (!fs::is_directory(directory))
    {
        result.success = false;
        result.messages.push_back("Julia verify: '" + directory.string() + "' is not a directory");
        return result;
    }

    std::vector<fs::path> generated_files;
    for (const auto& entry: fs::directory_iterator(directory))
    {
        if (!entry.is_regular_file())
        {
            continue;
        }
        const std::string file_name = entry.path().filename().string();
        if (file_name.ends_with("_gen.jl"))
        {
            generated_files.push_back(entry.path());
        }
    }
    std::ranges::sort(generated_files);

    // One module can span several files (`classes_gen.jl` and `freefuncs_gen.jl` share `KwxFFI`;
    // every idiomatic file shares the consumer module), so the duplicate map is keyed by owning
    // module and hoisted out of the per-file loop.  A signature repeated across two files of the
    // same module is the same method overwrite as one repeated inside a single file.
    struct JuliaSignatureClaim
    {
        std::string file;
        std::size_t line { 0 };
    };
    std::unordered_map<std::string, JuliaSignatureClaim> signatures;
    const auto owning_module = [](const std::string& file_name) -> std::string
    {
        if (file_name == "classes_gen.jl" || file_name == "freefuncs_gen.jl" ||
            file_name == "events_gen.jl" || file_name == "keys_gen.jl" ||
            file_name == "constants_gen.jl")
        {
            return "KwxFFI";
        }
        return "Idiomatic";
    };

    for (const fs::path& file_path: generated_files)
    {
        std::ifstream input(file_path);
        if (!input.is_open())
        {
            result.success = false;
            result.messages.push_back("Julia verify: cannot read " + file_path.string());
            continue;
        }

        const std::string file_name = file_path.filename().string();
        const std::string module_name = owning_module(file_name);
        std::string line;
        std::size_t line_number = 0;
        while (std::getline(input, line))
        {
            ++line_number;
            if (!line.starts_with("function"))
            {
                continue;
            }
            if (line.starts_with("function ("))
            {
                // "function (obj::T)" — a definition whose value is discarded and which
                // defines no method (lang_julia.cpp's inverted guard produced 9,000 of these).
                result.success = false;
                result.messages.push_back(file_name + ":" + std::to_string(line_number) +
                                          ": anonymous method definition");
                continue;
            }
            const std::string signature = DeclarationSignature(line);
            const std::string claim_key = module_name + "::" + signature;
            const auto [existing, was_inserted] =
                signatures.try_emplace(claim_key, JuliaSignatureClaim { file_name, line_number });
            if (!was_inserted)
            {
                result.success = false;
                result.messages.push_back(file_name + ":" + std::to_string(line_number) +
                                          ": duplicate signature '" + signature + "' in module " +
                                          module_name + " (first at " + existing->second.file +
                                          ":" + std::to_string(existing->second.line) + ")");
            }
        }
    }

    if (!JuliaInterpreterAvailable())
    {
        result.messages.emplace_back(
            "Julia parse check skipped: 'julia' not found on PATH (static checks ran)");
        return result;
    }

    // Meta.parseall over every file catches syntax errors the static checks cannot see.  The
    // script lives outside the compared directory (or verify would report it as an extra file)
    // and takes the directory as ARGV[1] (so no path escaping inside a Julia literal).
    // A unique name per run so two concurrent verifies never overwrite each other's script.
    const std::chrono::steady_clock::rep verify_stamp =
        std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path script_path =
        fs::temp_directory_path() / ("kwxgen_julia_verify_" + std::to_string(verify_stamp) + ".jl");
    // Remove the temp script on every exit path, including a nonzero system() result and any
    // early return.
    struct ScopedScriptCleanup
    {
        fs::path path;
        ~ScopedScriptCleanup()
        {
            std::error_code cleanup_error;
            std::ignore = fs::remove(path, cleanup_error);
        }
    };
    const ScopedScriptCleanup script_cleanup { script_path };
    {
        std::ofstream script(script_path, std::ios::binary | std::ios::trunc);
        if (!script.is_open())
        {
            result.success = false;
            result.messages.push_back("Julia verify: cannot create " + script_path.string());
            return result;
        }
        script << "failed = Ref(false)\n";
        script << "for f in readdir(ARGS[1]; join=true)\n";
        script << "    endswith(f, \".jl\") || continue\n";
        script << "    try\n";
        script << "        Meta.parseall(read(f, String))\n";
        script << "    catch err\n";
        script << "        println(stderr, \"parse error: \", f, \": \", err)\n";
        script << "        failed[] = true\n";
        script << "    end\n";
        script << "end\n";
        script << "exit(failed[] ? 1 : 0)\n";
    }

    const std::string command = "julia --startup-file=no " + QuoteForShell(script_path.string()) +
                                " " + QuoteForShell(directory.string());
    if (std::system(command.c_str()) != 0)
    {
        result.success = false;
        result.messages.push_back("Julia parse check failed (script: " + script_path.string() +
                                  ")");
    }

    return result;
}

// -------------------------------------------------------------------------
// Coverage report
// -------------------------------------------------------------------------

// Count the valid methods the backend emits for one class.  The idiomatic wrapper file writes
// one block per valid method, plus one per plain (non-constructor, non-destructor) method of
// each mixin the class consumes.  A kSkipStruct class skips its idiomatic struct, but a Create*
// factory is still wrapped and the raw ccall layer in classes_gen.jl declares every method, so
// each valid method counts here.
[[nodiscard]] static size_t CountJuliaEmittedMethods(const ClassInfo& class_info,
                                                     const ParsedFFI& parsed_ffi)
{
    size_t method_count = 0;
    for (const auto& func: class_info.methods)
    {
        if (IsValidFunction(func))
        {
            ++method_count;
        }
    }

    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        parsed_ffi.mixin_map.find(class_info.name);
    if (mixin_iter == parsed_ffi.mixin_map.end())
    {
        return method_count;
    }
    for (const std::string& mixin_name: mixin_iter->second)
    {
        if (kSkipClass.contains(mixin_name))
        {
            continue;  // its lifecycle lives in core/strings.jl
        }
        for (const auto& mixin_class: parsed_ffi.classes)
        {
            if (mixin_class.name != mixin_name)
            {
                continue;
            }
            for (const auto& func: mixin_class.methods)
            {
                if (!IsValidFunction(func) || func.is_constructor || IsJuliaTrueDestructor(func))
                {
                    continue;
                }
                ++method_count;
            }
            break;
        }
    }
    return method_count;
}

CoverageInfo JuliaEmitter::Coverage(const ParsedFFI& parsed_ffi) const
{
    CoverageInfo report;
    report.free_function_count = parsed_ffi.free_functions.size();
    report.event_count = parsed_ffi.events.size();
    report.key_count = parsed_ffi.keys.size();
    report.constant_count = parsed_ffi.constants.size();

    for (const std::string& skip_name: kSkipClass)
    {
        report.consumer_provided_classes.push_back(skip_name);
    }
    for (const std::string& skip_name: kSkipStruct)
    {
        report.consumer_provided_classes.push_back(skip_name);
    }

    // The same policy GenerateIdiomaticClasses() uses, so the report describes what is emitted.
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(parsed_ffi);

    for (const auto& class_entry: parsed_ffi.classes)
    {
        if (kSkipClass.contains(class_entry.name))
        {
            // core/strings.jl owns the wxString lifecycle, but the raw ccall layer in
            // classes_gen.jl still declares every method, so those methods do reach the
            // backend output and belong in the count.
            size_t raw_count = 0;
            for (const auto& func: class_entry.methods)
            {
                if (IsValidFunction(func))
                {
                    ++raw_count;
                }
            }
            if (raw_count != 0)
            {
                report.method_counts_by_class[class_entry.name] = raw_count;
            }
            continue;  // already reported as consumer-provided
        }
        if (!wrapped_classes.contains(class_entry.name))
        {
            report.skipped_classes.push_back(class_entry.name);
            continue;
        }

        report.wrapped_classes.push_back(class_entry.name);

        report.method_counts_by_class[class_entry.name] =
            CountJuliaEmittedMethods(class_entry, parsed_ffi);
    }

    std::ranges::sort(report.wrapped_classes);
    std::ranges::sort(report.consumer_provided_classes);
    std::ranges::sort(report.skipped_classes);
    return report;
}

// -------------------------------------------------------------------------
// events_gen.jl
// -------------------------------------------------------------------------

void JuliaEmitter::GenerateEvents(const ParsedFFI& parsed_ffi, const fs::path& outDir,
                                  SurfaceRecorder* recorder)
{
    const fs::path path = outDir / "events_gen.jl";
    ConditionalFileWriter output(path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(output, "#");
    if (recorder != nullptr)
    {
        recorder->BeginFile("events_gen.jl");
        recorder->SetGroupFile("events", "events_gen.jl");
    }

    std::vector<EventDecl> sorted = parsed_ffi.events;
    std::ranges::sort(sorted,
                      [](const EventDecl& lhs, const EventDecl& rhs)
                      {
                          return lhs.event_name < rhs.event_name;
                      });

    for (const auto& event: sorted)
    {
        output << event.event_name << "() = ccall((:" << event.export_name
               << ", libkwxFFI), Cint, ())\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = event.event_name;
            item.usage = event.event_name + "()";
            item.form = "function";
            item.type = "Cint";
            item.anchor = event.event_name + "() = ccall";
            recorder->AddEvent(std::move(item));
        }
        // Every docstring refers to the wxEVT_ spelling, but the export symbol only records
        // the un-prefixed name.  Emit the prefixed form as a deprecated alias.
        if (event.export_name.starts_with("exp_wx") && !event.event_name.starts_with("wx"))
        {
            output << "Base.@deprecate wx" << event.event_name << "() " << event.event_name
                   << "()\n";
        }
    }

    std::println(stderr, "  events_gen.jl:       {} events", parsed_ffi.events.size());
    if (recorder != nullptr)
    {
        recorder->EndFile(output.str());
    }
}

// -------------------------------------------------------------------------
// keys_gen.jl
// -------------------------------------------------------------------------

void JuliaEmitter::GenerateKeys(const ParsedFFI& parsed_ffi, const fs::path& outDir,
                                SurfaceRecorder* recorder)
{
    const fs::path path = outDir / "keys_gen.jl";
    ConditionalFileWriter output(path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(output, "#");
    if (recorder != nullptr)
    {
        recorder->BeginFile("keys_gen.jl");
        recorder->SetGroupFile("keys", "keys_gen.jl");
    }

    std::vector<KeyDecl> sorted = parsed_ffi.keys;
    std::ranges::sort(sorted,
                      [](const KeyDecl& lhs, const KeyDecl& rhs)
                      {
                          return lhs.key_name < rhs.key_name;
                      });

    for (const auto& key_item: sorted)
    {
        output << key_item.key_name << "() = ccall((:" << key_item.export_name
               << ", libkwxFFI), Cint, ())\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = key_item.key_name;
            item.usage = key_item.key_name + "()";
            item.form = "function";
            item.type = "Cint";
            item.anchor = key_item.key_name + "() = ccall";
            recorder->AddKey(std::move(item));
        }
    }

    std::println(stderr, "  keys_gen.jl:         {} keys", parsed_ffi.keys.size());
    if (recorder != nullptr)
    {
        recorder->EndFile(output.str());
    }
}

// -------------------------------------------------------------------------
// constants_gen.jl
// -------------------------------------------------------------------------

// Enumerated argument values with no C accessor of their own live in the shared
// ENUM_CONSTANTS table (lang_common.h), so every backend declares the same names and values.
void JuliaEmitter::GenerateConstants(const ParsedFFI& parsed_ffi, const fs::path& outDir,
                                     SurfaceRecorder* recorder)
{
    const fs::path path = outDir / "constants_gen.jl";
    ConditionalFileWriter output(path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(output, "#");
    if (recorder != nullptr)
    {
        recorder->BeginFile("constants_gen.jl");
        recorder->SetGroupFile("constants", "constants_gen.jl");
    }

    // This file is included inside `module KwxFFI` (see GenerateModule), where the idiomatic helper
    // `_wx_take_wxstring` from wxstring_gen.jl is NOT in scope: that one lives in the consumer's
    // parent module and needs the hand-written `wxString` wrapper type.  A constant accessor that
    // returns `wxString*` allocates a wxString the caller owns, so emit a module-local conversion
    // built only on accessors this module defines (freefuncs_gen.jl / classes_gen.jl are included
    // after this file and resolve at call time).
    output << "if !@isdefined(_wx_constant_wxstring)\n";
    output << "    function _wx_constant_wxstring(ptr::Ptr{Cvoid})\n";
    output << "        ptr == C_NULL && return \"\"\n";
    output << "        try\n";
    output << "            buf = kwxUtf8Buffer_Create(ptr)\n";
    output << "            buf == C_NULL && return \"\"\n";
    output << "            try\n";
    output << "                return unsafe_string(kwxUtf8Buffer_Data(buf))\n";
    output << "            finally\n";
    output << "                kwxUtf8Buffer_Delete(buf)\n";
    output << "            end\n";
    output << "        finally\n";
    output << "            wxString_Delete(ptr)\n";
    output << "        end\n";
    output << "    end\n";
    output << "end\n\n";

    std::vector<ConstantDecl> sorted = parsed_ffi.constants;
    std::ranges::sort(sorted,
                      [](const ConstantDecl& lhs, const ConstantDecl& rhs)
                      {
                          return lhs.export_name < rhs.export_name;
                      });

    for (const auto& constant: sorted)
    {
        if (constant.return_type == "wxString*")
        {
            // The C accessor allocates a wxString the caller owns, so take the string out of it
            // and release the allocation — same contract as every other wxString* result.  The
            // module-local helper is used, not `_wx_take_wxstring`: this file is included inside
            // `module KwxFFI`, where the parent module's helper is not in scope.
            output << constant.constant_name
                   << "() = _wx_constant_wxstring(ccall((:" << constant.export_name
                   << ", libkwxFFI), Ptr{Cvoid}, ()))\n";
            if (recorder != nullptr)
            {
                SurfaceItem item;
                item.name = constant.constant_name;
                item.usage = constant.constant_name + "()";
                item.form = "function";
                item.type = "String";
                item.anchor = constant.constant_name + "() = ";
                recorder->AddConstant(std::move(item));
            }
            continue;
        }

        const std::string retType =
            JuliaReturnType(constant.return_type, std::string(), constant.constant_name);
        if (retType == "Cint" && constant.return_type != "int" && constant.return_type != "TBool" &&
            constant.return_type != "TBoolInt" && constant.return_type != "TArrayLen" &&
            constant.return_type != "TByteStringLen" &&
            constant.return_type.find('*') == std::string::npos)
        {
            ReportDiagnostic(DiagnosticSeverity::warning,
                             constant.constant_name + ": unmapped constant return type '" +
                                 constant.return_type + "'; assuming Cint");
        }

        output << constant.constant_name << "() = ccall((:" << constant.export_name
               << ", libkwxFFI), " << retType << ", ())\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = constant.constant_name;
            item.usage = constant.constant_name + "()";
            item.form = "function";
            item.type = retType;
            item.anchor = constant.constant_name + "() = ";
            const std::unordered_map<std::string, long long>::const_iterator value_iter =
                parsed_ffi.constant_values.find(constant.constant_name);
            if (value_iter != parsed_ffi.constant_values.end())
            {
                item.value = value_iter->second;
            }
            recorder->AddConstant(std::move(item));
        }
    }

    // Enumerated argument values with no C accessor of their own.  Emitted as `const` rather than
    // a zero-argument function so the text never implies an FFI call that does not exist.
    for (const EnumConstant& enum_constant: CollectEnumConstants(parsed_ffi))
    {
        const std::string enum_name(enum_constant.name);
        output << "\nconst " << enum_name << " = " << enum_constant.value << "\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = enum_name;
            item.usage = enum_name;
            item.form = "const";
            item.type = "Int";
            item.value = enum_constant.value;
            item.anchor = "const " + enum_name + " =";
            recorder->AddConstant(std::move(item));
        }
    }

    std::println(stderr, "  constants_gen.jl:    {} constants", parsed_ffi.constants.size());
    if (recorder != nullptr)
    {
        recorder->EndFile(output.str());
    }
}

void JuliaEmitter::GenerateClasses(const ParsedFFI& parsed_ffi, const fs::path& outDir)
{
    const fs::path path = outDir / "classes_gen.jl";
    ConditionalFileWriter output(path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(output, "#");

    size_t methodCount = 0;
    size_t skippedCount = 0;

    for (const auto& class_entry: parsed_ffi.classes)
    {
        if (class_entry.methods.empty())
        {
            continue;
        }

        output << "# " << class_entry.name << "\n";

        for (const auto& func: class_entry.methods)
        {
            if (!IsValidFunction(func))
            {
                ++skippedCount;
                continue;
            }
            EmitFunctionWrapper(output, func);
            ++methodCount;
        }

        output << "\n";
    }

    std::print(stderr, "  classes_gen.jl:      {} methods", methodCount);
    if (skippedCount > 0)
    {
        std::print(stderr, " ({} skipped)", skippedCount);
    }
    std::println(stderr, "");
}

// -------------------------------------------------------------------------
// freefuncs_gen.jl
// -------------------------------------------------------------------------

void JuliaEmitter::GenerateFreeFunctions(const ParsedFFI& parsed_ffi, const fs::path& outDir)
{
    const fs::path path = outDir / "freefuncs_gen.jl";
    ConditionalFileWriter output(path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(output, "#");

    size_t count = 0;

    for (const auto& func: parsed_ffi.free_functions)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        EmitFunctionWrapper(output, func);
        ++count;
    }

    std::println(stderr, "  freefuncs_gen.jl:    {} free functions", count);
}

// -------------------------------------------------------------------------
// KwxFFI_gen.jl — Julia module that includes all generated files
// -------------------------------------------------------------------------

// Escape a value for inclusion inside a Julia double-quoted string literal.
[[nodiscard]] static std::string JuliaEscapeStringLiteral(const std::string& text)
{
    std::string escaped;
    escaped.reserve(text.size());
    for (const char character: text)
    {
        if (character == '\\' || character == '"')
        {
            escaped += '\\';
        }
        escaped += character;
    }
    return escaped;
}

void JuliaEmitter::GenerateModule(const fs::path& outDir, const std::string& libName)
{
    if (libName.empty())
    {
        ReportDiagnostic(DiagnosticSeverity::error,
                         "Julia module: lib_name is empty; cannot emit const libkwxFFI");
        return;
    }
    const fs::path path = outDir / "KwxFFI_gen.jl";
    ConditionalFileWriter output(path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(output, "#");
    output << "module KwxFFI\n\n";
    output << "const libkwxFFI = \"" << JuliaEscapeStringLiteral(libName) << "\"\n\n";
    output << "include(\"events_gen.jl\")\n";
    output << "include(\"keys_gen.jl\")\n";
    output << "include(\"constants_gen.jl\")\n";
    output << "include(\"classes_gen.jl\")\n";
    output << "include(\"freefuncs_gen.jl\")\n";
    output << "\nend # module KwxFFI\n";

    std::println(stderr, "  KwxFFI_gen.jl:       module definition");
}

// -------------------------------------------------------------------------
// GenerateIdiomaticClasses: per-class idiomatic Julia wrapper files
// + a master wx_idiomatic_gen.jl that includes them all.
// -------------------------------------------------------------------------

// The parsed class with this name, or nullptr.
[[nodiscard]] static const ClassInfo* JuliaFindClass(const ParsedFFI& parsed_ffi,
                                                     const std::string& class_name)
{
    for (const auto& class_info: parsed_ffi.classes)
    {
        if (class_info.name == class_name)
        {
            return &class_info;
        }
    }
    return nullptr;
}

// True when a Create* factory result is owned by C++ as soon as it is handed to its container,
// so the Julia wrapper must stay borrowed (no finalizer):
//   * wxClosure           -- wxEvtHandler_Bind()/Connect() wrap it in a wxCallback whose DecRef()
//                            deletes it together with the handler.
//   * any wxSizer subclass -- wxWindow::SetSizer() and wxSizer::AddSizer() delete it.
//   * wxMenu, wxMenuItem   -- wxMenuBar::Append() and wxMenu::Append() delete it.
//   * the grid hook helpers -- kwx_grid_extra.h:120-123 states the contract: "a renderer created
//                            by kwxGridCellRendererHook_Create is owned by the cell attribute or
//                            grid it is passed to, an editor by the grid, and a provider by the
//                            table".  kwxGridTable is the same bargain -- wxGrid_SetTable() takes
//                            the table (its takeOwnership argument) and the grid deletes it at
//                            teardown.  A finalizer on such a wrapper double-frees the object the
//                            grid/attribute/table already deletes; the hook objects are the only
//                            family where C++ takes ownership even though the class keeps a
//                            _Delete binding of its own (kwxGridTable::Delete) or inherits one
//                            through the wxObject root, so the hierarchy walk below cannot decide
//                            it -- the header contract is per symbol and is listed here.
// A finalizer on the wrapper freed an object its C++ owner also deletes, which crashed in
// wxObject_Delete (sizer, grid hook, grid table) and wxClosure::~wxClosure (closure) at shutdown.
[[nodiscard]] static bool JuliaIsCppOwnedFactory(const ParsedFFI& parsed_ffi,
                                                 const std::string& class_name)
{
    if (class_name == "wxClosure" || class_name == "wxMenu" || class_name == "wxMenuItem")
    {
        return true;
    }

    if (class_name == "kwxGridCellRendererHook" || class_name == "kwxGridCellAttrProviderHook" ||
        class_name == "kwxGridColumnHeaderRendererHook" ||
        class_name == "kwxGridCellActivatableEditorHook" || class_name == "kwxGridTable")
    {
        return true;
    }

    const ClassInfo* current = JuliaFindClass(parsed_ffi, class_name);
    for (int depth = 0; current != nullptr && depth < 64; ++depth)
    {
        if (current->name == "wxSizer")
        {
            return true;
        }
        if (current->parent.empty())
        {
            return false;
        }
        current = JuliaFindClass(parsed_ffi, current->parent);
    }
    return false;
}

// True when the curated surface flattened wxFoo's inheritance: both wxFoo and wxFooBase are wrapped
// classes declared with the same parent, although wxFoo really derives from wxFooBase.
[[nodiscard]] static bool
    JuliaIsFlattenedBase(const ParsedFFI& parsed_ffi, const std::string& class_name,
                         const std::string& base_name,
                         const std::unordered_set<std::string>& wrapped_classes)
{
    if (!wrapped_classes.contains(class_name) || !wrapped_classes.contains(base_name))
    {
        return false;
    }
    const std::unordered_map<std::string, std::string>::const_iterator class_parent =
        parsed_ffi.parent_map.find(class_name);
    const std::unordered_map<std::string, std::string>::const_iterator base_parent =
        parsed_ffi.parent_map.find(base_name);
    if (class_parent == parsed_ffi.parent_map.end() || base_parent == parsed_ffi.parent_map.end())
    {
        return false;
    }
    return class_parent->second == base_parent->second;
}

void JuliaEmitter::EmitIdiomaticClassFile(std::ostream& output, const ClassInfo& class_info,
                                          const ParsedFFI& parsed_ffi, SurfaceRecorder* recorder)
{
    WriteGeneratedHeader(output, "#");

    // Types with a generated struct: only those can be constructed by _wx_wrap().
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(parsed_ffi);
    // Julia dispatch signatures already written in this file, mapped to the C symbol and Julia
    // name that produced them.  A repeat must be skipped or renamed: method overwriting fails
    // precompilation.
    std::unordered_map<std::string, JuliaEmittedSignature> emitted_signatures;

    // kSkipStruct and the fixed abstract roots: skip the concrete struct, but STILL emit methods --
    // these types are declared abstractly in types_gen.jl, so the methods dispatch polymorphically.
    const bool skip_struct =
        kSkipStruct.contains(class_info.name) || kFixedAbstractRoots.contains(class_info.name);

    // The struct itself is emitted by GenerateIdiomaticStructs() into wx_structs_gen.jl, which the
    // master includes ahead of every class file: a method signature names the wrapper type of each
    // class-typed parameter, and Julia evaluates signature annotations at definition time, so the
    // struct must already exist when a file names it.  The C++ hierarchy cannot supply that order
    // (wxWindow and wxSizer name each other), so all structs are emitted first.
    if (!skip_struct)
    {
        // The struct's own default constructors already occupy these signatures.  A C
        // Create* factory that maps to the same shape (wxMemoryDC_CreateCompatible,
        // wxStyledTextCtrl_Create) would overwrite them, which fails precompilation, so the
        // guard makes such a factory fall back to its C symbol name.  A skipped struct has no
        // implicit constructor, so it seeds nothing and a factory keeps the class name.
        emitted_signatures.emplace(
            class_info.name + "(Ptr{Cvoid})",
            JuliaEmittedSignature { class_info.name + "(implicit struct constructor)",
                                    class_info.name });
        if (class_info.is_window_derived)
        {
            emitted_signatures.emplace(
                class_info.name + "(Ptr{Cvoid}, Vector{Any}, Vector{Any})",
                JuliaEmittedSignature { class_info.name + "(implicit struct constructor)",
                                        class_info.name });
        }
    }

    // ---------- constructors ----------
    // Emitted for a skipped struct as well: the C surface exports a Create* factory for wxControl
    // (and for every other root that declares one) and the object it returns is carried by the
    // class's root reference type, because there is no struct to build.
    for (const auto& func: class_info.methods)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        if (!func.is_constructor || func.has_self)
        {
            continue;  // skip factory methods (has_self) and non-constructors
        }

        // Build the idiomatic parameter list.
        std::string declaration;
        std::string type_signature;
        std::vector<std::vector<JuliaIdiomParam>> param_groups;
        std::string preserve_names;
        std::string parent_param_name;  // first window-derived class argument, if any
        bool has_post_calls = false;
        for (const auto& param: func.params)
        {
            if (param.macro_name == "TSelf")
            {
                continue;
            }
            std::vector<JuliaIdiomParam> group = ConvertToIdiomParams(param, wrapped_classes);
            if (parent_param_name.empty() && param.macro_name == "TClass" &&
                !param.macro_arg.empty() && !group.empty() && !group.front().decl.empty())
            {
                const ClassInfo* const parent_class = JuliaFindClass(parsed_ffi, param.macro_arg);
                if (parent_class != nullptr && parent_class->is_window_derived)
                {
                    const std::size_t separator = group.front().decl.find("::");
                    parent_param_name = separator == std::string::npos ?
                                            group.front().decl :
                                            group.front().decl.substr(0, separator);
                }
            }
            for (const auto& julia_param: group)
            {
                if (julia_param.decl.empty())
                {
                    continue;
                }
                if (!declaration.empty())
                {
                    declaration += ", ";
                    type_signature += ", ";
                }
                declaration += julia_param.decl;
                type_signature += JuliaParamType(julia_param.decl);
                if (!julia_param.post_call.empty())
                {
                    has_post_calls = true;
                }
                if (!julia_param.preserve.empty())
                {
                    preserve_names += " " + julia_param.preserve;
                }
            }
            param_groups.push_back(std::move(group));
        }

        // Two factories of this class naming different wrapper types at one position overlap
        // on Nothing, so the later one widens that position instead.
        if (WidenConflictingUnions(class_info.name, std::string(), param_groups))
        {
            declaration.clear();
            type_signature.clear();
            for (const auto& group: param_groups)
            {
                for (const auto& julia_param: group)
                {
                    if (julia_param.decl.empty())
                    {
                        continue;
                    }
                    if (!declaration.empty())
                    {
                        declaration += ", ";
                        type_signature += ", ";
                    }
                    declaration += julia_param.decl;
                    type_signature += JuliaParamType(julia_param.decl);
                }
            }
        }

        // Every factory is named ClassName(paramtypes...), so two genuinely different
        // factories collapse onto one signature: wxColour_CreateFromStock(int) and
        // wxColour_CreateFromUnsignedInt(unsigned) are both wxColour(::Integer).  A collision
        // therefore does not mean a duplicate, so the second factory is emitted under its C
        // symbol name and its binding is kept.
        std::string julia_name = class_info.name;
        const std::string signature = class_info.name + "(" + type_signature + ")";
        if (!emitted_signatures
                 .try_emplace(signature, JuliaEmittedSignature { CFuncName(func), julia_name })
                 .second)
        {
            // Only the emitted function name changes; the constructed struct type, the error
            // message and the wrapping still name the class.
            julia_name = CFuncName(func);
            const std::string fallback_signature = julia_name + "(" + type_signature + ")";
            if (!emitted_signatures
                     .try_emplace(fallback_signature,
                                  JuliaEmittedSignature { CFuncName(func), julia_name })
                     .second)
            {
                continue;
            }
            ++s_duplicate_tally.recovered_factories;
        }
        s_idiomatic_exports.insert(julia_name);

        // Constructor signature.
        output << "function " << julia_name << "(" << declaration << ")\n";
        if (recorder != nullptr)
        {
            SurfaceMethod ctor_record;
            ctor_record.name = julia_name;
            ctor_record.kind = "function";
            for (const auto& group: param_groups)
            {
                for (const auto& julia_param: group)
                {
                    if (!julia_param.decl.empty())
                    {
                        ctor_record.params.push_back(julia_param.decl);
                    }
                }
            }
            ctor_record.ret = class_info.name;
            // A skipped struct is carried by a borrowed root ref, a window is owned by its parent,
            // and a C++-owned factory (see JuliaIsCppOwnedFactory) is owned by its container.
            // Only a non-skipped, non-window factory object the emitter finalizes is owned by the
            // wrapper; the record must agree with the emitted `_wx_attach_finalizer` flag.
            ctor_record.owned = !skip_struct && !class_info.is_window_derived &&
                                !JuliaIsCppOwnedFactory(parsed_ffi, class_info.name);
            ctor_record.anchor = "function " + julia_name + "(";
            recorder->AddCtor(class_info.name, std::move(ctor_record));
        }

        // Pre-call statements.
        for (const auto& group: param_groups)
        {
            for (const auto& julia_param: group)
            {
                if (!julia_param.pre_call.empty())
                {
                    output << "    " << julia_param.pre_call << "\n";
                }
            }
        }

        // C call, with string/vector arguments preserved across it.
        std::string call = "KwxFFI." + CFuncName(func) + "(";
        bool first_arg = true;
        for (const auto& group: param_groups)
        {
            for (const auto& julia_param: group)
            {
                if (!julia_param.call_expr.empty())
                {
                    if (!first_arg)
                    {
                        call += ", ";
                    }
                    call += julia_param.call_expr;
                    first_arg = false;
                }
            }
        }
        call += ")";
        if (!preserve_names.empty())
        {
            call = "GC.@preserve" + preserve_names + " " + call;
        }

        // A wxString temporary must be released even when the call throws.
        if (has_post_calls)
        {
            output << "    ptr = try\n        " << call << "\n    finally\n";
            for (const auto& group: param_groups)
            {
                for (const auto& julia_param: group)
                {
                    if (!julia_param.post_call.empty())
                    {
                        output << "        " << julia_param.post_call << "\n";
                    }
                }
            }
            output << "    end\n";
        }
        else
        {
            output << "    ptr = " << call << "\n";
        }

        // Null check.
        output << "    ptr == C_NULL && error(\"Failed to create " << class_info.name << "\")\n";

        // A skipped struct has no concrete type to build, so the created object is carried by
        // its root reference type (every kSkipStruct class is also a kRootRefs root).  _wx_ref
        // is non-owning: the C++ object is destroyed by its owner -- a child window by its
        // parent -- never by a finalizer.
        if (skip_struct)
        {
            output << "    return _wx_ref(" << class_info.name << ", ptr)\n";
            output << "end\n\n";
            continue;
        }

        // Construct Julia object.  Construction routes through _wx_attach_finalizer so an owned
        // factory object is finalized.  A window is owned by its parent (owned = false), so it
        // gets no deleting finalizer and is instead rooted in the parent's children vector.
        if (class_info.is_window_derived)
        {
            output << "    obj = _wx_attach_finalizer(" << class_info.name
                   << "(ptr, Any[], Any[]), false)\n";
            if (!parent_param_name.empty())
            {
                // Root the child in the parent's children vector using the exact escaped name of
                // the window-derived argument, so a parent spelled anything but "parent" works.
                output << "    isnothing(" << parent_param_name << ") || push!("
                       << parent_param_name << ".children, obj)\n";
            }
        }
        else if (JuliaIsCppOwnedFactory(parsed_ffi, class_info.name))
        {
            // Borrowed: C++ owns it once it is attached (see JuliaIsCppOwnedFactory).
            output << "    obj = _wx_attach_finalizer(" << class_info.name << "(ptr), false)\n";
        }
        else
        {
            output << "    obj = _wx_attach_finalizer(" << class_info.name << "(ptr), true)\n";
        }
        output << "    return obj\n";
        output << "end\n\n";
    }

    // ---------- methods (emitted for ALL classes, including abstract types) ----------
    // A polymorphic base declares its own instance methods on its dispatch base so the structs
    // derived from that base inherit them.  Everything else (constructors, _wx_wrap, field
    // emission, mixin re-emission) keeps the concrete class name.
    std::string receiver_type = class_info.name;
    const std::unordered_map<std::string, std::string>::const_iterator base_iter =
        s_polymorphic_bases.find(class_info.name);
    if (base_iter != s_polymorphic_bases.end())
    {
        receiver_type = base_iter->second;
    }

    // ---------- mixin methods re-emitted through this class ----------
    // A consumer of a mixin (wxTextCtrl consumes wxTextEntry, wxListBox consumes
    // wxItemContainer) exposes the mixin's methods on itself, so the wrapper is emitted here
    // against the consumer's dispatch type.  It is written before the class's own methods so
    // that, when the class also declares a method with the same dispatch signature, the mixin's
    // wrapper claims it and the class's own wrapper is the duplicate that is dropped.
    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        parsed_ffi.mixin_map.find(class_info.name);
    if (mixin_iter != parsed_ffi.mixin_map.end())
    {
        for (const std::string& mixin_name: mixin_iter->second)
        {
            if (kSkipClass.contains(mixin_name))
            {
                continue;  // its lifecycle lives in core/strings.jl
            }
            for (const auto& mixin_class: parsed_ffi.classes)
            {
                if (mixin_class.name != mixin_name)
                {
                    continue;
                }
                const bool mixin_explicit_receiver = JuliaUsesExplicitReceiver(mixin_class);
                for (const auto& func: mixin_class.methods)
                {
                    if (!IsValidFunction(func) || func.is_constructor ||
                        IsJuliaTrueDestructor(func))
                    {
                        continue;
                    }
                    // A receiver-less function (static member of the mixin, e.g.
                    // wxPropertyGridInterface_RegisterAdditionalEditors) belongs to the mixin
                    // class, not to each consumer; re-emitting it here would define the same
                    // module-level method once per consumer and fail precompilation.
                    if (!func.has_self && !IsJuliaPseudoSelf(func))
                    {
                        continue;
                    }
                    std::ignore = EmitIdiomaticMethod(
                        output, func, receiver_type, mixin_explicit_receiver, wrapped_classes,
                        emitted_signatures, recorder, class_info.name);
                }
                break;
            }
        }
    }

    const bool explicit_receiver = JuliaUsesExplicitReceiver(class_info);
    for (const auto& func: class_info.methods)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        if (func.is_constructor && !func.has_self)
        {
            continue;  // true constructors already emitted (or skipped for abstract)
        }

        std::ignore =
            EmitIdiomaticMethod(output, func, receiver_type, explicit_receiver, wrapped_classes,
                                emitted_signatures, recorder, class_info.name);
    }

    // ---------- methods hidden by a flattened wxFoo/wxFooBase pair ----------
    // The curated C surface declares some wxWidgets base classes as siblings of their derived
    // class (wxStaticBitmap and wxStaticBitmapBase both derive from wxControl) instead of chaining
    // wxFoo : wxFooBase.  A Julia struct carries one supertype, so the derived class silently loses
    // every wxFooBase method: set_bitmap!(obj::wxStaticBitmap, ::wxBitmapBundle) was missing for
    // exactly that reason, even though wxStaticBitmapBase_SetBitmap takes a bundle.  Re-emit the
    // sibling's own instance methods against this class; EmitIdiomaticMethod drops every signature
    // this class already declares.  Class-typed arguments are non-nullable here: two nullable
    // class-typed overloads on overlapping receivers are ambiguous on a `nothing` argument, and the
    // union widener would otherwise degrade both of them to Ptr{Cvoid}.
    const std::string flattened_base_name = class_info.name + "Base";
    const ClassInfo* const flattened_base = JuliaFindClass(parsed_ffi, flattened_base_name);
    if (flattened_base != nullptr && !flattened_base->is_mixin &&
        JuliaIsFlattenedBase(parsed_ffi, class_info.name, flattened_base_name, wrapped_classes))
    {
        std::unordered_set<std::string> own_signatures;
        for (const auto& func: class_info.methods)
        {
            if (!IsValidFunction(func) || (func.is_constructor && !func.has_self))
            {
                continue;
            }
            own_signatures.insert(
                JuliaNormalizedSignature(func, explicit_receiver, wrapped_classes));
        }

        const bool base_explicit_receiver = JuliaUsesExplicitReceiver(*flattened_base);
        for (const auto& func: flattened_base->methods)
        {
            if (!IsValidFunction(func) || func.is_constructor || func.is_destructor)
            {
                continue;
            }
            // A receiver-less static helper belongs to the base class, not to each subclass.
            if (!func.has_self && !IsJuliaPseudoSelf(func))
            {
                continue;
            }
            // This class already dispatches the same call through its own wrapper.
            if (own_signatures.contains(
                    JuliaNormalizedSignature(func, base_explicit_receiver, wrapped_classes)))
            {
                continue;
            }
            std::ignore = EmitIdiomaticMethod(output, func, receiver_type, base_explicit_receiver,
                                              wrapped_classes, emitted_signatures, recorder,
                                              class_info.name, false);
        }
    }

    if (recorder != nullptr)
    {
        SurfaceClass class_record;
        class_record.name = class_info.name;
        class_record.file = JuliaClassFileName(class_info.name);
        const std::unordered_map<std::string, std::string>::const_iterator parent_iter =
            parsed_ffi.parent_map.find(class_info.name);
        if (parent_iter != parsed_ffi.parent_map.end())
        {
            class_record.parent = parent_iter->second;
        }
        if (class_info.is_mixin)
        {
            class_record.kind = "mixin";
        }
        for (const FunctionDecl& method: class_info.methods)
        {
            if (IsValidFunction(method) && method.is_destructor && IsJuliaTrueDestructor(method))
            {
                class_record.dispose = "Base.delete!";
                break;
            }
        }
        recorder->AddClass(std::move(class_record));
    }
}

// -------------------------------------------------------------------------
// Factory-handle classes: C++ templates the C surface exposes through free functions
// -------------------------------------------------------------------------

// wxFloatingPointValidator<T> is a class template, so kwxFFI declares no TClassDef for it.  The
// C surface publishes wxMakeFloatingPointValidator[WithPrecision], which hands back a bare
// void*, plus the wxFloatingPointValidator_Set*/Get* accessors that take that pointer.  Every
// other backend can pass the raw pointer along, but Julia needs a concrete type: the accessors
// must resolve as methods on it, and a parameter typed Union{wxValidatorBase, Nothing}
// (wxWindow::SetValidator) rejects an untyped Ptr{Cvoid}.  Each entry therefore gets a thin
// struct over the factory's pointer plus one method per <Class>_<Member> free function, derived
// by EmitJuliaFactoryHandleFile.  Add an entry here -- never a per-sample special case -- when
// another template-only class reaches the Julia surface that way.
struct JuliaFactoryHandle
{
    const char* class_name;  // wrapper type emitted into wx_structs_gen.jl
    const char* base_name;   // wxWidgets base class, for the dispatch supertype
};

static constexpr JuliaFactoryHandle kFactoryHandles[] = {
    { "wxFloatingPointValidator", "wxValidator" },
};

// A class the curated model already declares has a full TClassDef wrapper; the thin one must not
// shadow it, because two structs of one name fail to load.
[[nodiscard]] static bool JuliaFactoryHandleIsEmittable(const ParsedFFI& parsed_ffi,
                                                        const JuliaFactoryHandle& handle)
{
    return !kSkipClass.contains(handle.class_name) &&
           JuliaFindClass(parsed_ffi, handle.class_name) == nullptr;
}

// The dispatch supertype for a factory handle: the abstract base generated for its wxWidgets base
// (wxValidator -> wxValidatorBase), so the thin struct is accepted wherever that base is expected.
// A concrete struct cannot subtype another concrete struct, so a base with no dispatch base gets
// no supertype and the generated file still loads.
[[nodiscard]] static std::string JuliaFactoryHandleParent(const std::string& base_name)
{
    const std::unordered_map<std::string, std::string>::const_iterator iter =
        s_polymorphic_bases.find(base_name);
    return iter == s_polymorphic_bases.end() ? std::string() : iter->second;
}

// One generated mutable struct.  Emitted into wx_structs_gen.jl for every wrapped class with a
// concrete struct; a kSkipStruct class or a fixed abstract root is declared abstractly in
// types_gen.jl instead.
static void EmitIdiomaticStruct(std::ostream& output, const ClassInfo& class_info,
                                const ParsedFFI& parsed_ffi)
{
    // Determine Julia abstract parent by walking the parent_map.  A by-value handle keeps no
    // supertype when the walk would fall back to the wxObject root: kwxFFI declares no wxObject
    // base for it, so the root is a false supertype that hijacks Base.delete! dispatch.
    std::string abstract_parent = JuliaAbstractParent(class_info.name, parsed_ffi.parent_map);
    if (abstract_parent == "wxObject" && JuliaIsByValueHandle(class_info))
    {
        abstract_parent.clear();
    }

    if (abstract_parent.empty())
    {
        output << "mutable struct " << class_info.name << "\n";
    }
    else
    {
        output << "mutable struct " << class_info.name << " <: " << abstract_parent << "\n";
    }
    output << "    ptr::Ptr{Cvoid}\n";
    if (class_info.is_window_derived)
    {
        output << "    children::Vector{Any}\n";
        output << "    closures::Vector{Any}\n";
    }
    output << "end\n\n";
}

// The thin struct of a factory handle.  One field only: the wrapper carries the factory's pointer
// and never owns it -- wxWindow::SetValidator clones the validator and owns the clone, so a
// finalizer here would free a pointer the caller has already released.
static void EmitJuliaFactoryHandleStruct(std::ostream& output, const JuliaFactoryHandle& handle)
{
    const std::string parent = JuliaFactoryHandleParent(handle.base_name);
    output << "mutable struct " << handle.class_name;
    if (!parent.empty())
    {
        output << " <: " << parent;
    }
    output << "\n    ptr::Ptr{Cvoid}\nend\n\n";
}

// One factory-handle class file.  The struct's implicit constructor takes the factory's pointer
// unchanged (the C surface has no Create* factory to wrap), and every <Class>_<Member> free
// function becomes a method on that pointer.
static void EmitJuliaFactoryHandleFile(std::ostream& output, const JuliaFactoryHandle& handle,
                                       const ParsedFFI& parsed_ffi,
                                       const std::unordered_set<std::string>& wrapped_classes,
                                       SurfaceRecorder* recorder)
{
    WriteGeneratedHeader(output, "#");

    const std::string prefix = std::string(handle.class_name) + "_";
    std::unordered_map<std::string, JuliaEmittedSignature> emitted_signatures;
    for (const FunctionDecl& accessor: parsed_ffi.free_functions)
    {
        if (!IsValidFunction(accessor))
        {
            continue;
        }
        const std::string symbol = CFuncName(accessor);
        if (!symbol.starts_with(prefix) || accessor.params.empty() ||
            !IsJuliaOpaqueReceiverParam(accessor.params.front()))
        {
            // Not this class's accessor, or it does not name the handle first, so it is not an
            // instance method at all.
            continue;
        }
        // Re-present the accessor as an instance method: its leading void* is the receiver, which
        // becomes the TSelf the emitter already understands, so it is never forwarded as well.
        FunctionDecl method = accessor;
        method.class_name = handle.class_name;
        method.method_name = symbol.substr(prefix.size());
        method.c_func_name = symbol;
        method.has_self = true;
        method.is_constructor = false;
        method.is_destructor = false;
        method.params.erase(method.params.begin());
        method.params.insert(method.params.begin(),
                             Param { "TSelf(" + std::string(handle.class_name) + ")", "TSelf",
                                     handle.class_name, "pObject" });
        std::ignore = EmitIdiomaticMethod(output, method, handle.class_name, false, wrapped_classes,
                                          emitted_signatures, recorder, handle.class_name);
    }

    if (recorder != nullptr)
    {
        SurfaceClass class_record;
        class_record.name = handle.class_name;
        class_record.file = JuliaClassFileName(handle.class_name);
        class_record.parent = handle.base_name;
        recorder->AddClass(std::move(class_record));
    }
}

void JuliaEmitter::GenerateIdiomaticStructs(const ParsedFFI& parsed_ffi, const fs::path& outDir)
{
    const fs::path path = outDir / "wx_structs_gen.jl";
    ConditionalFileWriter output(path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(output, "#");

    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(parsed_ffi);
    size_t count = 0;
    for (const auto& class_entry: parsed_ffi.classes)
    {
        if (kSkipClass.contains(class_entry.name) || !wrapped_classes.contains(class_entry.name) ||
            kSkipStruct.contains(class_entry.name) ||
            kFixedAbstractRoots.contains(class_entry.name))
        {
            continue;
        }
        EmitIdiomaticStruct(output, class_entry, parsed_ffi);
        ++count;
    }

    // Template-only classes reached through factory free functions (see kFactoryHandles): a thin
    // struct over the factory's Ptr{Cvoid}, after the model classes so the file stays stable.
    for (const JuliaFactoryHandle& handle: kFactoryHandles)
    {
        if (!JuliaFactoryHandleIsEmittable(parsed_ffi, handle))
        {
            continue;
        }
        EmitJuliaFactoryHandleStruct(output, handle);
        ++count;
    }

    std::println(stderr, "  wx_structs_gen.jl:  {} structs", count);
}

void JuliaEmitter::GenerateIdiomaticClasses(const ParsedFFI& parsed_ffi, const fs::path& outDir,
                                            SurfaceRecorder* recorder)
{
    // Master include file that a package includes after the raw KwxFFI module.  types_gen.jl
    // is included here so the tree loads with no hand-written type preamble; its definitions
    // are guarded and tolerate a second include.
    const fs::path masterPath = outDir / "wx_idiomatic_gen.jl";
    ConditionalFileWriter master(masterPath);
    if (!master.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + masterPath.string());
        return;
    }
    master << "# Code generated by kwxgen. DO NOT EDIT.\n";
    master << "# Include this file from your module AFTER KwxFFI_gen.jl and wxstring_gen.jl.\n";
    master << "include(\"types_gen.jl\")\n";
    master << "include(\"wx_structs_gen.jl\")\n\n";

    size_t classCount = 0;
    size_t skippedCount = 0;
    size_t methodCount = 0;

    // The collision maps are per class file; these counters are reset per run so the aggregate
    // line reports only this generation.
    s_duplicate_tally = {};

    // kSkipClass: completely exclude from idiomatic generation.
    // Only utility types that have dedicated implementations (strings.jl) are excluded.
    // Abstract types (wxWindow, etc.) are included here but kSkipStruct prevents
    // struct generation; their methods are still emitted and dispatch polymorphically.
    //
    // The class set comes from the shared wrapper policy, so a zero-method direct wxEvent
    // subclass still gets a struct and an include line even though it contributes no methods.
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(parsed_ffi);

    for (const auto& class_entry: parsed_ffi.classes)
    {
        if (kSkipClass.contains(class_entry.name))
        {
            ++skippedCount;
            continue;
        }
        if (!wrapped_classes.contains(class_entry.name))
        {
            continue;
        }

        const std::string fileName = JuliaClassFileName(class_entry.name);
        const fs::path filePath = outDir / fileName;

        ConditionalFileWriter output(filePath);
        if (!output.is_open())
        {
            ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + filePath.string());
            continue;
        }
        ++classCount;
        if (!kSkipStruct.contains(class_entry.name))
        {
            s_idiomatic_exports.insert(class_entry.name);
        }

        if (recorder != nullptr)
        {
            recorder->BeginFile(fileName);
        }
        EmitIdiomaticClassFile(output, class_entry, parsed_ffi, recorder);
        if (recorder != nullptr)
        {
            recorder->EndFile(output.str());
        }

        for (const auto& func: class_entry.methods)
        {
            if (IsValidFunction(func))
            {
                ++methodCount;
            }
        }

        master << "include(\"" << fileName << "\")\n";
    }

    // Factory-handle classes get a class file of their own, included before the free functions it
    // derives its methods from (and before the export list either way).
    for (const JuliaFactoryHandle& handle: kFactoryHandles)
    {
        if (!JuliaFactoryHandleIsEmittable(parsed_ffi, handle))
        {
            continue;
        }
        const std::string handle_file_name = JuliaClassFileName(handle.class_name);
        const fs::path handle_path = outDir / handle_file_name;

        ConditionalFileWriter output(handle_path);
        if (!output.is_open())
        {
            ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + handle_path.string());
            continue;
        }
        ++classCount;
        s_idiomatic_exports.insert(handle.class_name);

        if (recorder != nullptr)
        {
            recorder->BeginFile(handle_file_name);
        }
        EmitJuliaFactoryHandleFile(output, handle, parsed_ffi, wrapped_classes, recorder);
        if (recorder != nullptr)
        {
            recorder->EndFile(output.str());
        }

        master << "include(\"" << handle_file_name << "\")\n";
    }
    master << "include(\"wx_freefuncs_gen.jl\")\n";
    // Last: `export` is only meaningful once every binding above exists.  This file is included
    // inside the consumer's module, so the exports reach `using WxWidgets` with no downstream
    // edit.
    master << "include(\"wx_exports_gen.jl\")\n";

    std::print(stderr, "  wx_idiomatic_gen.jl: {} classes, {} methods", classCount, methodCount);
    bool has_detail = false;
    const auto start_detail = [&has_detail]()
    {
        if (has_detail)
        {
            std::print(stderr, "; ");
            return;
        }
        std::print(stderr, " (");
        has_detail = true;
    };
    if (skippedCount > 0)
    {
        start_detail();
        std::print(stderr, "{} skipped", skippedCount);
    }
    if (s_duplicate_tally.inherent_mixin_duplicates > 0)
    {
        start_detail();
        std::print(stderr, "{} inherent mixin duplicates suppressed",
                   s_duplicate_tally.inherent_mixin_duplicates);
    }
    if (s_duplicate_tally.recovered_methods > 0)
    {
        start_detail();
        std::print(stderr, "{} method bindings recovered under their C names",
                   s_duplicate_tally.recovered_methods);
    }
    if (s_duplicate_tally.recovered_factories > 0)
    {
        start_detail();
        std::print(stderr, "{} factories emitted under their C names",
                   s_duplicate_tally.recovered_factories);
    }
    if (has_detail)
    {
        std::print(stderr, ")");
    }
    std::println(stderr, "");
}

void JuliaEmitter::GenerateIdiomaticFreeFunctions(const ParsedFFI& parsed_ffi,
                                                  const fs::path& outDir, SurfaceRecorder* recorder)
{
    const fs::path path = outDir / "wx_freefuncs_gen.jl";
    ConditionalFileWriter output(path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(output, "#");
    if (recorder != nullptr)
    {
        recorder->BeginFile("wx_freefuncs_gen.jl");
        recorder->SetFreeFile("wx_freefuncs_gen.jl");
    }

    // The same emitter the class files use: a free function has no receiver, so
    // JuliaDeriveMethodNaming keeps its C symbol name and no class-specific logic applies.
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(parsed_ffi);
    std::unordered_map<std::string, JuliaEmittedSignature> emitted_signatures;

    size_t count = 0;
    for (const auto& func: parsed_ffi.free_functions)
    {
        if (EmitIdiomaticMethod(output, func, "", false, wrapped_classes, emitted_signatures,
                                recorder, {}))
        {
            ++count;
        }
    }

    std::println(stderr, "  wx_freefuncs_gen.jl: {} free functions", count);
    if (recorder != nullptr)
    {
        recorder->EndFile(output.str());
    }
}

void JuliaEmitter::GenerateIdiomaticExports(const fs::path& outDir)
{
    const fs::path path = outDir / "wx_exports_gen.jl";
    ConditionalFileWriter output(path);
    if (!output.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(output, "#");

    // Declared by types_gen.jl and wxstring_gen.jl rather than by a class file, so the collectors
    // that fill s_idiomatic_exports never see them.
    static const std::vector<std::string> FIXED_NAMES = { "wxObject",         "wxEvtHandler",
                                                          "wxWindow",         "wxControl",
                                                          "wxTopLevelWindow", "wxSizer",
                                                          "wxEvent",          "wxString" };
    for (const std::string& fixed_name: FIXED_NAMES)
    {
        s_idiomatic_exports.insert(fixed_name);
    }
    // The per-root reference types are declared by types_gen.jl (GenerateTypePreamble), so no
    // class-file collector can see them either.
    for (const JuliaRootRef& root_ref: kRootRefs)
    {
        s_idiomatic_exports.insert(root_ref.ref_type);
    }
    for (const auto& [class_name, base_name]: s_polymorphic_bases)
    {
        std::ignore = class_name;
        s_idiomatic_exports.insert(base_name);
    }

    std::vector<std::string> names(s_idiomatic_exports.begin(), s_idiomatic_exports.end());
    std::ranges::sort(names);

    constexpr size_t NAMES_PER_LINE = 12;
    for (size_t i = 0; i < names.size(); ++i)
    {
        if (i % NAMES_PER_LINE == 0)
        {
            output << "export ";
        }
        output << names[i];
        if (i + 1 == names.size() || (i % NAMES_PER_LINE) == NAMES_PER_LINE - 1)
        {
            output << "\n";
        }
        else
        {
            output << ", ";
        }
    }

    std::println(stderr, "  wx_exports_gen.jl:  {} exported names", names.size());
}

// -------------------------------------------------------------------------
// emit-ui / check-ui: the UI descriptor and its verification
// -------------------------------------------------------------------------

// One role of a required class, paired with the wxWidgets method the role names.  An empty
// method means the idiom has no emitted callable and `reason` explains why.
struct JuliaUiRoleSpec
{
    std::string_view role;
    std::string_view method;
    std::string_view reason;
    std::string_view returns;
};

// Every generated object exposes its C pointer as a `.ptr` field; no emitted function returns it.
static constexpr JuliaUiRoleSpec JULIA_UI_PTR_ROLE { "ptr", {}, "no_naming", {} };

// The id form of Bind is the same emitted wrapper: wxEvtHandler_Bind takes a first/last id
// range, so the id form passes the id as both endpoints.
static constexpr JuliaUiRoleSpec JULIA_UI_BIND_ROLE { "bind", "Bind", {}, {} };
static constexpr JuliaUiRoleSpec JULIA_UI_BIND_ID_ROLE { "bind_id", "Bind", {}, {} };

// destroy is wxWindow::Destroy, emitted as destroy(obj); delete is the emitted destructor
// Base.delete!, which Generate() writes for every class whose hierarchy declares Delete.
static constexpr JuliaUiRoleSpec JULIA_UI_DESTROY_ROLE { "destroy", "Destroy", {}, {} };
static constexpr JuliaUiRoleSpec JULIA_UI_DELETE_ROLE { "delete", "Delete", {}, {} };

static const std::vector<JuliaUiRoleSpec> JULIA_UI_FRAME_ROLES {
    { "show", "Show", {}, {} },
    { "hide", "Hide", {}, {} },
    { "set_title", "SetTitle", {}, {} },
    { "set_size", "SetSize", {}, {} },
    { "set_min_size", "SetMinSize", {}, {} },
    { "center", "Center", {}, {} },
    { "set_sizer", "SetSizer", {}, {} },
    { "set_font", "SetFont", {}, {} },
    { "set_icon", "SetIcon", {}, {} },
    { "create_statusbar", "CreateStatusBar", {}, "wxStatusBar" },
    { "set_menubar", "SetMenuBar", {}, {} },
    JULIA_UI_BIND_ROLE,
    JULIA_UI_BIND_ID_ROLE,
    JULIA_UI_PTR_ROLE,
    JULIA_UI_DESTROY_ROLE,
    JULIA_UI_DELETE_ROLE,
};

static const std::vector<JuliaUiRoleSpec> JULIA_UI_DIALOG_ROLES {
    { "show", "Show", {}, {} },
    { "hide", "Hide", {}, {} },
    { "set_title", "SetTitle", {}, {} },
    { "set_size", "SetSize", {}, {} },
    { "set_min_size", "SetMinSize", {}, {} },
    { "center", "Center", {}, {} },
    { "set_sizer", "SetSizer", {}, {} },
    { "set_font", "SetFont", {}, {} },
    { "set_icon", "SetIcon", {}, {} },
    { "show_modal", "ShowModal", {}, "int" },
    { "end_modal", "EndModal", {}, {} },
    { "set_escape_id", "SetEscapeId", {}, {} },
    { "set_affirmative_id", "SetAffirmativeId", {}, {} },
    JULIA_UI_BIND_ROLE,
    JULIA_UI_BIND_ID_ROLE,
    JULIA_UI_PTR_ROLE,
    JULIA_UI_DESTROY_ROLE,
    JULIA_UI_DELETE_ROLE,
};

static const std::vector<JuliaUiRoleSpec> JULIA_UI_TEXT_CTRL_ROLES {
    { "show", "Show", {}, {} },
    { "hide", "Hide", {}, {} },
    { "set_value", "SetValue", {}, {} },
    { "set_label", "SetLabel", {}, {} },
    { "set_size", "SetSize", {}, {} },
    { "set_min_size", "SetMinSize", {}, {} },
    { "set_font", "SetFont", {}, {} },
    { "set_size_hints", "SetSizeHints", {}, {} },
    JULIA_UI_BIND_ROLE,
    JULIA_UI_BIND_ID_ROLE,
    JULIA_UI_PTR_ROLE,
    JULIA_UI_DESTROY_ROLE,
    JULIA_UI_DELETE_ROLE,
};

static const std::vector<JuliaUiRoleSpec> JULIA_UI_BOX_SIZER_ROLES {
    { "add_window", "AddWindow", {}, {} },
    { "add_sizer", "AddSizer", {}, {} },
    { "add_spacer", "AddSpacer", {}, "wxSizerItem" },
    JULIA_UI_PTR_ROLE,
    JULIA_UI_DESTROY_ROLE,
    JULIA_UI_DELETE_ROLE,
};

static const std::vector<JuliaUiRoleSpec> JULIA_UI_STATIC_BITMAP_ROLES {
    { "set_bitmap", "SetBitmap", {}, {} },
    { "set_size", "SetSize", {}, {} },
    { "set_min_size", "SetMinSize", {}, {} },
    { "show", "Show", {}, {} },
    { "hide", "Hide", {}, {} },
    JULIA_UI_PTR_ROLE,
    JULIA_UI_DESTROY_ROLE,
    JULIA_UI_DELETE_ROLE,
};

static const std::vector<JuliaUiRoleSpec> JULIA_UI_STD_BUTTON_ROLES {
    { "add_button", "AddButton", {}, {} },
    { "realize", "Realize", {}, {} },
    { "add_window", "AddWindow", {}, {} },
    JULIA_UI_PTR_ROLE,
    JULIA_UI_DESTROY_ROLE,
    JULIA_UI_DELETE_ROLE,
};

static const std::vector<JuliaUiRoleSpec> JULIA_UI_SIZER_FLAGS_ROLES {
    { "proportion", "Proportion", {}, {} },
    { "expand", "Expand", {}, {} },
    { "border", "Border", {}, {} },
    { "left", "Left", {}, {} },
    { "right", "Right", {}, {} },
    { "top", "Top", {}, {} },
    { "bottom", "Bottom", {}, {} },
    { "align_h", "CenterHorizontal", {}, {} },
    { "align_v", "CenterVertical", {}, {} },
    JULIA_UI_DELETE_ROLE,
};

// Role contracts of classes outside UiRequiredClasses(): the form's menu tree.  A generic class
// publishes only its constructor, so the append idiom has to be named here to be resolvable.
static const std::vector<JuliaUiRoleSpec> JULIA_UI_MENU_BAR_ROLES {
    { "append", "Append", {}, {} },
};

static const std::vector<JuliaUiRoleSpec> JULIA_UI_MENU_ROLES {
    // The item carries the separator and check kinds itself, so one append role covers both.
    { "append", "AppendItem", {}, {} },
    // The id form of a menu append: wxMenu::AppendById, the shape all six ports prove.
    { "append_by_id", "AppendById", {}, {} },
};

static const std::vector<JuliaUiRoleSpec> JULIA_UI_SET_VALUE_ROLES {
    { "set_value", "SetValue", {}, {} },
};

[[nodiscard]] static const std::vector<JuliaUiRoleSpec>*
    JuliaUiOptionalRoles(std::string_view class_name)
{
    if (class_name == "wxMenuBar")
    {
        return &JULIA_UI_MENU_BAR_ROLES;
    }
    if (class_name == "wxMenu")
    {
        return &JULIA_UI_MENU_ROLES;
    }
    if (class_name == "wxRichTextCtrl" || class_name == "wxSearchCtrl" ||
        class_name == "wxSpinCtrlDouble")
    {
        return &JULIA_UI_SET_VALUE_ROLES;
    }
    return nullptr;
}

// Constants Julia emits for a class, taken from the model so the map lists only what the
// generated constants_gen.jl actually carries.  Julia spells a constant as a zero-argument
// function without the wx prefix.
[[nodiscard]] static std::map<std::string, std::string>
    JuliaUiConstants(const ParsedFFI& parsed_ffi, const std::vector<std::string_view>& wanted)
{
    std::map<std::string, std::string> constants;
    for (const std::string_view name: wanted)
    {
        for (const ConstantDecl& constant: parsed_ffi.constants)
        {
            if (constant.constant_name != name)
            {
                continue;
            }
            constants.emplace(std::string(name), std::string(name) + "()");
            break;
        }
    }
    return constants;
}

// The wrapped-class set BuildUiDescriptor is describing.  ConvertToIdiomParams needs it to spell
// a class-typed argument exactly as the emitter does; it is set from the same model at the top of
// BuildUiDescriptor, so the descriptor cannot drift from the generated text.
static std::unordered_set<std::string> s_ui_wrapped_classes;

// The call-site parameter list of a function, exactly as EmitIdiomaticMethod and
// EmitIdiomaticClassFile spell it: one entry per emitted argument, with the implicit receiver
// removed.
[[nodiscard]] static std::vector<UiParam>
    JuliaUiParams(const FunctionDecl& func, bool explicit_receiver,
                  const std::unordered_set<std::string>& wrapped_classes)
{
    std::vector<UiParam> params;
    const bool opaque_destructor = func.is_destructor && IsJuliaTrueDestructor(func);
    // A by-value handle destructor names its receiver with TClass(own class) even though the class
    // does not use the mixin shape for its other methods (explicit_receiver false).
    bool receiver_pending = (explicit_receiver || opaque_destructor) && IsJuliaPseudoSelf(func);
    for (const Param& param: func.params)
    {
        if (param.macro_name == "TSelf")
        {
            continue;
        }
        if (opaque_destructor && IsJuliaOpaqueReceiverParam(param))
        {
            continue;  // a value struct's raw pointer receiver
        }
        if (receiver_pending && param.macro_name == "TClass" && param.macro_arg == func.class_name)
        {
            receiver_pending = false;
            continue;
        }
        for (const JuliaIdiomParam& idiom_param: ConvertToIdiomParams(param, wrapped_classes))
        {
            if (idiom_param.decl.empty())
            {
                continue;
            }
            const std::size_t separator = idiom_param.decl.find("::");
            UiParam ui_param;
            ui_param.name = separator == std::string::npos ? idiom_param.decl :
                                                             idiom_param.decl.substr(0, separator);
            ui_param.type = JuliaParamType(idiom_param.decl);
            params.push_back(std::move(ui_param));
        }
    }
    return params;
}

// A callable this backend cannot express: no symbol, and a reason code from the vocabulary.
[[nodiscard]] static UiCallable JuliaUiUnsupported(std::string_view reason)
{
    UiCallable callable;
    callable.idiom = "unsupported";
    callable.reason = std::string(reason);
    return callable;
}

// A constructor factory.  The selection rule and the emitted spelling are the ones
// EmitIdiomaticClassFile uses: the first valid constructor of the class itself that takes no
// TSelf receiver, emitted under the class name.  The duplicate-signature fallback that would
// rename it is only reachable for a class with several factories of the same shape.
[[nodiscard]] static UiCallable JuliaUiConstructor(const ClassInfo& class_info)
{
    for (const FunctionDecl& func: class_info.methods)
    {
        if (!IsValidFunction(func) || !func.is_constructor || func.has_self)
        {
            continue;
        }

        UiCallable callable;
        callable.symbol = class_info.name;
        callable.params = JuliaUiParams(func, false, s_ui_wrapped_classes);
        callable.idiom = "constructor";
        callable.returns = class_info.name;
        return callable;
    }
    return JuliaUiUnsupported("no_method");
}

// The first constructor EmitIdiomaticClassFile emits for a class: the first valid
// non-receiver constructor of the class itself.
[[nodiscard]] static const FunctionDecl* JuliaUiFirstConstructor(const ClassInfo& class_info)
{
    for (const FunctionDecl& func: class_info.methods)
    {
        if (IsValidFunction(func) && func.is_constructor && !func.has_self)
        {
            return &func;
        }
    }
    return nullptr;
}

// The Julia name EmitIdiomaticClassFile gives that constructor.  Every emitted class
// pre-registers Class(Ptr{Cvoid}) -- and, when window derived, Class(Ptr{Cvoid}, Vector{Any},
// Vector{Any}) -- for the implicit struct constructor, so a factory of that shape is emitted
// under its C symbol name (kwxView_Create) rather than the class name.
[[nodiscard]] static std::string
    JuliaUiConstructorName(const ClassInfo& class_info, const FunctionDecl& func,
                           const std::unordered_set<std::string>& wrapped_classes)
{
    std::string type_signature;
    for (const Param& param: func.params)
    {
        if (param.macro_name == "TSelf")
        {
            continue;
        }
        for (const JuliaIdiomParam& julia_param: ConvertToIdiomParams(param, wrapped_classes))
        {
            if (julia_param.decl.empty())
            {
                continue;
            }
            if (!type_signature.empty())
            {
                type_signature += ", ";
            }
            type_signature += JuliaParamType(julia_param.decl);
        }
    }

    const std::string signature = class_info.name + "(" + type_signature + ")";
    const bool claimed_by_struct =
        signature == class_info.name + "(Ptr{Cvoid})" ||
        (class_info.is_window_derived &&
         signature == class_info.name + "(Ptr{Cvoid}, Vector{Any}, Vector{Any})");
    return claimed_by_struct ? CFuncName(func) : class_info.name;
}

// A role resolved through the class hierarchy.  The emitted name comes from
// JuliaDeriveMethodNaming, so it is spelled exactly as Generate() spells it.
[[nodiscard]] static UiCallable JuliaUiRoleCallable(const ParsedFFI& parsed_ffi,
                                                    std::string_view class_name,
                                                    std::string_view method_name,
                                                    std::string_view returns)
{
    const FunctionDecl* const func = UiFindMethod(parsed_ffi, class_name, method_name);
    if (func == nullptr)
    {
        return JuliaUiUnsupported("no_method");
    }

    const ClassInfo* const defining_class = UiFindClass(parsed_ffi, func->class_name);
    const bool explicit_receiver =
        defining_class != nullptr && JuliaUsesExplicitReceiver(*defining_class);
    const JuliaMethodNaming naming = JuliaDeriveMethodNaming(*func, explicit_receiver);
    if (naming.name.empty())
    {
        return JuliaUiUnsupported("no_naming");
    }

    UiCallable callable;
    callable.symbol = naming.name;
    callable.params = JuliaUiParams(*func, explicit_receiver, s_ui_wrapped_classes);
    callable.idiom = naming.has_receiver ? "method-on-self" : "procedure";

    // A role resolved through the parent chain or a mixin is still invoked on the instance
    // itself, so its idiom is method-on-self; `owner` records where the declaration lives.
    // method-on-parent is reserved for a call whose receiver is the parent and whose result is a
    // child handle (wxStdDialogButtonSizer.ctor), which no role here is.
    const bool inherited = !func->class_name.empty() && func->class_name != class_name;
    bool consumed_mixin = false;
    if (inherited)
    {
        const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
            parsed_ffi.mixin_map.find(std::string(class_name));
        if (mixin_iter != parsed_ffi.mixin_map.end())
        {
            const std::string defining_name(func->class_name);
            consumed_mixin =
                std::ranges::find(mixin_iter->second, defining_name) != mixin_iter->second.end();
        }
    }
    if (inherited && !consumed_mixin && naming.has_receiver && !naming.is_true_destructor)
    {
        callable.idiom = "method-on-self";
        callable.owner = func->class_name;
    }
    if (!returns.empty())
    {
        callable.returns = std::string(returns);
    }
    return callable;
}

// Add one required class: its constructor, every role it can express, its constants, and an
// `unsupported` entry for every role it cannot.
static void JuliaUiAddClass(UiDescriptor& descriptor, const ParsedFFI& parsed_ffi,
                            std::string_view class_name, const std::vector<JuliaUiRoleSpec>& roles,
                            const std::vector<std::string_view>& constant_names)
{
    const ClassInfo* const class_info = UiFindClass(parsed_ffi, class_name);
    if (class_info == nullptr)
    {
        descriptor.unsupported.push_back(UiUnsupported {
            .class_name = std::string(class_name), .role = {}, .reason = "not_in_profile" });
        return;
    }

    UiClass ui_class;
    ui_class.type = class_info->name;
    ui_class.idiom = "constructor";
    ui_class.ctor = JuliaUiConstructor(*class_info);
    ui_class.constants = JuliaUiConstants(parsed_ffi, constant_names);
    if (ui_class.ctor.symbol.empty())
    {
        // Without a constructor there is no handle to hand back, so the class cannot be used.
        descriptor.unsupported.push_back(UiUnsupported {
            .class_name = std::string(class_name), .role = {}, .reason = "no_method" });
        return;
    }

    for (const JuliaUiRoleSpec& spec: roles)
    {
        if (spec.method.empty())
        {
            descriptor.unsupported.push_back(UiUnsupported { .class_name = std::string(class_name),
                                                             .role = std::string(spec.role),
                                                             .reason = std::string(spec.reason) });
            continue;
        }
        UiCallable callable =
            JuliaUiRoleCallable(parsed_ffi, class_name, spec.method, spec.returns);
        if (callable.symbol.empty())
        {
            descriptor.unsupported.push_back(
                UiUnsupported { .class_name = std::string(class_name),
                                .role = std::string(spec.role),
                                .reason = callable.reason.value_or("no_method") });
            continue;
        }
        ui_class.roles.emplace(std::string(spec.role), std::move(callable));
    }

    descriptor.classes.emplace(std::string(class_name), std::move(ui_class));
}

// Number of top-level comma-separated entries in a Julia parameter list.
[[nodiscard]] static std::size_t JuliaParameterCount(const std::string& text)
{
    std::size_t count = 0;
    int depth = 0;
    std::size_t start = 0;
    for (std::size_t index = 0; index <= text.size(); ++index)
    {
        if (index < text.size())
        {
            const char character = text[index];
            if (character == '{' || character == '(' || character == '[')
            {
                ++depth;
            }
            else if (character == '}' || character == ')' || character == ']')
            {
                --depth;
            }
            if (character != ',' || depth != 0)
            {
                continue;
            }
        }
        if (!TrimEdges(text.substr(start, index - start)).empty())
        {
            ++count;
        }
        start = index + 1;
    }
    return count;
}

// A recorded Julia declaration: its argument count and the ccall type of each argument (empty
// when the argument was emitted without a type annotation).
struct JuliaDeclaration
{
    std::size_t arity { 0 };
    std::vector<std::string> param_types;
};

// The top-level comma-separated entries of a Julia parameter list.
[[nodiscard]] static std::vector<std::string> JuliaTopLevelParams(const std::string& text)
{
    std::vector<std::string> entries;
    int depth = 0;
    std::size_t start = 0;
    for (std::size_t index = 0; index <= text.size(); ++index)
    {
        if (index < text.size())
        {
            const char character = text[index];
            if (character == '{' || character == '(' || character == '[')
            {
                ++depth;
            }
            else if (character == '}' || character == ')' || character == ']')
            {
                --depth;
            }
            if (character != ',' || depth != 0)
            {
                continue;
            }
        }
        const std::string entry = TrimEdges(text.substr(start, index - start));
        if (!entry.empty())
        {
            entries.push_back(entry);
        }
        start = index + 1;
    }
    return entries;
}

// The declared type of one Julia parameter ("x::Integer" -> "Integer", "x" -> "").
[[nodiscard]] static std::string JuliaDeclaredType(const std::string& entry)
{
    const std::size_t separator = entry.find("::");
    return separator == std::string::npos ? std::string() : TrimEdges(entry.substr(separator + 2));
}

// Record every Julia function declaration in one generated file as name -> arity + param types.
// Both the multi-line "function name(args)" form and the compact "name(args) = ccall(...)" form
// are read, because Generate() uses the compact form for zero-argument functions.
static void CollectJuliaDeclarations(
    const fs::path& file_path,
    std::unordered_map<std::string, std::vector<JuliaDeclaration>>& declarations)
{
    std::ifstream input(file_path);
    if (!input.is_open())
    {
        return;
    }

    std::string line;
    while (std::getline(input, line))
    {
        const std::string trimmed = TrimEdges(line);
        std::string declaration;
        if (trimmed.starts_with("function "))
        {
            declaration = trimmed.substr(std::string("function ").size());
        }
        else
        {
            const std::size_t compact_end = trimmed.find(" = ccall(");
            if (compact_end == std::string::npos)
            {
                continue;
            }
            declaration = trimmed.substr(0, compact_end);
        }

        const std::size_t open = declaration.find('(');
        if (open == std::string::npos)
        {
            continue;
        }
        const std::string name = TrimEdges(declaration.substr(0, open));
        if (name.empty())
        {
            continue;
        }
        std::string arguments = declaration.substr(open + 1);
        const std::size_t close = arguments.rfind(')');
        if (close != std::string::npos)
        {
            arguments = arguments.substr(0, close);
        }
        JuliaDeclaration recorded_declaration;
        recorded_declaration.arity = JuliaParameterCount(arguments);
        for (const std::string& entry: JuliaTopLevelParams(arguments))
        {
            recorded_declaration.param_types.push_back(JuliaDeclaredType(entry));
        }
        declarations[name].push_back(std::move(recorded_declaration));
    }
}

UiDescriptor JuliaEmitter::BuildUiDescriptor(const ParsedFFI& parsed_ffi) const
{
    // VerifyUiDescriptor has no model parameter and emit-ui calls the two methods back to back,
    // so the model is kept here for the verification pass to regenerate from.
    m_ui_model = parsed_ffi;
    // The class-typed parameter text is spelled from s_polymorphic_bases, which GenerateInto
    // computes from this same model.  Recompute it here so the descriptor never reads a stale or
    // empty map left over from a previous generation into a different model.
    s_polymorphic_bases = ComputePolymorphicBases(parsed_ffi);
    s_parent_map = parsed_ffi.parent_map;
    s_ui_wrapped_classes = CollectWrappedClasses(parsed_ffi);

    UiDescriptor descriptor;
    descriptor.naming = {
        { "class_type", "mutable struct named after the wx class, e.g. wxFrame" },
        { "constructor",
          "class name called as a function, e.g. wxFrame(parent, id, text, left, top, width, "
          "height, style)" },
        { "method",
          "snake_case function taking the object as its first argument, with a trailing ! for a "
          "void method, e.g. set_title!(obj, text)" },
        { "constant", "zero-argument function named without the wx prefix, e.g. ID_ANY()" },
        { "module",
          "KwxFFI for the raw ccall layer, plus one generated file per class for the idiomatic "
          "layer" },
    };

    static const std::vector<std::string_view> JULIA_UI_ID_ANY { "ID_ANY" };
    static const std::vector<std::string_view> JULIA_UI_FRAME_CONSTANTS { "ID_ANY",
                                                                          "DEFAULT_FRAME_STYLE" };
    static const std::vector<std::string_view> JULIA_UI_SIZER_CONSTANTS { "VERTICAL",
                                                                          "HORIZONTAL" };
    static const std::vector<std::string_view> JULIA_UI_FLAGS_CONSTANTS {
        "EXPAND", "ALL", "ALIGN_CENTER", "ALIGN_LEFT", "ALIGN_RIGHT", "ALIGN_TOP", "ALIGN_BOTTOM"
    };
    static const std::vector<std::string_view> JULIA_UI_NO_CONSTANTS {};

    JuliaUiAddClass(descriptor, parsed_ffi, "wxFrame", JULIA_UI_FRAME_ROLES,
                    JULIA_UI_FRAME_CONSTANTS);
    JuliaUiAddClass(descriptor, parsed_ffi, "wxDialog", JULIA_UI_DIALOG_ROLES, JULIA_UI_ID_ANY);
    JuliaUiAddClass(descriptor, parsed_ffi, "wxTextCtrl", JULIA_UI_TEXT_CTRL_ROLES,
                    JULIA_UI_ID_ANY);
    JuliaUiAddClass(descriptor, parsed_ffi, "wxBoxSizer", JULIA_UI_BOX_SIZER_ROLES,
                    JULIA_UI_SIZER_CONSTANTS);
    JuliaUiAddClass(descriptor, parsed_ffi, "wxStaticBitmap", JULIA_UI_STATIC_BITMAP_ROLES,
                    JULIA_UI_ID_ANY);
    JuliaUiAddClass(descriptor, parsed_ffi, "wxStdDialogButtonSizer", JULIA_UI_STD_BUTTON_ROLES,
                    JULIA_UI_NO_CONSTANTS);
    JuliaUiAddClass(descriptor, parsed_ffi, "wxSizerFlags", JULIA_UI_SIZER_FLAGS_ROLES,
                    JULIA_UI_FLAGS_CONSTANTS);

    // ---- every other class the emit-ui selection names ----
    // The seven calls above describe the UI form idioms; a selection that names any other class
    // (Auto is every profiled class) still has to account for it, either with a constructor
    // descriptor or with an explicit unsupported entry, so an absence is never silent.
    std::vector<std::string> missing;
    const std::vector<std::string> selected_classes =
        UiResolveClassSelection(parsed_ffi, ui_class_selection_, missing);

    const CoverageInfo coverage = Coverage(parsed_ffi);
    const std::unordered_set<std::string> wrapped(coverage.wrapped_classes.begin(),
                                                  coverage.wrapped_classes.end());
    for (const std::string& class_name: selected_classes)
    {
        if (UiIsRequiredClass(class_name) || descriptor.classes.contains(class_name))
        {
            continue;  // the explicit required-class work above already owns these
        }
        const ClassInfo* const class_info = UiFindClass(parsed_ffi, class_name);
        if (class_info == nullptr)
        {
            continue;
        }

        // Coverage counts a kSkipStruct/kSkipClass/fixed-root class as wrapped, but it has no
        // struct, so EmitIdiomaticClassFile can neither build it nor construct it (its lifecycle
        // belongs to the hand-written package), and a descriptor naming it could never verify.
        if (!wrapped.contains(class_name) || kSkipStruct.contains(class_name) ||
            kSkipClass.contains(class_name) || kFixedAbstractRoots.contains(class_name))
        {
            descriptor.unsupported.push_back(
                UiUnsupported { .class_name = class_name, .role = {}, .reason = "not_supported" });
            continue;
        }
        if (UiFindCanonicalConstructor(parsed_ffi, class_name) == nullptr)
        {
            descriptor.unsupported.push_back(
                UiUnsupported { .class_name = class_name, .role = {}, .reason = "no_method" });
            continue;
        }

        // Same spellings JuliaUiAddClass uses: ClassInfo::name for the struct type and
        // JuliaUiConstructor for the callable.
        UiClass ui_class;
        ui_class.type = class_info->name;
        ui_class.idiom = "constructor";
        ui_class.ctor = JuliaUiConstructor(*class_info);
        if (const FunctionDecl* const first_ctor = JuliaUiFirstConstructor(*class_info);
            first_ctor != nullptr)
        {
            // The implicit struct constructor already claims Class(Ptr{Cvoid});
            // EmitIdiomaticClassFile then emits that factory under its C symbol name.
            ui_class.ctor.symbol =
                JuliaUiConstructorName(*class_info, *first_ctor, s_ui_wrapped_classes);
        }
        if (ui_class.type.empty() || ui_class.ctor.symbol.empty())
        {
            descriptor.unsupported.push_back(
                UiUnsupported { .class_name = class_name, .role = "ctor", .reason = "no_naming" });
            continue;
        }
        // A class with a role contract outside UiRequiredClasses() (the menu tree) publishes
        // that role here; every other generic class keeps its constructor-only entry.
        if (const std::vector<JuliaUiRoleSpec>* const optional_roles =
                JuliaUiOptionalRoles(class_name);
            optional_roles != nullptr)
        {
            for (const JuliaUiRoleSpec& spec: *optional_roles)
            {
                UiCallable callable =
                    JuliaUiRoleCallable(parsed_ffi, class_name, spec.method, spec.returns);
                if (callable.symbol.empty())
                {
                    descriptor.unsupported.push_back(
                        UiUnsupported { .class_name = class_name,
                                        .role = std::string(spec.role),
                                        .reason = callable.reason.value_or("no_method") });
                    continue;
                }
                ui_class.roles.emplace(std::string(spec.role), std::move(callable));
            }
        }
        descriptor.classes.emplace(class_name, std::move(ui_class));
    }

    // ---- sizers.wxBoxSizer ----
    if (const ClassInfo* const box_sizer = UiFindClass(parsed_ffi, "wxBoxSizer");
        box_sizer != nullptr)
    {
        descriptor.sizers.wx_box_sizer.ctor = JuliaUiConstructor(*box_sizer);
    }
    else
    {
        descriptor.sizers.wx_box_sizer.ctor = JuliaUiUnsupported("not_in_profile");
    }
    descriptor.sizers.wx_box_sizer.add_window =
        JuliaUiRoleCallable(parsed_ffi, "wxBoxSizer", "AddWindow", {});
    descriptor.sizers.wx_box_sizer.add_sizer =
        JuliaUiRoleCallable(parsed_ffi, "wxBoxSizer", "AddSizer", {});
    descriptor.sizers.wx_box_sizer.add_spacer =
        JuliaUiRoleCallable(parsed_ffi, "wxBoxSizer", "AddSpacer", "wxSizerItem");

    // ---- sizers.flags ----
    if (const ClassInfo* const sizer_flags = UiFindClass(parsed_ffi, "wxSizerFlags");
        sizer_flags != nullptr)
    {
        descriptor.sizers.flags.ctor = JuliaUiConstructor(*sizer_flags);
    }
    else
    {
        descriptor.sizers.flags.ctor = JuliaUiUnsupported("not_in_profile");
    }
    descriptor.sizers.flags.proportion =
        JuliaUiRoleCallable(parsed_ffi, "wxSizerFlags", "Proportion", {});
    descriptor.sizers.flags.expand = JuliaUiRoleCallable(parsed_ffi, "wxSizerFlags", "Expand", {});
    descriptor.sizers.flags.border = JuliaUiRoleCallable(parsed_ffi, "wxSizerFlags", "Border", {});
    descriptor.sizers.flags.left = JuliaUiRoleCallable(parsed_ffi, "wxSizerFlags", "Left", {});
    descriptor.sizers.flags.right = JuliaUiRoleCallable(parsed_ffi, "wxSizerFlags", "Right", {});
    descriptor.sizers.flags.top = JuliaUiRoleCallable(parsed_ffi, "wxSizerFlags", "Top", {});
    descriptor.sizers.flags.bottom = JuliaUiRoleCallable(parsed_ffi, "wxSizerFlags", "Bottom", {});
    descriptor.sizers.flags.align_h =
        JuliaUiRoleCallable(parsed_ffi, "wxSizerFlags", "CenterHorizontal", {});
    descriptor.sizers.flags.align_v =
        JuliaUiRoleCallable(parsed_ffi, "wxSizerFlags", "CenterVertical", {});

    // ---- events ----
    // The emitted wrapper is Base.bind(obj, first, last, type, closure), so the declared
    // arguments are the full id range plus the event type and the C closure pointer.
    descriptor.events.bind = JuliaUiRoleCallable(parsed_ffi, "wxEvtHandler", "Bind", {});
    descriptor.events.bind_id = descriptor.events.bind;
    descriptor.events.handler_type =
        "Function taking one wxEvent argument, wrapped in a @cfunction closure";

    // ---- bitmap ----
    // wxBitmap has several three-argument factories, so the duplicate-signature guard in
    // EmitIdiomaticClassFile emits this one under its C symbol; the raw ccall layer carries the
    // same spelling, which is what is declared here.
    if (const FunctionDecl* const factory =
            UiFindMethod(parsed_ffi, "wxBitmap", "CreateFromBase64");
        factory != nullptr)
    {
        descriptor.bitmap.from_base64.symbol = CFuncName(*factory);
        descriptor.bitmap.from_base64.params = JuliaUiParams(*factory, false, s_ui_wrapped_classes);
        descriptor.bitmap.from_base64.idiom = "procedure";
        descriptor.bitmap.from_base64.returns = "wxBitmap";
    }
    else
    {
        descriptor.bitmap.from_base64 = JuliaUiUnsupported("no_method");
    }
    descriptor.bitmap.get_bitmap =
        JuliaUiRoleCallable(parsed_ffi, "wxAnyButton", "GetBitmap", "wxBitmap");
    descriptor.bitmap.delete_fn = JuliaUiRoleCallable(parsed_ffi, "wxBitmap", "Delete", {});

    // ---- font ----
    if (const ClassInfo* const font_class = UiFindClass(parsed_ffi, "wxFont");
        font_class != nullptr)
    {
        descriptor.font.create = JuliaUiConstructor(*font_class);
    }
    else
    {
        descriptor.font.create = JuliaUiUnsupported("not_in_profile");
    }
    descriptor.font.delete_fn = JuliaUiRoleCallable(parsed_ffi, "wxFont", "Delete", {});

    // ---- std_buttons ----
    // Julia constructs this sizer directly (wxStdDialogButtonSizer()) rather than through a
    // wxDialog method, so create is the same constructor the class entry declares.
    if (const ClassInfo* const std_buttons = UiFindClass(parsed_ffi, "wxStdDialogButtonSizer");
        std_buttons != nullptr)
    {
        descriptor.std_buttons.create = JuliaUiConstructor(*std_buttons);
    }
    else
    {
        descriptor.std_buttons.create = JuliaUiUnsupported("not_in_profile");
    }
    descriptor.std_buttons.add_button =
        JuliaUiRoleCallable(parsed_ffi, "wxStdDialogButtonSizer", "AddButton", {});
    descriptor.std_buttons.realize =
        JuliaUiRoleCallable(parsed_ffi, "wxStdDialogButtonSizer", "Realize", {});

    // ---- app ----
    // GenerateApp emits the lifecycle as wx_app_gen.jl, so both the entry point and the
    // top-window setter name symbols that file declares.
    descriptor.app.entry = "run_app";
    descriptor.app.entry_signature = "run_app(setup::Function; app_name::String=\"wxApp\")";

    UiCallable set_top_window;
    set_top_window.symbol = "set_top_window";
    set_top_window.params = { UiParam { .name = "window", .type = "wxWindow" } };
    set_top_window.idiom = "procedure";
    descriptor.app.set_top_window = set_top_window;
    descriptor.app.emit_entry = true;

    return descriptor;
}

std::vector<std::string> JuliaEmitter::VerifyUiDescriptor(const UiDescriptor& descriptor,
                                                          const fs::path& generated_dir) const
{
    std::vector<std::string> mismatches;
    if (!m_ui_model.has_value())
    {
        return mismatches;  // BuildUiDescriptor never ran, so there is nothing to regenerate
    }

    GenerateInto(*m_ui_model, generated_dir);
    // app.set_top_window names a symbol from the app layer, which GenerateInto does not write,
    // so emit that layer here too and let the scan below see its declarations.
    GenerateAppFile(generated_dir);

    // symbol -> every arity the generated tree declares it with.  Any declaration of the symbol
    // with the expected arity is accepted, because a Julia generic function has one method per
    // receiver type.
    std::unordered_map<std::string, std::vector<JuliaDeclaration>> declarations;
    std::error_code iteration_error;
    const fs::recursive_directory_iterator end_iter;
    for (fs::recursive_directory_iterator iter(generated_dir, iteration_error);
         iter != end_iter && !iteration_error; iter.increment(iteration_error))
    {
        if (!iter->is_regular_file())
        {
            continue;
        }
        CollectJuliaDeclarations(iter->path(), declarations);
    }

    const auto check =
        [&mismatches, &declarations](const std::string& label, const UiCallable& callable)
    {
        if (callable.symbol.empty())
        {
            return;
        }

        // A method declaration carries the receiver as its first parameter, which the callable
        // does not list.
        std::size_t receiver_count = 0;
        if (callable.idiom == "method-on-self" || callable.idiom == "method-on-parent" ||
            callable.idiom == "builder")
        {
            receiver_count = 1;
        }

        const std::unordered_map<std::string, std::vector<JuliaDeclaration>>::const_iterator iter =
            declarations.find(callable.symbol);
        bool matched = false;
        if (iter != declarations.end())
        {
            for (const JuliaDeclaration& declaration: iter->second)
            {
                if (declaration.arity < receiver_count ||
                    (declaration.arity - receiver_count) != callable.params.size())
                {
                    continue;
                }
                // The arity agrees; now require the parameter types the descriptor publishes to
                // match the emitted ones.  A recorded parameter without an annotation does not
                // constrain the type.
                bool types_match = true;
                for (std::size_t index = 0; index < callable.params.size(); ++index)
                {
                    const std::string& recorded = declaration.param_types[receiver_count + index];
                    const std::string& expected = callable.params[index].type;
                    if (!recorded.empty() && !expected.empty() && recorded != expected)
                    {
                        types_match = false;
                        break;
                    }
                }
                if (types_match)
                {
                    matched = true;
                    break;
                }
            }
        }
        if (!matched)
        {
            mismatches.push_back("MISMATCH " + label + " " + callable.symbol);
        }
    };

    for (const auto& [class_name, ui_class]: descriptor.classes)
    {
        check(class_name + ".ctor", ui_class.ctor);
        for (const auto& [role_name, callable]: ui_class.roles)
        {
            check(class_name + "." + role_name, callable);
        }
    }

    const UiSizerOps& sizer_ops = descriptor.sizers.wx_box_sizer;
    check("sizers.wxBoxSizer.ctor", sizer_ops.ctor);
    check("sizers.wxBoxSizer.add_window", sizer_ops.add_window);
    check("sizers.wxBoxSizer.add_sizer", sizer_ops.add_sizer);
    check("sizers.wxBoxSizer.add_spacer", sizer_ops.add_spacer);

    const UiFlags& flags = descriptor.sizers.flags;
    check("sizers.flags.ctor", flags.ctor);
    check("sizers.flags.proportion", flags.proportion);
    check("sizers.flags.expand", flags.expand);
    check("sizers.flags.border", flags.border);
    check("sizers.flags.left", flags.left);
    check("sizers.flags.right", flags.right);
    check("sizers.flags.top", flags.top);
    check("sizers.flags.bottom", flags.bottom);
    check("sizers.flags.align_h", flags.align_h);
    check("sizers.flags.align_v", flags.align_v);

    check("events.bind", descriptor.events.bind);
    check("events.bind_id", descriptor.events.bind_id);
    check("bitmap.from_base64", descriptor.bitmap.from_base64);
    check("bitmap.get_bitmap", descriptor.bitmap.get_bitmap);
    check("bitmap.delete", descriptor.bitmap.delete_fn);
    check("font.create", descriptor.font.create);
    check("font.delete", descriptor.font.delete_fn);
    check("std_buttons.create", descriptor.std_buttons.create);
    check("std_buttons.add_button", descriptor.std_buttons.add_button);
    check("std_buttons.realize", descriptor.std_buttons.realize);
    check("app.set_top_window", descriptor.app.set_top_window);

    return mismatches;
}

// NOLINTEND(readability-magic-string)
