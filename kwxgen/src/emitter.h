/////////////////////////////////////////////////////////////////////////////
// Purpose:   Base class for language-specific code emitters
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

#include "diagnostics.h"
#include "model.h"
#include "surface_json.h"
#include "ui_descriptor.h"

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct VerifyResult
{
    bool success = true;
    std::vector<std::string> missing_files;
    std::vector<std::string> extra_files;
    std::vector<std::string> mismatched_files;
    std::vector<std::string> messages;
};

// What a backend actually wraps, as reported by the `coverage` command.
//
// wrapped_classes are the classes the backend emits a wrapper for, named exactly as the
// C++ model names them.  consumer_provided_classes are the classes the generated code
// deliberately omits because the target runtime supplies an equivalent (hand-maintained
// types, kSkipStruct types).  skipped_classes are parsed classes the backend leaves out.
//
// method_counts_by_class counts the valid model methods that reach the backend's wrapper
// output, while deduplicated_method_counts_by_class counts the methods that were collapsed
// into an already-emitted wrapper (the same member name or the same C symbol).  The two
// maps together must account for every valid model method of a wrapped class, including
// its mixin methods, which is what the parity check enforces.
struct CoverageInfo
{
    std::vector<std::string> wrapped_classes;
    std::vector<std::string> consumer_provided_classes;
    std::vector<std::string> skipped_classes;
    std::map<std::string, size_t> method_counts_by_class;
    std::map<std::string, size_t> deduplicated_method_counts_by_class;
    size_t deduplicated_method_count = 0;
    size_t free_function_count = 0;
    size_t event_count = 0;
    size_t key_count = 0;
    size_t constant_count = 0;
};

class LanguageEmitter : public DiagnosticSink
{
public:
    virtual ~LanguageEmitter() = default;

    // Generate all output files for this language into outDir.
    virtual void Generate(const ParsedFFI& ffi, const std::filesystem::path& outDir) = 0;

    // Generate this language's app/runtime surface into appDir.  The API tree is emitted by
    // Generate(); the two outputs are independently selectable commands.  default: this
    // backend emits no app surface.
    virtual void GenerateApp(const ParsedFFI& /* ffi */, const std::filesystem::path& /* appDir */)
    {
    }

    // Verify existing generated files in dir match the current FFI model.
    virtual VerifyResult Verify(const ParsedFFI& ffi, const std::filesystem::path& dir) = 0;

    // Short name of the language backend (e.g., "go", "lua").
    virtual std::string_view Name() const = 0;

    // True when this backend generates a binding for a consumer repository.  False marks a
    // host backend (the `cpp` bridge emitter): it emits code kwxFFI itself compiles and is not
    // a language any consumer generates into.  The commands that iterate every emitter --
    // `--lang all`, `langs`, `coverage --require-parity`, `--wx_surface` -- skip a backend that
    // is not a consumer backend, otherwise a host emitter would write a bridge into every
    // consumer's manifest directory.
    [[nodiscard]] virtual bool IsConsumerBackend() const { return true; }

    // Diagnostics the last Generate() run recorded at error severity: the emitted code is known
    // to disagree with the model.  A non-zero count must fail the run, otherwise the generator
    // reports success while writing a binding it has already flagged as wrong.
    [[nodiscard]] virtual std::size_t ErrorCount() const { return error_count_; }

    // Diagnostics the last Generate() run recorded at warning severity: the emitted code is
    // correct, but type information was lost.
    [[nodiscard]] virtual std::size_t WarningCount() const { return warning_count_; }

    // Diagnostics recorded by the current run, in the order they were reported.
    const std::vector<std::pair<DiagnosticSeverity, std::string>>& Diagnostics() const
    {
        return diagnostics_;
    }

    // DiagnosticSink: record one diagnostic.  ReportDiagnostic() echoes it first; this only
    // keeps the counts a command gates on.
    void AddDiagnostic(DiagnosticSeverity severity, std::string message) override
    {
        diagnostics_.emplace_back(severity, std::move(message));
        if (severity == DiagnosticSeverity::error)
        {
            ++error_count_;
        }
        else
        {
            ++warning_count_;
        }
    }

    // Report which classes, methods and symbols this backend wraps.  The default report is
    // empty, which the coverage command shows as zero coverage.
    virtual CoverageInfo Coverage(const ParsedFFI& /* ffi */) const { return CoverageInfo {}; }

    // Describe how this backend expresses the UI idioms (JSON schema 1).  The default is an
    // empty descriptor, which the emit-ui command rejects as invalid; a backend that
    // supports UI emission overrides this.
    virtual UiDescriptor BuildUiDescriptor(const ParsedFFI& /* ffi */) const { return {}; }

    // Generate the UI layer into generated_dir and report every descriptor entry whose
    // emitted symbol disagrees with the descriptor.  Each line is
    // "MISMATCH <class>.<role> <symbol>".  The default reports nothing.
    virtual std::vector<std::string>
        VerifyUiDescriptor(const UiDescriptor& /* descriptor */,
                           const std::filesystem::path& /* generated_dir */) const
    {
        return {};
    }

    // Set by emit-ui before BuildUiDescriptor; the descriptor's class coverage follows it.
    // VerifyUiDescriptor relies on the model the emitter stashed during BuildUiDescriptor,
    // so the selection must be stored on the emitter, not passed through BuildUiDescriptor.
    void SetUiClassSelection(UiClassSelection selection)
    {
        ui_class_selection_ = std::move(selection);
    }
    const UiClassSelection& GetUiClassSelection() const { return ui_class_selection_; }

    // Set by `generate --wx_surface` before Generate(); the backend records each declaration it
    // writes so the manifest is a by-product of emission.  Null (the default) leaves the
    // generated bytes untouched.
    void SetSurfaceRecorder(SurfaceRecorder* recorder) { surface_recorder_ = recorder; }
    [[nodiscard]] SurfaceRecorder* surface_recorder() const { return surface_recorder_; }

protected:
    // Clear the diagnostics so a reused emitter reports only the current run.  Generate() and
    // GenerateApp() call this before doing anything else.
    void ResetDiagnostics()
    {
        diagnostics_.clear();
        error_count_ = 0;
        warning_count_ = 0;
    }

    UiClassSelection ui_class_selection_;

private:
    SurfaceRecorder* surface_recorder_ = nullptr;

    std::size_t error_count_ = 0;
    std::size_t warning_count_ = 0;
    std::vector<std::pair<DiagnosticSeverity, std::string>> diagnostics_;
};
