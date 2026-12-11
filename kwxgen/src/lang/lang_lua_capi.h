/////////////////////////////////////////////////////////////////////////////
// Purpose:   Portable Lua binding generator calling typed stubs (no ffi.cdef)
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

#include "../emitter.h"

#include <ostream>

// The `lua_capi` backend.
//
// It emits the same idiomatic Lua surface the LuaJIT backend emits -- one module per wrapped
// class, the aggregate modules, and an app/runtime pair -- but nothing in the tree calls
// `ffi.cdef`, `ffi.C`, `ffi.cast` or `ffi.typeof`.  Every C symbol reaches the tree through a
// typed stub, described by a manifest the backend writes beside the tree (kwx_stubs.tsv) and
// implemented by a Rust crate (kwx-stubs/src/lib.rs) that forwards each export to kwxFFI.
//
// The call convention the emitted tree relies on, and the output layout, are recorded in
// kwxgen/docs/lua_capi.md.
//
// Two rules decide the shape of the emitted guards:
//
//   * D3.3 (.private/luaport/feasibility.md) -- a handle return (TClass/TSelf/TClassRef) is
//     declared `intptr_t`, so a handle arrives in Lua as a plain number and the 1,038
//     `tonumber(ptr) == 0` sites keep their meaning.  An export whose real return is `void*`
//     keeps `void*`: a null pointer arrives as Lua `nil`, which the first half of the same
//     guard already catches.
//   * Defect B -- no module tests `type(value) == "cdata"`.  A handle is a number and a null
//     pointer is nil, so that test can never be true; the tree recognises a wrapper by
//     `type(value) == "table"` and everything else by nil/number arithmetic.
class LuaCapiEmitter : public LanguageEmitter
{
public:
    void Generate(const ParsedFFI& ffi_data, const std::filesystem::path& out_dir) override;
    void GenerateApp(const ParsedFFI& parsed_ffi, const std::filesystem::path& app_dir) override;
    VerifyResult Verify(const ParsedFFI& ffi_data, const std::filesystem::path& out_dir) override;
    [[nodiscard]] std::string_view Name() const override { return "lua_capi"; }
    [[nodiscard]] CoverageInfo Coverage(const ParsedFFI& ffi_data) const override;

private:
    // The generation sequence without the closing progress line.
    static void GenerateInto(const ParsedFFI& ffi_data, const std::filesystem::path& out_dir,
                             SurfaceRecorder* recorder);

    // The typed-stub surface: kwx_stubs.tsv, kwx-stubs/Cargo.toml and kwx-stubs/src/lib.rs.
    // One pass builds the rows, so the manifest and the crate describe the same signatures and a
    // symbol with no recorded prototype is reported once.
    static void GenerateStubSurface(const ParsedFFI& ffi_data,
                                    const std::filesystem::path& out_dir);

    // The raw layer, in signature-index form: kwxffi_gen.lua (the entry point and the host
    // stub-table completeness check), kwxffi_classes_gen.lua and kwxffi_freefuncs_gen.lua.
    static void GenerateStubLayer(const ParsedFFI& ffi_data, const std::filesystem::path& out_dir);
    static void GenerateEvents(const ParsedFFI& ffi_data, const std::filesystem::path& out_dir,
                               SurfaceRecorder* recorder);
    static void GenerateKeys(const ParsedFFI& ffi_data, const std::filesystem::path& out_dir,
                             SurfaceRecorder* recorder);
    static void GenerateConstants(const ParsedFFI& ffi_data, const std::filesystem::path& out_dir,
                                  SurfaceRecorder* recorder);

    // The idiomatic layer.
    static void GenerateHelpers(const std::filesystem::path& out_dir, SurfaceRecorder* recorder);
    static void GenerateIdiomaticClasses(const ParsedFFI& ffi_data,
                                         const std::filesystem::path& out_dir,
                                         SurfaceRecorder* recorder);
    static void GenerateIdiomaticFreeFunctions(const ParsedFFI& ffi_data,
                                               const std::filesystem::path& out_dir,
                                               SurfaceRecorder* recorder);
    static void EmitIdiomaticClassFile(std::ostream& output, const ClassInfo& class_info,
                                       const ParsedFFI& ffi_data, SurfaceRecorder* recorder);

    // events.lua and app.lua.  LuaJIT's copies are emitted by GenerateApp; this backend emits
    // its own pair because both are built on the stub layer instead of `ffi.typeof`/`ffi.C`.
    static void GenerateEventsFile(const std::filesystem::path& app_dir);
    static void GenerateAppFile(const std::filesystem::path& app_dir);
};
