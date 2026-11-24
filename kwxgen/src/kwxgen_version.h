/////////////////////////////////////////////////////////////////////////////
// Purpose:   kwxgen's own semantic version — the single source of truth for `version`/`--version`
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

#include <string_view>

// This is the first *app-policy* release: one `generate-app` run now rewrites the application
// layer of six published language APIs at once, so a consumer pins the MAJOR version (via
// `kwxgen version --assert <pin file>`) instead of tracking the tool release by release.
inline constexpr std::string_view kKwxgenVersion = "1.0.0";
inline constexpr int kKwxgenMajor = 1;
