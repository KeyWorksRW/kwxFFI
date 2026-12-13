/////////////////////////////////////////////////////////////////////////////
// Purpose:   Parse the hook-signature corpus that records every SetOn* hook's
//            real C parameter list and result kind
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#include "hook_signatures.h"

#include <fstream>
#include <string>
#include <string_view>
#include <vector>

static constexpr std::string_view COLUMN_HEADER = "class\tsetter\ttypedef\tsource_file\tc_result";
static constexpr std::size_t RESULT_INDEX = 4;
static constexpr std::size_t PARAMS_INDEX = 5;
static constexpr std::size_t RESULT_USED_INDEX = 6;
// A row written before `c_result_used` existed has six fields; the seventh is optional.
static constexpr std::size_t MIN_FIELD_COUNT = 6;
static constexpr std::size_t MAX_FIELD_COUNT = 7;

// A parameter crosses the FFI as a scalar or a pointer to a scalar/wx object.  These are the
// spellings tools/gen_hook_signatures.py and the FFI typedefs actually produce; anything else
// marks the hook unsupported so a backend never installs a thunk it cannot marshal.
static constexpr std::string_view SUPPORTED_PARAMS[] = {
    "void*",  "void**", "int",     "int*",     "unsigned", "long",
    "long*",  "size_t", "int64_t", "uint64_t", "intptr_t", "uintptr_t",
    "double", "float",  "char*",   "char**",   "bool",     "wxString*",
};

[[nodiscard]] static bool IsSupportedParam(std::string_view param)
{
    for (const std::string_view supported: SUPPORTED_PARAMS)
    {
        if (param == supported)
        {
            return true;
        }
    }
    // A wxWidgets or kwx helper object crosses as an opaque pointer to that type.
    std::string_view base = param;
    if (!base.empty() && base.back() == '*')
    {
        base.remove_suffix(1);
    }
    if (!base.empty() && base.back() == '*')
    {
        base.remove_suffix(1);
    }
    return base.starts_with("wx") || base.starts_with("kwx");
}

[[nodiscard]] static std::vector<std::string> SplitFields(const std::string& line)
{
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true)
    {
        const std::size_t tab_position = line.find('\t', start);
        if (tab_position == std::string::npos)
        {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, tab_position - start));
        start = tab_position + 1;
    }
    return fields;
}

[[nodiscard]] static std::vector<std::string> SplitParams(const std::string& text)
{
    std::vector<std::string> params;
    if (text.empty())
    {
        return params;
    }
    std::size_t start = 0;
    while (true)
    {
        const std::size_t comma = text.find(',', start);
        if (comma == std::string::npos)
        {
            params.push_back(text.substr(start));
            break;
        }
        params.push_back(text.substr(start, comma - start));
        start = comma + 1;
    }
    return params;
}

std::vector<HookSignature> ParseHookSignatures(const std::filesystem::path& path,
                                               std::vector<std::string>& diagnostics,
                                               std::vector<std::string>& warnings)
{
    std::vector<HookSignature> signatures;

    std::ifstream file(path);
    if (!file.is_open())
    {
        diagnostics.push_back("cannot open hook-signature corpus '" + path.string() + "'");
        return signatures;
    }

    std::string line;
    long line_number = 0;
    while (std::getline(file, line))
    {
        ++line_number;
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (line.empty() || line.starts_with('#'))
        {
            continue;
        }
        if (line.starts_with(COLUMN_HEADER))
        {
            continue;
        }

        const std::vector<std::string> fields = SplitFields(line);
        if (fields.size() < MIN_FIELD_COUNT || fields.size() > MAX_FIELD_COUNT)
        {
            diagnostics.push_back(path.string() + ":" + std::to_string(line_number) +
                                  ": expected " + std::to_string(MIN_FIELD_COUNT) + "" + " or " +
                                  std::to_string(MAX_FIELD_COUNT) +
                                  " tab-separated fields, found " + std::to_string(fields.size()));
            continue;
        }

        HookSignature signature;
        signature.class_name = fields[0];
        signature.setter = fields[1];
        signature.typedef_name = fields[2];
        signature.source_file = fields[3];
        signature.c_result = fields[RESULT_INDEX];
        signature.c_params = SplitParams(fields[PARAMS_INDEX]);
        // `c_result_used` is `no` only when the FFI implementation provably discards the
        // value a non-void callback returns.  A six-field row, or any spelling other than
        // `no`, keeps the conservative `true`, so an unknown hook is never downgraded to an
        // installable void thunk.
        signature.result_used =
            fields.size() <= RESULT_USED_INDEX || fields[RESULT_USED_INDEX] != "no";
        // Record an unmarshalable shape instead of dropping it: report the typedef name so a
        // hook the runtime cannot install is never lost silently. This is a warning, not a
        // fatal diagnostic -- the hook stays in the model with `supported = false`.
        bool reported = false;
        for (const std::string& param: signature.c_params)
        {
            if (!IsSupportedParam(param))
            {
                signature.supported = false;
                if (!reported)
                {
                    warnings.push_back(signature.typedef_name + " (" + signature.class_name + "_" +
                                       signature.setter + "): parameter '" + param +
                                       "' is outside the crossing set; the hook is marked "
                                       "unsupported");
                    reported = true;
                }
            }
        }
        signatures.push_back(std::move(signature));
    }

    return signatures;
}
