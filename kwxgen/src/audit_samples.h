/////////////////////////////////////////////////////////////////////////////
// Purpose:   `kwxgen audit-samples` — the sample-driven demand ledger
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

// Implements plan §4.1 (M1). The command scans the wxWidgets sample sources, resolves every
// wx class / method / constant / event / key they name against the parsed model and against
// the generated surface of the selected backends, and writes:
//
//   <out>/ledger.tsv    sample<TAB>lang<TAB>kind<TAB>symbol<TAB>owner<TAB>detail
//   <out>/summary.md    per-sample/per-language counts plus the top-100 symbol table
//
// Only unresolved symbols reach the ledger: a symbol the audit resolves is not demand. The
// owner vocabulary is plan §4.1's (c-surface, model, emitter, hook, language-native,
// non-portable) plus `uncertain`, the fallback for a method call whose receiver type could
// not be inferred.
//
// The command also self-tests against tests/issue_tests/audit_regressions.tsv: rows that a
// historical defect was fixed for must still resolve, and rows recorded as open must still be
// reported as gaps. A self-test failure fails the command, because it means the audit (not
// the history) is wrong.

#include "model.h"

#include <filesystem>
#include <string>
#include <vector>

struct AuditOptions
{
    std::string headers_dir;               // --headers (the kwxFFI include tree)
    std::string defs_file;                 // --defs
    std::vector<std::string> sample_dirs;  // --samples (repeatable)
    std::string out_dir;                   // --out
    std::vector<std::string> languages;    // --lang (empty means all six)
    bool require_zero = false;             // --require-zero
    std::string only_sample;               // --only-sample
    std::string wx_headers;                // --wx-headers (optional override)
    std::string regression_file = "tests/issue_tests/audit_regressions.tsv";
};

// Parse the model exactly the way main.cpp's RunParsers does. Shared with
// `kwxgen member-inventory` so both audit instruments describe the same surface.
[[nodiscard]] ParsedFFI LoadFfiModel(const std::filesystem::path& headers_dir,
                                     const std::filesystem::path& defs_file);

// Read a one-name-per-line file (blank lines and lines starting with '#' are skipped).
[[nodiscard]] bool ReadNameList(const std::string& path, std::vector<std::string>& names);

// Returns 0 on success, 1 on a failed audit or a failed regression self-test.
int RunAuditSamples(const AuditOptions& options);
