/////////////////////////////////////////////////////////////////////////////
// Purpose:   `kwxgen member-inventory` — exact per-class completeness
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

// Implements plan §4.2 (M2). For every requested class it lists every public member the
// wxWidgets headers declare (on the class and its wx base chain), one row per declaration so
// overloads stay visible, and says whether the model wraps it:
//
//   class<TAB>member<TAB>kind<TAB>declared<TAB>wrapped_name<TAB>status<TAB>reason
//
// `declared` is the whitespace-normalized declaration text from the wx header. `status` is
// wrapped, excluded (a row exists in include/gen/kwx_exclusions.tsv) or absent. `reason` is
// the exclusion reason for an excluded row, a *suggested* reason for an absent row, and empty
// for a wrapped row — a suggestion is not an exclusion, and `--require-covered` accepts only
// ledger rows (plan §3: "Exclude only through the ledger").
//
// The command also prints a per-class declared/wrapped/percentage table, which is the exact
// number that replaces the §1.2 heuristic.

#include <string>

struct MemberInventoryOptions
{
    std::string headers_dir;  // --headers
    std::string defs_file;    // --defs
    std::string wx_headers;   // --wx-headers (optional override)
    std::string out_path;     // --out
    std::string classes;      // --classes <file> | demand
    bool require_covered = false;
};

// Returns 0 on success, 1 on a failed --require-covered gate or an unresolvable input.
int RunMemberInventory(const MemberInventoryOptions& options);
