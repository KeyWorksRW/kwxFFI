/////////////////////////////////////////////////////////////////////////////
// Purpose:   Fortran ISO_C_BINDING FFI code generator
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

#include "../emitter.h"

#include <cstddef>
#include <filesystem>
#include <set>
#include <string>
#include <string_view>
#include <vector>

// Area partition and generated module names. Defined in lang_fortran.cpp.
struct FortranModulePlan;

// A problem the Fortran emitter could not resolve while building one wrapper procedure.
//
// `error` means the emitted declaration no longer matches the model — a class-typed parameter
// or result degraded to type(c_ptr) — so the generated signature is wrong.  `warning` means the
// emitted declaration is the exact ISO_C_BINDING expansion of the C interface: the call is
// correct and only type information is lost.
struct FortranDiagnostic
{
    enum class Severity
    {
        error,
        warning
    };

    Severity severity = Severity::warning;
    std::string message;
};

class FortranEmitter : public LanguageEmitter
{
public:
    void Generate(const ParsedFFI& ffi_data, const std::filesystem::path& outDir) override;
    void GenerateApp(const ParsedFFI& parsed_ffi, const std::filesystem::path& app_dir) override;
    VerifyResult Verify(const ParsedFFI& ffi_data, const std::filesystem::path& out_dir) override;
    [[nodiscard]] std::string_view Name() const override { return "fortran"; }
    [[nodiscard]] CoverageInfo Coverage(const ParsedFFI& ffi_data) const override;
    [[nodiscard]] std::size_t ErrorCount() const override;
    [[nodiscard]] std::size_t WarningCount() const override;

    // Describe how this backend expresses the UI idioms (emit-ui), built from the same
    // naming helpers and wrapper builder Generate() uses.
    UiDescriptor BuildUiDescriptor(const ParsedFFI& parsed_ffi) const override;

    // Compare every descriptor symbol against the declaration the generator wrote into
    // generated_dir and report arity disagreements as "MISMATCH <class>.<role> <symbol>".
    std::vector<std::string>
        VerifyUiDescriptor(const UiDescriptor& descriptor,
                           const std::filesystem::path& generated_dir) const override;

private:
    // Diagnostics recorded by the current run. Generate() and GenerateApp() clear them first, so
    // the counts and messages describe exactly one run.
    std::vector<FortranDiagnostic> diagnostics_;

    // Records the app layer GenerateApp writes into the --wx_surface manifest.  Generate()
    // never writes wx_app.f90, so the recorder rebuilds the same bytes from FORTRAN_APP_MODULE.
    void RecordSurfaceAppLayer() const;

    // Raw C interface declarations, one module per area (kwxffi_core.f90, kwxffi_gdi.f90, …).
    static void GenerateEvents(const std::vector<EventDecl>& events, std::ostream& output,
                               SurfaceRecorder* recorder, const std::string& file);
    static void GenerateKeys(const std::vector<KeyDecl>& keys, std::ostream& output,
                             SurfaceRecorder* recorder, const std::string& file);
    static void GenerateConstants(const ParsedFFI& ffi_data, std::ostream& output,
                                  SurfaceRecorder* recorder, const std::string& file);
    static std::size_t GenerateClassInterfaces(const ClassInfo& class_info, std::ostream& output,
                                               std::set<std::string>& emitted_interfaces);
    static void GenerateFreeFunctions(const ParsedFFI& ffi_data, std::ostream& output);
    static void GenerateInterfaceModules(const ParsedFFI& ffi_data, const FortranModulePlan& plan,
                                         const std::vector<EventDecl>& events,
                                         const std::vector<KeyDecl>& keys,
                                         const std::filesystem::path& outDir,
                                         std::set<std::string>& generated_files,
                                         SurfaceRecorder* recorder);

    // kwxffi_gen.f90 — umbrella module that re-exports every area module, so `use kwxffi`
    // keeps working for hand-written consumer code.
    static void GenerateInterfaceUmbrella(const FortranModulePlan& plan,
                                          const std::filesystem::path& outDir,
                                          std::set<std::string>& generated_files);

    // Idiomatic Fortran wrapper modules
    static void GenerateTypeTree(const ParsedFFI& ffi_data, const FortranModulePlan& plan,
                                 const std::filesystem::path& outDir,
                                 std::set<std::string>& generated_files);
    static void GenerateStringModule(const FortranModulePlan& plan,
                                     const std::filesystem::path& outDir,
                                     std::set<std::string>& generated_files,
                                     SurfaceRecorder* recorder);
    static void GenerateEventsModule(const ParsedFFI& ffi_data, const FortranModulePlan& plan,
                                     const std::filesystem::path& outDir,
                                     std::set<std::string>& generated_files);

    // One generated module per class that has at least one valid method.
    static void GenerateClassModules(const ParsedFFI& ffi_data, const FortranModulePlan& plan,
                                     const std::filesystem::path& outDir,
                                     std::set<std::string>& generated_files,
                                     std::vector<FortranDiagnostic>& diagnostics,
                                     SurfaceRecorder* recorder);
    // wx_free_functions.f90 — typed wrappers for every valid free function.
    static void GenerateFreeFunctionModule(const ParsedFFI& ffi_data, const FortranModulePlan& plan,
                                           const std::filesystem::path& outDir,
                                           std::set<std::string>& generated_files,
                                           std::vector<FortranDiagnostic>& diagnostics,
                                           SurfaceRecorder* recorder);
    static void EmitClassModule(std::ostream& output, const ClassInfo& class_info,
                                const ParsedFFI& ffi_data, const FortranModulePlan& plan,
                                std::vector<FortranDiagnostic>& diagnostics,
                                SurfaceRecorder* recorder);
};
