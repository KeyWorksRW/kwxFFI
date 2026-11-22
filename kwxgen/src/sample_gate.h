/////////////////////////////////////////////////////////////////////////////
// Purpose:   `kwxgen sample-gate` — the per-language sample compile gate
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

// Implements plan §4.4 (M4). The command scans the wxWidgets sample sources, derives the
// demand a sample places on the bindings (the classes it constructs and the members it
// calls through a known receiver type), emits one reference source per sample in the
// selected target language, and — with `--compile` — type-checks that reference against
// freshly generated bindings.
//
// The gate is deliberately red today: most samples call members the surface does not
// export, so the reference file does not compile. That is the measurement, not a defect
// of this command. Nothing here fixes a surface gap.
//
// What is blocking, and what is not
// ---------------------------------
//   * class            a `wx*` token declared in the wxWidgets headers must be wrapped by
//                      the selected backend.
//   * member           an instance call (`obj.Member(`, `obj->Member(`,
//                      `wxClass().Member(`) must resolve to a wrapper on the receiver's
//                      class chain, and the generated binding must export it.
//   * constructor      a `new wxClass(` / `wxClass name(` mention must resolve to the
//                      class factory.
//
// Static calls (`wxString::Format(`), calls whose receiver type cannot be inferred
// (`Bind(`, `wxSizerFlags().Foo()` was made inferable, free functions and
// constant/event/key tokens are recorded in the reference as `NOTE` lines and reported as
// advisory. They are owned by `audit-samples` (owner `c-surface` / `hook` / `uncertain`
// classification) and by later phases; treating a guessed target-language name for them
// as blocking would make the gate lie about which symbol is missing.
//
// Output
// ------
//   <out>/<lang>/               freshly generated bindings for the backend
//   <out>/<lang>/sample_gate_<sample>.<ext>   the reference source per sample
//   <out>/compiler_logs/<lang>_<label>.log    complete toolchain output for a failed build
//   <out>/go_package/           the single Go build package (Phase 2)
// Deterministic, LF-only, and independent of the output directory's absolute path.

#include <filesystem>
#include <string>
#include <vector>

struct SampleGateOptions
{
    std::string headers_dir;                         // --headers (the kwxFFI include tree)
    std::string defs_file;                           // --defs
    std::string lang;                                // --lang (one of the six backends)
    std::vector<std::string> sample_dirs;            // --samples
    std::string out_dir;                             // --out
    bool compile = false;                            // --compile
    int compiler_lines = 25;                         // --compiler-lines
    std::string toolchain;                           // --toolchain (explicit executable)
    std::string only_sample;                         // --only-sample
    std::string adapters_dir = "tests/sample_gate";  // adapter JSON directory
};

// Returns 0 when every gated sample compiles, 1 when a sample fails, and 77 when the
// backend's toolchain is not available (the repository's SKIP convention).
int RunSampleGate(const SampleGateOptions& options);
