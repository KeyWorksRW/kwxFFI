/////////////////////////////////////////////////////////////////////////////
// Purpose:   C++ host code generator — the kwxApp_* application bridge
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

#include "../emitter.h"

#include <string_view>
#include <vector>

// The `cpp` host backend.  It is not a consumer binding: it emits the C application bridge
// (include/kwxapp_host.h and src/kwxapp_host.cpp) that kwxFFI itself compiles, so the six
// language repositories call one implementation instead of each compiling a copy.  A run is
// therefore reachable only through `generate-app --lang cpp`, and IsConsumerBackend() keeps it
// out of `--lang all`, `langs`, `coverage --require-parity` and `--wx_surface`.
class CppHostEmitter : public LanguageEmitter
{
public:
    // The host backend has no API tree.  The CLI rejects `generate --lang cpp`, so this is
    // reachable only from a caller that dispatches an emitter directly.
    void Generate(const ParsedFFI& parsed_ffi, const std::filesystem::path& out_dir) override;

    // Write <app_dir>/include/kwxapp_host.h and <app_dir>/src/kwxapp_host.cpp.
    void GenerateApp(const ParsedFFI& parsed_ffi, const std::filesystem::path& app_dir) override;

    // The bridge is a fixed transcription of the app contract; the byte comparison that
    // `--check` performs is the whole verification.
    [[nodiscard]] VerifyResult Verify(const ParsedFFI& parsed_ffi,
                                      const std::filesystem::path& directory) override;

    [[nodiscard]] std::string_view Name() const override { return "cpp"; }

    [[nodiscard]] bool IsConsumerBackend() const override { return false; }

private:
    static void GenerateHostHeader(const std::filesystem::path& include_dir);
    static void GenerateHostSource(const std::filesystem::path& src_dir);

    // The bridge is recorded in the export manifest, not in a binding-surface manifest.
    void RecordSurfaceAppLayer() const {}
};

// Every C symbol the emitted bridge defines, sorted.  CollectExportSymbols() appends this list
// so the emitter's text and the library's export set cannot drift apart.
[[nodiscard]] std::vector<std::string_view> CppHostBridgeSymbols();
