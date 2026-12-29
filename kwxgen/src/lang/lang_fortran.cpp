/////////////////////////////////////////////////////////////////////////////
// Purpose:   Fortran ISO_C_BINDING FFI code generator
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////
// CR: [12-04-2026]

#include "lang_fortran.h"

#include "../file_writer.h"
#include "fortran_areas.h"
#include "fortran_idiom_map.h"
#include "fortran_type_map.h"
#include "lang_common.h"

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
#include <unordered_set>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

// Free-form Fortran forbids a source line longer than 132 characters. A `use ... only:` list
// is wrapped well before that so the generated line never depends on how long the imported
// names happen to be.
static constexpr std::size_t FORTRAN_USE_LINE_LIMIT = 100;

// Free-form Fortran caps a source line at 132 characters, continuation lines included.
static constexpr std::size_t FORTRAN_SOURCE_LINE_LIMIT = 132;

// The `wxString_Delete` export as the raw interface module spells it. Every wrapper that
// converts a Fortran string to a wxString releases the buffer through it.
static constexpr std::string_view WX_STRING_DELETE_INTERFACE = "wxString_Delete";

// A `TClass(wxString)` return does NOT by itself mean the callee allocated the string. These
// exports return a `const wxString&` into a member of the receiver, and their headers say so
// explicitly ("never pass it to wxString_Delete" — include/kwx_debugreport.h and
// include/kwx_classes.h). Handing one to wxString_Delete frees memory wxWidgets still owns,
// which corrupts the heap and only surfaces later, typically while a window is being destroyed.
// Every other TClass(wxString) export is written as `return new wxString(...)`, so it is owned.
static constexpr std::array<std::string_view, 5> BORROWED_WXSTRING_RETURNS {
    { "wxVersionInfo_GetName", "wxVersionInfo_GetDescription", "wxVersionInfo_GetCopyright",
      "wxDebugReport_GetDirectory", "wxDebugReportCompress_GetCompressedFileName" }
};

[[nodiscard]] static bool IsBorrowedWxStringReturn(const std::string& export_name)
{
    for (const std::string_view borrowed: BORROWED_WXSTRING_RETURNS)
    {
        if (export_name == borrowed)
        {
            return true;
        }
    }
    return false;
}

// -------------------------------------------------------------------------
// Area partition of the generated bindings
// -------------------------------------------------------------------------

// The area partition of one generated binding tree.
//
// A Fortran module is the unit of recompilation: touching a module's source invalidates its
// .mod file and therefore every module that `use`s it. Two monolithic modules (`kwxffi` and
// `kwx_types`) meant an FFI change recompiled all 830 generated class modules. The emitter
// now writes one raw-interface module and one type module per area, and each class module
// imports only the areas it references.
//
// `interface_module` maps every raw C interface identifier to the module declaring it, so a
// wrapper module can emit a precise `only:` list. `class_type_module` maps a class to the
// type module declaring its wrapper type; that is not always the class's own area, because
// two areas whose classes extend one another are merged into a single type module — Fortran
// cannot express a circular `use`.
struct FortranModulePlan
{
    // Class name -> area name (fortran_areas::AREA_*).
    std::map<std::string, std::string> class_area;
    // Class name -> the class it extends, after inheritance cycles are broken.
    std::map<std::string, std::string> class_parent;
    // Class name -> the type module that declares `<type>_t` and `<type>_from_ptr`.
    std::map<std::string, std::string> class_type_module;
    // Type module name -> classes it declares, parents before children.
    std::map<std::string, std::vector<std::string>> type_module_classes;
    // Type module name -> (imported type module -> parent classes imported from it).
    std::map<std::string, std::map<std::string, std::set<std::string>>> type_module_imports;
    // Type module emission order: every module before a module in this list declares the
    // types it imports.
    std::vector<std::string> type_module_order;
    // Raw interface module name -> classes whose interfaces it declares, in parse order.
    std::map<std::string, std::vector<std::string>> interface_module_classes;
    // Module that declares the non-class interfaces (events, keys, constants, free functions).
    std::string global_interface_module;
    // Every raw interface module that has at least one declaration.
    std::set<std::string> interface_modules;
    // Raw C interface identifier -> the module that declares it.
    std::map<std::string, std::string> interface_module;
};

[[nodiscard]] static FortranModulePlan BuildFortranModulePlan(const ParsedFFI& ffi_data);

// Emit one `use <module>, only: <names>` statement, wrapping the import list at
// FORTRAN_USE_LINE_LIMIT with a trailing continuation ampersand.
static void EmitFortranUse(std::ostream& output, const std::string& module_name,
                           const std::set<std::string>& names, std::size_t indent);

// String prefix constants for export name transformation
static constexpr std::string_view EXP_WX_PREFIX = "exp_wx";
static constexpr std::string_view EXPWX_PREFIX = "expwx";
static constexpr std::string_view EXPEVT_PREFIX = "expEVT_";
static constexpr std::string_view EXPK_PREFIX = "expK_";
static constexpr std::string_view EXP_PREFIX = "exp";
static constexpr std::string_view EXP_UNDER_PREFIX = "exp_";

// Transform a C export name (with "exp" prefix) into an idiomatic Fortran name.
//   exp_wxEVT_FOO -> wxEVT_FOO  (strip "exp_")
//   expwxFOO      -> wxFOO      (strip "exp")
//   expEVT_FOO    -> wxEVT_FOO  (replace "exp" with "wx")
//   expK_FOO      -> WXK_FOO    (replace "exp" with "WX")
//   expOther      -> Other      (strip "exp" fallback)
static std::string FortranName(const std::string& exportName)
{
    if (exportName.starts_with(EXP_WX_PREFIX))
    {
        return exportName.substr(EXP_UNDER_PREFIX.size());  // "exp_wxEVT_X" -> "wxEVT_X"
    }
    if (exportName.compare(0, EXPWX_PREFIX.size(), EXPWX_PREFIX.data()) == 0)
    {
        return exportName.substr(EXP_PREFIX.size());  // strip "exp" -> "wxFOO"
    }
    if (exportName.compare(0, EXPEVT_PREFIX.size(), EXPEVT_PREFIX.data()) == 0)
    {
        return "wx" + exportName.substr(EXP_PREFIX.size());  // "expEVT_X" -> "wxEVT_X"
    }
    if (exportName.compare(0, EXPK_PREFIX.size(), EXPK_PREFIX.data()) == 0)
    {
        return "WX" + exportName.substr(EXP_PREFIX.size());  // "expK_X" -> "WXK_X"
    }
    if (exportName.compare(0, EXP_PREFIX.size(), EXP_PREFIX.data()) == 0)
    {
        return exportName.substr(EXP_PREFIX.size());  // strip "exp"
    }
    return exportName;
}

// Fortran identifiers are case-insensitive, so a constant such as wxPROCESS_REDIRECT cannot be
// declared next to the wxProcess_Redirect method in the same module — that would be a duplicate
// identifier. The method keeps its exact C name; a colliding constant gets a "_FLAG" suffix,
// which keeps it recognizable as the wxWidgets flag it represents. Constants, events, keys and
// methods all live in the single kwxffi module, so this pass is the only naming authority.
struct ConstantFortranName
{
    std::string name;
    bool renamed = false;
};

// Map every constant's C export name to the Fortran identifier that must be used for it. The
// result is independent of parser order, so emitted identifiers are stable across runs.
[[nodiscard]] static std::map<std::string, ConstantFortranName>
    BuildConstantNames(const ParsedFFI& ffi_data)
{
    // Case-insensitive names already claimed by events, keys, methods and free functions; the
    // free-function reservation includes the snake_case wrapper identifier that is emitted.
    std::set<std::string> used;
    for (const auto& event: ffi_data.events)
    {
        used.insert(ToLower(FortranName(event.export_name)));
    }
    for (const auto& key_decl: ffi_data.keys)
    {
        used.insert(ToLower(FortranName(key_decl.export_name)));
    }
    for (const auto& class_info: ffi_data.classes)
    {
        for (const auto& method: class_info.methods)
        {
            if (IsValidFunction(method))
            {
                used.insert(ToLower(CFuncName(method)));
            }
        }
    }
    for (const auto& func: ffi_data.free_functions)
    {
        if (IsValidFunction(func))
        {
            used.insert(ToLower(CFuncName(func)));
            // The wrapper procedure is emitted from the snake_case spelling (see the
            // FortranProcedureBaseIdentifier call in BuildFortranWrapperProcedure), so the
            // constant allocator must reserve that spelling too. Otherwise a new constant whose
            // name lowercases to the wrapper name (expLOG_Status vs LogStatus) claims the
            // wrapper's identifier and the long-published procedure is emitted as `log_status_2`.
            used.insert(ToLower(FortranProcedureBaseIdentifier(ToSnakeCase(CFuncName(func)), 0)));
        }
    }

    std::vector<const ConstantDecl*> sorted_constants;
    sorted_constants.reserve(ffi_data.constants.size());
    for (const auto& constant: ffi_data.constants)
    {
        sorted_constants.push_back(&constant);
    }
    std::ranges::sort(sorted_constants,
                      [](const ConstantDecl* left, const ConstantDecl* right)
                      {
                          return left->export_name < right->export_name;
                      });

    std::map<std::string, ConstantFortranName> names;
    // A constant can be declared twice in the parsed surface. Naming must not depend on which
    // copy is seen: the first declaration wins, exactly as it does for methods and events.
    std::set<std::string> seen_export_names;
    for (const ConstantDecl* constant: sorted_constants)
    {
        if (!seen_export_names.insert(constant->export_name).second)
        {
            continue;
        }
        const std::string natural_name = FortranName(constant->export_name);
        // A constant's Fortran identifier is capped at 63 characters like every other
        // identifier. Without this, a long wxRichTextStyleOrganiserDialog ID spelling (68
        // characters) makes gfortran lose the enclosing interface block and reject the whole
        // kwxffi_global module.
        std::string name = FortranCInterfaceIdentifier(natural_name);
        bool renamed = name != natural_name;
        if (used.contains(ToLower(name)))
        {
            // The cap above ran before the suffix was appended, so reserve room for the suffix
            // before truncating again: 63 characters plus "_FLAG" is a fatal gfortran error.
            const std::string suffix_marker = "_FLAG";
            std::string base_name = name;
            if (base_name.size() + suffix_marker.size() > FORTRAN_IDENTIFIER_LIMIT)
            {
                base_name.resize(FORTRAN_IDENTIFIER_LIMIT - suffix_marker.size());
            }
            base_name += suffix_marker;
            name = base_name;
            renamed = true;
            int suffix = 0;
            while (used.contains(ToLower(name)))
            {
                ++suffix;
                const std::string numeric_suffix = std::to_string(suffix);
                std::string candidate = base_name;
                if (candidate.size() + numeric_suffix.size() > FORTRAN_IDENTIFIER_LIMIT)
                {
                    candidate.resize(FORTRAN_IDENTIFIER_LIMIT - numeric_suffix.size());
                }
                name = candidate + numeric_suffix;
            }
        }
        used.insert(ToLower(name));
        names.insert_or_assign(constant->export_name, ConstantFortranName { name, renamed });
    }
    return names;
}

// Emit a single Fortran interface declaration for a C function.
// Handles both subroutines (void return) and functions (non-void return).
static void EmitFortranInterface(std::ostream& output, const std::string& cName,
                                 const FortranReturnInfo& retInfo,
                                 const std::vector<FortranParam>& params)
{
    const std::set<std::string> imports = CollectImports(params, retInfo);
    // The interface identifier is what callers in this binding use; bind(C, name=...) keeps
    // the exact C export. Names longer than the Fortran 63-character cap are shortened.
    const std::string interface_name = FortranCInterfaceIdentifier(cName);

    if (retInfo.is_void)
    {
        // Subroutine
        output << "    subroutine " << interface_name << "(";
        for (size_t i = 0; i < params.size(); ++i)
        {
            if (i > 0)
            {
                output << ", ";
            }
            output << params[i].name;
        }
        output << ") &\n";
        output << "        bind(C, name='" << cName << "')\n";
    }
    else
    {
        // Function with return type
        output << "    " << retInfo.fortran_type << " function " << interface_name << "(";
        for (size_t i = 0; i < params.size(); ++i)
        {
            if (i > 0)
            {
                output << ", ";
            }
            output << params[i].name;
        }
        output << ") &\n";
        output << "        bind(C, name='" << cName << "')\n";
    }

    // Import statement
    if (!imports.empty())
    {
        output << "      import :: ";
        bool first = true;
        for (const auto& symbol: imports)
        {
            if (!first)
            {
                output << ", ";
            }
            output << symbol;
            first = false;
        }
        output << "\n";
    }

    // Parameter declarations
    for (const auto& param: params)
    {
        output << "      " << param.fortran_type << (param.pass_by_value ? ", value" : "")
               << " :: " << param.name << "\n";
    }

    if (retInfo.is_void)
    {
        output << "    end subroutine\n";
    }
    else
    {
        output << "    end function\n";
    }
}

// Emit an interface declaration from a FunctionDecl.
static void EmitFunctionInterface(std::ostream& output, const FunctionDecl& func)
{
    const std::string cName = CFuncName(func);
    const FortranReturnInfo retInfo =
        FortranReturnType(func.return_type, func.return_macro, CFuncName(func));

    std::vector<FortranParam> fParams;
    for (const auto& param: func.params)
    {
        std::vector<FortranParam> expanded = ExpandParamToFortran(param, CFuncName(func));
        for (auto&& fort_param: expanded)
        {
            fParams.push_back(std::move(fort_param));
        }
    }

    EmitFortranInterface(output, cName, retInfo, fParams);
}

// -------------------------------------------------------------------------
// FortranEmitter public interface
// -------------------------------------------------------------------------

void FortranEmitter::Generate(const ParsedFFI& ffi_data, const fs::path& outDir)
{
    // The counts describe exactly this run, so a reused emitter cannot report a stale result.
    ResetDiagnostics();
    diagnostics_.clear();
    const DiagnosticSinkScope sink_scope(*this);

    if (!EnsureDirectory(outDir))
    {
        return;
    }

    // Sort once; passed to all sub-generators that need ordered output.
    std::vector<EventDecl> sorted_events = ffi_data.events;
    std::ranges::sort(sorted_events,
                      [](const EventDecl& left, const EventDecl& right)
                      {
                          return left.event_name < right.event_name;
                      });

    std::vector<KeyDecl> sorted_keys = ffi_data.keys;
    std::ranges::sort(sorted_keys,
                      [](const KeyDecl& left, const KeyDecl& right)
                      {
                          return left.key_name < right.key_name;
                      });

    // One partition shared by every sub-generator, so the raw interface a wrapper calls and
    // the type it names always resolve to the same module.
    const FortranModulePlan plan = BuildFortranModulePlan(ffi_data);
    std::set<std::string> generated_files;

    // 1. Raw C interface modules, one per area, plus the umbrella (kwxffi_gen.f90) that
    //    re-exports them so hand-written `use kwxffi` code keeps working.
    GenerateInterfaceModules(ffi_data, plan, sorted_events, sorted_keys, outDir, generated_files,
                             surface_recorder());
    GenerateInterfaceUmbrella(plan, outDir, generated_files);

    // 2. Idiomatic Fortran wrapper modules
    GenerateTypeTree(ffi_data, plan, outDir, generated_files);
    GenerateStringModule(plan, outDir, generated_files, surface_recorder());
    GenerateEventsModule(ffi_data, plan, outDir, generated_files);
    GenerateClassModules(ffi_data, plan, outDir, generated_files, diagnostics_, surface_recorder());
    GenerateFreeFunctionModule(ffi_data, plan, outDir, generated_files, diagnostics_,
                               surface_recorder());

    // Every file is registered before the sweep, so a file this run did not write is either
    // stale (removed) or not generated at all.
    const std::size_t removed_count =
        RemoveStaleGeneratedFiles(outDir, generated_files, std::string_view(".f90"));
    if (removed_count > 0)
    {
        std::println(stderr, "  Removed {} stale generated file(s)", removed_count);
    }

    if (surface_recorder() != nullptr)
    {
        RecordSurfaceAppLayer();
    }

    std::println(stderr, "Fortran: generated {} file(s) in {}", generated_files.size(),
                 outDir.string());
}

VerifyResult FortranEmitter::Verify(const ParsedFFI& /* ffi_data */, const fs::path& /* out_dir */)
{
    VerifyResult result;
    result.success = false;
    result.messages.emplace_back("Fortran verify: use 'kwxgen verify' command instead");
    return result;
}

// Root of every generated Fortran wrapper type. It owns the two handle fields that all
// wrapper types inherit.
static constexpr std::string_view FORTRAN_ROOT_CLASS = "wxObject";

// The FFI spells a few macro arguments with stray whitespace (TClass( wxArrayString)), so a
// name used as a type key is trimmed before it reaches the type tree.
[[nodiscard]] static std::string TrimFortranTypeName(std::string_view name)
{
    std::size_t first = 0;
    while (first < name.size() && std::isspace(static_cast<unsigned char>(name[first])) != 0)
    {
        ++first;
    }
    std::size_t last = name.size();
    while (last > first && std::isspace(static_cast<unsigned char>(name[last - 1])) != 0)
    {
        --last;
    }
    return std::string(name.substr(first, last - first));
}

// Class names a wrapper procedure declares as `class(<name>_t)` but the parsed model has no
// ClassInfo for: an internal implementation class whose header is outside the parsed surface
// (wxReadOnlyDC, wxFileDialogButtonImpl), a class defined by another translation unit
// (wxRichTextLine), or a plain typedef/enum the FFI spells with TClass(...) (wxCoord,
// wxDouble). Without its own type a wrapper degrades to type(c_ptr), so every name a signature
// references is collected here and given a type in the kwx_types tree.
[[nodiscard]] static std::set<std::string>
    CollectFortranReferencedClassNames(const ParsedFFI& ffi_data)
{
    std::set<std::string> referenced_names;

    const auto collect_from = [&referenced_names](const FunctionDecl& func)
    {
        for (const Param& param: func.params)
        {
            if (ClassifyFortranParam(param) != FortranParamKind::class_pointer)
            {
                continue;
            }
            const std::string class_name = TrimFortranTypeName(param.macro_arg);
            if (!class_name.empty())
            {
                referenced_names.insert(class_name);
            }
        }
        // Mirrors the returns_class branch of BuildFortranWrapperProcedure(): a wxString return
        // becomes a native Fortran string, so it never names a class type.
        if ((func.return_macro == "TClass" || func.return_macro == "TClassRef") &&
            !func.return_arg.empty() && TrimFortranTypeName(func.return_arg) != "wxString")
        {
            referenced_names.insert(TrimFortranTypeName(func.return_arg));
        }
    };

    for (const ClassInfo& class_info: ffi_data.classes)
    {
        for (const FunctionDecl& method: class_info.methods)
        {
            if (IsValidFunction(method))
            {
                collect_from(method);
            }
        }
    }
    for (const FunctionDecl& free_function: ffi_data.free_functions)
    {
        if (IsValidFunction(free_function))
        {
            collect_from(free_function);
        }
    }
    return referenced_names;
}

// Every class the model knows about: parsed classes, every parent named by the hierarchy,
// every mixin, and every class a signature references without a ClassInfo entry. A mixin is
// not itself instantiated by a consumer, but wrapper modules take `class(<mixin>_t)`
// arguments, so the type must exist.
[[nodiscard]] static std::set<std::string> CollectFortranClassNames(const ParsedFFI& ffi_data)
{
    std::set<std::string> class_names;
    for (const ClassInfo& class_info: ffi_data.classes)
    {
        class_names.insert(class_info.name);
    }
    for (const std::pair<const std::string, std::string>& parent_entry: ffi_data.parent_map)
    {
        class_names.insert(parent_entry.first);
        if (!parent_entry.second.empty())
        {
            class_names.insert(parent_entry.second);
        }
    }
    for (const std::pair<const std::string, std::vector<std::string>>& mixin_entry:
         ffi_data.mixin_map)
    {
        class_names.insert(mixin_entry.first);
        for (const std::string& mixin_name: mixin_entry.second)
        {
            class_names.insert(mixin_name);
        }
    }
    // A class only ever named by a signature still needs a type, or the wrapper that names it
    // falls back to type(c_ptr) and emits a signature that does not match the model.
    for (const std::string& referenced_name: CollectFortranReferencedClassNames(ffi_data))
    {
        class_names.insert(referenced_name);
    }
    class_names.insert(std::string(FORTRAN_ROOT_CLASS));
    return class_names;
}

// -------------------------------------------------------------------------
// Coverage report
// -------------------------------------------------------------------------

// Count the wrapper procedures a class module exposes, using the same C-name dedupe rule as
// CollectFortranClassProcedures(). Mixin methods belong to the consumer's module, so they
// are counted here as well. Counting the emitted procedures rather than the raw model keeps
// the parity gate honest about what the module really exposes.
static void CountFortranClassProcedures(const ClassInfo& class_info, const ParsedFFI& ffi_data,
                                        CoverageInfo& report)
{
    std::set<std::string> emitted_c_functions;
    size_t wrapped_count = 0;
    size_t collapsed_count = 0;

    const auto count_methods = [&](const ClassInfo& method_owner)
    {
        for (const FunctionDecl& method: method_owner.methods)
        {
            if (!IsValidFunction(method))
            {
                continue;
            }
            if (emitted_c_functions.insert(ToLower(CFuncName(method))).second)
            {
                ++wrapped_count;
            }
            else
            {
                ++collapsed_count;
            }
        }
    };

    count_methods(class_info);

    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        ffi_data.mixin_map.find(class_info.name);
    if (mixin_iter != ffi_data.mixin_map.end())
    {
        for (const std::string& mixin_name: mixin_iter->second)
        {
            for (const ClassInfo& mixin_class: ffi_data.classes)
            {
                if (mixin_class.name == mixin_name)
                {
                    count_methods(mixin_class);
                    break;
                }
            }
        }
    }

    report.method_counts_by_class[class_info.name] = wrapped_count;
    if (collapsed_count != 0)
    {
        report.deduplicated_method_counts_by_class[class_info.name] = collapsed_count;
        report.deduplicated_method_count += collapsed_count;
    }
}

// Every parsed class plus every synthesized parent and mixin is represented in
// kwx_types.f90, so the whole type set counts as wrapped. A class contributes method counts
// only when GenerateClassModules() actually writes a module for it, so the report measures
// the emitted wrapper surface rather than the type tree.
std::size_t FortranEmitter::ErrorCount() const
{
    // Wrapper diagnostics live in diagnostics_; an I/O failure reported through
    // ReportDiagnostic() lands in the base counters, so a run must add both.
    std::size_t error_count = LanguageEmitter::ErrorCount();
    for (const FortranDiagnostic& diagnostic: diagnostics_)
    {
        if (diagnostic.severity == FortranDiagnostic::Severity::error)
        {
            ++error_count;
        }
    }
    return error_count;
}

std::size_t FortranEmitter::WarningCount() const
{
    std::size_t warning_count = LanguageEmitter::WarningCount();
    for (const FortranDiagnostic& diagnostic: diagnostics_)
    {
        if (diagnostic.severity == FortranDiagnostic::Severity::warning)
        {
            ++warning_count;
        }
    }
    return warning_count;
}

CoverageInfo FortranEmitter::Coverage(const ParsedFFI& ffi_data) const
{
    CoverageInfo report;
    report.free_function_count = ffi_data.free_functions.size();
    report.event_count = ffi_data.events.size();
    report.key_count = ffi_data.keys.size();
    report.constant_count = ffi_data.constants.size();

    // Count from the same source GenerateClassModules() iterates, so a class the emitter skips
    // can never be reported as wrapped.
    const std::unordered_set<std::string> wrapped_names = CollectWrappedClasses(ffi_data);
    for (const std::string& class_name: CollectFortranClassNames(ffi_data))
    {
        if (wrapped_names.contains(class_name))
        {
            report.wrapped_classes.push_back(class_name);
        }
    }

    // Mirror GenerateClassModules(): a class gets a module only when it owns at least one
    // valid method and its module name does not collide with an earlier class.
    std::set<std::string> generated_modules;
    for (const std::string& class_name: report.wrapped_classes)
    {
        const ClassInfo* class_info = nullptr;
        for (const ClassInfo& candidate: ffi_data.classes)
        {
            if (candidate.name == class_name)
            {
                class_info = &candidate;
                break;
            }
        }
        if (class_info == nullptr)
        {
            continue;
        }

        bool has_valid_method = false;
        for (const FunctionDecl& method: class_info->methods)
        {
            if (IsValidFunction(method))
            {
                has_valid_method = true;
                break;
            }
        }
        if (!has_valid_method)
        {
            continue;
        }

        if (!generated_modules.insert(FortranClassModuleName(class_name)).second)
        {
            continue;
        }

        CountFortranClassProcedures(*class_info, ffi_data, report);
    }

    return report;
}

// -------------------------------------------------------------------------
// Events
// -------------------------------------------------------------------------

void FortranEmitter::GenerateEvents(const std::vector<EventDecl>& events, std::ostream& output,
                                    SurfaceRecorder* recorder, const std::string& file)
{
    output << "    ! Events\n\n";

    for (const auto& event: events)
    {
        const std::string fname = FortranName(event.export_name);
        output << "    integer(c_int) function " << fname << "() &\n";
        output << "        bind(C, name='" << event.export_name << "')\n";
        output << "      import :: c_int\n";
        output << "    end function\n\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = fname;
            item.usage = fname + "()";
            item.form = "function";
            item.type = "integer(c_int)";
            item.anchor = "integer(c_int) function " + fname + "(";
            recorder->AddEvent(std::move(item));
        }
    }
    if (recorder != nullptr)
    {
        recorder->SetGroupFile("events", file);
    }

    std::println(stderr, "  Events:           {:L}", events.size());
}

// -------------------------------------------------------------------------
// Keys
// -------------------------------------------------------------------------

void FortranEmitter::GenerateKeys(const std::vector<KeyDecl>& keys, std::ostream& output,
                                  SurfaceRecorder* recorder, const std::string& file)
{
    output << "    ! Keys\n\n";

    for (const auto& key_decl: keys)
    {
        const std::string fname = FortranName(key_decl.export_name);
        output << "    integer(c_int) function " << fname << "() &\n";
        output << "        bind(C, name='" << key_decl.export_name << "')\n";
        output << "      import :: c_int\n";
        output << "    end function\n\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = fname;
            item.usage = fname + "()";
            item.form = "function";
            item.type = "integer(c_int)";
            item.anchor = "integer(c_int) function " + fname + "(";
            recorder->AddKey(std::move(item));
        }
    }
    if (recorder != nullptr)
    {
        recorder->SetGroupFile("keys", file);
    }

    std::println(stderr, "  Keys:             {:L}", keys.size());
}

// -------------------------------------------------------------------------
// Constants
// -------------------------------------------------------------------------

void FortranEmitter::GenerateConstants(const ParsedFFI& ffi_data, std::ostream& output,
                                       SurfaceRecorder* recorder, const std::string& file)
{
    output << "    ! Constants\n\n";
    if (recorder != nullptr)
    {
        recorder->SetGroupFile("constants", file);
    }

    const std::map<std::string, ConstantFortranName> constant_names = BuildConstantNames(ffi_data);

    std::vector<ConstantDecl> sorted_constants = ffi_data.constants;
    std::ranges::sort(sorted_constants,
                      [](const ConstantDecl& left, const ConstantDecl& right)
                      {
                          return left.export_name < right.export_name;
                      });

    std::set<std::string> emitted_constant_exports;
    for (const auto& constant: sorted_constants)
    {
        // BuildConstantNames() maps a duplicate export name to the first declaration's
        // identifier, so emitting the second copy would declare the same interface twice.
        if (!emitted_constant_exports.insert(constant.export_name).second)
        {
            continue;
        }
        if (constant.return_type == "wxString*")
        {
            // The C accessor allocates a wxString the caller owns. Its idiomatic form is a
            // native Fortran string, emitted with the other typed wrappers in
            // wx_free_functions.f90; only the raw C binding stays here, under its C export
            // name, so the wrapper never has to shadow the identifier it exposes.
            output << "    type(c_ptr) function "
                   << FortranCInterfaceIdentifier(constant.export_name) << "() &\n";
            output << "        bind(C, name='" << constant.export_name << "')\n";
            output << "      import :: c_ptr\n";
            output << "    end function\n\n";
            continue;
        }

        std::string fType;
        std::string importSym;
        if (constant.return_type.find('*') != std::string::npos)
        {
            fType = "type(c_ptr)";
            importSym = "c_ptr";
        }
        else
        {
            fType = "integer(c_int)";
            importSym = "c_int";
        }

        const ConstantFortranName& fortran_name = constant_names.at(constant.export_name);
        if (fortran_name.renamed)
        {
            output << "    ! " << FortranName(constant.export_name) << " renamed to "
                   << fortran_name.name << ":\n";
            output << "    ! Fortran identifiers are case-insensitive.\n";
        }
        output << "    " << fType << " function " << fortran_name.name << "() &\n";
        output << "        bind(C, name='" << constant.export_name << "')\n";
        output << "      import :: " << importSym << "\n";
        output << "    end function\n\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = fortran_name.name;
            item.usage = fortran_name.name + "()";
            item.form = "function";
            item.type = fType;
            const std::unordered_map<std::string, long long>::const_iterator value_iter =
                ffi_data.constant_values.find(constant.constant_name);
            if (!fType.starts_with("type(") && value_iter != ffi_data.constant_values.end())
            {
                item.value = value_iter->second;
            }
            item.anchor = fType + " function " + fortran_name.name + "(";
            recorder->AddConstant(std::move(item));
        }
    }

    std::println(stderr, "  Constants:        {:L}", sorted_constants.size());
}

// -------------------------------------------------------------------------
// Classes
// -------------------------------------------------------------------------

// Write the raw interfaces of one class into its area module. Returns the number of
// interfaces written; a class whose declarations are all invalid still contributes its
// heading comment, exactly as the previous single-module output did.
std::size_t FortranEmitter::GenerateClassInterfaces(const ClassInfo& class_info,
                                                    std::ostream& output,
                                                    std::set<std::string>& emitted_interfaces)
{
    if (class_info.methods.empty())
    {
        return 0;
    }

    output << "    ! " << class_info.name << "\n\n";

    std::size_t method_count = 0;
    for (const auto& func: class_info.methods)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        // Fortran is case-insensitive, so two C exports that differ only in case
        // (`wxVariant_Unshare` vs `wxVariant_UnShare`) cannot both be declared. Keep the
        // first; the other stays available in the case-sensitive bindings.
        const std::string identifier = ToLower(FortranCInterfaceIdentifier(CFuncName(func)));
        if (!emitted_interfaces.insert(identifier).second)
        {
            std::println(stderr,
                         "Fortran: {}::{} shares a case-insensitive identifier with an "
                         "earlier declaration and is not emitted",
                         class_info.name, func.method_name);
            continue;
        }
        EmitFunctionInterface(output, func);
        output << "\n";
        ++method_count;
    }
    return method_count;
}

// -------------------------------------------------------------------------
// Free Functions
// -------------------------------------------------------------------------

// Write the free-function interfaces, skipping any identifier already emitted into the same
// module. Fortran is case-insensitive, so two exports that differ only in case cannot both be
// declared; the first one wins.
static void EmitFreeFunctionInterfaces(const ParsedFFI& ffi_data, std::ostream& output,
                                       std::set<std::string>& emitted_interfaces)
{
    if (ffi_data.free_functions.empty())
    {
        return;
    }

    output << "    ! Free functions\n\n";

    std::size_t count = 0;
    for (const FunctionDecl& func: ffi_data.free_functions)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        const std::string interface_name = ToLower(FortranCInterfaceIdentifier(CFuncName(func)));
        if (!emitted_interfaces.insert(interface_name).second)
        {
            continue;
        }
        EmitFunctionInterface(output, func);
        output << "\n";
        ++count;
    }

    std::println(stderr, "  Free functions:   {:L}", count);
}

void FortranEmitter::GenerateFreeFunctions(const ParsedFFI& ffi_data, std::ostream& output)
{
    std::set<std::string> emitted_interfaces;
    EmitFreeFunctionInterfaces(ffi_data, output, emitted_interfaces);
}

// -------------------------------------------------------------------------
// kwxffi_<area>.f90 — raw C interface modules
// -------------------------------------------------------------------------

// Emit the enumeration values the C surface accepts as a plain integer but exports no accessor
// for (see ENUM_CONSTANTS).  They have no C symbol, so they cannot be `bind(C)` interface
// functions like every other constant: they are module `parameter` declarations, written after
// the interface block because an interface body may only declare procedures.
static void EmitFortranEnumConstants(const ParsedFFI& ffi_data, std::ostream& output,
                                     SurfaceRecorder* recorder)
{
    const std::vector<EnumConstant> enum_constants = CollectEnumConstants(ffi_data);
    if (enum_constants.empty())
    {
        return;
    }

    output << "  ! Enumeration values accepted as plain integers by the C surface.\n";
    for (const EnumConstant& enum_constant: enum_constants)
    {
        const std::string enum_name(enum_constant.name);
        output << "  integer(c_int), parameter :: " << enum_name << " = " << enum_constant.value
               << "\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = enum_name;
            item.usage = enum_name;
            item.form = "const";
            item.type = "integer(c_int)";
            item.value = enum_constant.value;
            item.anchor = "  integer(c_int), parameter :: " + enum_name + " =";
            recorder->AddConstant(std::move(item));
        }
    }
    output << "\n";
}

// Write one interface module per area. Fortran modules are the unit of recompilation, so an
// area module only ever changes when one of its own declarations changes: editing a grid
// method no longer invalidates the 800-odd modules that never mention grid.
void FortranEmitter::GenerateInterfaceModules(
    const ParsedFFI& ffi_data, const FortranModulePlan& plan, const std::vector<EventDecl>& events,
    const std::vector<KeyDecl>& keys, const fs::path& outDir,
    std::set<std::string>& generated_files, SurfaceRecorder* recorder)
{
    std::size_t class_method_count = 0;
    for (const std::string& module_name: plan.interface_modules)
    {
        ConditionalFileWriter output(outDir / (module_name + ".f90"));
        std::set<std::string> emitted_interfaces;

        output << "! Code generated by kwxgen. DO NOT EDIT.\n";
        output << "module " << module_name << "\n";
        output << "  use, intrinsic :: iso_c_binding\n";
        output << "  implicit none\n\n";
        output << "  interface\n\n";

        // The global module owns everything that is not a class member. Keeping events,
        // keys, constants and free functions out of `core` means a new constant cannot
        // invalidate the core classes.
        const bool record_module =
            recorder != nullptr && module_name == plan.global_interface_module;
        if (record_module)
        {
            recorder->BeginFile(module_name + ".f90");
        }
        if (module_name == plan.global_interface_module)
        {
            // Fortran is case-insensitive and the same C symbol can be declared twice, so
            // events, keys, free functions and this module's class interfaces share one
            // lowercased identifier set. The first declaration wins; the other stays available
            // in the case-sensitive bindings.
            std::vector<EventDecl> unique_events;
            unique_events.reserve(events.size());
            for (const EventDecl& event: events)
            {
                if (emitted_interfaces.insert(ToLower(FortranName(event.export_name))).second)
                {
                    unique_events.push_back(event);
                }
            }
            std::vector<KeyDecl> unique_keys;
            unique_keys.reserve(keys.size());
            for (const KeyDecl& key_decl: keys)
            {
                if (emitted_interfaces.insert(ToLower(FortranName(key_decl.export_name))).second)
                {
                    unique_keys.push_back(key_decl);
                }
            }
            GenerateEvents(unique_events, output, recorder, module_name + ".f90");
            GenerateKeys(unique_keys, output, recorder, module_name + ".f90");
            GenerateConstants(ffi_data, output, recorder, module_name + ".f90");
            EmitFreeFunctionInterfaces(ffi_data, output, emitted_interfaces);
        }

        const std::map<std::string, std::vector<std::string>>::const_iterator class_iter =
            plan.interface_module_classes.find(module_name);
        if (class_iter != plan.interface_module_classes.end())
        {
            for (const std::string& class_name: class_iter->second)
            {
                for (const ClassInfo& class_info: ffi_data.classes)
                {
                    if (class_info.name == class_name)
                    {
                        class_method_count +=
                            GenerateClassInterfaces(class_info, output, emitted_interfaces);
                        break;
                    }
                }
            }
        }

        output << "  end interface\n\n";
        if (module_name == plan.global_interface_module)
        {
            // Emitted after `end interface`: an interface body declares only procedures, so a
            // `parameter` declaration there would be rejected by gfortran.
            EmitFortranEnumConstants(ffi_data, output, record_module ? recorder : nullptr);
        }
        output << "end module " << module_name << "\n";
        if (record_module)
        {
            recorder->EndFile(output.str());
        }
        generated_files.insert(module_name + ".f90");
    }

    std::println(stderr, "  Class methods:    {:L}", class_method_count);
    std::println(stderr, "  Interface modules: {:L}", plan.interface_modules.size());
}

// kwxffi_gen.f90 re-exports every area module under the historical module name, so existing
// consumer code keeps compiling unchanged. New consumer code should `use` the area module it
// needs instead: going through this umbrella re-couples the whole tree to every change.
void FortranEmitter::GenerateInterfaceUmbrella(const FortranModulePlan& plan,
                                               const fs::path& outDir,
                                               std::set<std::string>& generated_files)
{
    ConditionalFileWriter output(outDir / "kwxffi_gen.f90");

    output << "! Code generated by kwxgen. DO NOT EDIT.\n";
    output
        << "! Umbrella module. Prefer importing `kwxffi_<area>` directly with an `only:` list.\n";
    output << "! This module depends on every area module, so any raw interface change invalidates "
              "it.\n";
    output << "module kwxffi\n";
    output << "  use, intrinsic :: iso_c_binding\n";
    for (const std::string& module_name: plan.interface_modules)
    {
        output << "  use " << module_name << "\n";
    }
    output << "  implicit none\n";
    output << "end module kwxffi\n";
    generated_files.insert("kwxffi_gen.f90");
}

// -------------------------------------------------------------------------
// kwx_types.f90 — Generated class type tree
// -------------------------------------------------------------------------

// Map every model class name to its Fortran type identifier. Names arrive sorted so the
// assignment — and any collision suffix — is deterministic across runs.
[[nodiscard]] static std::map<std::string, std::string>
    BuildFortranTypeIdentifiers(const std::set<std::string>& class_names)
{
    std::map<std::string, std::string> identifiers;
    std::set<std::string> used_identifiers;

    for (const std::string& class_name: class_names)
    {
        std::string identifier =
            FortranSanitizeIdentifier(class_name, FORTRAN_TYPE_IDENTIFIER_BASE_MAX);
        if (used_identifiers.contains(identifier))
        {
            const std::string base_identifier = identifier;
            for (size_t ordinal = 2;; ++ordinal)
            {
                identifier = base_identifier + "_" + std::to_string(ordinal);
                if (!used_identifiers.contains(identifier))
                {
                    break;
                }
            }
            std::println(stderr,
                         "Fortran type tree: '{}' collides with an existing identifier, using '{}'",
                         class_name, identifier);
        }
        used_identifiers.insert(identifier);
        identifiers.insert_or_assign(class_name, identifier);
    }
    return identifiers;
}

// Fortran requires the parent type to be declared before the type that extends it, so the
// emission order must be a topological order of the parent relation. Kahn's algorithm gives
// that order; any class left unplaced is appended in name order so the output stays complete
// even if the hierarchy was malformed.
[[nodiscard]] static std::vector<std::string>
    TopologicalClassOrder(const std::map<std::string, std::string>& parents,
                          const std::set<std::string>& class_names, std::string_view root_class)
{
    std::map<std::string, std::vector<std::string>> children;
    std::map<std::string, size_t> pending_parents;
    for (const std::string& class_name: class_names)
    {
        const std::map<std::string, std::string>::const_iterator parent_iter =
            parents.find(class_name);
        if (parent_iter == parents.end())
        {
            continue;  // the root type is emitted separately
        }
        children[parent_iter->second].push_back(class_name);
        ++pending_parents[class_name];
    }

    std::vector<std::string> ordered_classes;
    ordered_classes.reserve(class_names.size());

    // `class_names` is sorted, so this queue is deterministic.
    std::vector<std::string> ready { std::string(root_class) };
    for (size_t next = 0; next < ready.size(); ++next)
    {
        const std::string& parent_name = ready[next];
        const std::map<std::string, std::vector<std::string>>::const_iterator child_iter =
            children.find(parent_name);
        if (child_iter == children.end())
        {
            continue;
        }
        for (const std::string& child_name: child_iter->second)
        {
            size_t& remaining = pending_parents[child_name];
            --remaining;
            if (remaining == 0)
            {
                ordered_classes.push_back(child_name);
                ready.push_back(child_name);
            }
        }
    }

    if (ordered_classes.size() + 1 != class_names.size())
    {
        const std::set<std::string> placed(ordered_classes.begin(), ordered_classes.end());
        for (const std::string& class_name: class_names)
        {
            if (class_name != root_class && !placed.contains(class_name))
            {
                std::println(stderr, "Fortran type tree: '{}' is unreachable from the root type",
                             class_name);
                ordered_classes.push_back(class_name);
            }
        }
    }

    return ordered_classes;
}

// Break inheritance cycles. Fortran rejects a circular type extension, and the parsed
// hierarchy is not guaranteed acyclic: a malformed input can make two classes each other's
// parent. Each cycle is broken at its lexicographically first member, which extends the root
// type instead, and the affected classes are reported.
static void BreakFortranParentCycles(std::map<std::string, std::string>& parents,
                                     std::string_view root_class)
{
    std::set<std::string> resolved;
    for (const std::pair<const std::string, std::string>& parent_entry: parents)
    {
        std::set<std::string> chain;
        std::string current = parent_entry.first;
        while (current != root_class)
        {
            if (chain.contains(current))
            {
                // `current` starts the cycle. Walk the cycle to find its first member.
                std::string first_member = current;
                std::string walker = parents.at(current);
                while (walker != current)
                {
                    first_member = std::min(first_member, walker);
                    walker = parents.at(walker);
                }
                if (resolved.contains(first_member))
                {
                    break;
                }
                resolved.insert(first_member);
                parents.insert_or_assign(first_member, std::string(root_class));
                std::println(stderr, "Fortran type tree: inheritance cycle broken at '{}'",
                             first_member);
                break;
            }
            chain.insert(current);
            const std::map<std::string, std::string>::const_iterator parent_iter =
                parents.find(current);
            if (parent_iter == parents.end())
            {
                break;
            }
            current = parent_iter->second;
        }
    }
}

// Emit one `use <module>, only: <names>` statement. The import list is wrapped with a
// continuation ampersand so a module that references many types still produces a legal
// free-form source line.
static void EmitFortranUse(std::ostream& output, const std::string& module_name,
                           const std::set<std::string>& names, std::size_t indent)
{
    if (names.empty())
    {
        return;
    }

    std::string line(indent, ' ');
    line += "use ";
    line += module_name;
    line += ", only: ";

    std::size_t remaining = names.size();
    for (const std::string& name: names)
    {
        const std::string piece = name + (remaining > 1 ? ", " : "");
        if (line.size() + piece.size() > FORTRAN_USE_LINE_LIMIT)
        {
            line += " &";
            output << line << "\n";
            line.assign(indent + 4, ' ');
        }
        line += piece;
        --remaining;
    }
    output << line << "\n";
}

// Write one statement, breaking an over-long argument list at ", " boundaries with a trailing
// continuation ampersand and the continuation indented to `indent`. Text that already fits on a
// single line is emitted unchanged, so short statements stay byte-identical.
[[nodiscard]] static std::string WrapFortranContinuation(const std::string& prefix,
                                                         const std::string& body,
                                                         const std::string& suffix,
                                                         std::size_t indent)
{
    std::string wrapped = prefix + body + suffix;
    if (wrapped.size() <= FORTRAN_SOURCE_LINE_LIMIT)
    {
        return wrapped;
    }

    wrapped.clear();
    std::string line = prefix;
    std::size_t piece_start = 0;
    while (piece_start <= body.size())
    {
        const std::size_t separator = body.find(", ", piece_start);
        const std::size_t piece_end =
            (separator == std::string::npos) ? body.size() : (separator + 2);
        const std::string piece = body.substr(piece_start, piece_end - piece_start);
        if (line.size() + piece.size() > FORTRAN_SOURCE_LINE_LIMIT && line.size() > indent)
        {
            wrapped += line;
            wrapped += " &\n";
            line.assign(indent, ' ');
        }
        line += piece;
        if (separator == std::string::npos)
        {
            break;
        }
        piece_start = piece_end;
    }
    wrapped += line;
    wrapped += suffix;
    return wrapped;
}

// Resolve the type each class extends. An empty, self-referential, or unknown parent extends
// the root type, which keeps a malformed hierarchy from producing invalid Fortran.
[[nodiscard]] static std::map<std::string, std::string>
    BuildFortranParentMap(const ParsedFFI& ffi_data, const std::set<std::string>& class_names)
{
    std::map<std::string, std::string> parents;
    for (const std::string& class_name: class_names)
    {
        if (class_name == FORTRAN_ROOT_CLASS)
        {
            continue;
        }
        std::string parent_name;
        const std::unordered_map<std::string, std::string>::const_iterator parent_iter =
            ffi_data.parent_map.find(class_name);
        if (parent_iter != ffi_data.parent_map.end())
        {
            parent_name = parent_iter->second;
        }
        if (parent_name.empty() || parent_name == class_name || !class_names.contains(parent_name))
        {
            parent_name = std::string(FORTRAN_ROOT_CLASS);
        }
        parents.insert_or_assign(class_name, parent_name);
    }
    return parents;
}

// Build the area partition shared by every generated file. See FortranModulePlan for why the
// partition exists and fortran_areas.h for the classification itself.
[[nodiscard]] static FortranModulePlan BuildFortranModulePlan(const ParsedFFI& ffi_data)
{
    FortranModulePlan plan;
    const std::string root_class(FORTRAN_ROOT_CLASS);
    const std::set<std::string> class_names = CollectFortranClassNames(ffi_data);

    plan.class_parent = BuildFortranParentMap(ffi_data, class_names);
    BreakFortranParentCycles(plan.class_parent, FORTRAN_ROOT_CLASS);

    for (const std::string& class_name: class_names)
    {
        plan.class_area.insert_or_assign(
            class_name, std::string(fortran_areas::FortranAreaForClass(class_name)));
    }

    // ---- Type modules -------------------------------------------------------
    std::set<std::string> areas;
    for (const std::pair<const std::string, std::string>& entry: plan.class_area)
    {
        if (entry.first != root_class)
        {
            areas.insert(entry.second);
        }
    }

    const std::vector<std::string> area_list(areas.begin(), areas.end());
    const std::size_t area_count = area_list.size();
    std::map<std::string, std::size_t> area_index;
    for (std::size_t index = 0; index < area_count; ++index)
    {
        area_index.emplace(area_list[index], index);
    }

    std::vector<std::vector<bool>> reachable(area_count, std::vector<bool>(area_count, false));
    for (const std::pair<const std::string, std::string>& entry: plan.class_parent)
    {
        const std::string& from_area = plan.class_area.at(entry.first);
        const std::string& to_area = plan.class_area.at(entry.second);
        if (from_area != to_area)
        {
            reachable[area_index.at(from_area)][area_index.at(to_area)] = true;
        }
    }

    // Transitive closure. Two areas whose classes extend one another would need each other's
    // module file, which Fortran cannot express, so they are emitted as one module.
    for (std::size_t pivot = 0; pivot < area_count; ++pivot)
    {
        for (std::size_t from = 0; from < area_count; ++from)
        {
            if (!reachable[from][pivot])
            {
                continue;
            }
            for (std::size_t to = 0; to < area_count; ++to)
            {
                if (reachable[pivot][to])
                {
                    reachable[from][to] = true;
                }
            }
        }
    }

    std::map<std::string, std::string> area_component;
    std::map<std::string, std::size_t> component_members;
    for (std::size_t index = 0; index < area_count; ++index)
    {
        // The component is named after its lexicographically first area, which is stable
        // across runs and orders the emitted files predictably.
        std::string representative = area_list[index];
        for (std::size_t other = 0; other < area_count; ++other)
        {
            if (reachable[index][other] && reachable[other][index])
            {
                representative = std::min(representative, area_list[other]);
            }
        }
        area_component.emplace(area_list[index], representative);
        ++component_members[representative];
    }

    for (const std::pair<const std::string, std::size_t>& entry: component_members)
    {
        if (entry.second > 1)
        {
            std::println(stderr,
                         "Fortran type tree: {} areas merged into {} because their classes "
                         "extend one another",
                         entry.second, fortran_areas::FortranAreaTypeModule(entry.first));
        }
    }

    // Component dependency graph, then a deterministic topological order.
    std::map<std::string, std::set<std::string>> component_dependencies;
    for (std::size_t from = 0; from < area_count; ++from)
    {
        for (std::size_t to = 0; to < area_count; ++to)
        {
            if (!reachable[from][to])
            {
                continue;
            }
            const std::string& from_component = area_component.at(area_list[from]);
            const std::string& to_component = area_component.at(area_list[to]);
            if (from_component != to_component)
            {
                component_dependencies[from_component].insert(to_component);
            }
        }
    }

    std::set<std::string> pending_components;
    for (const std::pair<const std::string, std::size_t>& entry: component_members)
    {
        pending_components.insert(entry.first);
    }

    std::vector<std::string> component_order;
    component_order.reserve(pending_components.size());
    while (!pending_components.empty())
    {
        bool emitted = false;
        for (const std::string& candidate: pending_components)
        {
            bool ready = true;
            const std::map<std::string, std::set<std::string>>::const_iterator dependency_iter =
                component_dependencies.find(candidate);
            if (dependency_iter != component_dependencies.end())
            {
                for (const std::string& dependency: dependency_iter->second)
                {
                    if (pending_components.contains(dependency))
                    {
                        ready = false;
                        break;
                    }
                }
            }
            if (!ready)
            {
                continue;
            }
            component_order.push_back(candidate);
            pending_components.erase(candidate);
            emitted = true;
            break;
        }
        if (!emitted)
        {
            // The closure above should have merged every cycle; keep the output complete
            // rather than dropping areas if one survived anyway.
            for (const std::string& leftover: pending_components)
            {
                component_order.push_back(leftover);
            }
            break;
        }
    }

    // The root type lives in its own module so that every other type module imports one
    // small, stable file.
    plan.class_type_module.insert_or_assign(root_class,
                                            std::string(fortran_areas::TYPE_BASE_MODULE));
    for (const std::pair<const std::string, std::string>& entry: plan.class_area)
    {
        if (entry.first == root_class)
        {
            continue;
        }
        plan.class_type_module.insert_or_assign(
            entry.first, fortran_areas::FortranAreaTypeModule(area_component.at(entry.second)));
    }

    // Classes within a module keep the global parent-before-child order.
    const std::vector<std::string> ordered_classes =
        TopologicalClassOrder(plan.class_parent, class_names, FORTRAN_ROOT_CLASS);
    for (const std::string& class_name: ordered_classes)
    {
        plan.type_module_classes[plan.class_type_module.at(class_name)].push_back(class_name);
    }

    for (const std::string& class_name: ordered_classes)
    {
        const std::string& module_name = plan.class_type_module.at(class_name);
        const std::string& parent_name = plan.class_parent.at(class_name);
        const std::string& parent_module = plan.class_type_module.at(parent_name);
        if (parent_module != module_name)
        {
            plan.type_module_imports[module_name][parent_module].insert(parent_name);
        }
    }

    for (const std::string& component: component_order)
    {
        const std::string module_name = fortran_areas::FortranAreaTypeModule(component);
        if (plan.type_module_classes.contains(module_name))
        {
            plan.type_module_order.push_back(module_name);
        }
    }

    // ---- Raw interface modules ---------------------------------------------
    plan.global_interface_module =
        fortran_areas::FortranAreaInterfaceModule(fortran_areas::AREA_GLOBAL);
    plan.interface_modules.insert(plan.global_interface_module);

    for (const EventDecl& event: ffi_data.events)
    {
        plan.interface_module.insert_or_assign(FortranName(event.export_name),
                                               plan.global_interface_module);
    }
    for (const KeyDecl& key_decl: ffi_data.keys)
    {
        plan.interface_module.insert_or_assign(FortranName(key_decl.export_name),
                                               plan.global_interface_module);
    }

    const std::map<std::string, ConstantFortranName> constant_names = BuildConstantNames(ffi_data);
    for (const ConstantDecl& constant: ffi_data.constants)
    {
        const std::map<std::string, ConstantFortranName>::const_iterator name_iter =
            constant_names.find(constant.export_name);
        if (name_iter == constant_names.end())
        {
            continue;
        }
        // A wxString*-valued constant keeps its C export spelling in the raw module; every
        // other constant is declared under the identifier BuildConstantNames assigned.
        const std::string identifier = (constant.return_type == "wxString*") ?
                                           FortranCInterfaceIdentifier(constant.export_name) :
                                           name_iter->second.name;
        plan.interface_module.insert_or_assign(identifier, plan.global_interface_module);
    }

    for (const FunctionDecl& func: ffi_data.free_functions)
    {
        if (IsValidFunction(func))
        {
            plan.interface_module.insert_or_assign(FortranCInterfaceIdentifier(CFuncName(func)),
                                                   plan.global_interface_module);
        }
    }

    for (const ClassInfo& class_info: ffi_data.classes)
    {
        if (class_info.methods.empty())
        {
            continue;
        }
        const std::map<std::string, std::string>::const_iterator area_iter =
            plan.class_area.find(class_info.name);
        if (area_iter == plan.class_area.end())
        {
            continue;
        }
        const std::string module_name =
            fortran_areas::FortranAreaInterfaceModule(area_iter->second);
        plan.interface_modules.insert(module_name);
        plan.interface_module_classes[module_name].push_back(class_info.name);
        for (const FunctionDecl& method: class_info.methods)
        {
            if (IsValidFunction(method))
            {
                plan.interface_module.insert_or_assign(
                    FortranCInterfaceIdentifier(CFuncName(method)), module_name);
            }
        }
    }

    return plan;
}

// The `use` statements one wrapper module needs: the type modules declaring every wrapper
// type it names, and the raw interface modules declaring every C function it calls. Each
// import carries an `only:` list, so a change elsewhere in an area module still costs a
// recompile but never an ambiguous name.
[[nodiscard]] static std::string BuildFortranModuleImports(
    const FortranModulePlan& plan, const std::map<std::string, std::string>& type_names,
    const std::set<std::string>& used_types, const std::set<std::string>& used_interfaces)
{
    std::map<std::string, std::set<std::string>> imports;

    for (const std::string& class_name: used_types)
    {
        const std::map<std::string, std::string>::const_iterator module_iter =
            plan.class_type_module.find(class_name);
        const std::map<std::string, std::string>::const_iterator name_iter =
            type_names.find(class_name);
        if (module_iter == plan.class_type_module.end() || name_iter == type_names.end())
        {
            continue;
        }
        imports[module_iter->second].insert(name_iter->second + "_t");
        imports[module_iter->second].insert(name_iter->second + "_from_ptr");
    }

    for (const std::string& interface_name: used_interfaces)
    {
        const std::map<std::string, std::string>::const_iterator module_iter =
            plan.interface_module.find(interface_name);
        if (module_iter == plan.interface_module.end())
        {
            // Leave an interface the model does not declare out of the import list: the
            // generated call then fails to compile, which is the same signal the previous
            // single-module output gave.
            continue;
        }
        imports[module_iter->second].insert(interface_name);
    }

    std::ostringstream text;
    for (const std::pair<const std::string, std::set<std::string>>& entry: imports)
    {
        EmitFortranUse(text, entry.first, entry.second, 4);
    }
    return text.str();
}

// Emit the module function that wraps a raw C pointer in the matching derived type.
// `owned` is optional so a borrowed handle — the common case for getters — never deletes
// an object the C++ side still owns.
static void EmitFromPtr(std::ostream& output, const std::string& type_name)
{
    output << "    function " << type_name << "_from_ptr(ptr, owned) result(obj)\n";
    output << "        type(c_ptr), intent(in), value :: ptr\n";
    output << "        logical, intent(in), optional :: owned\n";
    output << "        type(" << type_name << "_t) :: obj\n";
    output << "        obj%ptr = ptr\n";
    output << "        if (present(owned)) obj%owned = owned\n";
    output << "    end function " << type_name << "_from_ptr\n\n";
}

void FortranEmitter::GenerateTypeTree(const ParsedFFI& ffi_data, const FortranModulePlan& plan,
                                      const fs::path& outDir,
                                      std::set<std::string>& generated_files)
{
    // Every class the model knows about: parsed classes, every parent named by the hierarchy,
    // and every mixin. A mixin is not itself instantiated by a consumer, but wrapper modules
    // take `class(<mixin>_t)` arguments, so the type must exist.
    const std::set<std::string> class_names = CollectFortranClassNames(ffi_data);
    const std::map<std::string, std::string> identifiers = BuildFortranTypeIdentifiers(class_names);
    const std::string root_type = identifiers.at(std::string(FORTRAN_ROOT_CLASS));

    // 1. The base module: the root type and the two handle fields every other type inherits.
    //    It is emitted separately from the areas because every type module imports it, so it
    //    must stay as small and as stable as possible.
    {
        ConditionalFileWriter output(outDir / "kwx_types_base.f90");

        output << "! Code generated by kwxgen. DO NOT EDIT.\n";
        output << "module kwx_types_base\n";
        output << "    use, intrinsic :: iso_c_binding\n";
        output << "    implicit none\n";
        output << "    private\n\n";

        output << "    type, public :: " << root_type << "_t\n";
        output << "        type(c_ptr) :: ptr = c_null_ptr\n";
        output << "        logical :: owned = .false.\n";
        output << "    contains\n";
        output << "        procedure :: is_valid => " << root_type << "_is_valid\n";
        output << "    end type " << root_type << "_t\n\n";

        // A wrapper module in another file calls the handle builder, so it cannot be a
        // private module procedure.
        output << "    public :: " << root_type << "_from_ptr\n\n";
        output << "contains\n\n";

        output << "    pure logical function " << root_type << "_is_valid(self) result(valid)\n";
        output << "        class(" << root_type << "_t), intent(in) :: self\n";
        output << "        valid = c_associated(self%ptr)\n";
        output << "    end function " << root_type << "_is_valid\n\n";

        EmitFromPtr(output, root_type);
        output << "end module kwx_types_base\n";
        generated_files.insert("kwx_types_base.f90");
    }

    // 2. One module per area. A merged area group extends the types of the module it imports,
    //    so each module only pulls in the parent types it really names.
    std::size_t type_count = 1;
    for (const std::string& module_name: plan.type_module_order)
    {
        ConditionalFileWriter output(outDir / (module_name + ".f90"));

        output << "! Code generated by kwxgen. DO NOT EDIT.\n";
        output << "module " << module_name << "\n";
        output << "    use, intrinsic :: iso_c_binding\n";

        const std::map<std::string, std::map<std::string, std::set<std::string>>>::const_iterator
            import_iter = plan.type_module_imports.find(module_name);
        if (import_iter != plan.type_module_imports.end())
        {
            for (const std::pair<const std::string, std::set<std::string>>& import_entry:
                 import_iter->second)
            {
                std::set<std::string> parent_types;
                for (const std::string& parent_name: import_entry.second)
                {
                    parent_types.insert(identifiers.at(parent_name) + "_t");
                }
                EmitFortranUse(output, import_entry.first, parent_types, 4);
            }
        }

        output << "    implicit none\n";
        output << "    private\n\n";

        const std::map<std::string, std::vector<std::string>>::const_iterator class_iter =
            plan.type_module_classes.find(module_name);
        if (class_iter != plan.type_module_classes.end())
        {
            for (const std::string& class_name: class_iter->second)
            {
                const std::string& type_name = identifiers.at(class_name);
                const std::string& parent_type = identifiers.at(plan.class_parent.at(class_name));
                output << "    type, extends(" << parent_type << "_t), public :: " << type_name
                       << "_t\n";
                output << "    end type " << type_name << "_t\n\n";
            }

            // The handle builders are public: a wrapper module in another file calls them.
            for (const std::string& class_name: class_iter->second)
            {
                output << "    public :: " << identifiers.at(class_name) << "_from_ptr\n";
            }
            output << "\ncontains\n\n";

            for (const std::string& class_name: class_iter->second)
            {
                EmitFromPtr(output, identifiers.at(class_name));
            }
            type_count += class_iter->second.size();
        }
        else
        {
            output << "contains\n\n";
        }

        output << "end module " << module_name << "\n";
        generated_files.insert(module_name + ".f90");
    }

    // 3. The umbrella module keeps `use kwx_types` working for existing consumer code. It
    //    depends on every area module, so new code should import the area module it needs.
    {
        ConditionalFileWriter output(outDir / "kwx_types.f90");

        output << "! Code generated by kwxgen. DO NOT EDIT.\n";
        output
            << "! Umbrella module. Prefer importing `kwx_types_<area>` directly with an `only:`\n";
        output << "! list. This module depends on every type module, so any type change "
                  "invalidates it.\n";
        output << "module kwx_types\n";
        output << "    use, intrinsic :: iso_c_binding\n";
        output << "    use " << fortran_areas::TYPE_BASE_MODULE << "\n";
        for (const std::string& module_name: plan.type_module_order)
        {
            output << "    use " << module_name << "\n";
        }
        output << "    implicit none\n";
        output << "end module kwx_types\n";
        generated_files.insert("kwx_types.f90");
    }

    std::println(stderr, "  Generated {} type module(s) ({} types), plus kwx_types.f90",
                 plan.type_module_order.size() + 1, type_count);
}

// -------------------------------------------------------------------------
// wx_string.f90 — String conversion utilities
// -------------------------------------------------------------------------

// The two declaration prefixes a Fortran module procedure uses.  Four leading spaces: the
// interface declarations in the same file are indented one level deeper (8 spaces), so a raw C
// binding is never mistaken for a module procedure.
static constexpr std::array<std::string_view, 2> kFortranLayerPrefixes = { "    subroutine ",
                                                                           "    function " };

// One row per procedure wx_string.f90 declares.  The anchor is the exact leading text of the
// declaration in the emitted module, which is what CheckLayerTable claims and what EndFile
// resolves to a 1-based line.
static const std::array<LayerFunctionSpec, 5> kFortranHelpersLayer = { {
    { .name = "to_wxstring",
      .params = { "fstring" },
      .ret = "type(c_ptr)",
      .anchor = "    function to_wxstring(fstring) result(ptr)" },
    { .name = "from_wxstring",
      .params = { "wx_str_ptr" },
      .ret = "character(len=:), allocatable",
      .anchor = "    function from_wxstring(wx_str_ptr) result(fstring)" },
    { .name = "from_cstring",
      .params = { "cstr" },
      .ret = "character(len=:), allocatable",
      .summary = "Copies a NUL-terminated UTF-8 C string into a Fortran string.",
      .anchor = "    function from_cstring(cstr) result(fstring)" },
    { .name = "free_cstring",
      .params = { "cstr" },
      .ret = "void",
      .summary = "Releases a string buffer the C side allocated with malloc()/strdup() and "
                 "clears the caller's pointer.",
      .anchor = "    subroutine free_cstring(cstr)" },
    { .name = "wx_string_delete",
      .params = { "wx_str_ptr" },
      .ret = "void",
      .summary = "Frees wx_str_ptr and clears it.",
      .anchor = "    subroutine wx_string_delete(wx_str_ptr)" },
} };

void FortranEmitter::GenerateStringModule(const FortranModulePlan& plan, const fs::path& outDir,
                                          std::set<std::string>& generated_files,
                                          SurfaceRecorder* recorder)
{
    ConditionalFileWriter writer(outDir / "wx_string.f90");
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error,
                         "cannot create " + (outDir / "wx_string.f90").string());
        return;
    }

    // The text is buffered so the same bytes reach the file and the manifest recorder.
    std::ostringstream buffer;
    std::ostream& output = buffer;

    // wxString_Delete is NOT declared here. The raw `kwxffi_string` module already provides
    // it (generated from include/kwx_classes.h), and the wrappers that release a string
    // import it from there. Declaring a second module procedure with that name makes any
    // scope that imports both ambiguous, so this module re-exports the raw entity instead and
    // offers the null-resetting convenience as wx_string_delete.
    output << "! Code generated by kwxgen. DO NOT EDIT.\n";
    output << "module wx_string\n";
    output << "    use, intrinsic :: iso_c_binding\n";
    // Imports are resolved by identifier, never through an umbrella: wxString_Delete lands in
    // kwxffi_string and kwxFree in kwxffi_global. wx_string is imported by ~400 class
    // modules, so it must not depend on a module that changes with every FFI update.
    output << BuildFortranModuleImports(plan, {}, {},
                                        { std::string(WX_STRING_DELETE_INTERFACE), "kwxFree" });
    output << R"(    implicit none
    private

    public :: to_wxstring, from_wxstring, from_cstring, free_cstring, wx_string_delete, &
        wxString_Delete

    interface
        function wxString_CreateUTF8(str) bind(C, name="wxString_CreateUTF8")
            import :: c_ptr, c_char
            character(kind=c_char), dimension(*), intent(in) :: str
            type(c_ptr) :: wxString_CreateUTF8
        end function

        function wxString_GetString(wx_str, buffer) bind(C, name="wxString_GetString")
            import :: c_ptr, c_int
            type(c_ptr), value :: wx_str
            type(c_ptr), value :: buffer
            integer(c_int) :: wxString_GetString
        end function

        ! A TString is a bare char*, so its length comes from the C library rather than from
        ! an FFI accessor.
        function c_strlen(str) bind(C, name="strlen")
            import :: c_ptr, c_size_t
            type(c_ptr), value :: str
            integer(c_size_t) :: c_strlen
        end function
    end interface

contains

    function to_wxstring(fstring) result(ptr)
        character(len=*), intent(in) :: fstring
        type(c_ptr) :: ptr
        character(kind=c_char, len=:), allocatable :: cstr

        cstr = trim(fstring) // c_null_char
        ptr = wxString_CreateUTF8(cstr)
    end function to_wxstring

    function from_wxstring(wx_str_ptr) result(fstring)
        type(c_ptr), intent(in) :: wx_str_ptr
        character(len=:), allocatable :: fstring
        integer(c_int) :: slen, i
        character(kind=c_char), dimension(:), allocatable, target :: buffer
        type(c_ptr) :: buf_ptr

        if (.not. c_associated(wx_str_ptr)) then
            fstring = ""
            return
        end if

        slen = wxString_GetString(wx_str_ptr, c_null_ptr)
        if (slen <= 0) then
            fstring = ""
            return
        end if

        allocate(buffer(slen + 1))
        buf_ptr = c_loc(buffer(1))
        slen = wxString_GetString(wx_str_ptr, buf_ptr)

        allocate(character(len=slen) :: fstring)
        do i = 1, slen
            fstring(i:i) = buffer(i)
        end do
    end function from_wxstring

    ! Copies a NUL-terminated UTF-8 C string into a Fortran string. The pointer is NOT freed:
    ! the FFI does not state whether a TString result is strdup()ed or borrowed. Use
    ! free_cstring() on the raw pointer when the C function documents caller ownership.
    function from_cstring(cstr) result(fstring)
        type(c_ptr), intent(in) :: cstr
        character(len=:), allocatable :: fstring
        character(kind=c_char), dimension(:), pointer :: chars
        integer(c_size_t) :: slen
        integer :: idx

        if (.not. c_associated(cstr)) then
            fstring = ""
            return
        end if

        slen = c_strlen(cstr)
        if (slen <= 0) then
            fstring = ""
            return
        end if

        allocate(character(len=int(slen)) :: fstring)
        call c_f_pointer(cstr, chars, [int(slen)])
        do idx = 1, int(slen)
            fstring(idx:idx) = chars(idx)
        end do
    end function from_cstring

    ! Releases a string buffer the C side allocated with malloc()/strdup() and clears the
    ! caller's pointer so a stale handle cannot survive the call.
    subroutine free_cstring(cstr)
        type(c_ptr), intent(inout) :: cstr
        if (c_associated(cstr)) then
            call kwxFree(cstr)
            cstr = c_null_ptr
        end if
    end subroutine free_cstring

    ! Frees wx_str_ptr and clears it. The re-exported kwxffi wxString_Delete takes its
    ! argument by value, so it cannot null the caller's pointer; use this when a stale
    ! handle must not survive the call.
    subroutine wx_string_delete(wx_str_ptr)
        type(c_ptr), intent(inout) :: wx_str_ptr
        if (c_associated(wx_str_ptr)) then
            call wxString_Delete(wx_str_ptr)
            wx_str_ptr = c_null_ptr
        end if
    end subroutine wx_string_delete

end module wx_string
)";

    const std::string text = buffer.str();
    writer << text;

    if (recorder != nullptr)
    {
        recorder->BeginFile("wx_string.f90");
        recorder->SetHelperGroup("wx/wx_string.f90",
                                 { "The raw kwxffi_string module it re-exports wxString_Delete "
                                   "from is generated separately; wx_string only holds the "
                                   "conversion helpers." });
        std::ignore =
            CheckLayerTable(kFortranHelpersLayer, text, kFortranLayerPrefixes, "wx/wx_string.f90");
        for (const LayerFunctionSpec& row: kFortranHelpersLayer)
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

    std::println(stderr, "  Generated wx_string.f90");
    generated_files.insert("wx_string.f90");
}

// -------------------------------------------------------------------------
// wx_events.f90 — Event connection and accessor wrappers
// -------------------------------------------------------------------------

void FortranEmitter::GenerateEventsModule(const ParsedFFI& ffi_data, const FortranModulePlan& plan,
                                          const fs::path& outDir,
                                          std::set<std::string>& generated_files)
{
    ConditionalFileWriter output(outDir / "wx_events.f90");

    // Every type and raw interface the module body calls, imported by name rather than through
    // the `kwx_types` / `kwxffi` umbrellas: an event accessor change must not invalidate the
    // class modules that never touch events.
    const std::set<std::string> class_names = CollectFortranClassNames(ffi_data);
    const std::map<std::string, std::string> type_names = BuildFortranTypeIdentifiers(class_names);
    const std::set<std::string> event_interfaces = {
        "wxEvtHandler_Bind",
        "wxEvtHandler_BindOwned",
        "wxEvtHandler_Connect",
        "wxEvtHandler_ConnectOwned",
        "wxEvtHandler_Disconnect",
        "wxEvtHandler_Unbind",
        "wxEvent_GetEventObject",
        "wxEvent_GetEventType",
        "wxEvent_GetId",
        "wxEvent_GetSkipped",
        "wxEvent_GetTimestamp",
        "wxEvent_IsCommandEvent",
        "wxEvent_Skip",
        "wxCommandEvent_GetExtraLong",
        "wxCommandEvent_GetInt",
        "wxCommandEvent_GetSelection",
        "wxCommandEvent_GetString",
        "wxCommandEvent_IsChecked",
        "wxCommandEvent_IsSelection",
        "wxClosure_Create",
        "wxString_Delete",
    };

    output << "! Code generated by kwxgen. DO NOT EDIT.\n";
    output << "module wx_events\n";
    output << "    use, intrinsic :: iso_c_binding\n";
    // wxEvtHandler is named by every `class(wxevthandler_t)` dummy declaration, so its type
    // module is imported alongside the root type the event-object accessor returns.
    output << BuildFortranModuleImports(plan, type_names, { "wxObject", "wxEvtHandler" },
                                        event_interfaces);
    output << "    use wx_string, only: from_wxstring\n";
    output << R"(    implicit none
    private

    ! Connection
    public :: wx_bind, wx_unbind, wx_connect, wx_disconnect

    ! Base event accessors
    public :: wx_event_get_id, wx_event_get_type, wx_event_get_event_object, wx_event_skip
    public :: wx_event_get_timestamp, wx_event_get_skipped
    public :: wx_event_is_command_event

    ! Command event accessors
    public :: wx_command_event_get_string
    public :: wx_command_event_get_selection
    public :: wx_command_event_get_int
    public :: wx_command_event_get_extra_long
    public :: wx_command_event_is_checked
    public :: wx_command_event_is_selection

    ! Abstract callback interface
    public :: event_callback

    abstract interface
        subroutine event_callback(fun, data, evt) bind(C)
            import :: c_ptr
            type(c_ptr), value :: fun, data, evt
        end subroutine event_callback
    end interface

contains

    !--- Connection ---
    !  The receiver may be any wxEvtHandler (wxWindow, wxTimer, wxProcess,
    !  wxNotificationMessage or a custom handler), not only a wxWindow.

    subroutine wx_connect(handler, event_type, callback, user_data, id, last_id)
        class(wxevthandler_t), intent(in) :: handler
        integer, intent(in) :: event_type
        procedure(event_callback) :: callback
        type(c_ptr), intent(in), optional :: user_data
        integer, intent(in), optional :: id
        integer, intent(in), optional :: last_id

        type(c_funptr) :: fptr
        type(c_ptr) :: data_ptr
        integer(c_int) :: c_first, c_last, c_type, dummy

        fptr = c_funloc(callback)
        data_ptr = c_null_ptr
        if (present(user_data)) data_ptr = user_data
        c_first = -1_c_int
        if (present(id)) c_first = int(id, c_int)
        c_last = c_first
        if (present(last_id)) c_last = int(last_id, c_int)
        c_type = int(event_type, c_int)

        ! TClosureFun is void* in C, so the function pointer crosses as a c_ptr.
        ! The owned path frees the closure when its last binding is dropped, so a
        ! per-connection closure no longer outlives the connection.
        dummy = wxEvtHandler_ConnectOwned(handler%ptr, c_first, c_last, c_type, &
            wxClosure_Create(transfer(fptr, c_null_ptr), data_ptr))
    end subroutine

    subroutine wx_bind(handler, event_type, callback, user_data, id, last_id)
        class(wxevthandler_t), intent(in) :: handler
        integer, intent(in) :: event_type
        procedure(event_callback) :: callback
        type(c_ptr), intent(in), optional :: user_data
        integer, intent(in), optional :: id
        integer, intent(in), optional :: last_id

        type(c_funptr) :: fptr
        type(c_ptr) :: data_ptr
        integer(c_int) :: c_first, c_last, c_type, dummy

        fptr = c_funloc(callback)
        data_ptr = c_null_ptr
        if (present(user_data)) data_ptr = user_data
        c_first = -1_c_int
        if (present(id)) c_first = int(id, c_int)
        c_last = c_first
        if (present(last_id)) c_last = int(last_id, c_int)
        c_type = int(event_type, c_int)

        ! Owned path: the closure is freed on its last unbind (see wx_connect above).
        dummy = wxEvtHandler_BindOwned(handler%ptr, c_first, c_last, c_type, &
            wxClosure_Create(transfer(fptr, c_null_ptr), data_ptr))
    end subroutine

    subroutine wx_unbind(handler, event_type, id, last_id)
        class(wxevthandler_t), intent(in) :: handler
        integer, intent(in) :: event_type
        integer, intent(in), optional :: id, last_id

        integer(c_int) :: c_first, c_last, c_type, dummy

        c_first = -1_c_int
        if (present(id)) c_first = int(id, c_int)
        c_last = c_first
        if (present(last_id)) c_last = int(last_id, c_int)
        c_type = int(event_type, c_int)

        dummy = wxEvtHandler_Unbind(handler%ptr, c_first, c_last, c_type)
    end subroutine

    subroutine wx_disconnect(handler, event_type, id, last_id)
        class(wxevthandler_t), intent(in) :: handler
        integer, intent(in) :: event_type
        integer, intent(in), optional :: id, last_id

        integer(c_int) :: c_first, c_last, c_type, dummy

        c_first = -1_c_int
        if (present(id)) c_first = int(id, c_int)
        c_last = c_first
        if (present(last_id)) c_last = int(last_id, c_int)
        c_type = int(event_type, c_int)

        dummy = wxEvtHandler_Disconnect(handler%ptr, c_first, c_last, &
            c_type, -1_c_int)
    end subroutine

    !--- Base event accessors ---

    function wx_event_get_id(evt) result(id)
        type(c_ptr), intent(in) :: evt
        integer :: id
        id = 0
        if (.not. c_associated(evt)) return
        id = int(wxEvent_GetId(evt))
    end function

    function wx_event_get_type(evt) result(etype)
        type(c_ptr), intent(in) :: evt
        integer :: etype
        etype = 0
        if (.not. c_associated(evt)) return
        etype = int(wxEvent_GetEventType(evt))
    end function

    ! The object the event was sent to (wxEvent::GetEventObject).  Callbacks
    ! receive the raw c_ptr event, so this pointer-taking accessor is what keeps a
    ! handler off the raw wxEvent_GetEventObject() export.  The result is a
    ! non-owning handle: it is the widget the event came from, never a copy.
    function wx_event_get_event_object(evt) result(object)
        type(c_ptr), intent(in) :: evt
        type(wxobject_t) :: object
        if (.not. c_associated(evt)) return
        object = wxobject_from_ptr(wxEvent_GetEventObject(evt), .false.)
    end function

    subroutine wx_event_skip(evt, skip)
        type(c_ptr), intent(in) :: evt
        logical, intent(in), optional :: skip
        integer(c_int) :: c_skip
        if (.not. c_associated(evt)) return
        c_skip = 1_c_int
        if (present(skip)) then
            c_skip = 0_c_int
            if (skip) c_skip = 1_c_int
        end if
        call wxEvent_Skip(evt, c_skip)
    end subroutine

    function wx_event_get_timestamp(evt) result(ts)
        type(c_ptr), intent(in) :: evt
        integer :: ts
        ts = 0
        if (.not. c_associated(evt)) return
        ts = int(wxEvent_GetTimestamp(evt))
    end function

    function wx_event_get_skipped(evt) result(skipped)
        type(c_ptr), intent(in) :: evt
        logical :: skipped
        skipped = .false.
        if (.not. c_associated(evt)) return
        skipped = (wxEvent_GetSkipped(evt) /= 0)
    end function

    function wx_event_is_command_event(evt) result(is_cmd)
        type(c_ptr), intent(in) :: evt
        logical :: is_cmd
        is_cmd = .false.
        if (.not. c_associated(evt)) return
        is_cmd = (wxEvent_IsCommandEvent(evt) /= 0)
    end function

    !--- Command event accessors ---

    function wx_command_event_get_string(evt) result(str)
        type(c_ptr), intent(in) :: evt
        character(len=:), allocatable :: str
        type(c_ptr) :: ws_ptr
        if (.not. c_associated(evt)) then
            str = ""
            return
        end if
        ws_ptr = wxCommandEvent_GetString(evt)
        str = from_wxstring(ws_ptr)
        call wxString_Delete(ws_ptr)
    end function

    function wx_command_event_get_selection(evt) result(sel)
        type(c_ptr), intent(in) :: evt
        integer :: sel
        sel = -1
        if (.not. c_associated(evt)) return
        sel = int(wxCommandEvent_GetSelection(evt))
    end function

    function wx_command_event_get_int(evt) result(val)
        type(c_ptr), intent(in) :: evt
        integer :: val
        val = 0
        if (.not. c_associated(evt)) return
        val = int(wxCommandEvent_GetInt(evt))
    end function

    function wx_command_event_get_extra_long(evt) result(val)
        type(c_ptr), intent(in) :: evt
        integer :: val
        val = 0
        if (.not. c_associated(evt)) return
        val = int(wxCommandEvent_GetExtraLong(evt))
    end function

    function wx_command_event_is_checked(evt) result(checked)
        type(c_ptr), intent(in) :: evt
        logical :: checked
        checked = .false.
        if (.not. c_associated(evt)) return
        checked = (wxCommandEvent_IsChecked(evt) /= 0)
    end function

    function wx_command_event_is_selection(evt) result(is_sel)
        type(c_ptr), intent(in) :: evt
        logical :: is_sel
        is_sel = .false.
        if (.not. c_associated(evt)) return
        is_sel = (wxCommandEvent_IsSelection(evt) /= 0)
    end function

end module wx_events
)";
    std::println(stderr, "  Generated wx_events.f90");
    generated_files.insert("wx_events.f90");
}

// -------------------------------------------------------------------------
// Per-class wrapper modules
// -------------------------------------------------------------------------

// The index of the first parameter that is not the receiver. A leading TSelf(...) or a
// leading TClass(OwnClass) is the receiver and must not become a dummy argument.
[[nodiscard]] static std::size_t FortranReceiverParamCount(const FunctionDecl& func)
{
    if (func.params.empty())
    {
        return 0;
    }
    const Param& first_param = func.params.front();
    if (first_param.macro_name == "TSelf")
    {
        return 1;
    }
    if (first_param.macro_name == "TClass" &&
        TrimFortranTypeName(first_param.macro_arg) == func.class_name)
    {
        return 1;
    }
    return 0;
}

// True when a FunctionDecl is an instance method rather than a factory. A TBool-returning
// Create() still takes a TSelf receiver and so belongs to the instance-method path; a
// Create() with a leading TClass(OwnClass) argument constructs an already allocated object
// and is also an instance method. Only a Create() with neither receiver form is a factory.
[[nodiscard]] static bool IsFortranInstanceMethod(const FunctionDecl& func)
{
    if (!func.is_constructor)
    {
        return true;
    }
    return func.has_self || FortranReceiverParamCount(func) > 0;
}

// A constructor must be a factory AND declare a class return. A function whose C declaration
// carries no return type (for example wxSingleInstanceChecker_Create) parses as an integer and
// must not be treated as a constructor, or its result would be assigned to a handle field.
[[nodiscard]] static bool IsFortranConstructor(const FunctionDecl& func)
{
    if (!func.is_constructor || IsFortranInstanceMethod(func))
    {
        return false;
    }
    return func.return_macro == "TClass" || func.return_macro == "TClassRef" || func.returns_owned;
}

// True when the only parameter a destructor declares is its receiver.
[[nodiscard]] static bool IsFortranDestructor(const FunctionDecl& func)
{
    // A destructor with no receiver declares no `self` dummy but its body still references one,
    // so the receiver must be present as well as being the only parameter.
    return func.is_destructor && FortranReceiverParamCount(func) > 0 &&
           func.params.size() == FortranReceiverParamCount(func);
}

// A single wrapper procedure ready to be written into its class module.
struct FortranWrapperProcedure
{
    std::string identifier;
    std::string base_identifier;  // identifier before the uniqueness suffix
    std::string signature;        // type-only dummy list, used to detect ambiguous overloads
    std::string identity;         // full dummy declaration identity, redundant-duplicate key
    std::string text;
    bool is_constructor = false;
    bool is_destructor = false;
    bool is_function = false;
};

// State while a single class module is being built.
struct FortranClassModuleState
{
    std::string class_name;
    std::string module_name;
    std::string type_name;
    std::vector<std::string> public_names;
    std::vector<FortranWrapperProcedure> procedures;
    std::set<std::string> used_identifiers;
    bool uses_to_wxstring = false;
    bool uses_from_wxstring = false;
    bool uses_from_cstring = false;
    bool uses_free_cstring = false;
    std::size_t deduplicated_count = 0;
    // Raw C interfaces this module calls, keyed by the identifier the raw module declares
    // them under. The emitter turns this into one `use kwxffi_<area>, only: …` per area.
    std::set<std::string> used_interfaces;
    // Classes whose wrapper type this module names (receiver, parameter or result). Turned
    // into one `use kwx_types_<area>, only: …` per type module.
    std::set<std::string> used_types;
    // Records each emitted procedure into the --wx_surface manifest; null when absent.
    SurfaceRecorder* recorder = nullptr;
};

// Make an identifier unique and no longer than the Fortran limit.
[[nodiscard]] static std::string MakeFortranIdentifierUnique(const std::string& identifier,
                                                             std::set<std::string>& used)
{
    std::string candidate = identifier;
    for (std::size_t ordinal = 2; used.contains(candidate); ++ordinal)
    {
        const std::string suffix = "_" + std::to_string(ordinal);
        candidate = identifier;
        if (candidate.size() + suffix.size() > FORTRAN_IDENTIFIER_LIMIT)
        {
            candidate.resize(FORTRAN_IDENTIFIER_LIMIT - suffix.size());
        }
        candidate += suffix;
    }
    used.insert(candidate);
    return candidate;
}

// Convert a scalar C type to its Fortran declaration. Returns false when the type is not a
// plain scalar, so the caller falls back to the raw ISO_C_BINDING expansion.
[[nodiscard]] static bool FortranScalarDeclaration(const std::string& raw_type,
                                                   std::string& declaration,
                                                   std::string& argument_expression,
                                                   const std::string& name)
{
    if (raw_type.empty() || raw_type == "int" || raw_type == "TBoolInt" ||
        raw_type == "TArrayLen" || raw_type == "TByteStringLen")
    {
        declaration = "integer(c_int), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    // A TUInt16 parameter reaches the C export as a 16-bit integer, so the dummy must match the
    // kind ExpandParamToFortran() declares for it in the raw interface, not integer(c_int).
    if (raw_type == "TUInt16")
    {
        declaration = "integer(c_int16_t), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    // Fortran has no unsigned integer kind, so a 32-bit unsigned raw type is declared as the
    // signed kind of the same width — the same choice FortranReturnType() makes.
    if (raw_type == "TUInt32" || raw_type == "TUInt" || raw_type == "unsigned" ||
        raw_type == "unsigned int")
    {
        declaration = "integer(c_int32_t), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    if (raw_type == "unsigned short")
    {
        declaration = "integer(c_short), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    if (raw_type == "intptr_t" || raw_type == "TIntPtr")
    {
        declaration = "integer(c_intptr_t), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    if (raw_type == "long" || raw_type == "unsigned long")
    {
        declaration = "integer(c_long), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    if (raw_type == "size_t" || raw_type == "wxUIntPtr" || raw_type == "uintptr_t")
    {
        declaration = "integer(c_size_t), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    if (raw_type == "time_t" || raw_type == "TInt64" || raw_type == "int64_t")
    {
        declaration = "integer(c_int64_t), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    // Fortran has no unsigned integer kind; a 64-bit unsigned raw type is declared as the signed
    // kind of the same width, matching FortranReturnType() and the raw interface expansion.
    // Without this the wrapper degrades to type(c_ptr), which cannot receive the value at all.
    if (raw_type == "uint64_t" || raw_type == "TUInt64")
    {
        declaration = "integer(c_int64_t), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    if (raw_type == "double")
    {
        declaration = "real(c_double), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    if (raw_type == "float")
    {
        declaration = "real(c_float), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    if (raw_type == "TChar" || raw_type == "char" || raw_type == "signed char")
    {
        declaration = "character(c_char), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    if (raw_type == "TUInt8" || raw_type == "unsigned char")
    {
        declaration = "integer(c_int8_t), intent(in) :: " + name;
        argument_expression = name;
        return true;
    }
    if (raw_type == "TBool")
    {
        declaration = "logical, intent(in) :: " + name;
        argument_expression = "merge(1_c_int, 0_c_int, " + name + ")";
        return true;
    }
    return false;
}

// Fortran type of the pointee behind a scalar-pointer macro. Fortran has no unsigned
// integer, so T*Out and TUIntOut share integer(c_int) exactly as their value parameters do.
// Returns false when the pointee is outside the known set; the caller reports a diagnostic
// rather than letting an unknown type silently become an integer(c_int) written through.
[[nodiscard]] static bool FortranScalarPointerType(const std::string& c_type,
                                                   std::string& declaration)
{
    if (c_type == "long" || c_type == "unsigned long")
    {
        declaration = "integer(c_long)";
        return true;
    }
    if (c_type == "double")
    {
        declaration = "real(c_double)";
        return true;
    }
    if (c_type == "float")
    {
        declaration = "real(c_float)";
        return true;
    }
    if (c_type == "short" || c_type == "unsigned short")
    {
        declaration = "integer(c_short)";
        return true;
    }
    if (c_type == "size_t")
    {
        declaration = "integer(c_size_t)";
        return true;
    }
    if (c_type == "int64_t")
    {
        declaration = "integer(c_int64_t)";
        return true;
    }
    if (c_type == "char" || c_type == "TChar" || c_type == "signed char")
    {
        declaration = "character(c_char)";
        return true;
    }
    if (c_type == "TUInt8" || c_type == "unsigned char")
    {
        declaration = "integer(c_int8_t)";
        return true;
    }
    if (c_type.empty() || c_type == "int" || c_type == "unsigned" || c_type == "unsigned int" ||
        c_type == "TUInt" || c_type == "TUInt16" || c_type == "TUInt32" || c_type == "TBool")
    {
        declaration = "integer(c_int)";
        return true;
    }
    return false;
}

// True when a parameter is a scalar length argument for a neighbouring buffer. A TStringOut
// parameter can only be exposed as a Fortran character buffer when the C declaration also
// names the buffer length; otherwise the caller has to own a raw C buffer.
[[nodiscard]] static bool HasFortranLengthSibling(const FunctionDecl& func,
                                                  std::size_t receiver_params)
{
    for (std::size_t param_index = receiver_params; param_index < func.params.size(); ++param_index)
    {
        const Param& sibling = func.params[param_index];
        if (ClassifyFortranParam(sibling) != FortranParamKind::scalar)
        {
            continue;
        }
        const std::string sibling_name = ToLower(sibling.param_name);
        if (sibling_name.contains("size") || sibling_name.contains("len"))
        {
            return true;
        }
    }
    return false;
}

// True when the parameter at `param_index` is followed by an explicit byte count: a scalar named
// exactly len/length/size that precedes any other string parameter.  A TString paired with such
// a count carries data rather than blank padding, so the copy must keep every character the
// caller's length covers instead of trimming.  The name is matched exactly, not by substring:
// wxMBConv_MB2WC(..., TString input, int output_size) names a different buffer's size and must
// keep its trimmed conversion.
[[nodiscard]] static bool HasFortranByteCountAfter(const FunctionDecl& func,
                                                   std::size_t receiver_params,
                                                   std::size_t param_index)
{
    for (std::size_t sibling_index = param_index + 1; sibling_index < func.params.size();
         ++sibling_index)
    {
        const Param& sibling = func.params[sibling_index];
        const FortranParamKind sibling_kind = ClassifyFortranParam(sibling);
        if (sibling_kind == FortranParamKind::string_input ||
            sibling_kind == FortranParamKind::string_output ||
            sibling_kind == FortranParamKind::string_array_input)
        {
            return false;
        }
        if (sibling_kind != FortranParamKind::scalar)
        {
            continue;
        }
        const std::string sibling_name = ToLower(sibling.param_name);
        if (sibling_name == "len" || sibling_name == "length" || sibling_name == "size")
        {
            return true;
        }
    }
    return false;
}

// True when `ch` can continue an ISO_C_BINDING kind name, so kind folding never rewrites the
// interior of a longer identifier (`c_intptr_t`, `c_int64_t`).
[[nodiscard]] static bool IsFortranKeyIdentifierChar(char ch)
{
    return ch == '_' || std::isalnum(static_cast<unsigned char>(ch)) != 0;
}

// Rewrite every ISO_C_BINDING kind that Fortran cannot distinguish from another one on the
// targeted ABI onto a single spelling, so two dummies that would make a generic ambiguous
// share a key.
//
// On the Windows ABIs this binding targets (LLP64), `c_long`, `c_int32_t` and `c_int` are all
// the same 32-bit kind, and `c_int16_t` is the same kind as `c_short` (16 bits). Emitting two
// of those spellings as separate specifics is exactly what gfortran rejects as "Ambiguous
// interfaces in generic interface". Both key functions below must therefore fold them the
// same way, which is why this lives in one shared helper: previously the fold existed only in
// the signature key, so a mixin overload carrying `integer(c_int32_t)` no longer matched the
// class method carrying `integer(c_int)`. `c_int8_t` keeps its own spelling because nothing
// else emitted aliases it. Whole identifiers are replaced, so `c_ptr`, `c_size_t`,
// `c_intptr_t`, `c_int64_t` and `character(c_char)` pass through untouched.
static void FoldFortranKindAliases(std::string& key)
{
    static constexpr std::array<std::pair<std::string_view, std::string_view>, 3> KIND_FOLDS {
        { { "c_int32_t", "c_int" }, { "c_int16_t", "c_short" }, { "c_long", "c_int" } }
    };
    for (const std::pair<std::string_view, std::string_view>& fold: KIND_FOLDS)
    {
        std::size_t search_pos = 0;
        while ((search_pos = key.find(fold.first, search_pos)) != std::string::npos)
        {
            const std::size_t after_pos = search_pos + fold.first.size();
            const bool is_whole_identifier =
                (search_pos == 0 || !IsFortranKeyIdentifierChar(key[search_pos - 1])) &&
                (after_pos >= key.size() || !IsFortranKeyIdentifierChar(key[after_pos]));
            if (!is_whole_identifier)
            {
                search_pos = after_pos;
                continue;
            }
            key.replace(search_pos, fold.first.size(), fold.second);
            search_pos += fold.second.size();
        }
    }
}

// Type-only key for one dummy argument. Fortran resolves a generic interface on dummy types
// and ranks, never on names or intent, so two specifics agreeing here would be ambiguous.
[[nodiscard]] static std::string FortranDummySignatureKey(const std::string& declaration)
{
    const std::size_t name_pos = declaration.rfind(" :: ");
    std::string key = declaration.substr(0, name_pos);
    const std::size_t comma_pos = key.find(',');
    if (comma_pos != std::string::npos)
    {
        key.resize(comma_pos);
    }
    FoldFortranKindAliases(key);
    if (declaration.contains("(:)") || declaration.contains("dimension("))
    {
        key += "(:)";
    }
    return key;
}

// Full dummy declaration with the dummy name removed. Two procedures that agree on this for
// every dummy (same types, intents and attributes, in the same order) are the same Fortran
// procedure: a class method also emitted for a mixin it overrides, or one operation declared
// under a second C symbol. Only one of them is emitted, so the same kind folding applies here.
[[nodiscard]] static std::string FortranDummyIdentityKey(const std::string& declaration)
{
    const std::size_t name_pos = declaration.rfind(" :: ");
    std::string key = name_pos == std::string::npos ? declaration : declaration.substr(0, name_pos);
    FoldFortranKindAliases(key);
    return key;
}

// Record one diagnostic and echo it, so a reader of the build log still sees which class and
// method lost type information.  `diagnostics` is null when the caller only resolves names
// (BuildFortranUiProcedureIndex()) and is not emitting output.
static void RecordFortranDiagnostic(std::vector<FortranDiagnostic>* diagnostics,
                                    FortranDiagnostic::Severity severity, std::string message)
{
    std::println(stderr, "{}: {}",
                 severity == FortranDiagnostic::Severity::error ? "Fortran error" :
                                                                  "Fortran warning",
                 message);
    if (diagnostics != nullptr)
    {
        diagnostics->push_back(FortranDiagnostic { severity, std::move(message) });
    }
}

// A C export that substitutes a wxNull object when a class pointer is NULL accepts that
// argument as optional in Fortran: the wrapper passes c_null_ptr and the callee supplies the
// default. Without this a caller could not omit it, because no generated call can build an
// empty wxBitmap to pass in its place (see src/wx_imagelist.cpp, which writes
// `mask ? *mask : wxNullBitmap`). Each entry is keyed by the C export plus the parameter name,
// so a mixin re-emission of the same symbol is covered too, and a renamed parameter in the
// header simply stops matching instead of silently changing an unrelated method.
struct FortranDefaultedClassParam
{
    std::string_view export_name;
    std::string_view param_name;
};

// Every parameter listed here is a trailing class pointer, so the emitted dummy stays legal:
// Fortran requires an absent optional dummy to follow every required one.
static constexpr std::array<FortranDefaultedClassParam, 3> FORTRAN_DEFAULTED_CLASS_PARAMS {
    { { "wxImageList_Add", "mask" },
      { "wxImageList_AddBitmap", "mask" },
      { "wxImageList_Replace", "mask" } }
};

[[nodiscard]] static bool IsFortranDefaultedClassParam(const std::string& export_name,
                                                       const std::string& param_name)
{
    for (const FortranDefaultedClassParam& entry: FORTRAN_DEFAULTED_CLASS_PARAMS)
    {
        if (export_name == entry.export_name && param_name == entry.param_name)
        {
            return true;
        }
    }
    return false;
}

// True when a class macro is spelled with a trailing pointer (`TClass(wxDataViewColumn) *`),
// so the C parameter is a pointer to a handle slot rather than a handle. The callee writes a
// produced object pointer into that slot, so the wrapper must pass the slot's address instead
// of a borrowed object pointer.
[[nodiscard]] static bool IsFortranObjectHandleSlot(const Param& param)
{
    if (param.macro_name != "TClass" && param.macro_name != "TClassRef" &&
        param.macro_name != "TClassOwned")
    {
        return false;
    }
    const std::size_t close_paren = param.raw_type.rfind(')');
    return close_paren != std::string::npos &&
           param.raw_type.find('*', close_paren) != std::string::npos;
}

// Build the wrapper procedure for one model method or one free function. `self_type` is the
// type the receiver is declared as, which is the consumer class for a mixin method.
// `is_mixin_method` is true when the method comes from a mixin, which allows the folded-signature
// duplicate rule below. `is_free_function` marks a declaration from ffi_data.free_functions,
// which has no receiver, is never a constructor or destructor, and takes its whole procedure
// name from its C export.
static void BuildFortranWrapperProcedure(FortranClassModuleState& state, const FunctionDecl& func,
                                         const std::string& self_type,
                                         const std::map<std::string, std::string>& type_names,
                                         std::vector<FortranDiagnostic>* diagnostics,
                                         bool is_mixin_method, bool is_free_function)
{
    const std::string c_function = CFuncName(func);
    // A free function declares no receiver, so a leading TSelf/TClass parameter is an ordinary
    // argument and must stay in the dummy list.
    const std::size_t receiver_params = is_free_function ? 0 : FortranReceiverParamCount(func);
    // Some functions are attached to a class by their C prefix but declare no receiver (a static
    // helper such as wxColour_ValidName or wxComboCtrl_GetFeatures). Only emit `self` when the
    // model actually declares one, otherwise the call would pass an extra argument.
    const bool has_receiver = !is_free_function && (receiver_params > 0);
    const bool is_constructor = !is_free_function && IsFortranConstructor(func);
    const bool is_destructor = !is_free_function && IsFortranDestructor(func);
    const bool has_buffer_length = HasFortranLengthSibling(func, receiver_params);

    // Ordinal counts earlier same-named methods in this module so overloads get distinct
    // identifiers while remaining deterministic.
    std::string base_identifier;
    if (is_free_function)
    {
        // No class prefix belongs on a free function: the C export name alone becomes the
        // procedure name, so wxGetColourFromUserEx becomes wx_get_colour_from_user_ex. The
        // whole name is kept up to the Fortran limit; only a longer one is shortened.
        base_identifier = FortranProcedureBaseIdentifier(ToSnakeCase(c_function), 0);
    }
    else if (is_destructor)
    {
        base_identifier = FortranDestructorIdentifier(state.class_name);
    }
    else
    {
        base_identifier = FortranMethodIdentifier(state.class_name, func.method_name, 1);
    }

    const std::string receiver_name = "self";
    // Method parameters occasionally include a C parameter literally named `self`; make the
    // generated dummy names unique so the receiver and that parameter can coexist. A free
    // function declares no receiver, so the name is not reserved there.
    std::set<std::string> dummy_names;
    if (!is_free_function)
    {
        dummy_names.insert(receiver_name);
    }
    // The fallback result name is spelled literally in the emitted declarations, so a C
    // parameter with that name must yield instead of becoming the function result variable.
    dummy_names.insert("result_value");
    std::vector<std::string> dummy_declarations;
    std::vector<std::string> call_arguments;
    std::vector<std::string> local_declarations;
    std::vector<std::string> setup_statements;
    std::vector<std::string> cleanup_statements;

    const auto make_dummy_name = [&dummy_names](const std::string& base_name)
    {
        return MakeFortranIdentifierUnique(
            FortranSanitizeIdentifier(base_name, FORTRAN_DUMMY_IDENTIFIER_BASE_MAX), dummy_names);
    };

    if (!is_constructor && has_receiver)
    {
        dummy_declarations.push_back("class(" + self_type + "), intent(" +
                                     std::string(is_destructor ? "inout" : "in") +
                                     ") :: " + receiver_name);
        call_arguments.push_back(receiver_name + "%ptr");
    }

    for (std::size_t param_index = receiver_params; param_index < func.params.size(); ++param_index)
    {
        const Param& param = func.params[param_index];
        const std::string base_name =
            make_dummy_name(param.param_name.empty() ? "arg" : param.param_name);
        const FortranParamKind kind = ClassifyFortranParam(param);

        if (kind == FortranParamKind::string_input)
        {
            dummy_declarations.push_back("character(len=*), intent(in) :: " + base_name);
            if (param.raw_type == "TString")
            {
                // A bare TString is a UTF-8 C string, not a wxString handle: copy it into a
                // NUL-terminated buffer and pass the address.  When the declaration also names
                // the byte count, every character the caller's length covers is data -- copy it
                // verbatim; otherwise the value is a plain string and Fortran's blank padding is
                // noise, so trim it.
                const std::string buffer_name = base_name + "_c";
                local_declarations.push_back(
                    "character(kind=c_char, len=:), allocatable, target :: " + buffer_name);
                if (HasFortranByteCountAfter(func, receiver_params, param_index))
                {
                    setup_statements.push_back(buffer_name + " = " + base_name + " // c_null_char");
                }
                else
                {
                    setup_statements.push_back(buffer_name + " = trim(" + base_name +
                                               ") // c_null_char");
                }
                call_arguments.push_back("c_loc(" + buffer_name + ")");
            }
            else
            {
                const std::string pointer_name = base_name + "_ptr";
                local_declarations.push_back("type(c_ptr) :: " + pointer_name);
                setup_statements.push_back(pointer_name + " = to_wxstring(" + base_name + ")");
                cleanup_statements.push_back("call wxString_Delete(" + pointer_name + ")");
                call_arguments.push_back(pointer_name);
                state.uses_to_wxstring = true;
                state.used_interfaces.insert(std::string(WX_STRING_DELETE_INTERFACE));
            }
            continue;
        }

        if (kind == FortranParamKind::string_output)
        {
            if (has_buffer_length)
            {
                // The C declaration names the buffer length, so a Fortran character array is
                // the complete contract: the caller sizes it and passes the length alongside.
                dummy_declarations.push_back(
                    "character(kind=c_char), dimension(:), intent(out), target, contiguous :: " +
                    base_name);
                call_arguments.push_back("c_loc(" + base_name + ")");
            }
            else
            {
                // Without a length in the C declaration the caller cannot prove the buffer
                // size, so hand back an untyped pointer it allocates itself.
                dummy_declarations.push_back("type(c_ptr), intent(out) :: " + base_name);
                call_arguments.push_back(base_name);
            }
            continue;
        }

        if (kind == FortranParamKind::string_array_input)
        {
            // TArrayString(n, p) is `int n, TString *p` — an array of C string pointers. Build
            // one NUL-terminated buffer per element, collect their addresses, and pass the
            // count plus the address of the pointer array.
            const std::string count_name = base_name + "_count";
            const std::string index_name = base_name + "_index";
            const std::string length_name = base_name + "_maxlen";
            const std::string buffer_name = base_name + "_buffer";
            const std::string pointers_name = base_name + "_ptrs";

            dummy_declarations.push_back("character(len=*), intent(in) :: " + base_name + "(:)");
            local_declarations.push_back("integer :: " + count_name + ", " + index_name + ", " +
                                         length_name);
            local_declarations.push_back(
                "character(kind=c_char, len=:), allocatable, target :: " + buffer_name + "(:)");
            local_declarations.push_back("type(c_ptr), allocatable, target :: " + pointers_name +
                                         "(:)");

            setup_statements.push_back(count_name + " = int(size(" + base_name + "), c_int)");
            setup_statements.push_back(length_name + " = 1");
            setup_statements.push_back("if (" + count_name + " > 0) " + length_name +
                                       " = maxval(len_trim(" + base_name + ")) + 1");
            // Always allocate at least one element: c_loc() is undefined for an unallocated
            // allocatable, and a zero-length array would pass an invalid address.
            setup_statements.push_back("allocate(character(len=" + length_name +
                                       ") :: " + buffer_name + "(max(1, " + count_name + ")))");
            setup_statements.push_back("allocate(" + pointers_name + "(max(1, " + count_name +
                                       ")))");
            setup_statements.push_back("do " + index_name + " = 1, " + count_name);
            setup_statements.push_back("    " + buffer_name + "(" + index_name + ") = trim(" +
                                       base_name + "(" + index_name + ")) // c_null_char");
            setup_statements.push_back("    " + pointers_name + "(" + index_name + ") = c_loc(" +
                                       buffer_name + "(" + index_name + "))");
            setup_statements.push_back("end do");

            call_arguments.push_back(count_name);
            call_arguments.push_back("c_loc(" + pointers_name + ")");
            continue;
        }

        if (kind == FortranParamKind::object_array_input)
        {
            // TArrayObject(n, tp, p) is `int n, TClass(tp)* p`: pass the element count and the
            // address of the caller's table of object pointers.  The table stays caller-owned,
            // so the wrapper only needs its address.
            const std::vector<std::string> names = FortranSplitMacroArg(param.macro_arg);
            if (names.size() >= 3)
            {
                const std::string count_name =
                    make_dummy_name(names[0].empty() ? "count" : names[0]);
                const std::string data_name =
                    make_dummy_name(names[2].empty() ? "objects" : names[2]);
                dummy_declarations.push_back("integer(c_int), intent(in) :: " + count_name);
                dummy_declarations.push_back(
                    "type(c_ptr), dimension(:), intent(in), target, contiguous :: " + data_name);
                call_arguments.push_back(count_name);
                call_arguments.push_back("c_loc(" + data_name + ")");
                continue;
            }
        }

        if (kind == FortranParamKind::integer_array_input)
        {
            // TArrayInt(n, p) is `int n, int *p`, so the Fortran array can be passed directly
            // once it is known to be contiguous and addressable.
            dummy_declarations.push_back(
                "integer(c_int), intent(in), target, contiguous :: " + base_name + "(:)");
            call_arguments.push_back("int(size(" + base_name + "), c_int)");
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }

        if (kind == FortranParamKind::callback)
        {
            dummy_declarations.push_back("type(c_funptr), intent(in), value :: " + base_name);
            call_arguments.push_back(base_name);
            continue;
        }

        if (kind == FortranParamKind::opaque_pointer)
        {
            // A bare void* is a user-data slot or an untyped buffer. type(c_ptr) is the whole
            // type, so this is the complete mapping rather than a fallback.
            dummy_declarations.push_back("type(c_ptr), intent(in), value :: " + base_name);
            call_arguments.push_back(base_name);
            continue;
        }

        if (kind == FortranParamKind::byte_array_input)
        {
            dummy_declarations.push_back(
                "integer(c_int8_t), dimension(:), intent(in), target, contiguous :: " + base_name);
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }
        if (kind == FortranParamKind::byte_array_output)
        {
            dummy_declarations.push_back(
                "integer(c_int8_t), dimension(:), intent(out), target, contiguous :: " + base_name);
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }
        if (kind == FortranParamKind::byte_scalar_output)
        {
            dummy_declarations.push_back("integer(c_int8_t), intent(out), target :: " + base_name);
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }
        if (kind == FortranParamKind::char_scalar_output)
        {
            dummy_declarations.push_back("character(kind=c_char), intent(out), target :: " +
                                         base_name);
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }
        if (kind == FortranParamKind::int_array_input)
        {
            dummy_declarations.push_back(
                "integer(c_int), dimension(:), intent(in), target, contiguous :: " + base_name);
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }
        if (kind == FortranParamKind::int_array_output)
        {
            dummy_declarations.push_back(
                "integer(c_int), dimension(:), intent(out), target, contiguous :: " + base_name);
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }
        if (kind == FortranParamKind::intptr_array_output)
        {
            dummy_declarations.push_back(
                "integer(c_intptr_t), dimension(:), intent(out), target, contiguous :: " +
                base_name);
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }
        if (kind == FortranParamKind::double_array_output)
        {
            dummy_declarations.push_back(
                "real(c_double), dimension(:), intent(out), target, contiguous :: " + base_name);
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }
        if (kind == FortranParamKind::int_scalar_input ||
            kind == FortranParamKind::bool_scalar_input)
        {
            // The C function retains this pointer (wxGenericValidator stores it), so the
            // caller's storage must persist; INTENT(INOUT) documents that and forbids a
            // temporary copy.
            dummy_declarations.push_back("integer(c_int), intent(inout), target :: " + base_name);
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }
        if (kind == FortranParamKind::cookie)
        {
            dummy_declarations.push_back("type(c_ptr), intent(inout), target :: " + base_name);
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }
        if (kind == FortranParamKind::string_array_output ||
            kind == FortranParamKind::object_array_output)
        {
            dummy_declarations.push_back(
                "type(c_ptr), dimension(:), intent(out), contiguous, target :: " + base_name);
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }

        if (kind == FortranParamKind::class_pointer || kind == FortranParamKind::self)
        {
            // The type key is trimmed to match the type tree; see TrimFortranTypeName().
            const std::string class_name = TrimFortranTypeName(param.macro_arg);
            const std::map<std::string, std::string>::const_iterator type_iter =
                type_names.find(class_name);

            // TClassOut(tp) is NOT a handle slot: the C parameter is the object pointer itself,
            // and the callee mutates the caller's object.  The actual argument is therefore
            // `obj%ptr`, with no local slot and no adoption afterwards.  Emitting c_loc() here
            // would hand the callee a wxString** (the wxSecretStore_Load shape: it returns TBool
            // and fills the caller's `username` in place, so it is never a void-export slot).
            if (param.is_class_out && !IsFortranObjectHandleSlot(param))
            {
                if (type_iter != type_names.end())
                {
                    dummy_declarations.push_back("class(" + type_iter->second +
                                                 "_t), intent(inout) :: " + base_name);
                    call_arguments.push_back(base_name + "%ptr");
                    state.used_types.insert(class_name);
                    continue;
                }
                // A class with no derived type cannot be spelled as an object argument; hand the
                // caller's handle across by value so the callee still receives the real pointer.
                dummy_declarations.push_back("type(c_ptr), value, intent(in) :: " + base_name);
                call_arguments.push_back(base_name);
                continue;
            }

            // A pointer-to-object slot is only an out-parameter on a void export. A
            // value-returning export reuses the same spelling for a borrowed operand (the
            // sizer IsShown queries), where the callee reads the pointer rather than
            // replacing it, so there the parameter must stay an input.
            const bool fills_handle =
                func.return_type == "void" && IsFortranObjectHandleSlot(param);
            if (type_iter != type_names.end())
            {
                if (fills_handle)
                {
                    // Expose the slot as a wrapped handle: the caller passes an (empty) handle,
                    // the local c_ptr receives the object pointer the callee writes through the
                    // slot, and the handle adopts it afterwards. INTENT(INOUT) preserves a
                    // caller's incoming value because the export dereferences the slot before
                    // it overwrites it.
                    const std::string handle_name = base_name + "_handle";
                    dummy_declarations.push_back("class(" + type_iter->second +
                                                 "_t), intent(inout) :: " + base_name);
                    local_declarations.push_back("type(c_ptr), target :: " + handle_name);
                    setup_statements.push_back(handle_name + " = " + base_name + "%ptr");
                    call_arguments.push_back("c_loc(" + handle_name + ")");
                    cleanup_statements.push_back(base_name + "%ptr = " + handle_name);
                    if (param.macro_name == "TClassOwned")
                    {
                        cleanup_statements.push_back(base_name + "%owned = .true.");
                    }
                    state.used_types.insert(class_name);
                    continue;
                }
                if (IsFortranDefaultedClassParam(c_function, param.param_name))
                {
                    // An absent optional dummy cannot supply `%ptr`, so mirror it into a local
                    // that already holds the null the callee turns into wxNullBitmap.
                    const std::string pointer_name = base_name + "_ptr";
                    dummy_declarations.push_back("class(" + type_iter->second +
                                                 "_t), intent(in), optional :: " + base_name);
                    local_declarations.push_back("type(c_ptr) :: " + pointer_name);
                    setup_statements.push_back(pointer_name + " = c_null_ptr");
                    setup_statements.push_back("if (present(" + base_name + ")) then");
                    setup_statements.push_back("    " + pointer_name + " = " + base_name + "%ptr");
                    setup_statements.push_back("end if");
                    call_arguments.push_back(pointer_name);
                    state.used_types.insert(class_name);
                    continue;
                }
                dummy_declarations.push_back("class(" + type_iter->second +
                                             "_t), intent(in) :: " + base_name);
                call_arguments.push_back(base_name + "%ptr");
                state.used_types.insert(class_name);
                continue;
            }
            if (fills_handle)
            {
                // The class has no entry in the type tree, but the callee still fills the slot:
                // keep it as a raw handle instead of a by-value c_ptr it could never write to.
                dummy_declarations.push_back("type(c_ptr), intent(inout), target :: " + base_name);
                call_arguments.push_back("c_loc(" + base_name + ")");
                RecordFortranDiagnostic(
                    diagnostics, FortranDiagnostic::Severity::warning,
                    state.class_name + "." + func.method_name + " parameter '" + class_name +
                        "' uses an unknown class, falling back to a raw handle");
                continue;
            }
            dummy_declarations.push_back("type(c_ptr), intent(in), value :: " + base_name);
            call_arguments.push_back(base_name);
            RecordFortranDiagnostic(diagnostics, FortranDiagnostic::Severity::error,
                                    state.class_name + "." + func.method_name + " parameter '" +
                                        class_name +
                                        "' uses an unknown class, falling back to type(c_ptr)");
            continue;
        }

        if (kind == FortranParamKind::geometry_output)
        {
            // int* outputs become individual scalars; c_loc() supplies the address the C
            // declaration expects. The *OutVoid spellings are the same thing as void*.
            std::string element_type = "integer(c_int)";
            if (param.macro_name == "TSizeOutDouble")
            {
                element_type = "real(c_double)";
            }
            else if (param.macro_name.ends_with("Long"))
            {
                element_type = "integer(c_long)";
            }
            for (const std::string& element: FortranSplitMacroArg(param.macro_arg))
            {
                const std::string element_name = make_dummy_name(element);
                dummy_declarations.push_back(element_type +
                                             ", intent(out), target :: " + element_name);
                call_arguments.push_back("c_loc(" + element_name + ")");
            }
            continue;
        }

        if (kind == FortranParamKind::scalar_output ||
            kind == FortranParamKind::scalar_input_output)
        {
            ScalarPointerInfo scalar_pointer;
            std::ignore = LookupScalarPointer(param, scalar_pointer);
            // A value-binding factory (wxIntegerValidator_CreateWithValue) does not write a
            // result out through this pointer: it stores the pointer and reads the storage
            // again later (wxNumValidator::TransferToWindow reads *value), so the actual must be
            // defined on entry and must not be a copy-in/copy-out temporary. INTENT(INOUT)
            // states both facts, while INTENT(OUT) states the opposite. A T*Out parameter of an
            // ordinary query writes only and keeps INTENT(OUT).
            const bool binds_caller_storage =
                kind == FortranParamKind::scalar_input_output ||
                (is_constructor && kind == FortranParamKind::scalar_output);
            const std::string intent = binds_caller_storage ? "inout" : "out";
            if (scalar_pointer.c_type == "TBool")
            {
                // The C function reads and writes an int. Expose a logical, converting the
                // incoming value when the callee reads the storage and the written value back
                // after the call, matching how TBool inputs are converted from logical.
                const std::string value_name = make_dummy_name(base_name + "_value");
                dummy_declarations.push_back("logical, intent(" + intent + ") :: " + base_name);
                local_declarations.push_back("integer(c_int), target :: " + value_name);
                if (binds_caller_storage)
                {
                    setup_statements.push_back(value_name + " = merge(1_c_int, 0_c_int, " +
                                               base_name + ")");
                }
                call_arguments.push_back("c_loc(" + value_name + ")");
                cleanup_statements.push_back(base_name + " = (" + value_name + " /= 0)");
                continue;
            }
            std::string pointer_type;
            if (!FortranScalarPointerType(scalar_pointer.c_type, pointer_type))
            {
                // An unknown pointee must not silently become integer(c_int): a char, short or
                // float written through a c_int dummy corrupts the callee's storage. Report it
                // so the missing case can be added.
                RecordFortranDiagnostic(
                    diagnostics, FortranDiagnostic::Severity::warning,
                    state.class_name + "." + func.method_name + " pointer parameter '" + base_name +
                        "' has unsupported pointee type '" +
                        (scalar_pointer.c_type.empty() ? std::string("unknown") :
                                                         scalar_pointer.c_type) +
                        "', falling back to integer(c_int)");
                pointer_type = "integer(c_int)";
            }
            dummy_declarations.push_back(pointer_type + ", intent(" + intent +
                                         "), target :: " + base_name);
            call_arguments.push_back("c_loc(" + base_name + ")");
            continue;
        }

        if (kind == FortranParamKind::geometry)
        {
            std::string element_type = "integer(c_int)";
            if (param.macro_name == "TPointLong" || param.macro_name == "TSizeLong" ||
                param.macro_name == "TRectLong" || param.macro_name == "TVectorLong")
            {
                element_type = "integer(c_long)";
            }
            else if (param.macro_name == "TColorRGB")
            {
                element_type = "integer(c_int8_t)";
            }
            for (const std::string& element: FortranSplitMacroArg(param.macro_arg))
            {
                const std::string element_name = make_dummy_name(element);
                dummy_declarations.push_back(element_type + ", intent(in) :: " + element_name);
                call_arguments.push_back(element_name);
            }
            continue;
        }

        if (kind == FortranParamKind::scalar)
        {
            std::string declaration;
            std::string argument_expression;
            if (FortranScalarDeclaration(param.raw_type, declaration, argument_expression,
                                         base_name))
            {
                dummy_declarations.push_back(declaration);
                call_arguments.push_back(argument_expression);
                continue;
            }
        }

        // Unsupported shape: reuse the raw ISO_C_BINDING expansion so the call still matches
        // the kwxffi interface exactly, and report the loss of type information once per method.
        for (const FortranParam& raw_param: ExpandParamToFortran(param, c_function))
        {
            const std::string raw_name = make_dummy_name(raw_param.name);
            dummy_declarations.push_back(
                raw_param.fortran_type +
                (raw_param.pass_by_value ? ", intent(in), value" : ", intent(in)") +
                " :: " + raw_name);
            call_arguments.push_back(raw_name);
        }
        // The emitted declaration is the exact ISO_C_BINDING expansion of the C interface, so
        // the call is correct; only the wrapper's type sugar is lost.  Warning, not error.
        RecordFortranDiagnostic(
            diagnostics, FortranDiagnostic::Severity::warning,
            state.class_name + "." + func.method_name + " parameter '" + base_name + "' (" +
                (param.raw_type.empty() ? std::string("unknown") : param.raw_type) +
                ") falls back to type(c_ptr)");
    }

    // Return handling. TBool becomes logical, TClass(wxString) and TString become Fortran
    // strings, a known class becomes its wrapper type, and everything else keeps the
    // ISO_C_BINDING type.
    bool returns_value = !func.return_type.empty() && func.return_type != "void";
    // The type key a class return resolves through, trimmed to match the type tree; see
    // TrimFortranTypeName().
    const std::string return_class_name = TrimFortranTypeName(func.return_arg);
    std::string result_declaration;
    std::string result_assignment;
    std::string result_name = "result_value";
    bool result_is_string = false;
    bool result_is_cstring = false;
    bool result_is_owned_cstring = false;
    bool result_is_wrapper = false;

    if (is_constructor)
    {
        returns_value = true;
        result_name = make_dummy_name("result_object");
        // A Create* factory declared inside class A can return a different class B: for example
        // wxGenericAnimationCtrl::CreateCompatibleAnimation() returns a wxAnimation. The handle
        // must be B's, because a wxAnimation pointer stored in a wxGenericAnimationCtrl handle
        // would be handed to every wx_generic_animation_ctrl_* routine. A return class this run
        // cannot name keeps A's type, which at least yields a usable handle.
        std::string result_type = state.type_name;
        const std::map<std::string, std::string>::const_iterator returned_type_iter =
            type_names.find(return_class_name);
        if (returned_type_iter != type_names.end())
        {
            // type_names holds the handle's base name; the derived type is spelled <base>_t.
            result_type = returned_type_iter->second + "_t";
            state.used_types.insert(return_class_name);
        }
        result_declaration = "type(" + result_type + ") :: " + result_name;
    }
    else if (returns_value)
    {
        const bool returns_class =
            func.return_macro == "TClass" || func.return_macro == "TClassRef";
        if (func.return_type == "TString")
        {
            // TString is a NUL-terminated UTF-8 C string, so copy it into a Fortran string
            // before the export's buffer goes out of scope.
            result_is_cstring = true;
            result_name = make_dummy_name("result_text");
            result_declaration = "character(len=:), allocatable :: " + result_name;
            local_declarations.push_back("type(c_ptr) :: " + result_name + "_ptr");
            state.uses_from_cstring = true;
            // FFI-wide rule: a bare TString/TStringVoid return is strdup()ed by the export and
            // owned by the caller (see IsBareCStringReturn), so release it with wxCFree() once
            // the Fortran copy exists. wx_string::free_cstring() remains available for callers
            // that already hold such a pointer.
            if (IsBareCStringReturn(func))
            {
                result_is_owned_cstring = true;
                state.uses_free_cstring = true;
            }
        }
        else if (returns_class && TrimFortranTypeName(func.return_arg) == "wxString")
        {
            result_is_string = true;
            result_name = make_dummy_name("result_text");
            result_declaration = "character(len=:), allocatable :: " + result_name;
            local_declarations.push_back("type(c_ptr) :: " + result_name + "_ptr");
            state.uses_from_wxstring = true;
            state.used_interfaces.insert(std::string(WX_STRING_DELETE_INTERFACE));
        }
        else if (returns_class)
        {
            const std::map<std::string, std::string>::const_iterator type_iter =
                type_names.find(return_class_name);
            if (type_iter != type_names.end())
            {
                result_name = make_dummy_name("result_object");
                result_is_wrapper = true;
                result_declaration = "type(" + type_iter->second + "_t) :: " + result_name;
                state.used_types.insert(return_class_name);
            }
            else
            {
                result_name = "result_value";
                result_declaration = "type(c_ptr) :: result_value";
                RecordFortranDiagnostic(diagnostics, FortranDiagnostic::Severity::error,
                                        state.class_name + "." + func.method_name +
                                            " returns an unknown class '" + return_class_name +
                                            "', falling back to type(c_ptr)");
            }
        }
        else if (func.return_type == "TBool" || func.return_type == "TBoolInt")
        {
            result_declaration = "logical :: result_value";
        }
        else
        {
            const FortranReturnInfo return_info =
                FortranReturnType(func.return_type, func.return_macro, c_function);
            result_declaration = return_info.fortran_type + " :: result_value";
        }
    }

    // Drop a wrapper that repeats a procedure already emitted for this module: same method
    // name and same dummy declarations, or a mixin overload that only differs in a C type
    // that folds to the same Fortran type (int vs long). The first occurrence (the class's
    // own method) wins; a Fortran caller cannot tell the copies apart.
    std::string identity;
    std::string signature;
    for (const std::string& declaration: dummy_declarations)
    {
        identity += FortranDummyIdentityKey(declaration);
        identity += ";";
        signature += FortranDummySignatureKey(declaration);
        signature += ";";
    }
    for (const FortranWrapperProcedure& existing: state.procedures)
    {
        if (existing.base_identifier != base_identifier || existing.is_function != returns_value)
        {
            continue;
        }
        if (existing.identity == identity || (is_mixin_method && existing.signature == signature))
        {
            ++state.deduplicated_count;
            return;
        }
    }

    const std::string identifier =
        MakeFortranIdentifierUnique(base_identifier, state.used_identifiers);

    // Assemble the call expression. The callee name must match the interface identifier
    // emitted for the raw C export, which shortens names over the Fortran identifier cap.
    std::string joined_call_arguments;
    for (std::size_t arg_index = 0; arg_index < call_arguments.size(); ++arg_index)
    {
        if (arg_index > 0)
        {
            joined_call_arguments += ", ";
        }
        joined_call_arguments += call_arguments[arg_index];
    }
    // The call line and the result assignment both embed this expression, so wrapping it here
    // keeps a many-argument method inside free-form Fortran's 132-column limit. Continuation
    // lines sit one level deeper than the statement body indentation (8).
    const std::string call_expression = WrapFortranContinuation(
        FortranCInterfaceIdentifier(c_function) + "(", joined_call_arguments, ")", 12);

    if (is_constructor)
    {
        result_assignment = result_name + "%ptr = " + call_expression + "\n        " + result_name +
                            "%owned = .true.";
    }
    else if (returns_value && result_is_cstring)
    {
        result_assignment = result_name + "_ptr = " + call_expression + "\n        " + result_name +
                            " = from_cstring(" + result_name + "_ptr)";
        if (result_is_owned_cstring)
        {
            result_assignment += "\n        call free_cstring(" + result_name + "_ptr)";
        }
    }
    else if (returns_value && result_is_string)
    {
        result_assignment = result_name + "_ptr = " + call_expression + "\n        " + result_name +
                            " = from_wxstring(" + result_name + "_ptr)";
        // A TClass(wxString) accessor normally hands over a `new wxString` (see
        // IsOwnedWxStringReturn), so its pointer is owned even though the declaration carries the
        // borrowed TClass marker; TClassOwned reaches the emitters as returns_owned. The exports
        // in BORROWED_WXSTRING_RETURNS are the exception: they borrow a member string, so freeing
        // them corrupts the heap. Only a genuinely owned return is released.
        if (func.returns_owned ||
            (IsOwnedWxStringReturn(func) && !IsBorrowedWxStringReturn(c_function)))
        {
            result_assignment += "\n        call wxString_Delete(" + result_name + "_ptr)";
        }
    }
    else if (returns_value && result_is_wrapper)
    {
        const std::string owned_flag = func.returns_owned ? ".true." : ".false.";
        result_assignment = result_name + " = " + type_names.at(return_class_name) + "_from_ptr(" +
                            call_expression + ", " + owned_flag + ")";
    }
    else if (returns_value && result_declaration.starts_with("logical"))
    {
        result_assignment = result_name + " = (" + call_expression + " /= 0)";
    }
    else if (returns_value)
    {
        result_assignment = result_name + " = " + call_expression;
    }

    // Emit the procedure.
    std::ostringstream text;
    std::string argument_list;
    for (const std::string& declaration: dummy_declarations)
    {
        const std::size_t name_pos = declaration.rfind(" :: ");
        // A dummy argument list carries only the name: an array spec such as `x(:)` belongs
        // in the declaration, not in the list, or the line parses as a malformed definition.
        std::string dummy_name = declaration.substr(name_pos + 4);
        const std::size_t shape_pos = dummy_name.find('(');
        if (shape_pos != std::string::npos)
        {
            dummy_name.resize(shape_pos);
        }
        argument_list += (argument_list.empty() ? "" : ", ") + dummy_name;
    }

    if (!returns_value)
    {
        text << WrapFortranContinuation("    subroutine " + identifier + "(", argument_list, ")", 8)
             << "\n";
        for (const std::string& declaration: dummy_declarations)
        {
            text << "        " << declaration << "\n";
        }
        for (const std::string& declaration: local_declarations)
        {
            text << "        " << declaration << "\n";
        }
        for (const std::string& statement: setup_statements)
        {
            text << "        " << statement << "\n";
        }
        if (is_destructor)
        {
            text << "        if (self%owned .and. c_associated(self%ptr)) then\n";
            text << "            call " << call_expression << "\n";
            text << "        end if\n";
            text << "        self%ptr = c_null_ptr\n";
            text << "        self%owned = .false.\n";
        }
        else
        {
            text << "        call " << call_expression << "\n";
        }
        for (const std::string& statement: cleanup_statements)
        {
            text << "        " << statement << "\n";
        }
        text << "    end subroutine " << identifier << "\n";
    }
    else
    {
        text << WrapFortranContinuation("    function " + identifier + "(", argument_list,
                                        ") result(" + result_name + ")", 8)
             << "\n";
        for (const std::string& declaration: dummy_declarations)
        {
            text << "        " << declaration << "\n";
        }
        for (const std::string& declaration: local_declarations)
        {
            text << "        " << declaration << "\n";
        }
        text << "        " << result_declaration << "\n";
        for (const std::string& statement: setup_statements)
        {
            text << "        " << statement << "\n";
        }
        if (is_destructor)
        {
            // A non-void destructor still has to honour the ownership guard and reset the
            // handle, or the destroyed object stays owned and valid and the next destroy
            // double-frees it.
            text << "        if (self%owned .and. c_associated(self%ptr)) then\n";
            text << "            " << result_name << " = " << call_expression << "\n";
            text << "        end if\n";
            text << "        self%ptr = c_null_ptr\n";
            text << "        self%owned = .false.\n";
        }
        else
        {
            text << "        " << result_assignment << "\n";
        }
        for (const std::string& statement: cleanup_statements)
        {
            text << "        " << statement << "\n";
        }
        text << "    end function " << identifier << "\n";
    }

    FortranWrapperProcedure procedure;
    procedure.identifier = identifier;
    procedure.base_identifier = base_identifier;
    procedure.identity = std::move(identity);
    procedure.signature = std::move(signature);
    procedure.text = text.str();
    procedure.is_constructor = is_constructor;
    procedure.is_destructor = is_destructor;
    procedure.is_function = returns_value;
    state.procedures.push_back(std::move(procedure));
    state.public_names.push_back(identifier);

    if (state.recorder != nullptr)
    {
        std::vector<std::string> surface_params;
        const std::size_t first_argument = has_receiver ? 1U : 0U;
        for (std::size_t declaration_index = first_argument;
             declaration_index < dummy_declarations.size(); ++declaration_index)
        {
            surface_params.push_back(dummy_declarations[declaration_index]);
        }

        std::string surface_ret = "void";
        if (returns_value)
        {
            surface_ret = result_declaration;
            const std::size_t separator = surface_ret.find(" :: ");
            if (separator != std::string::npos)
            {
                surface_ret.resize(separator);
            }
        }
        const std::string anchor =
            std::string(returns_value ? "    function " : "    subroutine ") + identifier + "(";

        if (is_free_function)
        {
            SurfaceFreeFunction record;
            record.name = identifier;
            record.params = std::move(surface_params);
            record.ret = surface_ret;
            record.anchor = anchor;
            // Only the wrapper-typed result carries %owned (result_assignment sets it from
            // func.returns_owned); a wxString or owned C string is released inside the wrapper.
            if (result_is_wrapper && func.returns_owned && !return_class_name.empty())
            {
                record.owned = true;
                record.dispose = FortranDestructorIdentifier(return_class_name);
            }
            state.recorder->AddFree(std::move(record));
        }
        else
        {
            SurfaceMethod record;
            record.name = identifier;
            if (func.method_name != identifier)
            {
                record.cpp = func.method_name;
            }
            if (is_constructor)
            {
                record.kind = "function";
                record.owned = true;
            }
            else
            {
                record.is_static = !has_receiver;
                if (is_mixin_method && func.class_name != state.class_name)
                {
                    record.from = func.class_name;
                }
            }
            record.params = std::move(surface_params);
            record.ret = surface_ret;
            record.anchor = anchor;
            if (is_constructor)
            {
                state.recorder->AddCtor(state.class_name, std::move(record));
            }
            else
            {
                state.recorder->AddMethod(state.class_name, std::move(record));
            }
        }
    }

    // The callee lives in a raw interface area module, and the receiver is the module's own
    // wrapper type; record both so the module can import exactly what it calls.
    state.used_interfaces.insert(FortranCInterfaceIdentifier(c_function));
    if (!is_free_function)
    {
        state.used_types.insert(state.class_name);
    }
}

// Collect the valid methods a class module exposes: the class's own methods plus every mixin
// method. The C function name dedupe key prevents a duplicate wrapper for the same symbol.
static void CollectFortranClassProcedures(FortranClassModuleState& state,
                                          const ClassInfo& class_info, const ParsedFFI& ffi_data,
                                          const std::map<std::string, std::string>& type_names,
                                          std::vector<FortranDiagnostic>* diagnostics,
                                          std::set<std::string>& emitted_c_functions)
{
    const auto emit_methods = [&](const ClassInfo& method_owner, bool is_mixin_method)
    {
        for (const FunctionDecl& method: method_owner.methods)
        {
            if (!IsValidFunction(method))
            {
                continue;
            }
            if (!emitted_c_functions.insert(ToLower(CFuncName(method))).second)
            {
                ++state.deduplicated_count;
                continue;
            }
            BuildFortranWrapperProcedure(state, method, state.type_name, type_names, diagnostics,
                                         is_mixin_method, false);
        }
    };

    emit_methods(class_info, false);

    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        ffi_data.mixin_map.find(class_info.name);
    if (mixin_iter == ffi_data.mixin_map.end())
    {
        return;
    }
    for (const std::string& mixin_name: mixin_iter->second)
    {
        for (const ClassInfo& mixin_class: ffi_data.classes)
        {
            if (mixin_class.name == mixin_name)
            {
                emit_methods(mixin_class, true);
                break;
            }
        }
    }
}

// Build one generic interface per overload set. Fortran requires every specific of a generic
// to be the same kind (all functions or all subroutines), so the overload set is split on
// that first. Fortran also resolves a generic on the dummy types and ranks, so two specifics
// that agree on every dummy type cannot both be exposed under the base name: the first keeps
// the base name and the rest remain reachable only under their suffixed identifier. Exact
// duplicate wrappers are already dropped in BuildFortranWrapperProcedure, so reporting here
// only covers a pair that becomes ambiguous after the c_long/c_int folding.
[[nodiscard]] static std::string BuildFortranOverloadInterfaces(FortranClassModuleState& state)
{
    std::map<std::pair<std::string, bool>, std::vector<const FortranWrapperProcedure*>> groups;
    for (const FortranWrapperProcedure& procedure: state.procedures)
    {
        groups[std::make_pair(procedure.base_identifier, procedure.is_function)].push_back(
            &procedure);
    }

    std::set<std::string> public_names(state.public_names.begin(), state.public_names.end());
    std::ostringstream interfaces;
    for (const std::pair<const std::pair<std::string, bool>,
                         std::vector<const FortranWrapperProcedure*>>& group: groups)
    {
        if (group.second.size() < 2)
        {
            continue;
        }

        // The generic takes the first specific's name. That identifier is unique in the
        // module, so it cannot clash with a procedure from a different overload set.
        const std::string generic_name = group.second.front()->identifier;
        std::set<std::string> signatures;
        std::vector<std::string> specifics;
        for (const FortranWrapperProcedure* procedure: group.second)
        {
            if (!signatures.insert(procedure->signature).second)
            {
                std::println(stderr,
                             "Fortran: {}.{} overload has the same Fortran signature as an "
                             "earlier specific and is exposed only as '{}'",
                             state.class_name, group.first.first, procedure->identifier);
                continue;
            }
            specifics.push_back(procedure->identifier);
        }
        if (specifics.size() < 2)
        {
            continue;
        }

        interfaces << "    interface " << generic_name << "\n";
        for (const std::string& specific: specifics)
        {
            interfaces << "        module procedure " << specific << "\n";
        }
        interfaces << "    end interface\n\n";

        if (public_names.insert(generic_name).second)
        {
            state.public_names.push_back(generic_name);
        }
    }
    return interfaces.str();
}

void FortranEmitter::EmitClassModule(std::ostream& output, const ClassInfo& class_info,
                                     const ParsedFFI& ffi_data, const FortranModulePlan& plan,
                                     std::vector<FortranDiagnostic>& diagnostics,
                                     SurfaceRecorder* recorder)
{
    const std::set<std::string> class_names = CollectFortranClassNames(ffi_data);
    const std::map<std::string, std::string> type_names = BuildFortranTypeIdentifiers(class_names);

    FortranClassModuleState state;
    state.class_name = class_info.name;
    state.module_name = FortranClassModuleName(class_info.name);
    state.type_name = type_names.at(class_info.name) + "_t";
    state.recorder = recorder;

    std::size_t own_method_count = 0;
    for (const FunctionDecl& method: class_info.methods)
    {
        if (IsValidFunction(method))
        {
            ++own_method_count;
        }
    }
    if (own_method_count == 0)
    {
        return;
    }

    std::set<std::string> emitted_c_functions;
    CollectFortranClassProcedures(state, class_info, ffi_data, type_names, &diagnostics,
                                  emitted_c_functions);

    // Interfaces must be built before the public statements are written, because the builder
    // adds a public name for every generic it emits.
    const std::string interfaces = BuildFortranOverloadInterfaces(state);

    output << "! Code generated by kwxgen. DO NOT EDIT.\n";
    output << "module " << state.module_name << "\n";
    output << "    use, intrinsic :: iso_c_binding\n";
    // Only the type modules and raw interface areas this class module actually references,
    // so an FFI change in another area does not invalidate this file.
    output << BuildFortranModuleImports(plan, type_names, state.used_types, state.used_interfaces);

    std::vector<std::string> string_imports;
    if (state.uses_to_wxstring)
    {
        string_imports.emplace_back("to_wxstring");
    }
    if (state.uses_from_wxstring)
    {
        string_imports.emplace_back("from_wxstring");
    }
    if (state.uses_from_cstring)
    {
        string_imports.emplace_back("from_cstring");
    }
    if (state.uses_free_cstring)
    {
        string_imports.emplace_back("free_cstring");
    }
    if (!string_imports.empty())
    {
        output << "    use wx_string, only: ";
        for (std::size_t import_index = 0; import_index < string_imports.size(); ++import_index)
        {
            if (import_index > 0)
            {
                output << ", ";
            }
            output << string_imports[import_index];
        }
        output << "\n";
    }
    output << "    implicit none\n";
    output << "    private\n\n";

    for (const std::string& public_name: state.public_names)
    {
        output << "    public :: " << public_name << "\n";
    }
    output << interfaces;
    output << "\ncontains\n\n";

    for (const FortranWrapperProcedure& procedure: state.procedures)
    {
        output << procedure.text << "\n";
    }
    output << "end module " << state.module_name << "\n";

    if (recorder != nullptr)
    {
        SurfaceClass record;
        record.name = class_info.name;
        record.file = state.module_name + ".f90";
        if (!class_info.parent.empty())
        {
            record.parent = class_info.parent;
        }
        if (class_info.is_mixin)
        {
            record.kind = "mixin";
        }
        for (const FortranWrapperProcedure& procedure: state.procedures)
        {
            if (procedure.is_destructor)
            {
                record.dispose = procedure.identifier;
                break;
            }
        }
        const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
            ffi_data.mixin_map.find(class_info.name);
        if (mixin_iter != ffi_data.mixin_map.end())
        {
            record.mixins = mixin_iter->second;
        }
        recorder->AddClass(std::move(record));
    }
}

void FortranEmitter::GenerateClassModules(const ParsedFFI& ffi_data, const FortranModulePlan& plan,
                                          const fs::path& outDir,
                                          std::set<std::string>& generated_files,
                                          std::vector<FortranDiagnostic>& diagnostics,
                                          SurfaceRecorder* recorder)
{
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi_data);
    std::vector<std::string> ordered_classes(wrapped_classes.begin(), wrapped_classes.end());
    std::ranges::sort(ordered_classes);

    size_t module_count = 0;
    std::set<std::string> generated_modules;
    for (const std::string& class_name: ordered_classes)
    {
        const ClassInfo* class_info = nullptr;
        for (const ClassInfo& candidate: ffi_data.classes)
        {
            if (candidate.name == class_name)
            {
                class_info = &candidate;
                break;
            }
        }
        if (class_info == nullptr)
        {
            continue;
        }

        bool has_valid_method = false;
        for (const FunctionDecl& method: class_info->methods)
        {
            if (IsValidFunction(method))
            {
                has_valid_method = true;
                break;
            }
        }
        if (!has_valid_method)
        {
            continue;
        }

        const std::string module_name = FortranClassModuleName(class_name);
        if (!generated_modules.insert(module_name).second)
        {
            std::println(stderr,
                         "Fortran: class '{}' maps to the already generated module '{}', skipped",
                         class_name, module_name);
            continue;
        }

        const fs::path module_path = outDir / (module_name + ".f90");
        {
            ConditionalFileWriter output(module_path);
            if (recorder != nullptr)
            {
                recorder->BeginFile(module_name + ".f90");
            }
            EmitClassModule(output, *class_info, ffi_data, plan, diagnostics, recorder);
            if (recorder != nullptr)
            {
                recorder->EndFile(output.str());
            }
        }
        generated_files.insert(module_name + ".f90");
        ++module_count;
    }

    std::println(stderr, "  Generated {} class module(s)", module_count);
}

// -------------------------------------------------------------------------
// wx_free_functions.f90 — typed wrappers for the free (non-class) functions
// -------------------------------------------------------------------------

// Every identifier the raw kwxffi module exports, lowercased because Fortran is
// case-insensitive. A wrapper procedure may not reuse any of them: `Null_Bitmap` and a module
// procedure named `null_bitmap` are the same name to a Fortran compiler, and the module imports
// kwxffi wholesale so the raw call resolves.
[[nodiscard]] static std::set<std::string>
    CollectFortranRawInterfaceNames(const ParsedFFI& ffi_data)
{
    std::set<std::string> names;
    for (const EventDecl& event: ffi_data.events)
    {
        names.insert(ToLower(FortranName(event.export_name)));
    }
    for (const KeyDecl& key_decl: ffi_data.keys)
    {
        names.insert(ToLower(FortranName(key_decl.export_name)));
    }
    for (const std::pair<const std::string, ConstantFortranName>& constant_entry:
         BuildConstantNames(ffi_data))
    {
        names.insert(ToLower(constant_entry.second.name));
    }
    for (const ClassInfo& class_info: ffi_data.classes)
    {
        for (const FunctionDecl& method: class_info.methods)
        {
            if (IsValidFunction(method))
            {
                names.insert(ToLower(FortranCInterfaceIdentifier(CFuncName(method))));
            }
        }
    }
    for (const FunctionDecl& func: ffi_data.free_functions)
    {
        if (IsValidFunction(func))
        {
            names.insert(ToLower(FortranCInterfaceIdentifier(CFuncName(func))));
        }
    }
    return names;
}

void FortranEmitter::GenerateFreeFunctionModule(const ParsedFFI& ffi_data,
                                                const FortranModulePlan& plan,
                                                const fs::path& outDir,
                                                std::set<std::string>& generated_files,
                                                std::vector<FortranDiagnostic>& diagnostics,
                                                SurfaceRecorder* recorder)
{
    std::vector<const FunctionDecl*> free_functions;
    free_functions.reserve(ffi_data.free_functions.size());
    for (const FunctionDecl& func: ffi_data.free_functions)
    {
        if (IsValidFunction(func))
        {
            free_functions.push_back(&func);
        }
    }
    // A wxString*-valued constant is a parameterless C function whose idiomatic form is a
    // native Fortran string, so it is wrapped here with the other non-class functions. The
    // identifier is the one BuildConstantNames() assigns, so it stays the name a consumer
    // already uses for that constant.
    struct FortranStringConstant
    {
        std::string name;
        std::string export_name;
    };

    std::vector<FortranStringConstant> string_constants;
    {
        const std::map<std::string, ConstantFortranName> constant_names =
            BuildConstantNames(ffi_data);
        std::vector<ConstantDecl> sorted_constants = ffi_data.constants;
        std::ranges::sort(sorted_constants, {}, &ConstantDecl::export_name);
        std::set<std::string> emitted_names;
        for (const ConstantDecl& constant: sorted_constants)
        {
            if (constant.return_type != "wxString*")
            {
                continue;
            }
            const std::map<std::string, ConstantFortranName>::const_iterator name_iter =
                constant_names.find(constant.export_name);
            if (name_iter == constant_names.end())
            {
                continue;
            }
            if (!emitted_names.insert(ToLower(name_iter->second.name)).second)
            {
                continue;
            }
            string_constants.push_back({ name_iter->second.name, constant.export_name });
        }
    }

    if (free_functions.empty() && string_constants.empty())
    {
        return;
    }

    // The emission order — and so every identifier and overload set in the module — must not
    // depend on the order the parser happened to see the declarations in.
    std::ranges::sort(free_functions,
                      [](const FunctionDecl* left, const FunctionDecl* right)
                      {
                          return CFuncName(*left) < CFuncName(*right);
                      });

    const std::set<std::string> class_names = CollectFortranClassNames(ffi_data);
    const std::map<std::string, std::string> type_names = BuildFortranTypeIdentifiers(class_names);

    FortranClassModuleState state;
    state.class_name = "wx_free_functions";
    state.module_name = "wx_free_functions";
    state.recorder = recorder;
    if (recorder != nullptr)
    {
        recorder->BeginFile(state.module_name + ".f90");
        recorder->SetFreeFile(state.module_name + ".f90");
    }
    // Reserve the raw interface names first so a wrapper whose C export is already snake_case
    // (Null_Bitmap) gets a uniqueness suffix instead of clashing with the imported interface.
    state.used_identifiers = CollectFortranRawInterfaceNames(ffi_data);

    // The same C symbol can be declared twice; the first declaration wins, exactly as it does
    // when a class module collects its own methods.
    std::set<std::string> emitted_c_functions;
    for (const FunctionDecl* func: free_functions)
    {
        if (!emitted_c_functions.insert(ToLower(CFuncName(*func))).second)
        {
            ++state.deduplicated_count;
            continue;
        }
        BuildFortranWrapperProcedure(state, *func, std::string {}, type_names, &diagnostics, false,
                                     true);
    }
    if (!string_constants.empty())
    {
        // The wrappers below read the wxString through wx_string::from_wxstring and release
        // the C accessor's buffer through the raw wxString_Delete interface.
        state.uses_from_wxstring = true;
        state.used_interfaces.insert(std::string(WX_STRING_DELETE_INTERFACE));
        for (const FortranStringConstant& constant: string_constants)
        {
            state.used_interfaces.insert(FortranCInterfaceIdentifier(constant.export_name));
        }
    }
    if (state.procedures.empty() && string_constants.empty())
    {
        // BeginFile() already ran, so the surface recorder's file has to be closed before
        // leaving or the next module's anchors land in a file that was never finished.
        if (recorder != nullptr)
        {
            recorder->EndFile({});
        }
        return;
    }

    // Interfaces must be built before the public statements are written, because the builder
    // adds a public name for every generic it emits.
    const std::string interfaces = BuildFortranOverloadInterfaces(state);

    for (const FortranStringConstant& constant: string_constants)
    {
        state.public_names.push_back(constant.name);
    }

    ConditionalFileWriter output(outDir / (state.module_name + ".f90"));
    output << "! Code generated by kwxgen. DO NOT EDIT.\n";
    output << "module " << state.module_name << "\n";
    output << "    use, intrinsic :: iso_c_binding\n";
    output << BuildFortranModuleImports(plan, type_names, state.used_types, state.used_interfaces);

    std::vector<std::string> string_imports;
    if (state.uses_to_wxstring)
    {
        string_imports.emplace_back("to_wxstring");
    }
    if (state.uses_from_wxstring)
    {
        string_imports.emplace_back("from_wxstring");
    }
    if (state.uses_from_cstring)
    {
        string_imports.emplace_back("from_cstring");
    }
    if (state.uses_free_cstring)
    {
        string_imports.emplace_back("free_cstring");
    }
    if (!string_imports.empty())
    {
        output << "    use wx_string, only: ";
        for (std::size_t import_index = 0; import_index < string_imports.size(); ++import_index)
        {
            if (import_index > 0)
            {
                output << ", ";
            }
            output << string_imports[import_index];
        }
        output << "\n";
    }
    output << "    implicit none\n";
    output << "    private\n\n";

    for (const std::string& public_name: state.public_names)
    {
        output << "    public :: " << public_name << "\n";
    }
    output << interfaces;
    output << "\ncontains\n\n";

    for (const FortranWrapperProcedure& procedure: state.procedures)
    {
        output << procedure.text << "\n";
    }
    for (const FortranStringConstant& constant: string_constants)
    {
        // The C accessor hands over a wxString the caller owns: copy it into a Fortran string
        // and release it exactly once.
        output << "    function " << constant.name << "() result(result_text)\n";
        output << "        character(len=:), allocatable :: result_text\n";
        output << "        type(c_ptr) :: result_text_ptr\n\n";
        output << "        result_text_ptr = " << FortranCInterfaceIdentifier(constant.export_name)
               << "()\n";
        output << "        result_text = from_wxstring(result_text_ptr)\n";
        output << "        call wxString_Delete(result_text_ptr)\n";
        output << "    end function " << constant.name << "\n\n";
        if (recorder != nullptr)
        {
            SurfaceItem item;
            item.name = constant.name;
            item.usage = constant.name + "()";
            item.form = "function";
            item.type = "character(len=:), allocatable";
            item.anchor = "    function " + constant.name + "()";
            recorder->AddConstant(std::move(item));
        }
    }

    output << "end module " << state.module_name << "\n";
    if (recorder != nullptr)
    {
        recorder->EndFile(output.str());
    }
    generated_files.insert(state.module_name + ".f90");

    std::println(stderr, "  Free function module: {:L} procedure(s)", state.procedures.size());
}

// -------------------------------------------------------------------------
// wx_app.f90 — application lifecycle module (app surface)
// -------------------------------------------------------------------------

// GenerateApp() writes this text into the app directory. The kwxApp_* bindings it declares are
// resolved from the kwxFFI bridge (include/kwxapp_host.h, src/kwxapp_host.cpp), so the module has
// no hand-written counterpart. `module wx_app` and every exported procedure name must stay
// identical: `use kwxffi` consumer code and the samples bind to those names. The file is a module
// only — the Fortran consumer still writes the `program` unit that calls wx_initialize /
// wx_main_loop / wx_shutdown.
static constexpr std::string_view FORTRAN_APP_MODULE =
    R"F90APP(! wx_app.f90 - Fortran wrapper for wxWidgets application lifecycle
! Part of kwxFortran - Fortran bindings for wxWidgets via wxFFI
!
! This module provides a high-level Fortran interface to the kwxApp functions.
! It handles string conversions and provides idiomatic Fortran function signatures.
!
! Usage:
!   use wx_app
!   ok = wx_initialize()
!   ! ... create windows ...
!   exit_code = wx_main_loop()

module wx_app
    use, intrinsic :: iso_c_binding
    use kwx_types_controls, only: wxwindow_t
    implicit none
    private

    ! Initialization and main loop
    public :: wx_initialize, wx_main_loop, wx_exit_main_loop
    public :: wx_shutdown, wx_is_terminating

    ! Application properties
    public :: wx_set_app_name, wx_get_app_name
    public :: wx_set_vendor_name, wx_get_vendor_name
    public :: wx_set_top_window, wx_get_top_window
    public :: wx_set_exit_on_frame_delete, wx_get_exit_on_frame_delete

    ! System information
    public :: wx_get_display_size, wx_get_mouse_position

    ! Event processing
    public :: wx_pending, wx_dispatch, wx_yield, wx_safe_yield

    ! Utilities
    public :: wx_init_all_image_handlers, wx_bell
    public :: wx_sleep, wx_milli_sleep
    public :: wx_enable_tooltips, wx_set_tooltip_delay
    public :: wx_get_os_version
    public :: wx_get_os_description, wx_get_user_id, wx_get_user_name
    public :: wx_find_window_by_id, wx_find_window_by_label, wx_find_window_by_name
    public :: wx_set_idle_callback, wx_get_idle_interval

    !---------------------------------------------------------------------------
    ! Private C bindings for kwxApp_* functions (provided by the kwxFFI bridge,
    ! include/kwxapp_host.h)
    !---------------------------------------------------------------------------
    interface
        function kwxApp_Initialize(argc, argv) bind(C, name="kwxApp_Initialize")
            import :: c_int, c_ptr
            integer(c_int), value :: argc
            type(c_ptr), value :: argv
            integer(c_int) :: kwxApp_Initialize
        end function kwxApp_Initialize

        function kwxApp_MainLoop() bind(C, name="kwxApp_MainLoop")
            import :: c_int
            integer(c_int) :: kwxApp_MainLoop
        end function kwxApp_MainLoop

        subroutine kwxApp_ExitMainLoop() bind(C, name="kwxApp_ExitMainLoop")
        end subroutine kwxApp_ExitMainLoop

        subroutine kwxApp_Shutdown() bind(C, name="kwxApp_Shutdown")
        end subroutine kwxApp_Shutdown

        function kwxApp_IsTerminating() bind(C, name="kwxApp_IsTerminating")
            import :: c_int
            integer(c_int) :: kwxApp_IsTerminating
        end function kwxApp_IsTerminating

        function kwxApp_GetAppName() bind(C, name="kwxApp_GetAppName")
            import :: c_ptr
            type(c_ptr) :: kwxApp_GetAppName
        end function kwxApp_GetAppName

        subroutine kwxApp_SetAppName(name) bind(C, name="kwxApp_SetAppName")
            import :: c_char
            character(kind=c_char), dimension(*), intent(in) :: name
        end subroutine kwxApp_SetAppName

        function kwxApp_GetVendorName() bind(C, name="kwxApp_GetVendorName")
            import :: c_ptr
            type(c_ptr) :: kwxApp_GetVendorName
        end function kwxApp_GetVendorName

        subroutine kwxApp_SetVendorName(name) bind(C, name="kwxApp_SetVendorName")
            import :: c_char
            character(kind=c_char), dimension(*), intent(in) :: name
        end subroutine kwxApp_SetVendorName

        function kwxApp_GetTopWindow() bind(C, name="kwxApp_GetTopWindow")
            import :: c_ptr
            type(c_ptr) :: kwxApp_GetTopWindow
        end function kwxApp_GetTopWindow

        subroutine kwxApp_SetTopWindow(window) bind(C, name="kwxApp_SetTopWindow")
            import :: c_ptr
            type(c_ptr), value :: window
        end subroutine kwxApp_SetTopWindow

        subroutine kwxApp_SetExitOnFrameDelete(flag) bind(C, name="kwxApp_SetExitOnFrameDelete")
            import :: c_int
            integer(c_int), value :: flag
        end subroutine kwxApp_SetExitOnFrameDelete

        function kwxApp_GetExitOnFrameDelete() bind(C, name="kwxApp_GetExitOnFrameDelete")
            import :: c_int
            integer(c_int) :: kwxApp_GetExitOnFrameDelete
        end function kwxApp_GetExitOnFrameDelete

        subroutine kwxApp_GetDisplaySize(width, height) bind(C, name="kwxApp_GetDisplaySize")
            import :: c_int
            integer(c_int), intent(out) :: width, height
        end subroutine kwxApp_GetDisplaySize

        subroutine kwxApp_GetMousePosition(x, y) bind(C, name="kwxApp_GetMousePosition")
            import :: c_int
            integer(c_int), intent(out) :: x, y
        end subroutine kwxApp_GetMousePosition

        function kwxApp_Pending() bind(C, name="kwxApp_Pending")
            import :: c_int
            integer(c_int) :: kwxApp_Pending
        end function kwxApp_Pending

        subroutine kwxApp_Dispatch() bind(C, name="kwxApp_Dispatch")
        end subroutine kwxApp_Dispatch

        function kwxApp_Yield() bind(C, name="kwxApp_Yield")
            import :: c_int
            integer(c_int) :: kwxApp_Yield
        end function kwxApp_Yield

        function kwxApp_SafeYield(window) bind(C, name="kwxApp_SafeYield")
            import :: c_int, c_ptr
            type(c_ptr), value :: window
            integer(c_int) :: kwxApp_SafeYield
        end function kwxApp_SafeYield

        subroutine kwxApp_InitAllImageHandlers() bind(C, name="kwxApp_InitAllImageHandlers")
        end subroutine kwxApp_InitAllImageHandlers

        subroutine kwxApp_Bell() bind(C, name="kwxApp_Bell")
        end subroutine kwxApp_Bell

        subroutine kwxApp_FreeString(str) bind(C, name="kwxApp_FreeString")
            import :: c_ptr
            type(c_ptr), value :: str
        end subroutine kwxApp_FreeString

        function kwxApp_GetOsVersion(major, minor) bind(C, name="kwxApp_GetOsVersion")
            import :: c_ptr, c_int
            type(c_ptr), value :: major, minor
            integer(c_int) :: kwxApp_GetOsVersion
        end function kwxApp_GetOsVersion

        function kwxApp_GetOsDescription() bind(C, name="kwxApp_GetOsDescription")
            import :: c_ptr
            type(c_ptr) :: kwxApp_GetOsDescription
        end function kwxApp_GetOsDescription

        function kwxApp_GetUserId() bind(C, name="kwxApp_GetUserId")
            import :: c_ptr
            type(c_ptr) :: kwxApp_GetUserId
        end function kwxApp_GetUserId

        function kwxApp_GetUserName() bind(C, name="kwxApp_GetUserName")
            import :: c_ptr
            type(c_ptr) :: kwxApp_GetUserName
        end function kwxApp_GetUserName

        subroutine kwxApp_EnableTooltips(enable) bind(C, name="kwxApp_EnableTooltips")
            import :: c_int
            integer(c_int), value :: enable
        end subroutine kwxApp_EnableTooltips

        subroutine kwxApp_SetTooltipDelay(milliseconds) bind(C, name="kwxApp_SetTooltipDelay")
            import :: c_int
            integer(c_int), value :: milliseconds
        end subroutine kwxApp_SetTooltipDelay

        subroutine kwxApp_Sleep(seconds) bind(C, name="kwxApp_Sleep")
            import :: c_int
            integer(c_int), value :: seconds
        end subroutine kwxApp_Sleep

        subroutine kwxApp_MilliSleep(milliseconds) bind(C, name="kwxApp_MilliSleep")
            import :: c_int
            integer(c_int), value :: milliseconds
        end subroutine kwxApp_MilliSleep

        function kwxApp_FindWindowById(id, parent) bind(C, name="kwxApp_FindWindowById")
            import :: c_ptr, c_int
            integer(c_int), value :: id
            type(c_ptr), value :: parent
            type(c_ptr) :: kwxApp_FindWindowById
        end function kwxApp_FindWindowById

        function kwxApp_FindWindowByLabel(label, parent) &
            bind(C, name="kwxApp_FindWindowByLabel")
            import :: c_ptr
            type(c_ptr), value :: label, parent
            type(c_ptr) :: kwxApp_FindWindowByLabel
        end function kwxApp_FindWindowByLabel

        function kwxApp_FindWindowByName(name, parent) &
            bind(C, name="kwxApp_FindWindowByName")
            import :: c_ptr
            type(c_ptr), value :: name, parent
            type(c_ptr) :: kwxApp_FindWindowByName
        end function kwxApp_FindWindowByName

        subroutine kwxApp_SetIdleCallback(interval_ms, callback_func, callback_data) &
            bind(C, name="kwxApp_SetIdleCallback")
            import :: c_ptr, c_int, c_funptr
            integer(c_int), value :: interval_ms
            type(c_funptr), value :: callback_func
            type(c_ptr), value :: callback_data
        end subroutine kwxApp_SetIdleCallback

        function kwxApp_GetIdleInterval() bind(C, name="kwxApp_GetIdleInterval")
            import :: c_int
            integer(c_int) :: kwxApp_GetIdleInterval
        end function kwxApp_GetIdleInterval
    end interface

contains

    !---------------------------------------------------------------------------
    ! Initialize wxWidgets application
    ! Returns .true. on success, .false. on failure
    !---------------------------------------------------------------------------
    function wx_initialize() result(success)
        logical :: success
        integer(c_int) :: result

        ! Call with no command line args (0, NULL)
        result = kwxApp_Initialize(0_c_int, c_null_ptr)
        success = (result /= 0)
    end function wx_initialize

    !---------------------------------------------------------------------------
    ! Run the main event loop
    ! Returns the application exit code
    !---------------------------------------------------------------------------
    function wx_main_loop() result(exit_code)
        integer :: exit_code

        exit_code = int(kwxApp_MainLoop())
    end function wx_main_loop

    !---------------------------------------------------------------------------
    ! Exit the main event loop (call from an event handler)
    !---------------------------------------------------------------------------
    subroutine wx_exit_main_loop()
        call kwxApp_ExitMainLoop()
    end subroutine wx_exit_main_loop

    !---------------------------------------------------------------------------
    ! Shutdown wxWidgets and clean up
    !---------------------------------------------------------------------------
    subroutine wx_shutdown()
        call kwxApp_Shutdown()
    end subroutine wx_shutdown

    !---------------------------------------------------------------------------
    ! Check if the application is terminating
    !---------------------------------------------------------------------------
    function wx_is_terminating() result(terminating)
        logical :: terminating

        terminating = (kwxApp_IsTerminating() /= 0)
    end function wx_is_terminating

    !---------------------------------------------------------------------------
    ! Set application name (shown in dialogs, config files, etc.)
    !---------------------------------------------------------------------------
    subroutine wx_set_app_name(name)
        character(len=*), intent(in) :: name
        character(len=:, kind=c_char), allocatable :: c_name

        c_name = trim(name) // c_null_char
        call kwxApp_SetAppName(c_name)
    end subroutine wx_set_app_name

    !---------------------------------------------------------------------------
    ! Get application name
    !---------------------------------------------------------------------------
    function wx_get_app_name() result(name)
        use, intrinsic :: iso_c_binding, only: c_ptr, c_f_pointer, c_null_char
        character(len=:), allocatable :: name
        type(c_ptr) :: c_str
        character(kind=c_char, len=1024), pointer :: f_str
        integer :: n

        c_str = kwxApp_GetAppName()
        if (.not. c_associated(c_str)) then
            name = ""
            return
        end if
        call c_f_pointer(c_str, f_str)
        n = index(f_str, c_null_char)
        if (n <= 1) then
            name = ""
        else
            name = f_str(1:n-1)
        end if
    end function wx_get_app_name

    !---------------------------------------------------------------------------
    ! Set vendor name
    !---------------------------------------------------------------------------
    subroutine wx_set_vendor_name(name)
        character(len=*), intent(in) :: name
        character(len=:, kind=c_char), allocatable :: c_name

        c_name = trim(name) // c_null_char
        call kwxApp_SetVendorName(c_name)
    end subroutine wx_set_vendor_name

    !---------------------------------------------------------------------------
    ! Get vendor name
    !---------------------------------------------------------------------------
    function wx_get_vendor_name() result(name)
        use, intrinsic :: iso_c_binding, only: c_ptr, c_f_pointer, c_null_char
        character(len=:), allocatable :: name
        type(c_ptr) :: c_str
        character(kind=c_char, len=1024), pointer :: f_str
        integer :: n

        c_str = kwxApp_GetVendorName()
        if (.not. c_associated(c_str)) then
            name = ""
            return
        end if
        call c_f_pointer(c_str, f_str)
        n = index(f_str, c_null_char)
        if (n <= 1) then
            name = ""
        else
            name = f_str(1:n-1)
        end if
    end function wx_get_vendor_name

    !---------------------------------------------------------------------------
    ! Set top-level window
    !---------------------------------------------------------------------------
    subroutine wx_set_top_window(window)
        class(wxWindow_t), intent(in) :: window

        call kwxApp_SetTopWindow(window%ptr)
    end subroutine wx_set_top_window

    !---------------------------------------------------------------------------
    ! Get top-level window
    !---------------------------------------------------------------------------
    function wx_get_top_window() result(window)
        type(wxWindow_t) :: window

        window%ptr = kwxApp_GetTopWindow()
    end function wx_get_top_window

    !---------------------------------------------------------------------------
    ! Set whether app exits when last frame is deleted
    !---------------------------------------------------------------------------
    subroutine wx_set_exit_on_frame_delete(flag)
        logical, intent(in) :: flag
        integer(c_int) :: c_flag

        if (flag) then
            c_flag = 1
        else
            c_flag = 0
        end if
        call kwxApp_SetExitOnFrameDelete(c_flag)
    end subroutine wx_set_exit_on_frame_delete

    !---------------------------------------------------------------------------
    ! Get whether app exits when last frame is deleted
    !---------------------------------------------------------------------------
    function wx_get_exit_on_frame_delete() result(flag)
        logical :: flag

        flag = (kwxApp_GetExitOnFrameDelete() /= 0)
    end function wx_get_exit_on_frame_delete

    !---------------------------------------------------------------------------
    ! Get display size in pixels
    !---------------------------------------------------------------------------
    subroutine wx_get_display_size(width, height)
        integer, intent(out) :: width, height
        integer(c_int) :: c_width, c_height

        call kwxApp_GetDisplaySize(c_width, c_height)
        width = int(c_width)
        height = int(c_height)
    end subroutine wx_get_display_size

    !---------------------------------------------------------------------------
    ! Get current mouse position
    !---------------------------------------------------------------------------
    subroutine wx_get_mouse_position(x, y)
        integer, intent(out) :: x, y
        integer(c_int) :: c_x, c_y

        call kwxApp_GetMousePosition(c_x, c_y)
        x = int(c_x)
        y = int(c_y)
    end subroutine wx_get_mouse_position

    !---------------------------------------------------------------------------
    ! Check if there are pending events
    !---------------------------------------------------------------------------
    function wx_pending() result(has_pending)
        logical :: has_pending

        has_pending = (kwxApp_Pending() /= 0)
    end function wx_pending

    !---------------------------------------------------------------------------
    ! Dispatch the next event
    !---------------------------------------------------------------------------
    subroutine wx_dispatch()
        call kwxApp_Dispatch()
    end subroutine wx_dispatch

    !---------------------------------------------------------------------------
    ! Yield to allow pending events to be processed
    !---------------------------------------------------------------------------
    function wx_yield() result(yielded)
        logical :: yielded

        yielded = (kwxApp_Yield() /= 0)
    end function wx_yield

    !---------------------------------------------------------------------------
    ! Safe yield (for use from event handlers)
    !---------------------------------------------------------------------------
    function wx_safe_yield(window) result(yielded)
        type(wxWindow_t), intent(in), optional :: window
        logical :: yielded
        type(c_ptr) :: win_ptr

        if (present(window)) then
            win_ptr = window%ptr
        else
            win_ptr = c_null_ptr
        end if
        yielded = (kwxApp_SafeYield(win_ptr) /= 0)
    end function wx_safe_yield

    !---------------------------------------------------------------------------
    ! Initialize all image handlers (PNG, JPEG, etc.)
    !---------------------------------------------------------------------------
    subroutine wx_init_all_image_handlers()
        call kwxApp_InitAllImageHandlers()
    end subroutine wx_init_all_image_handlers

    !---------------------------------------------------------------------------
    ! System bell
    !---------------------------------------------------------------------------
    subroutine wx_bell()
        call kwxApp_Bell()
    end subroutine wx_bell

    !---------------------------------------------------------------------------
    ! Sleep for a given number of seconds
    !---------------------------------------------------------------------------
    subroutine wx_sleep(seconds)
        integer, intent(in) :: seconds
        call kwxApp_Sleep(int(seconds, c_int))
    end subroutine wx_sleep

    !---------------------------------------------------------------------------
    ! Sleep for a given number of milliseconds
    !---------------------------------------------------------------------------
    subroutine wx_milli_sleep(milliseconds)
        integer, intent(in) :: milliseconds
        call kwxApp_MilliSleep(int(milliseconds, c_int))
    end subroutine wx_milli_sleep

    !---------------------------------------------------------------------------
    ! Enable or disable tooltips globally
    !---------------------------------------------------------------------------
    subroutine wx_enable_tooltips(enable)
        logical, intent(in) :: enable
        integer(c_int) :: c_enable

        c_enable = 0
        if (enable) c_enable = 1
        call kwxApp_EnableTooltips(c_enable)
    end subroutine wx_enable_tooltips

    !---------------------------------------------------------------------------
    ! Set tooltip delay in milliseconds
    !---------------------------------------------------------------------------
    subroutine wx_set_tooltip_delay(milliseconds)
        integer, intent(in) :: milliseconds
        call kwxApp_SetTooltipDelay(int(milliseconds, c_int))
    end subroutine wx_set_tooltip_delay

    !---------------------------------------------------------------------------
    ! Get OS version
    ! Returns OS type integer; major/minor are optional output integers
    !---------------------------------------------------------------------------
    function wx_get_os_version(major, minor) result(os_type)
        integer, intent(out), optional :: major, minor
        integer :: os_type
        integer(c_int), target :: c_major, c_minor
        type(c_ptr) :: p_major, p_minor

        ! Pass pointers if caller wants the values
        if (present(major)) then
            p_major = c_loc(c_major)
        else
            p_major = c_null_ptr
        end if
        if (present(minor)) then
            p_minor = c_loc(c_minor)
        else
            p_minor = c_null_ptr
        end if

        os_type = int(kwxApp_GetOsVersion(p_major, p_minor))
        if (present(major)) major = int(c_major)
        if (present(minor)) minor = int(c_minor)
    end function wx_get_os_version

    !---------------------------------------------------------------------------
    ! Get OS description string
    !---------------------------------------------------------------------------
    function wx_get_os_description() result(desc)
        use, intrinsic :: iso_c_binding, only: c_ptr, c_f_pointer, c_null_char
        character(len=:), allocatable :: desc
        type(c_ptr) :: c_str
        character(kind=c_char, len=512), pointer :: f_str
        integer :: n

        c_str = kwxApp_GetOsDescription()
        if (.not. c_associated(c_str)) then
            desc = ""
            return
        end if
        call c_f_pointer(c_str, f_str)
        n = index(f_str, c_null_char)
        if (n <= 1) then
            desc = ""
        else
            desc = f_str(1:n-1)
        end if
        call kwxApp_FreeString(c_str)
    end function wx_get_os_description

    !---------------------------------------------------------------------------
    ! Get user login ID
    !---------------------------------------------------------------------------
    function wx_get_user_id() result(uid)
        use, intrinsic :: iso_c_binding, only: c_ptr, c_f_pointer, c_null_char
        character(len=:), allocatable :: uid
        type(c_ptr) :: c_str
        character(kind=c_char, len=256), pointer :: f_str
        integer :: n

        c_str = kwxApp_GetUserId()
        if (.not. c_associated(c_str)) then
            uid = ""
            return
        end if
        call c_f_pointer(c_str, f_str)
        n = index(f_str, c_null_char)
        if (n <= 1) then
            uid = ""
        else
            uid = f_str(1:n-1)
        end if
        call kwxApp_FreeString(c_str)
    end function wx_get_user_id

    !---------------------------------------------------------------------------
    ! Get user display name
    !---------------------------------------------------------------------------
    function wx_get_user_name() result(uname)
        use, intrinsic :: iso_c_binding, only: c_ptr, c_f_pointer, c_null_char
        character(len=:), allocatable :: uname
        type(c_ptr) :: c_str
        character(kind=c_char, len=256), pointer :: f_str
        integer :: n

        c_str = kwxApp_GetUserName()
        if (.not. c_associated(c_str)) then
            uname = ""
            return
        end if
        call c_f_pointer(c_str, f_str)
        n = index(f_str, c_null_char)
        if (n <= 1) then
            uname = ""
        else
            uname = f_str(1:n-1)
        end if
        call kwxApp_FreeString(c_str)
    end function wx_get_user_name

    !---------------------------------------------------------------------------
    ! Find a window by its integer ID
    ! parent: search only children of this window (optional, default: all windows)
    ! Returns wxWindow_t (check %is_valid() before use)
    !---------------------------------------------------------------------------
    function wx_find_window_by_id(id, parent) result(window)
        integer, intent(in) :: id
        type(wxWindow_t), intent(in), optional :: parent
        type(wxWindow_t) :: window
        type(c_ptr) :: parent_ptr

        if (present(parent)) then
            parent_ptr = parent%ptr
        else
            parent_ptr = c_null_ptr
        end if
        window%ptr = kwxApp_FindWindowById(int(id, c_int), parent_ptr)
    end function wx_find_window_by_id

    !---------------------------------------------------------------------------
    ! Find a window by its user-visible label
    !---------------------------------------------------------------------------
    function wx_find_window_by_label(label, parent) result(window)
        character(len=*), intent(in) :: label
        type(wxWindow_t), intent(in), optional :: parent
        type(wxWindow_t) :: window
        type(c_ptr) :: parent_ptr
        ! Convert to null-terminated C string
        character(kind=c_char, len=len(label)+1), target :: c_label

        c_label = label // c_null_char
        if (present(parent)) then
            parent_ptr = parent%ptr
        else
            parent_ptr = c_null_ptr
        end if
        window%ptr = kwxApp_FindWindowByLabel(c_loc(c_label), parent_ptr)
    end function wx_find_window_by_label

    !---------------------------------------------------------------------------
    ! Find a window by its programmatic name (set with SetName)
    !---------------------------------------------------------------------------
    function wx_find_window_by_name(name, parent) result(window)
        character(len=*), intent(in) :: name
        type(wxWindow_t), intent(in), optional :: parent
        type(wxWindow_t) :: window
        type(c_ptr) :: parent_ptr
        character(kind=c_char, len=len(name)+1), target :: c_name

        c_name = name // c_null_char
        if (present(parent)) then
            parent_ptr = parent%ptr
        else
            parent_ptr = c_null_ptr
        end if
        window%ptr = kwxApp_FindWindowByName(c_loc(c_name), parent_ptr)
    end function wx_find_window_by_name

    !---------------------------------------------------------------------------
    ! Set idle callback
    ! interval_ms: polling interval in ms (0 = disabled)
    ! callback:    c_funptr to a subroutine(data) bind(C) — one-arg idle callback
    ! data:        optional opaque data pointer passed to callback
    !---------------------------------------------------------------------------
    subroutine wx_set_idle_callback(interval_ms, callback, data)
        integer, intent(in) :: interval_ms
        type(c_funptr), intent(in), value :: callback
        type(c_ptr), intent(in), optional :: data
        type(c_ptr) :: data_ptr

        data_ptr = c_null_ptr
        if (present(data)) data_ptr = data
        call kwxApp_SetIdleCallback(int(interval_ms, c_int), callback, data_ptr)
    end subroutine wx_set_idle_callback

    !---------------------------------------------------------------------------
    ! Get current idle callback interval (0 if disabled)
    !---------------------------------------------------------------------------
    function wx_get_idle_interval() result(interval_ms)
        integer :: interval_ms
        interval_ms = int(kwxApp_GetIdleInterval())
    end function wx_get_idle_interval

end module wx_app
)F90APP";

// One row per module procedure wx_app.f90 declares, in emission order.  The anchor is the exact
// leading text of the declaration in the emitted module, which is what CheckLayerTable claims and
// what EndFile resolves to a 1-based line.
static const std::array<LayerFunctionSpec, 34> kFortranAppLayer = { {
    { .name = "wx_initialize",
      .params = {},
      .ret = "logical",
      .anchor = "    function wx_initialize() result(success)" },
    { .name = "wx_main_loop",
      .params = {},
      .ret = "integer",
      .anchor = "    function wx_main_loop() result(exit_code)" },
    { .name = "wx_exit_main_loop",
      .params = {},
      .ret = "void",
      .anchor = "    subroutine wx_exit_main_loop()" },
    { .name = "wx_shutdown",
      .params = {},
      .ret = "void",
      .anchor = "    subroutine wx_shutdown()" },
    { .name = "wx_is_terminating",
      .params = {},
      .ret = "logical",
      .anchor = "    function wx_is_terminating() result(terminating)" },
    { .name = "wx_set_app_name",
      .params = { "name" },
      .ret = "void",
      .anchor = "    subroutine wx_set_app_name(name)" },
    { .name = "wx_get_app_name",
      .params = {},
      .ret = "character(len=:), allocatable",
      .anchor = "    function wx_get_app_name() result(name)" },
    { .name = "wx_set_vendor_name",
      .params = { "name" },
      .ret = "void",
      .anchor = "    subroutine wx_set_vendor_name(name)" },
    { .name = "wx_get_vendor_name",
      .params = {},
      .ret = "character(len=:), allocatable",
      .anchor = "    function wx_get_vendor_name() result(name)" },
    { .name = "wx_set_top_window",
      .params = { "window" },
      .ret = "void",
      .anchor = "    subroutine wx_set_top_window(window)" },
    { .name = "wx_get_top_window",
      .params = {},
      .ret = "type(wxWindow_t)",
      .anchor = "    function wx_get_top_window() result(window)" },
    { .name = "wx_set_exit_on_frame_delete",
      .params = { "flag" },
      .ret = "void",
      .anchor = "    subroutine wx_set_exit_on_frame_delete(flag)" },
    { .name = "wx_get_exit_on_frame_delete",
      .params = {},
      .ret = "logical",
      .anchor = "    function wx_get_exit_on_frame_delete() result(flag)" },
    { .name = "wx_get_display_size",
      .params = { "width", "height" },
      .ret = "void",
      .anchor = "    subroutine wx_get_display_size(width, height)" },
    { .name = "wx_get_mouse_position",
      .params = { "x", "y" },
      .ret = "void",
      .anchor = "    subroutine wx_get_mouse_position(x, y)" },
    { .name = "wx_pending",
      .params = {},
      .ret = "logical",
      .anchor = "    function wx_pending() result(has_pending)" },
    { .name = "wx_dispatch",
      .params = {},
      .ret = "void",
      .anchor = "    subroutine wx_dispatch()" },
    { .name = "wx_yield",
      .params = {},
      .ret = "logical",
      .anchor = "    function wx_yield() result(yielded)" },
    { .name = "wx_safe_yield",
      .params = { "window" },
      .ret = "logical",
      .anchor = "    function wx_safe_yield(window) result(yielded)" },
    { .name = "wx_init_all_image_handlers",
      .params = {},
      .ret = "void",
      .anchor = "    subroutine wx_init_all_image_handlers()" },
    { .name = "wx_bell", .params = {}, .ret = "void", .anchor = "    subroutine wx_bell()" },
    { .name = "wx_sleep",
      .params = { "seconds" },
      .ret = "void",
      .anchor = "    subroutine wx_sleep(seconds)" },
    { .name = "wx_milli_sleep",
      .params = { "milliseconds" },
      .ret = "void",
      .anchor = "    subroutine wx_milli_sleep(milliseconds)" },
    { .name = "wx_enable_tooltips",
      .params = { "enable" },
      .ret = "void",
      .anchor = "    subroutine wx_enable_tooltips(enable)" },
    { .name = "wx_set_tooltip_delay",
      .params = { "milliseconds" },
      .ret = "void",
      .anchor = "    subroutine wx_set_tooltip_delay(milliseconds)" },
    { .name = "wx_get_os_version",
      .params = { "major", "minor" },
      .ret = "integer",
      .anchor = "    function wx_get_os_version(major, minor) result(os_type)" },
    { .name = "wx_get_os_description",
      .params = {},
      .ret = "character(len=:), allocatable",
      .anchor = "    function wx_get_os_description() result(desc)" },
    { .name = "wx_get_user_id",
      .params = {},
      .ret = "character(len=:), allocatable",
      .anchor = "    function wx_get_user_id() result(uid)" },
    { .name = "wx_get_user_name",
      .params = {},
      .ret = "character(len=:), allocatable",
      .anchor = "    function wx_get_user_name() result(uname)" },
    { .name = "wx_find_window_by_id",
      .params = { "id", "parent" },
      .ret = "type(wxWindow_t)",
      .anchor = "    function wx_find_window_by_id(id, parent) result(window)" },
    { .name = "wx_find_window_by_label",
      .params = { "label", "parent" },
      .ret = "type(wxWindow_t)",
      .anchor = "    function wx_find_window_by_label(label, parent) result(window)" },
    { .name = "wx_find_window_by_name",
      .params = { "name", "parent" },
      .ret = "type(wxWindow_t)",
      .anchor = "    function wx_find_window_by_name(name, parent) result(window)" },
    { .name = "wx_set_idle_callback",
      .params = { "interval_ms", "callback", "data" },
      .ret = "void",
      .anchor = "    subroutine wx_set_idle_callback(interval_ms, callback, data)" },
    { .name = "wx_get_idle_interval",
      .params = {},
      .ret = "integer",
      .anchor = "    function wx_get_idle_interval() result(interval_ms)" },
} };

// Emit the application lifecycle module. The file lives in the app tree, never in the API
// tree, so Generate() does not write it.
void FortranEmitter::GenerateApp([[maybe_unused]] const ParsedFFI& parsed_ffi,
                                 const fs::path& app_dir)
{
    ResetDiagnostics();
    diagnostics_.clear();
    const DiagnosticSinkScope sink_scope(*this);

    if (!EnsureDirectory(app_dir))
    {
        return;
    }

    // Buffered so the bytes written and the bytes recorded are the same string.
    std::ostringstream buffer;
    WriteGeneratedAppHeader(buffer, "!");
    buffer << FORTRAN_APP_MODULE;

    ConditionalFileWriter writer(app_dir / "wx_app.f90");
    writer << buffer.str();

    RecordSurfaceAppLayer();

    std::println(stderr, "Fortran app: checked wx_app.f90 in {}", app_dir.string());
}

void FortranEmitter::RecordSurfaceAppLayer() const
{
    SurfaceRecorder* const recorder = surface_recorder();
    if (recorder == nullptr)
    {
        return;
    }

    std::ostringstream buffer;
    WriteGeneratedAppHeader(buffer, "!");
    buffer << FORTRAN_APP_MODULE;
    const std::string text = buffer.str();

    recorder->BeginFile("wx_app.f90");
    recorder->SetAppGroup("wx/wx_app.f90",
                          { "App output: written by generate-app, not by generate." });
    std::ignore = CheckLayerTable(kFortranAppLayer, text, kFortranLayerPrefixes, "wx/wx_app.f90");
    for (const LayerFunctionSpec& row: kFortranAppLayer)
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
    recorder->AddAppFile("wx/wx_app.f90");
}

// -------------------------------------------------------------------------
// emit-ui / check-ui
// -------------------------------------------------------------------------

// One wrapper procedure exactly as Generate() wrote it.  The text is kept so the descriptor
// reports the dummy arguments the emitted subroutine really declares instead of re-deriving
// them from the model and drifting away from the generated code.
struct FortranUiProcedure
{
    std::string identifier;
    std::string text;
};

// class name -> base identifier -> emitted procedure.  A base identifier maps to more than one
// entry only for an overload set, where the first specific keeps the unsuffixed name.
using FortranUiProcedureIndex = std::map<std::string, std::map<std::string, FortranUiProcedure>>;

// Emitted declarations that can satisfy a descriptor symbol: lowercased name -> arities seen.
using FortranDeclarationArities = std::map<std::string, std::set<std::size_t>>;

[[nodiscard]] static std::string FortranUiTrim(const std::string& text)
{
    const std::size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
    {
        return {};
    }
    const std::size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, (last - first) + 1);
}

// A class followed by every ancestor.  A wrapper for an inherited method is emitted into the
// module of the class that declares it, so the lookup must walk the same chain.
[[nodiscard]] static std::vector<std::string> FortranUiOwnerChain(const ParsedFFI& ffi_data,
                                                                  const std::string& class_name)
{
    std::vector<std::string> owners;
    std::set<std::string> visited;
    std::string current = class_name;
    while (!current.empty() && visited.insert(current).second)
    {
        owners.push_back(current);
        const std::unordered_map<std::string, std::string>::const_iterator parent_iter =
            ffi_data.parent_map.find(current);
        if (parent_iter == ffi_data.parent_map.end())
        {
            break;
        }
        current = parent_iter->second;
    }
    return owners;
}

// Index the wrapper procedures Generate() writes, running the same collection path
// EmitClassModule() uses so the descriptor can only name a symbol that really is emitted.
[[nodiscard]] static FortranUiProcedureIndex
    BuildFortranUiProcedureIndex(const ParsedFFI& ffi_data,
                                 const std::set<std::string>& needed_classes,
                                 const std::map<std::string, std::string>& type_names)
{
    FortranUiProcedureIndex index;
    std::set<std::string> generated_modules;

    for (const std::string& class_name: needed_classes)
    {
        const ClassInfo* class_info = nullptr;
        for (const ClassInfo& candidate: ffi_data.classes)
        {
            if (candidate.name == class_name)
            {
                class_info = &candidate;
                break;
            }
        }
        if (class_info == nullptr)
        {
            continue;
        }

        bool has_valid_method = false;
        for (const FunctionDecl& method: class_info->methods)
        {
            if (IsValidFunction(method))
            {
                has_valid_method = true;
                break;
            }
        }
        // Mirror EmitClassModule(): a class with no valid method of its own gets no module,
        // so it can own no emitted procedure.
        if (!has_valid_method)
        {
            continue;
        }

        if (!generated_modules.insert(FortranClassModuleName(class_name)).second)
        {
            continue;
        }

        const std::map<std::string, std::string>::const_iterator type_iter =
            type_names.find(class_name);
        if (type_iter == type_names.end())
        {
            continue;
        }

        FortranClassModuleState state;
        state.class_name = class_name;
        state.module_name = FortranClassModuleName(class_name);
        state.type_name = type_iter->second + "_t";

        std::set<std::string> emitted_c_functions;
        // This index only resolves names, so a diagnostic a real emission would record is not
        // collected here.
        CollectFortranClassProcedures(state, *class_info, ffi_data, type_names, nullptr,
                                      emitted_c_functions);

        std::map<std::string, FortranUiProcedure>& module_procedures = index[class_name];
        for (const FortranWrapperProcedure& procedure: state.procedures)
        {
            std::ignore = module_procedures.try_emplace(
                procedure.base_identifier,
                FortranUiProcedure { .identifier = procedure.identifier, .text = procedure.text });
        }
    }
    return index;
}

// The emitted procedure that implements one role, plus the class module that owns it.
struct FortranUiResolution
{
    const FortranUiProcedure* procedure = nullptr;
    std::string owner;
};

[[nodiscard]] static FortranUiResolution
    FindFortranUiProcedure(const FortranUiProcedureIndex& index, const ParsedFFI& ffi_data,
                           const std::string& class_name, const FunctionDecl& func)
{
    const bool is_destructor = IsFortranDestructor(func);
    for (const std::string& owner: FortranUiOwnerChain(ffi_data, class_name))
    {
        const FortranUiProcedureIndex::const_iterator module_iter = index.find(owner);
        if (module_iter == index.end())
        {
            continue;
        }

        // Both spellings come from the same two helpers BuildFortranWrapperProcedure() uses.
        std::string base_identifier;
        if (is_destructor)
        {
            base_identifier = FortranDestructorIdentifier(owner);
        }
        else
        {
            base_identifier = FortranMethodIdentifier(owner, func.method_name, 1);
        }

        const std::map<std::string, FortranUiProcedure>::const_iterator procedure_iter =
            module_iter->second.find(base_identifier);
        if (procedure_iter != module_iter->second.end())
        {
            return FortranUiResolution { .procedure = &procedure_iter->second, .owner = owner };
        }
    }
    return FortranUiResolution {};
}

// Dummy arguments of an emitted wrapper procedure, read back from its own text.  Every dummy
// argument is reported, the explicit handle included, because a Fortran module procedure has
// no implicitly bound receiver.
[[nodiscard]] static std::vector<UiParam> FortranUiProcedureParams(const std::string& text)
{
    std::vector<UiParam> params;

    std::istringstream stream(text);
    std::string header_line;
    if (!std::getline(stream, header_line))
    {
        return params;
    }

    const std::size_t open_paren = header_line.find('(');
    if (open_paren == std::string::npos)
    {
        return params;
    }
    int paren_depth = 0;
    std::size_t close_paren = std::string::npos;
    for (std::size_t position = open_paren; position < header_line.size(); ++position)
    {
        if (header_line[position] == '(')
        {
            ++paren_depth;
            continue;
        }
        if (header_line[position] == ')')
        {
            --paren_depth;
            if (paren_depth == 0)
            {
                close_paren = position;
                break;
            }
        }
    }
    if (close_paren == std::string::npos)
    {
        return params;
    }

    std::vector<std::string> dummy_names;
    const std::string dummy_list = header_line.substr(open_paren + 1, close_paren - open_paren - 1);
    std::size_t token_start = 0;
    while (token_start <= dummy_list.size())
    {
        const std::size_t comma = dummy_list.find(',', token_start);
        const std::string token = FortranUiTrim(
            comma == std::string::npos ? dummy_list.substr(token_start) :
                                         dummy_list.substr(token_start, comma - token_start));
        if (!token.empty())
        {
            dummy_names.push_back(token);
        }
        if (comma == std::string::npos)
        {
            break;
        }
        token_start = comma + 1;
    }

    std::vector<std::string> declarations;
    std::string line;
    while (std::getline(stream, line))
    {
        declarations.push_back(FortranUiTrim(line));
    }

    for (const std::string& dummy_name: dummy_names)
    {
        UiParam param {};
        param.name = dummy_name;
        param.type = "type(c_ptr)";
        for (const std::string& declaration: declarations)
        {
            const std::size_t separator = declaration.rfind(" :: ");
            if (separator == std::string::npos)
            {
                continue;
            }
            const std::string declared_name = FortranUiTrim(declaration.substr(separator + 4));
            const std::size_t shape_pos = declared_name.find('(');
            if (declared_name.substr(0, shape_pos) != dummy_name)
            {
                continue;
            }

            std::string type_text = declaration.substr(0, separator);
            // The attribute list is comma separated, but a type spelling such as
            // character(kind=c_char) carries its own comma — only split at depth zero.
            int type_depth = 0;
            for (std::size_t position = 0; position < type_text.size(); ++position)
            {
                if (type_text[position] == '(')
                {
                    ++type_depth;
                    continue;
                }
                if (type_text[position] == ')')
                {
                    --type_depth;
                    continue;
                }
                if (type_text[position] == ',' && type_depth == 0)
                {
                    type_text.resize(position);
                    break;
                }
            }
            if (declaration.contains("dimension(") || shape_pos != std::string::npos)
            {
                type_text += ", dimension(:)";
            }
            param.type = type_text;
            break;
        }
        params.push_back(std::move(param));
    }
    return params;
}

// The wxWidgets method a role names, in the order the role definition prefers.
[[nodiscard]] static const std::vector<std::string_view>&
    FortranUiRoleMethods(std::string_view role)
{
    static const std::map<std::string_view, std::vector<std::string_view>> ROLE_METHODS {
        { "show", { "Show" } },
        { "hide", { "Hide" } },
        { "set_title", { "SetTitle" } },
        { "set_label", { "SetLabel" } },
        { "set_value", { "SetValue" } },
        { "set_size", { "SetSize" } },
        { "set_min_size", { "SetMinSize" } },
        { "center", { "Center", "Centre" } },
        { "set_sizer", { "SetSizer" } },
        { "set_size_hints", { "SetSizeHints" } },
        { "set_font", { "SetFont" } },
        { "set_icon", { "SetIcon" } },
        { "set_bitmap", { "SetBitmap" } },
        { "create_statusbar", { "CreateStatusBar" } },
        { "set_menubar", { "SetMenuBar" } },
        // A container append.  wxMenu takes the pre-built item (which carries separator and
        // check kinds itself); a class without AppendItem falls back to its own Append.
        { "append", { "AppendItem", "Append" } },
        // The id form of a menu append: wxMenu::AppendById, the shape all six ports prove.
        { "append_by_id", { "AppendById" } },
        { "show_modal", { "ShowModal" } },
        { "end_modal", { "EndModal" } },
        { "set_escape_id", { "SetEscapeId" } },
        { "set_affirmative_id", { "SetAffirmativeId" } },
        { "bind", { "Bind" } },
        { "bind_id", { "Bind" } },
        { "destroy", { "Destroy" } },
        { "delete", { "Delete" } },
        { "add_window", { "AddWindow" } },
        { "add_sizer", { "AddSizer" } },
        { "add_spacer", { "AddSpacer" } },
        { "realize", { "Realize" } },
        { "add_button", { "AddButton" } },
        { "proportion", { "Proportion" } },
        { "expand", { "Expand" } },
        { "border", { "Border" } },
        { "left", { "Left" } },
        { "right", { "Right" } },
        { "top", { "Top" } },
        { "bottom", { "Bottom" } },
        { "align_h", { "CenterHorizontal", "CentreHorizontal", "Align" } },
        { "align_v", { "CenterVertical", "CentreVertical", "Align" } },
        { "create", { "Create" } },
        { "get_bitmap", { "GetBitmap" } },
        { "from_base64", { "CreateFromBase64" } },
    };

    static const std::vector<std::string_view> NO_METHODS {};
    const std::map<std::string_view, std::vector<std::string_view>>::const_iterator entry_iter =
        ROLE_METHODS.find(role);
    return entry_iter == ROLE_METHODS.end() ? NO_METHODS : entry_iter->second;
}

// True when Generate() wrote the procedure as a Fortran function rather than a subroutine.  A
// caller must assign a function result and must `call` a subroutine, so the descriptor has to
// preserve that distinction; the emitted text is the ground truth.
[[nodiscard]] static bool FortranUiProcedureIsFunction(const FortranUiProcedure& procedure)
{
    std::istringstream stream(procedure.text);
    std::string header_line;
    if (!std::getline(stream, header_line))
    {
        return false;
    }
    const std::string trimmed = FortranUiTrim(header_line);
    return trimmed.starts_with("function ") || trimmed.contains(" function ");
}

// Every Fortran callable is a module procedure, so the idiom is always "procedure"; a symbol
// emitted by another class module records that class in `owner`.  A procedure emitted as a
// Fortran function records its result in `returns`, which is how the emitter knows to write an
// assignment instead of a `call` statement.
[[nodiscard]] static UiCallable FortranUiRoleCallable(const ParsedFFI& ffi_data,
                                                      const FortranUiProcedureIndex& index,
                                                      const std::string& class_name,
                                                      std::string_view role)
{
    for (const std::string_view method_name: FortranUiRoleMethods(role))
    {
        const FunctionDecl* const func = UiFindMethod(ffi_data, class_name, method_name);
        if (func == nullptr)
        {
            continue;
        }
        const FortranUiResolution resolution =
            FindFortranUiProcedure(index, ffi_data, class_name, *func);
        if (resolution.procedure == nullptr)
        {
            continue;
        }

        UiCallable callable {};
        callable.symbol = resolution.procedure->identifier;
        callable.idiom = "procedure";
        callable.params = FortranUiProcedureParams(resolution.procedure->text);
        if (FortranUiProcedureIsFunction(*resolution.procedure))
        {
            callable.returns = func->return_type.empty() ? "value" : func->return_type;
        }
        if (resolution.owner != class_name)
        {
            callable.owner = resolution.owner;
        }
        return callable;
    }
    return UiCallable {};
}

[[nodiscard]] static UiCallable FortranUiConstructorCallable(const ParsedFFI& ffi_data,
                                                             const FortranUiProcedureIndex& index,
                                                             const std::string& class_name)
{
    const FunctionDecl* const func = UiFindConstructor(ffi_data, class_name);
    if (func == nullptr)
    {
        return UiCallable {};
    }
    const FortranUiResolution resolution =
        FindFortranUiProcedure(index, ffi_data, class_name, *func);
    if (resolution.procedure == nullptr)
    {
        return UiCallable {};
    }

    UiCallable callable {};
    callable.symbol = resolution.procedure->identifier;
    callable.idiom = "procedure";
    callable.params = FortranUiProcedureParams(resolution.procedure->text);
    callable.returns = class_name;
    return callable;
}

// The identifier GenerateConstants() declares for one constant, as the source spelling
// "wxNAME()", or an empty string when the constant is not emitted at all.
[[nodiscard]] static std::string
    FindFortranUiConstant(const ParsedFFI& ffi_data,
                          const std::map<std::string, ConstantFortranName>& constant_names,
                          const std::string& constant_name)
{
    for (const ConstantDecl& constant: ffi_data.constants)
    {
        if (constant.constant_name != constant_name &&
            constant.constant_name != ("wx" + constant_name))
        {
            continue;
        }
        const std::map<std::string, ConstantFortranName>::const_iterator name_iter =
            constant_names.find(constant.export_name);
        if (name_iter == constant_names.end())
        {
            continue;
        }
        return name_iter->second.name + "()";
    }
    return {};
}

[[nodiscard]] static UiCallable FortranUiClassCtor(const UiDescriptor& descriptor,
                                                   const std::string& class_name)
{
    const std::map<std::string, UiClass>::const_iterator class_iter =
        descriptor.classes.find(class_name);
    return class_iter == descriptor.classes.end() ? UiCallable {} : class_iter->second.ctor;
}

[[nodiscard]] static UiCallable FortranUiClassRole(const UiDescriptor& descriptor,
                                                   const std::string& class_name,
                                                   const std::string& role)
{
    const std::map<std::string, UiClass>::const_iterator class_iter =
        descriptor.classes.find(class_name);
    if (class_iter == descriptor.classes.end())
    {
        return UiCallable {};
    }
    const std::map<std::string, UiCallable>::const_iterator role_iter =
        class_iter->second.roles.find(role);
    return role_iter == class_iter->second.roles.end() ? UiCallable {} : role_iter->second;
}

static void MarkFortranUiUnavailable(UiCallable& callable, std::string_view reason)
{
    if (!callable.symbol.empty())
    {
        return;
    }
    callable.idiom = "unsupported";
    callable.reason = std::string(reason);
}

// Every labelled callable a descriptor carries, using the labels check-ui reports so a
// MISMATCH line is directly comparable.
static void CollectFortranUiDescriptorCallables(
    const UiDescriptor& descriptor,
    std::vector<std::pair<std::string, const UiCallable*>>& callables_out)
{
    const auto add_callable = [&callables_out](const std::string& label, const UiCallable& callable)
    {
        callables_out.emplace_back(label, &callable);
    };

    for (const std::pair<const std::string, UiClass>& class_entry: descriptor.classes)
    {
        add_callable(class_entry.first + ".ctor", class_entry.second.ctor);
        for (const std::pair<const std::string, UiCallable>& role_entry: class_entry.second.roles)
        {
            add_callable(class_entry.first + "." + role_entry.first, role_entry.second);
        }
    }

    add_callable("sizers.wxBoxSizer.ctor", descriptor.sizers.wx_box_sizer.ctor);
    add_callable("sizers.wxBoxSizer.add_window", descriptor.sizers.wx_box_sizer.add_window);
    add_callable("sizers.wxBoxSizer.add_sizer", descriptor.sizers.wx_box_sizer.add_sizer);
    add_callable("sizers.wxBoxSizer.add_spacer", descriptor.sizers.wx_box_sizer.add_spacer);

    add_callable("sizers.flags.ctor", descriptor.sizers.flags.ctor);
    add_callable("sizers.flags.proportion", descriptor.sizers.flags.proportion);
    add_callable("sizers.flags.expand", descriptor.sizers.flags.expand);
    add_callable("sizers.flags.border", descriptor.sizers.flags.border);
    add_callable("sizers.flags.left", descriptor.sizers.flags.left);
    add_callable("sizers.flags.right", descriptor.sizers.flags.right);
    add_callable("sizers.flags.top", descriptor.sizers.flags.top);
    add_callable("sizers.flags.bottom", descriptor.sizers.flags.bottom);
    add_callable("sizers.flags.align_h", descriptor.sizers.flags.align_h);
    add_callable("sizers.flags.align_v", descriptor.sizers.flags.align_v);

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

UiDescriptor FortranEmitter::BuildUiDescriptor(const ParsedFFI& parsed_ffi) const
{
    UiDescriptor descriptor;
    descriptor.schema = UI_SCHEMA_VERSION;
    descriptor.lang = std::string(Name());

    // Factual naming rules, each naming the helper the Fortran backend really uses.
    descriptor.naming["class_type"] =
        "derived type <name>_t in kwx_types.f90, e.g. wxframe_t (FortranClassName / "
        "BuildFortranTypeIdentifiers)";
    descriptor.naming["constructor"] =
        "module function in the class module, e.g. wx_frame_create(...) result(result_object) "
        "(FortranMethodIdentifier)";
    descriptor.naming["method"] =
        "module subroutine/function in the class module, e.g. wx_frame_set_title(self, text) "
        "(FortranMethodIdentifier)";
    descriptor.naming["constant"] =
        "raw interface function in module kwxffi, e.g. wxID_ANY() (FortranName / "
        "BuildConstantNames)";
    descriptor.naming["module"] =
        "one Fortran module per class, e.g. module wx_frame in wx_frame.f90 "
        "(FortranClassModuleName)";

    // emit-ui has already rejected any requested name that is not in the model, so `missing`
    // is informational only.
    std::vector<std::string> missing;
    const std::vector<std::string> selected_classes =
        UiResolveClassSelection(parsed_ffi, ui_class_selection_, missing);

    const std::set<std::string> all_class_names = CollectFortranClassNames(parsed_ffi);
    const std::map<std::string, std::string> type_names =
        BuildFortranTypeIdentifiers(all_class_names);

    // Only the modules the descriptor can name are built: the selected classes, the classes
    // their methods are inherited from, and the bitmap/font classes the shared blocks use.
    std::set<std::string> needed_classes;
    for (const std::string& class_name: selected_classes)
    {
        for (const std::string& owner: FortranUiOwnerChain(parsed_ffi, class_name))
        {
            needed_classes.insert(owner);
        }
    }
    needed_classes.insert("wxBitmap");
    needed_classes.insert("wxFont");
    // The events block names wx_evt_handler_bind, so the handler module must be indexed even
    // though no required class lists it directly.
    needed_classes.insert("wxEvtHandler");

    const FortranUiProcedureIndex index =
        BuildFortranUiProcedureIndex(parsed_ffi, needed_classes, type_names);
    const std::map<std::string, ConstantFortranName> constant_names =
        BuildConstantNames(parsed_ffi);

    // Flags each class can use, restricted to the ones GenerateConstants() declares.
    static const std::map<std::string, std::vector<std::string>> CLASS_CONSTANTS {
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

    // Coverage() is this backend's own statement of which classes get a wrapper, so the
    // generic path below can never claim a wrapper Generate() would not write.
    const CoverageInfo coverage = Coverage(parsed_ffi);
    const std::unordered_set<std::string> wrapped_classes(coverage.wrapped_classes.begin(),
                                                          coverage.wrapped_classes.end());

    for (const std::string& class_name: selected_classes)
    {
        if (!UiIsRequiredClass(class_name))
        {
            if (UiFindClass(parsed_ffi, class_name) == nullptr)
            {
                continue;
            }
            if (!wrapped_classes.contains(class_name))
            {
                descriptor.unsupported.push_back(UiUnsupported {
                    .class_name = class_name, .role = "", .reason = "not_supported" });
                continue;
            }
            const FunctionDecl* const func = UiFindCanonicalConstructor(parsed_ffi, class_name);
            if (func == nullptr)
            {
                descriptor.unsupported.push_back(
                    UiUnsupported { .class_name = class_name, .role = "", .reason = "no_method" });
                continue;
            }

            // A generic class carries a constructor, plus any role that
            // UiRequiredRolesForClass() defines for it (the menu tree's append).
            UiClass class_info {};
            class_info.idiom = "procedure";
            const std::map<std::string, std::string>::const_iterator type_iter =
                type_names.find(class_name);
            class_info.type = type_iter == type_names.end() ? FortranClassName(class_name) :
                                                              type_iter->second + "_t";
            class_info.ctor = FortranUiConstructorCallable(parsed_ffi, index, class_name);
            if (class_info.type.empty() || class_info.ctor.symbol.empty())
            {
                descriptor.unsupported.push_back(UiUnsupported {
                    .class_name = class_name, .role = "ctor", .reason = "no_naming" });
                continue;
            }

            // A generic class carries its constructor alone unless UiRequiredRolesForClass()
            // defines a role contract for it (the menu tree's append), in which case that role
            // is published rather than dropped.
            for (const std::string_view optional_role_view: UiRequiredRolesForClass(class_name))
            {
                const std::string role(optional_role_view);
                if (role == "ctor")
                {
                    continue;
                }
                UiCallable callable = FortranUiRoleCallable(parsed_ffi, index, class_name, role);
                if (callable.symbol.empty())
                {
                    descriptor.unsupported.push_back(UiUnsupported {
                        .class_name = class_name, .role = role, .reason = "no_method" });
                    continue;
                }
                class_info.roles[role] = std::move(callable);
            }

            descriptor.classes.emplace(class_name, std::move(class_info));
            continue;
        }

        UiClass class_info {};
        class_info.idiom = "procedure";
        const std::map<std::string, std::string>::const_iterator type_iter =
            type_names.find(class_name);
        class_info.type =
            type_iter == type_names.end() ? FortranClassName(class_name) : type_iter->second + "_t";

        class_info.ctor = FortranUiConstructorCallable(parsed_ffi, index, class_name);
        if (class_info.ctor.symbol.empty())
        {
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
            if (role == "ptr")
            {
                // A Fortran handle is the derived type instance itself (obj%ptr); no emitted
                // procedure hands back the wrapped object pointer.
                descriptor.unsupported.push_back(UiUnsupported {
                    .class_name = class_name, .role = role, .reason = "no_naming" });
                continue;
            }

            UiCallable callable = FortranUiRoleCallable(parsed_ffi, index, class_name, role);
            if (callable.symbol.empty())
            {
                descriptor.unsupported.push_back(UiUnsupported {
                    .class_name = class_name, .role = role, .reason = "no_method" });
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
                const std::string symbol =
                    FindFortranUiConstant(parsed_ffi, constant_names, constant_name);
                if (!symbol.empty())
                {
                    class_info.constants[constant_name] = symbol;
                }
            }
        }

        descriptor.classes[class_name] = std::move(class_info);
    }

    // ---- sizers ----
    descriptor.sizers.wx_box_sizer.ctor = FortranUiClassCtor(descriptor, "wxBoxSizer");
    descriptor.sizers.wx_box_sizer.add_window =
        FortranUiClassRole(descriptor, "wxBoxSizer", "add_window");
    descriptor.sizers.wx_box_sizer.add_sizer =
        FortranUiClassRole(descriptor, "wxBoxSizer", "add_sizer");
    descriptor.sizers.wx_box_sizer.add_spacer =
        FortranUiClassRole(descriptor, "wxBoxSizer", "add_spacer");
    MarkFortranUiUnavailable(descriptor.sizers.wx_box_sizer.ctor, "no_method");
    MarkFortranUiUnavailable(descriptor.sizers.wx_box_sizer.add_window, "no_method");
    MarkFortranUiUnavailable(descriptor.sizers.wx_box_sizer.add_sizer, "no_method");
    MarkFortranUiUnavailable(descriptor.sizers.wx_box_sizer.add_spacer, "no_method");

    descriptor.sizers.flags.ctor = FortranUiClassCtor(descriptor, "wxSizerFlags");
    descriptor.sizers.flags.proportion =
        FortranUiClassRole(descriptor, "wxSizerFlags", "proportion");
    descriptor.sizers.flags.expand = FortranUiClassRole(descriptor, "wxSizerFlags", "expand");
    descriptor.sizers.flags.border = FortranUiClassRole(descriptor, "wxSizerFlags", "border");
    descriptor.sizers.flags.left = FortranUiClassRole(descriptor, "wxSizerFlags", "left");
    descriptor.sizers.flags.right = FortranUiClassRole(descriptor, "wxSizerFlags", "right");
    descriptor.sizers.flags.top = FortranUiClassRole(descriptor, "wxSizerFlags", "top");
    descriptor.sizers.flags.bottom = FortranUiClassRole(descriptor, "wxSizerFlags", "bottom");
    descriptor.sizers.flags.align_h = FortranUiClassRole(descriptor, "wxSizerFlags", "align_h");
    descriptor.sizers.flags.align_v = FortranUiClassRole(descriptor, "wxSizerFlags", "align_v");
    MarkFortranUiUnavailable(descriptor.sizers.flags.ctor, "no_method");
    MarkFortranUiUnavailable(descriptor.sizers.flags.proportion, "no_method");
    MarkFortranUiUnavailable(descriptor.sizers.flags.expand, "no_method");
    MarkFortranUiUnavailable(descriptor.sizers.flags.border, "no_method");
    MarkFortranUiUnavailable(descriptor.sizers.flags.left, "no_method");
    MarkFortranUiUnavailable(descriptor.sizers.flags.right, "no_method");
    MarkFortranUiUnavailable(descriptor.sizers.flags.top, "no_method");
    MarkFortranUiUnavailable(descriptor.sizers.flags.bottom, "no_method");
    MarkFortranUiUnavailable(descriptor.sizers.flags.align_h, "no_method");
    MarkFortranUiUnavailable(descriptor.sizers.flags.align_v, "no_method");

    // ---- events ----
    // wx_evt_handler_bind is the emitted module procedure that wraps wxEvtHandler_BindOwned;
    // its first/last argument pair carries the id form, so both roles name it.
    descriptor.events.bind = FortranUiRoleCallable(parsed_ffi, index, "wxEvtHandler", "bind");
    descriptor.events.bind_id = FortranUiRoleCallable(parsed_ffi, index, "wxEvtHandler", "bind_id");
    MarkFortranUiUnavailable(descriptor.events.bind, "no_method");
    MarkFortranUiUnavailable(descriptor.events.bind_id, "no_method");
    descriptor.events.handler_type =
        "event_callback (abstract interface subroutine event_callback(fun, data, evt) bind(C) "
        "in wx_events.f90, handed to wx_evt_handler_bind as a wxclosure_t)";

    // ---- bitmap ----
    descriptor.bitmap.from_base64 =
        FortranUiRoleCallable(parsed_ffi, index, "wxBitmap", "from_base64");
    descriptor.bitmap.get_bitmap =
        FortranUiRoleCallable(parsed_ffi, index, "wxStaticBitmap", "get_bitmap");
    descriptor.bitmap.delete_fn = FortranUiRoleCallable(parsed_ffi, index, "wxBitmap", "delete");
    MarkFortranUiUnavailable(descriptor.bitmap.from_base64, "no_method");
    MarkFortranUiUnavailable(descriptor.bitmap.get_bitmap, "no_method");
    MarkFortranUiUnavailable(descriptor.bitmap.delete_fn, "no_method");

    // ---- font ----
    descriptor.font.create = FortranUiRoleCallable(parsed_ffi, index, "wxFont", "create");
    descriptor.font.delete_fn = FortranUiRoleCallable(parsed_ffi, index, "wxFont", "delete");
    MarkFortranUiUnavailable(descriptor.font.create, "no_method");
    MarkFortranUiUnavailable(descriptor.font.delete_fn, "no_method");

    // ---- std_buttons ----
    // wx_std_dialog_button_sizer_create() takes no flags, so it cannot express the OK/Cancel set.
    // The port's shape is wxDialog::CreateStdDialogButtonSizer(flags), emitted as
    // wx_dialog_create_std_dialog_button_sizer(dialog, flags): a module procedure whose receiver
    // is the dialog (idiom method-on-parent) that creates, fills and realizes the sizer.
    descriptor.std_buttons.create = UiCallable {};
    if (const FortranUiProcedureIndex::const_iterator dialog_iter = index.find("wxDialog");
        dialog_iter != index.end())
    {
        const std::map<std::string, FortranUiProcedure>::const_iterator procedure_iter =
            dialog_iter->second.find("wx_dialog_create_std_dialog_button_sizer");
        if (procedure_iter != dialog_iter->second.end())
        {
            descriptor.std_buttons.create.symbol = procedure_iter->second.identifier;
            descriptor.std_buttons.create.idiom = "method-on-parent";
            descriptor.std_buttons.create.owner = "wxDialog";
            descriptor.std_buttons.create.returns = "wxStdDialogButtonSizer";
            descriptor.std_buttons.create.params =
                FortranUiProcedureParams(procedure_iter->second.text);
        }
    }
    descriptor.std_buttons.add_button =
        FortranUiClassRole(descriptor, "wxStdDialogButtonSizer", "add_button");
    descriptor.std_buttons.realize =
        FortranUiClassRole(descriptor, "wxStdDialogButtonSizer", "realize");
    MarkFortranUiUnavailable(descriptor.std_buttons.create, "no_method");
    MarkFortranUiUnavailable(descriptor.std_buttons.add_button, "no_method");
    MarkFortranUiUnavailable(descriptor.std_buttons.realize, "no_method");

    // ---- app ----
    // GenerateApp() writes the complete wx_app.f90 module into the app tree, so the entry the
    // descriptor names is the emitted procedure wx_main_loop. It is a module function, not a
    // program unit: the Fortran consumer still writes the program unit that calls it.
    descriptor.app.entry = "wx_main_loop";
    descriptor.app.entry_signature = "function wx_main_loop() result(exit_code)";
    descriptor.app.emit_entry = true;
    // wx_set_top_window is emitted by GenerateApp() in wx_app.f90, not by Generate(), so
    // VerifyUiDescriptor() also collects declarations from FORTRAN_APP_MODULE.
    descriptor.app.set_top_window = UiCallable {};
    descriptor.app.set_top_window.symbol = "wx_set_top_window";
    descriptor.app.set_top_window.idiom = "procedure";
    const UiParam top_window_param { .name = "window", .type = "class(wxWindow_t), intent(in)" };
    descriptor.app.set_top_window.params = { top_window_param };

    return descriptor;
}

// Index every subroutine/function declaration written under generated_dir by its lowercased
// name.  Fortran is case-insensitive, and the raw kwxffi interface declares the same export
// under the C spelling, so both spellings must resolve to the same symbol.
static void CollectFortranDeclarations(const std::string& source,
                                       FortranDeclarationArities& arities)
{
    static constexpr std::string_view SUBROUTINE_KEYWORD { "subroutine " };
    static constexpr std::string_view FUNCTION_KEYWORD { "function " };

    std::istringstream stream(source);
    std::string line;
    while (std::getline(stream, line))
    {
        const std::string trimmed = FortranUiTrim(line);
        std::size_t keyword_size = 0;
        if (trimmed.starts_with(SUBROUTINE_KEYWORD))
        {
            keyword_size = SUBROUTINE_KEYWORD.size();
        }
        else if (trimmed.starts_with(FUNCTION_KEYWORD))
        {
            keyword_size = FUNCTION_KEYWORD.size();
        }
        else
        {
            continue;
        }

        std::size_t cursor = keyword_size;
        const std::size_t name_start = cursor;
        while (cursor < trimmed.size() &&
               (std::isalnum(static_cast<unsigned char>(trimmed[cursor])) != 0 ||
                trimmed[cursor] == '_'))
        {
            ++cursor;
        }
        if (cursor == name_start)
        {
            continue;
        }
        const std::string name = ToLower(trimmed.substr(name_start, cursor - name_start));

        while (cursor < trimmed.size() && trimmed[cursor] == ' ')
        {
            ++cursor;
        }
        if (cursor >= trimmed.size() || trimmed[cursor] != '(')
        {
            continue;
        }

        std::size_t comma_count = 0;
        int paren_depth = 0;
        bool has_content = false;
        for (std::size_t position = cursor; position < trimmed.size(); ++position)
        {
            const char character = trimmed[position];
            if (character == '(')
            {
                ++paren_depth;
                continue;
            }
            if (character == ')')
            {
                --paren_depth;
                if (paren_depth == 0)
                {
                    break;
                }
                continue;
            }
            if (character == ',' && paren_depth == 1)
            {
                ++comma_count;
                continue;
            }
            if (std::isspace(static_cast<unsigned char>(character)) == 0)
            {
                has_content = true;
            }
        }

        arities[name].insert(has_content ? comma_count + 1 : std::size_t { 0 });
    }
}

std::vector<std::string> FortranEmitter::VerifyUiDescriptor(const UiDescriptor& descriptor,
                                                            const fs::path& generated_dir) const
{
    FortranDeclarationArities arities;
    std::error_code exists_error;
    if (fs::exists(generated_dir, exists_error) && !exists_error)
    {
        for (const fs::directory_entry& entry: fs::recursive_directory_iterator(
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
            CollectFortranDeclarations(buffer.str(), arities);
        }
    }

    // Generate() writes the API tree only; wx_app.f90 comes from GenerateApp() into the app
    // tree, so the app module's declarations are collected from the text GenerateApp() writes.
    CollectFortranDeclarations(std::string(FORTRAN_APP_MODULE), arities);

    std::vector<std::pair<std::string, const UiCallable*>> callables;
    CollectFortranUiDescriptorCallables(descriptor, callables);

    std::vector<std::string> mismatches;
    for (const std::pair<std::string, const UiCallable*>& labeled: callables)
    {
        const UiCallable& callable = *labeled.second;
        if (callable.symbol.empty())
        {
            continue;
        }
        // Any declaration of the symbol with the recorded arity satisfies the entry: an
        // inherited method lives in the module of the class that declares it.
        const FortranDeclarationArities::const_iterator arity_iter =
            arities.find(ToLower(callable.symbol));
        if (arity_iter != arities.end() && arity_iter->second.contains(callable.params.size()))
        {
            continue;
        }
        mismatches.push_back("MISMATCH " + labeled.first + " " + callable.symbol);
    }
    return mismatches;
}
