/////////////////////////////////////////////////////////////////////////////
// Purpose:   `kwxgen surface-gen` — declaration and EXPORT scaffold generator
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

// Implements plan §4.3 (M3). The command turns public member declarations taken from the
// wxWidgets headers into the two files the C surface is made of:
//
//   <decl-out>/kwx_gen_classes.h     TClassDef/TClassDefExtend blocks and declarations
//   <decl-out>/kwx_defs_gen.h        WXFFI_EXPORT declarations for the integer constants
//   <impl-out>/kwx_gen_classes.cpp   the EXPORT bodies for those declarations
//   <impl-out>/kwx_defs_gen.cpp      the constant EXPORT bodies (read back by ParseDefs)
//
// The constant companion covers every file-scope and class-scoped wx enumerator that exists
// unconditionally on every platform, plus the object-like macros in the committed
// `src/kwx_constant_macros.txt`; `include/gen/kwx_exclusions.tsv` removes what cannot cross
// the boundary (plan Phase 4, §3 reason vocabulary).
//
// Output is deterministic, LF-only and written through ConditionalFileWriter, so a run that
// changes nothing rewrites nothing. `--check` regenerates in memory and exits non-zero when
// the committed tree differs — including when the recorded input digest no longer matches,
// which is how a change to a wxWidgets header reaches review.
//
// A class whose block would duplicate a declaration the model already contains is refused
// when the output header lives inside the public include tree (the parser merges duplicate
// blocks silently, so a second declaration is a build/parse defect, not a warning). Writing
// to a directory outside that tree is the review-only pilot mode.
//
// The annotation file is the only place for a non-mechanical decision. Its vocabulary is
// plan §4.3: ownership, nullable, default-ctor, overload-suffix, hook, skip, string-shape,
// receiver, base-fallback. Everything else follows the conservative defaults documented in
// surface_gen.cpp, and every member that has no annotation row is listed in the
// needs-annotation report the command prints.

#include <string>

struct SurfaceGenOptions
{
    std::string headers_dir;  // --headers (the kwxFFI include tree)
    std::string defs_file;    // --defs
    std::string wx_headers;   // --wx-headers (optional override)
    std::string classes;      // --classes (one class name per line)
    std::string annotations;  // --annotations (the surface annotation TSV)
    std::string decl_out;     // --decl-out (directory for kwx_gen_*.h)
    std::string impl_out;     // --impl-out (directory for kwx_gen_*.cpp)
    bool check = false;       // --check (verify the tree, never write)
};

// Returns 0 on success, 1 when an input cannot be resolved, an annotation is malformed, or
// --check found the tree stale.
int RunSurfaceGen(const SurfaceGenOptions& options);
