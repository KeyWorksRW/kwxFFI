/////////////////////////////////////////////////////////////////////////////
// Purpose:   Diagnostic sink shared by the language emitters and the file writer
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

// A run that writes a binding it has already flagged as wrong must not exit 0, or every build
// gate reports success on output the generator knows is broken.  The emitter a run is
// generating through installs itself as the process-wide sink, so code that has no emitter
// reference -- the static type-mapping helpers, the shared file writer -- can still record a
// diagnostic instead of printing a line nothing counts.

#include <cstddef>
#include <print>
#include <string>
#include <utility>

enum class DiagnosticSeverity
{
    error,
    warning
};

// Receiver for diagnostics.  LanguageEmitter implements it and keeps the counts a command
// gates on; the echo to stderr is done by ReportDiagnostic() below, once, whichever path the
// diagnostic took.
class DiagnosticSink
{
public:
    DiagnosticSink() = default;
    virtual ~DiagnosticSink() = default;

    DiagnosticSink(const DiagnosticSink&) = delete;
    DiagnosticSink& operator=(const DiagnosticSink&) = delete;

    virtual void AddDiagnostic(DiagnosticSeverity severity, std::string message) = 0;
};

// The sink installed for the current Generate()/GenerateApp() call, or nullptr when no
// generation is in progress (a report command, or output written after Generate returns).
// Deliberately one process-wide value: a run generates through exactly one emitter, and a
// nested run is impossible because main dispatches a single command.
inline DiagnosticSink*& ActiveDiagnosticSink()
{
    // Mutable so a scope can save and restore it. clang-tidy proposes a const pointee here, but
    // AddDiagnostic() is a non-const member that ReportDiagnostic() calls through this pointer.
    // NOLINTNEXTLINE(misc-const-correctness)
    static DiagnosticSink* active_sink = nullptr;
    return active_sink;
}

// Echo one diagnostic to stderr and record it on the active sink.  With no sink installed the
// line is still printed; only the counting is skipped.
inline void ReportDiagnostic(DiagnosticSeverity severity, std::string message)
{
    std::println(stderr, "{}: {}", severity == DiagnosticSeverity::error ? "Error" : "Warning",
                 message);
    if (DiagnosticSink* const sink = ActiveDiagnosticSink(); sink != nullptr)
    {
        sink->AddDiagnostic(severity, std::move(message));
    }
}

// Install `sink` as the active diagnostic sink for the lifetime of the scope, restoring the
// previous sink on exit so a caller cannot be left pointing at an emitter that has finished.
class DiagnosticSinkScope
{
public:
    explicit DiagnosticSinkScope(DiagnosticSink& sink) : previous_sink_(ActiveDiagnosticSink())
    {
        ActiveDiagnosticSink() = &sink;
    }

    ~DiagnosticSinkScope() { ActiveDiagnosticSink() = previous_sink_; }

    DiagnosticSinkScope(const DiagnosticSinkScope&) = delete;
    DiagnosticSinkScope& operator=(const DiagnosticSinkScope&) = delete;
    DiagnosticSinkScope(DiagnosticSinkScope&&) = delete;
    DiagnosticSinkScope& operator=(DiagnosticSinkScope&&) = delete;

private:
    DiagnosticSink* previous_sink_ = nullptr;
};
