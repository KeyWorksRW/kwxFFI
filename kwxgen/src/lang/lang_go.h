/////////////////////////////////////////////////////////////////////////////
// Purpose:   Go/CGo FFI code generator
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

#include "../emitter.h"

#include <unordered_set>

class GoEmitter : public LanguageEmitter
{
public:
    void Generate(const ParsedFFI& parsed_ffi, const std::filesystem::path& out_dir) override;
    void GenerateApp(const ParsedFFI& parsed_ffi, const std::filesystem::path& app_dir) override;
    VerifyResult Verify(const ParsedFFI& parsed_ffi,
                        const std::filesystem::path& directory) override;
    std::string_view Name() const override { return "go"; }
    [[nodiscard]] CoverageInfo Coverage(const ParsedFFI& parsed_ffi) const override;

    UiDescriptor BuildUiDescriptor(const ParsedFFI& parsed_ffi) const override;
    std::vector<std::string>
        VerifyUiDescriptor(const UiDescriptor& descriptor,
                           const std::filesystem::path& generated_dir) const override;

private:
    static void GenerateGlueFile(const ParsedFFI& parsed_ffi, const std::filesystem::path& out_dir);
    static void GenerateHelpers(const std::filesystem::path& out_dir,
                                SurfaceRecorder* recorder = nullptr);
    static void GenerateAppFile(const std::filesystem::path& out_dir);
    static void GenerateXpmFile(const std::filesystem::path& out_dir);
    static void GenerateTypesFile(const std::filesystem::path& out_dir);
    static void GenerateEventFile(const std::filesystem::path& out_dir);
    static void GenerateModalHookFile(const std::filesystem::path& out_dir);

    // Record app.go's layer into the surface manifest; called at the end of Generate when a
    // recorder is installed.
    void RecordSurfaceAppLayer() const;
    static void GenerateConstants(const ParsedFFI& parsed_ffi, const std::filesystem::path& out_dir,
                                  SurfaceRecorder* recorder);
    static void GenerateEvents(const ParsedFFI& parsed_ffi, const std::filesystem::path& out_dir,
                               SurfaceRecorder* recorder);
    static void GenerateEventTypes(const ParsedFFI& parsed_ffi,
                                   const std::filesystem::path& out_dir);
    static void GenerateKeys(const ParsedFFI& parsed_ffi, const std::filesystem::path& out_dir,
                             SurfaceRecorder* recorder);
    static size_t GenerateClassFiles(const ParsedFFI& parsed_ffi,
                                     const std::filesystem::path& out_dir,
                                     SurfaceRecorder* recorder);
    static void GenerateFreeFunctions(const ParsedFFI& parsed_ffi,
                                      const std::filesystem::path& out_dir,
                                      SurfaceRecorder* recorder);

    // Emit a single class file: classname_gen.go
    static void EmitClassFile(std::ostream& output, const ClassInfo& class_info,
                              const ParsedFFI& /*parsed_ffi*/,
                              const std::unordered_set<std::string>& wrapped_classes,
                              SurfaceRecorder* recorder);
};
