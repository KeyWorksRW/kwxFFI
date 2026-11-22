/////////////////////////////////////////////////////////////////////////////
// Purpose:   Parse C++ type definitions for FFI generation
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

#include "model.h"

#include <filesystem>
#include <vector>

// Parse kwx_defs.cpp → vector<ConstantDecl>
// Patterns:
//   EXPORT int expwxNAME() { return (int) wxNAME; }
//   EXPORT wxString* expwxNAME() { return new wxString(...); }
//   EXPORT const wxColour* expwxNAME() { return wxNAME; }
//
// Also parses the generated companion (`gen/<stem>_gen.cpp` beside the given file) when it
// exists, so `--defs src/kwx_defs.cpp` sees the constants `kwxgen surface-gen` emits without
// a second command-line option. The companion is generated, never hand-edited.
std::vector<ConstantDecl> ParseDefs(const std::filesystem::path& filePath);

// Parse exactly one file. Used by `surface-gen` for the hand-written export set, which must
// not include the generated companion it is about to rewrite.
std::vector<ConstantDecl> ParseDefsFile(const std::filesystem::path& filePath);
