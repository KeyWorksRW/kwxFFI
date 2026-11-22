/////////////////////////////////////////////////////////////////////////////
// Purpose:   `kwxgen mixin-report` — measure drift in the hand-maintained mixin table
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

// Report-only derivation of the mixin links the hand-maintained table in
// `kwxgen/src/class_parser.cpp` (`BuildMixinMap`) might be missing, plus the links the model
// carries that cannot be resolved against the parsed classes.
//
// The table stays hand-maintained because the wxWidgets header index is a text index, not a
// C++ front end: it keeps one block per class name across the `wx/msw` and `wx/generic`
// variants, reduces a template base list to the template name and cannot see
// preprocessor-conditional inheritance. The command therefore never fails on a candidate; a
// non-zero exit means a genuine setup failure only (a missing headers root, an unreadable
// model or an unwritable `--out`).

#include <string>

struct MixinReportOptions
{
    std::string headers_dir;  // --headers (the kwxFFI include tree)
    std::string defs_file;    // --defs
    std::string wx_headers;   // --wx-headers (optional explicit wxWidgets headers root)
    std::string out_path;     // --out (optional; the report is always written to stdout)
};

// Write the report to stdout (and to `options.out_path` when set). Returns 0 on success and 1
// only for a setup failure — never because a candidate link was found.
int RunMixinReport(const MixinReportOptions& options);
