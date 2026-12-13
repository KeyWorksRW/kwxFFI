////////////////////////////////////////////////////
// Purpose:   TypeScript FFI binding generator
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
////////////////////////////////////////////////////
// CR: [11-12-2026]

#pragma once

#include "../emitter.h"

#include <filesystem>
#include <iosfwd>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class TypeScriptEmitter : public LanguageEmitter
{
public:
    void Generate(const ParsedFFI& ffi, const std::filesystem::path& out_dir) override;
    void GenerateApp(const ParsedFFI& parsed_ffi, const std::filesystem::path& app_dir) override;
    // Intentionally unsupported: this emitter has no independent Verify implementation.
    // Real verification of generated TypeScript is done by VerifyGeneratedFiles() /
    // the `kwxgen verify` command.  Any generic caller receives a guaranteed failure.
    [[nodiscard]] VerifyResult Verify(const ParsedFFI& ffi,
                                      const std::filesystem::path& out_dir) override;
    [[nodiscard]] std::string_view Name() const override { return "typescript"; }
    [[nodiscard]] CoverageInfo Coverage(const ParsedFFI& ffi) const override;

    UiDescriptor BuildUiDescriptor(const ParsedFFI& parsed_ffi) const override;
    std::vector<std::string>
        VerifyUiDescriptor(const UiDescriptor& descriptor,
                           const std::filesystem::path& generated_dir) const override;

private:
    // Emits kwx_ffi_gen.ts — the dlopen call with all C symbol definitions.
    static void GenerateFfi(const ParsedFFI& ffi, const std::filesystem::path& out_dir);

    // Emits kwx_constants_gen.ts — table-backed events, keys, and constants.
    static void GenerateConstants(const ParsedFFI& ffi, const std::filesystem::path& out_dir,
                                  SurfaceRecorder* recorder);

    // Emits kwx_constants_table_gen.cpp — the lazily-filled integer constant table.
    static void GenerateConstantsTableC(const ParsedFFI& ffi, const std::filesystem::path& out_dir);

    // Emits kwx_free_functions_gen.ts — free-function TypeScript wrappers.
    static void GenerateFreeFunctions(const ParsedFFI& ffi, const std::filesystem::path& out_dir,
                                      SurfaceRecorder* recorder);

    // Emits kwx_class_registry_gen.ts — runtime registry of generated wrapper classes.
    static void GenerateClassRegistry(const std::filesystem::path& out_dir);

    // Emits wx{Class}_gen.ts for each class that has methods.
    static void GenerateClassFiles(const ParsedFFI& ffi, const std::filesystem::path& out_dir,
                                   SurfaceRecorder* recorder);

    // Emits kwx_gen.ts — barrel re-export of all generated modules.
    static void GenerateIndex(const ParsedFFI& ffi, const std::filesystem::path& out_dir);

    // Emits kwxApp.ts — the runtime's application lifecycle layer.
    static void GenerateAppFile(const std::filesystem::path& app_dir);

    // Records kwxApp.ts in the --wx_surface manifest, from exactly the text GenerateAppFile
    // emits.  Called at the end of Generate(); does nothing when no recorder is installed.
    void RecordSurfaceAppLayer() const;

    // Emits the body of a single TypeScript class wrapper file.
    static void EmitClassFile(std::ostream& output, const ClassInfo& cls, const ParsedFFI& ffi,
                              const std::unordered_map<std::string, const ClassInfo*>& class_index,
                              const std::unordered_set<std::string>& wrapped_classes,
                              SurfaceRecorder* recorder);

    // Emits kwx_helpers_gen.ts — wxString conversion utilities for generated code.
    static void GenerateHelpers(const ParsedFFI& ffi, const std::filesystem::path& out_dir,
                                SurfaceRecorder* recorder);

    // Emits kwx_hook_signatures_gen.ts (one declaration object per exported SetOn* hook) and
    // kwx_hook_shapes_gen.ts (one record per distinct (parameters, result) pair, carrying the
    // real C spellings and a stable id).  Reads the corpus from ParsedFFI::hook_signatures.
    // A non-void C result is emitted `unsupported` only when the FFI implementation reads it
    // and there is no Set<Hook>Result publisher; a result the implementation discards is an
    // ordinary void hook, because installing a void thunk cannot change its behaviour.
    static void GenerateHookSignatures(const ParsedFFI& ffi, const std::filesystem::path& out_dir,
                                       SurfaceRecorder* recorder);

    // The generation sequence without the progress summary, so VerifyUiDescriptor can rebuild
    // the tree from the model the descriptor was built from.
    static void GenerateInto(const ParsedFFI& ffi, const std::filesystem::path& out_dir);

    // The model BuildUiDescriptor was last called with.  VerifyUiDescriptor has no model
    // parameter and emit-ui calls the two methods back to back, so the model is kept here for
    // the verification pass to regenerate from.
    mutable std::optional<ParsedFFI> m_ui_model;
};

// Set the destination for the machine-readable rename report written by the TypeScript
// emitter (generate --rename-report).  An empty path disables report writing.
void SetTypeScriptRenameReportPath(const std::string& path);
