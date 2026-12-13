/////////////////////////////////////////////////////////////////////////////
// Purpose:   `kwxgen surface-gen` — declaration and EXPORT scaffold generator
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#include "surface_gen.h"

#include "audit_samples.h"
#include "defs_parser.h"
#include "file_writer.h"
#include "model.h"
#include "parser_utils.h"
#include "wx_header_index.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <map>
#include <optional>
#include <print>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace
{

    // ---------------------------------------------------------------------
    // Generated file names and the current emission version
    // ---------------------------------------------------------------------

    constexpr std::string_view GENERATOR_ID = "kwxgen surface-gen v1";

    constexpr std::string_view GEN_CLASSES_HEADER = "kwx_gen_classes.h";
    constexpr std::string_view GEN_CONSTANTS_HEADER = "kwx_gen_constants.h";
    constexpr std::string_view GEN_CLASSES_IMPL = "kwx_gen_classes.cpp";
    constexpr std::string_view GEN_CONSTANTS_IMPL = "kwx_gen_constants.cpp";

    // Wrapping width for emitted declarations and definitions.
    constexpr size_t WRAP_WIDTH = 100;

    // ---------------------------------------------------------------------
    // Small text helpers
    // ---------------------------------------------------------------------

    [[nodiscard]] bool IsIdentifier(std::string_view text)
    {
        if (text.empty())
        {
            return false;
        }
        if (std::isalpha(static_cast<unsigned char>(text[0])) == 0 && text[0] != '_')
        {
            return false;
        }
        return std::ranges::all_of(
            text,
            [](char character)
            {
                return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_';
            });
    }

    // C++ keywords that can never be a parameter name.
    [[nodiscard]] bool IsTypeKeyword(std::string_view text)
    {
        static const std::set<std::string_view> KEYWORDS {
            "bool",     "char",    "class",  "const",   "constexpr", "double",   "enum",
            "explicit", "extern",  "float",  "inline",  "int",       "long",     "mutable",
            "short",    "signed",  "static", "struct",  "union",     "unsigned", "void",
            "volatile", "wchar_t", "size_t", "ssize_t", "intptr_t",  "uintptr_t"
        };
        return KEYWORDS.contains(text);
    }

    [[nodiscard]] std::string TrimRight(std::string_view text)
    {
        const size_t last = text.find_last_not_of(" \t\r\n");
        if (last == std::string_view::npos)
        {
            return {};
        }
        return std::string(text.substr(0, last + 1));
    }

    [[nodiscard]] bool ReadFileText(const fs::path& path, std::string& text)
    {
        const std::ifstream input(path, std::ios::binary);
        if (!input.is_open())
        {
            return false;
        }
        std::ostringstream buffer;
        buffer << input.rdbuf();
        text = buffer.str();
        return true;
    }

    // ---------------------------------------------------------------------
    // FNV-1a input digest
    // ---------------------------------------------------------------------
    //
    // The digest is the tool's staleness anchor: it covers the generator identity, the class
    // list, the annotation file and every wxWidgets header the shared index reads. It is
    // recorded in each generated file, so `--check` fails after any of those inputs change,
    // even when the emitted text would be identical — a declaration change must always reach
    // review. FNV-1a/64 is used rather than SHA-256 because kwxgen has no crypto dependency
    // and this is a change detector, not a security boundary.

    constexpr std::uint64_t FNV_OFFSET_BASIS = 0xcbf29ce484222325ULL;
    constexpr std::uint64_t FNV_PRIME = 0x100000001b3ULL;

    [[nodiscard]] std::uint64_t Fnv1aUpdate(std::uint64_t hash_value, std::string_view text)
    {
        for (const char character: text)
        {
            hash_value ^= static_cast<std::uint64_t>(static_cast<unsigned char>(character));
            hash_value *= FNV_PRIME;
        }
        return hash_value;
    }

    [[nodiscard]] std::string ToHex(std::uint64_t value)
    {
        return std::format("{:016x}", value);
    }

    // The three inputs a generated tree is derived from besides the headers themselves.
    struct DigestInputs
    {
        std::string wx_root;
        std::string classes_path;
        std::string annotations_path;
        std::string exclusions_path;
        std::string macro_list_path;
    };

    [[nodiscard]] std::string ComputeInputDigest(const DigestInputs& inputs,
                                                 const std::vector<std::string>& class_names)
    {
        const std::string& wx_root = inputs.wx_root;
        std::uint64_t hash_value = FNV_OFFSET_BASIS;
        constexpr std::string_view NUL_BYTE { "\0", 1 };
        hash_value = Fnv1aUpdate(hash_value, GENERATOR_ID);
        hash_value = Fnv1aUpdate(hash_value, NUL_BYTE);

        hash_value = Fnv1aUpdate(hash_value, "classes:");
        hash_value = Fnv1aUpdate(hash_value, NUL_BYTE);
        for (const std::string& class_name: class_names)
        {
            hash_value = Fnv1aUpdate(hash_value, class_name);
            hash_value = Fnv1aUpdate(hash_value, NUL_BYTE);
        }

        hash_value = Fnv1aUpdate(hash_value, "annotations:");
        hash_value = Fnv1aUpdate(hash_value, NUL_BYTE);
        std::string annotation_text;
        if (ReadFileText(inputs.annotations_path, annotation_text))
        {
            hash_value = Fnv1aUpdate(hash_value, annotation_text);
        }
        else
        {
            hash_value = Fnv1aUpdate(hash_value, "<missing>");
        }
        hash_value = Fnv1aUpdate(hash_value, NUL_BYTE);

        // Committed data the constant exports are derived from: the exclusion ledger and the
        // macro list. A hand edit to either must reach review, exactly like an annotation.
        for (const std::string* path: { &inputs.exclusions_path, &inputs.macro_list_path })
        {
            std::string text;
            if (ReadFileText(*path, text))
            {
                hash_value = Fnv1aUpdate(hash_value, text);
            }
            else
            {
                hash_value = Fnv1aUpdate(hash_value, "<missing>");
            }
            hash_value = Fnv1aUpdate(hash_value, NUL_BYTE);
        }

        // Every header the index reads. The walk mirrors wx_header_index.cpp: every .h file
        // under the root, in a stable relative-path order.
        std::vector<fs::path> header_files;
        std::error_code walk_error;
        for (const fs::directory_entry& entry: fs::recursive_directory_iterator(
                 wx_root, fs::directory_options::skip_permission_denied, walk_error))
        {
            if (walk_error)
            {
                break;
            }
            if (!entry.is_regular_file() || entry.path().extension() != ".h")
            {
                continue;
            }
            header_files.push_back(entry.path());
        }
        std::ranges::sort(header_files,
                          [&wx_root](const fs::path& left, const fs::path& right)
                          {
                              return ToForwardSlashPath(left.lexically_relative(wx_root)) <
                                     ToForwardSlashPath(right.lexically_relative(wx_root));
                          });

        for (const fs::path& header_file: header_files)
        {
            hash_value = Fnv1aUpdate(hash_value,
                                     ToForwardSlashPath(header_file.lexically_relative(wx_root)));
            hash_value = Fnv1aUpdate(hash_value, NUL_BYTE);
            std::string header_text;
            if (ReadFileText(header_file, header_text))
            {
                hash_value = Fnv1aUpdate(hash_value, header_text);
            }
        }

        std::ignore = inputs.classes_path;
        return ToHex(hash_value);
    }

    // ---------------------------------------------------------------------
    // Annotations
    // ---------------------------------------------------------------------

    struct Annotation
    {
        std::optional<bool> owned;        // ownership: owned | borrowed
        std::optional<bool> nullable;     // nullable: 1 | 0
        bool force_default_ctor = false;  // default-ctor: 1
        std::string overload_suffix;      // overload-suffix: <suffix>, may be empty
        bool hook = false;                // hook: 1
        std::string skip_reason;          // skip: <plan §3 reason>
        std::string string_shape;         // string-shape: TClass | TString
        std::string receiver;             // receiver: self | static
        bool base_fallback = false;       // base-fallback: 1
        std::string note;
    };

    using AnnotationKey = std::pair<std::string, std::string>;  // { class, member[#N] }
    using AnnotationTable = std::map<AnnotationKey, Annotation>;

    [[nodiscard]] bool ParseOnOff(std::string_view value, bool& result)
    {
        if (value == "1" || value == "true" || value == "yes")
        {
            result = true;
            return true;
        }
        if (value == "0" || value == "false" || value == "no")
        {
            result = false;
            return true;
        }
        return false;
    }

    [[nodiscard]] bool IsLegalSkipReason(std::string_view reason)
    {
        return reason == "language-native" || reason == "non-portable" || reason == "internal" ||
               reason == "deprecated-dead" || reason == "platform-absent";
    }

    // Parse `class<TAB>member<TAB>directive<TAB>value<TAB>note`. `member` may be `*` (every
    // member of the class) or `Name#N` (the Nth overload of Name, 1-based). Blank lines and
    // lines whose first non-space character is '#' are ignored.
    [[nodiscard]] bool LoadAnnotations(const std::string& path, AnnotationTable& table,
                                       std::vector<std::string>& errors)
    {
        std::ifstream input(path);
        if (!input.is_open())
        {
            errors.push_back(std::format("cannot read annotations file '{}'", path));
            return false;
        }

        std::string line;
        long line_number = 0;
        while (std::getline(input, line))
        {
            ++line_number;
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }
            const std::string trimmed = Trim(line);
            if (trimmed.empty() || trimmed.starts_with('#'))
            {
                continue;
            }

            std::vector<std::string> columns;
            size_t start = 0;
            while (true)
            {
                const size_t tab_pos = line.find('\t', start);
                if (tab_pos == std::string::npos)
                {
                    columns.push_back(line.substr(start));
                    break;
                }
                columns.push_back(line.substr(start, tab_pos - start));
                start = tab_pos + 1;
            }
            if (columns.size() < 4)
            {
                errors.push_back(std::format(
                    "{}:{}: expected class<TAB>member<TAB>directive<TAB>value[<TAB>note]", path,
                    line_number));
                continue;
            }

            const std::string& class_name = columns[0];
            const std::string& member = columns[1];
            const std::string& directive = columns[2];
            const std::string& value = columns[3];
            if (class_name.empty() || member.empty() || directive.empty())
            {
                errors.push_back(
                    std::format("{}:{}: empty class, member or directive", path, line_number));
                continue;
            }

            Annotation& annotation = table[{ class_name, member }];
            if (columns.size() > 4)
            {
                annotation.note = columns[4];
            }

            bool flag = false;
            if (directive == "ownership")
            {
                if (value != "owned" && value != "borrowed")
                {
                    errors.push_back(std::format("{}:{}: ownership must be owned or borrowed", path,
                                                 line_number));
                    continue;
                }
                annotation.owned = value == "owned";
            }
            else if (directive == "nullable")
            {
                if (!ParseOnOff(value, flag))
                {
                    errors.push_back(
                        std::format("{}:{}: nullable must be 1/0/true/false", path, line_number));
                    continue;
                }
                annotation.nullable = flag;
            }
            else if (directive == "default-ctor")
            {
                if (!ParseOnOff(value, flag))
                {
                    errors.push_back(
                        std::format("{}:{}: default-ctor must be 1 or 0", path, line_number));
                    continue;
                }
                annotation.force_default_ctor = flag;
            }
            else if (directive == "overload-suffix")
            {
                if (!value.empty() && !IsIdentifier(value))
                {
                    errors.push_back(std::format("{}:{}: overload-suffix must be an identifier",
                                                 path, line_number));
                    continue;
                }
                annotation.overload_suffix = value;
            }
            else if (directive == "hook")
            {
                if (!ParseOnOff(value, flag))
                {
                    errors.push_back(std::format("{}:{}: hook must be 1 or 0", path, line_number));
                    continue;
                }
                annotation.hook = flag;
            }
            else if (directive == "skip")
            {
                if (!IsLegalSkipReason(value))
                {
                    errors.push_back(
                        std::format("{}:{}: skip reason '{}' is not in the plan §3 vocabulary",
                                    path, line_number, value));
                    continue;
                }
                annotation.skip_reason = value;
            }
            else if (directive == "string-shape")
            {
                if (value != "TClass" && value != "TClass(wxString)" && value != "TString")
                {
                    errors.push_back(std::format(
                        "{}:{}: string-shape must be TClass, TClass(wxString) or TString", path,
                        line_number));
                    continue;
                }
                annotation.string_shape = value == "TString" ? "TString" : "TClass";
            }
            else if (directive == "receiver")
            {
                if (value != "self" && value != "static")
                {
                    errors.push_back(
                        std::format("{}:{}: receiver must be self or static", path, line_number));
                    continue;
                }
                annotation.receiver = value;
            }
            else if (directive == "base-fallback")
            {
                if (!ParseOnOff(value, flag))
                {
                    errors.push_back(
                        std::format("{}:{}: base-fallback must be 1 or 0", path, line_number));
                    continue;
                }
                annotation.base_fallback = flag;
            }
            else
            {
                errors.push_back(std::format(
                    "{}:{}: unknown directive '{}' (ownership, nullable, default-ctor, "
                    "overload-suffix, hook, skip, string-shape, receiver, base-fallback)",
                    path, line_number, directive));
            }
        }
        return true;
    }

    // Look up the annotation for one member. The most specific key wins: `Class#N`-style
    // overload rows, then the class-wide `Class`/`member` row, then the `*` wildcards.
    [[nodiscard]] const Annotation* FindAnnotation(const AnnotationTable& table,
                                                   const std::string& class_name,
                                                   const std::string& member, long ordinal)
    {
        const std::array<AnnotationKey, 5> keys {
            AnnotationKey { class_name, std::format("{}#{}", member, ordinal) },
            AnnotationKey { class_name, member },
            AnnotationKey { class_name, "*" },
            AnnotationKey { "*", std::format("{}#{}", member, ordinal) },
            AnnotationKey { "*", member },
        };
        for (const AnnotationKey& key: keys)
        {
            const AnnotationTable::const_iterator found = table.find(key);
            if (found != table.end())
            {
                return &found->second;
            }
        }
        return nullptr;
    }

    // ---------------------------------------------------------------------
    // Signature parsing
    // ---------------------------------------------------------------------

    struct CppParam
    {
        std::string type;
        std::string name;
        std::string default_value;
        bool has_default = false;
    };

    struct CppFunction
    {
        std::string return_type;
        std::string name;
        std::vector<CppParam> params;
        bool is_const = false;
        bool is_pure = false;
        bool is_deleted = false;
        bool is_variadic = false;
        bool all_params_defaulted = false;
    };

    // Split on `separator` while ignoring separators inside (), <>, [] and {}.
    [[nodiscard]] std::vector<std::string> SplitTopLevel(std::string_view text, char separator)
    {
        std::vector<std::string> parts;
        std::string current;
        int paren_depth = 0;
        int angle_depth = 0;
        int bracket_depth = 0;
        for (const char character: text)
        {
            if (character == '(')
            {
                ++paren_depth;
            }
            else if (character == ')')
            {
                paren_depth = std::max(0, paren_depth - 1);
            }
            else if (character == '<')
            {
                ++angle_depth;
            }
            else if (character == '>')
            {
                angle_depth = std::max(0, angle_depth - 1);
            }
            else if (character == '[')
            {
                ++bracket_depth;
            }
            else if (character == ']')
            {
                bracket_depth = std::max(0, bracket_depth - 1);
            }

            if (character == separator && paren_depth == 0 && angle_depth == 0 &&
                bracket_depth == 0)
            {
                const std::string part = Trim(current);
                if (!part.empty())
                {
                    parts.push_back(part);
                }
                current.clear();
                continue;
            }
            current.push_back(character);
        }
        const std::string last_part = Trim(current);
        if (!last_part.empty())
        {
            parts.push_back(last_part);
        }
        return parts;
    }

    // Drop `const`, `override`, `final`, `noexcept` and the `= 0`/`= default` suffixes from
    // the end of a declaration. `const` here is the member-function qualifier; a leading
    // `const` belongs to the return type and is kept. `= delete` is handled by the caller,
    // which needs to know about it explicitly.
    void StripTrailingQualifiers(std::string& text, bool& is_const, bool& is_pure)
    {
        while (true)
        {
            text = TrimRight(text);
            if (text.empty())
            {
                return;
            }
            if (text.ends_with("override"))
            {
                text.resize(text.size() - 8);
                continue;
            }
            if (text.ends_with("final"))
            {
                text.resize(text.size() - 5);
                continue;
            }
            if (text.ends_with("noexcept"))
            {
                text.resize(text.size() - 8);
                continue;
            }
            if (text.ends_with("= 0"))
            {
                is_pure = true;
                text.resize(text.size() - 3);
                continue;
            }
            if (text.ends_with("= default"))
            {
                text.resize(text.size() - 9);
                continue;
            }
            if (text.ends_with("const") && text.size() > 5)
            {
                const char previous = text[text.size() - 6];
                if (previous == ' ' || previous == ')' || previous == '*' || previous == '&')
                {
                    is_const = true;
                    text.resize(text.size() - 5);
                    continue;
                }
            }
            return;
        }
    }

    // Split a parameter token into its type and its name. `const wxString& label` becomes
    // type `const wxString&` and name `label`; `wxWindow *parent` becomes type `wxWindow *`
    // and name `parent`. An unnamed `unsigned char` keeps an empty name.
    void SplitTypeAndName(std::string token, std::string& type, std::string& name)
    {
        type.clear();
        name.clear();

        // Drop an array suffix; the parameter decays to a pointer, so the type keeps the '*'
        // and the call site passes the pointer unchanged. The array/count shape is reported
        // through the `array-parameter` review note.
        std::string array_suffix;
        const size_t bracket = token.find('[');
        if (bracket != std::string::npos && token.back() == ']')
        {
            token.resize(bracket);
            array_suffix = "*";
        }

        std::string working = TrimRight(token);
        if (working.empty())
        {
            return;
        }

        // The name is the trailing identifier; whatever precedes it (spaces, '*', '&') is
        // part of the type. A trailing identifier that is itself a type keyword means the
        // declaration is unnamed (`unsigned char`).
        const size_t name_end_pos = working.find_last_not_of(" \t");
        if (name_end_pos == std::string::npos)
        {
            type = working;
            return;
        }
        size_t name_begin_pos = name_end_pos;
        while (name_begin_pos > 0 &&
               (std::isalnum(static_cast<unsigned char>(working[name_begin_pos - 1])) != 0 ||
                working[name_begin_pos - 1] == '_'))
        {
            --name_begin_pos;
        }
        const std::string candidate =
            working.substr(name_begin_pos, name_end_pos - name_begin_pos + 1);
        if (name_begin_pos == 0 || !IsIdentifier(candidate) || IsTypeKeyword(candidate))
        {
            type = working;
            return;
        }

        name = candidate;
        type = TrimRight(working.substr(0, name_begin_pos)) + array_suffix;
    }

    // `int WXUNUSED(width)` is a declaration-level marker the wx headers use in inline code.
    // Strip it before the parameter is parsed.
    [[nodiscard]] std::string StripUnusedMarker(std::string token)
    {
        constexpr std::string_view MARKER = "WXUNUSED(";
        const size_t marker_pos = token.find(MARKER);
        if (marker_pos == std::string::npos)
        {
            return token;
        }
        const size_t close_paren = token.find(')', marker_pos + MARKER.size());
        if (close_paren == std::string::npos)
        {
            return token;
        }
        return Trim(
            token.substr(0, marker_pos) + " " +
            token.substr(marker_pos + MARKER.size(), close_paren - marker_pos - MARKER.size()) +
            token.substr(close_paren + 1));
    }

    [[nodiscard]] CppParam ParseParamToken(const std::string& token)
    {
        CppParam param;
        std::string declaration = StripUnusedMarker(token);

        const std::vector<std::string> halves = SplitTopLevel(declaration, '=');
        if (halves.size() >= 2)
        {
            param.has_default = true;
            param.default_value = halves[1];
            declaration = halves[0];
        }
        else
        {
            // A character-literal default (`char sep = 'T'`) is blanked by the header
            // sanitizer, leaving a trailing '=' with nothing after it.
            declaration = Trim(declaration);
            if (declaration.ends_with('='))
            {
                param.has_default = true;
                declaration = TrimRight(declaration.substr(0, declaration.size() - 1));
            }
        }

        SplitTypeAndName(declaration, param.type, param.name);
        return param;
    }

    [[nodiscard]] bool ParseMemberSignature(const WxHeaderMember& member, CppFunction& function)
    {
        std::string text = Trim(member.declaration);
        if (text.empty())
        {
            text = Trim(member.signature);
        }
        if (text.empty())
        {
            return false;
        }

        // Leading declaration specifiers and attribute spellings are not part of the
        // signature. The header index keeps the declaration text as written, so a
        // `wxNODISCARD`/`[[nodiscard]]`/`WXDLLIMPEXP_*` marker left in place would end up
        // in the emitted return type and the EXPORT body would not compile.
        while (true)
        {
            text = Trim(text);
            if (text.empty())
            {
                return false;
            }
            if (text.starts_with("[["))
            {
                const size_t close = text.find("]]");
                if (close == std::string::npos)
                {
                    return false;
                }
                text = Trim(text.substr(close + 2));
                continue;
            }
            const size_t word_end = text.find_first_of(" \t(");
            const std::string word = text.substr(0, word_end);
            static const std::set<std::string> LEADING_MARKERS { "virtual",   "static",
                                                                 "inline",    "explicit",
                                                                 "constexpr", "wxNODISCARD" };
            const bool is_marker = LEADING_MARKERS.contains(word) ||
                                   word.starts_with("WXDLLIMPEXP") || word == "WXEXPORT";
            if (!is_marker || word_end == std::string::npos)
            {
                break;
            }
            text = Trim(text.substr(word_end));
        }
        // `wxDEPRECATED_MSG("text")` carries a string argument the marker loop above cannot
        // consume; drop the whole call shape.
        while (text.starts_with("wxDEPRECATED"))
        {
            const size_t open = text.find('(');
            const size_t close =
                open == std::string::npos ? std::string::npos : text.find(')', open);
            if (close == std::string::npos)
            {
                text = Trim(text.substr(0, text.find_first_of(" \t")));
                break;
            }
            text = Trim(text.substr(close + 1));
        }

        // A deleted declaration is not part of the surface: calling it cannot compile.
        if (text.ends_with("= delete"))
        {
            function.is_deleted = true;
            text.resize(text.size() - 8);
            text = TrimRight(text);
        }
        StripTrailingQualifiers(text, function.is_const, function.is_pure);

        // The parameter list is the first paren group outside any angle brackets.
        size_t open_paren = std::string::npos;
        int angle_depth = 0;
        for (size_t index = 0; index < text.size(); ++index)
        {
            if (text[index] == '<')
            {
                ++angle_depth;
            }
            else if (text[index] == '>')
            {
                angle_depth = std::max(0, angle_depth - 1);
            }
            else if (text[index] == '(' && angle_depth == 0)
            {
                open_paren = index;
                break;
            }
            else if (text[index] == ';')
            {
                return false;
            }
        }
        if (open_paren == std::string::npos)
        {
            return false;
        }

        int depth = 0;
        size_t close_paren = std::string::npos;
        for (size_t index = open_paren; index < text.size(); ++index)
        {
            if (text[index] == '(')
            {
                ++depth;
            }
            else if (text[index] == ')')
            {
                --depth;
                if (depth == 0)
                {
                    close_paren = index;
                    break;
                }
            }
        }
        if (close_paren == std::string::npos)
        {
            return false;
        }

        const std::string prefix = TrimRight(text.substr(0, open_paren));
        const std::string param_text = text.substr(open_paren + 1, close_paren - open_paren - 1);

        // The function name is the last identifier of the prefix.
        const size_t name_end = prefix.find_last_not_of(" \t*&");
        if (name_end == std::string::npos)
        {
            return false;
        }
        size_t name_begin = name_end;
        while (name_begin > 0 &&
               (std::isalnum(static_cast<unsigned char>(prefix[name_begin - 1])) != 0 ||
                prefix[name_begin - 1] == '_'))
        {
            --name_begin;
        }
        function.name = prefix.substr(name_begin, name_end - name_begin + 1);
        function.return_type = TrimRight(prefix.substr(0, name_begin));
        if (function.name.empty())
        {
            return false;
        }
        if (function.return_type.empty())
        {
            function.return_type = "int";
        }

        const std::string trimmed_params = Trim(param_text);
        if (!trimmed_params.empty() && trimmed_params != "void")
        {
            const std::vector<std::string> tokens = SplitTopLevel(param_text, ',');
            bool all_defaulted = true;
            for (const std::string& token: tokens)
            {
                if (token == "...")
                {
                    function.is_variadic = true;
                    all_defaulted = false;
                    continue;
                }
                const CppParam param = ParseParamToken(token);
                if (!param.has_default)
                {
                    all_defaulted = false;
                }
                function.params.push_back(param);
            }
            function.all_params_defaulted = all_defaulted && !function.params.empty();
        }
        else
        {
            function.all_params_defaulted = true;
        }

        return true;
    }

    // ---------------------------------------------------------------------
    // Type analysis and mapping
    // ---------------------------------------------------------------------

    struct TypeInfo
    {
        std::string text;
        std::string base;
        bool is_const = false;
        bool is_pointer = false;
        bool is_reference = false;
        bool is_template = false;
        bool is_nested = false;
    };

    [[nodiscard]] TypeInfo AnalyzeType(std::string_view type_text)
    {
        TypeInfo info;
        info.text = Trim(std::string(type_text));

        std::string working = info.text;
        while (working.starts_with("const ") || working.starts_with("volatile "))
        {
            if (working.starts_with("const "))
            {
                info.is_const = true;
                working = Trim(working.substr(6));
            }
            else
            {
                working = Trim(working.substr(9));
            }
        }
        while (!working.empty() && (working.back() == '&' || working.back() == '*'))
        {
            if (working.back() == '&')
            {
                info.is_reference = true;
            }
            else
            {
                info.is_pointer = true;
            }
            working.pop_back();
            working = Trim(working);
        }
        if (working.starts_with("struct ") || working.starts_with("class "))
        {
            working = Trim(working.substr(7));
        }
        info.base = working;
        info.is_template = info.base.contains('<');
        info.is_nested = info.base.contains("::");
        return info;
    }

    // wxWidgets value types that the headers do not declare as classes but that the surface
    // must still treat as classes rather than as enums.
    [[nodiscard]] bool IsKnownWxClassType(std::string_view base)
    {
        static const std::set<std::string_view> KNOWN_TYPES {
            "wxArrayInt",      "wxArrayShort",        "wxArrayDouble",      "wxArrayString",
            "wxArrayStringEx", "wxArrayObject",       "wxVector",           "wxPoint2DDouble",
            "wxPoint2DInt",    "wxWindowIDRef",       "wxScopedCharBuffer", "wxCharBuffer",
            "wxStringBuffer",  "wxStringBufferLength"
        };
        return KNOWN_TYPES.contains(base);
    }

    struct ScalarMapping
    {
        std::string ffi;
        std::string cpp;
    };

    [[nodiscard]] bool MapScalar(std::string_view base, ScalarMapping& mapping)
    {
        if (base == "bool")
        {
            mapping = ScalarMapping { .ffi = "TBool", .cpp = "int" };
            return true;
        }
        if (base == "int" || base == "signed" || base == "signed int" || base == "wxWindowID")
        {
            mapping = ScalarMapping { .ffi = "int", .cpp = "int" };
            return true;
        }
        if (base == "wxCoord")
        {
            mapping = ScalarMapping { .ffi = "int", .cpp = "wxCoord" };
            return true;
        }
        if (base == "long" || base == "signed long")
        {
            mapping = ScalarMapping { .ffi = "long", .cpp = "long" };
            return true;
        }
        if (base == "short" || base == "signed short")
        {
            mapping = ScalarMapping { .ffi = "int", .cpp = "short" };
            return true;
        }
        if (base == "unsigned" || base == "unsigned int")
        {
            mapping = ScalarMapping { .ffi = "unsigned", .cpp = "unsigned" };
            return true;
        }
        if (base == "unsigned long")
        {
            mapping = ScalarMapping { .ffi = "unsigned long", .cpp = "unsigned long" };
            return true;
        }
        if (base == "unsigned short")
        {
            mapping = ScalarMapping { .ffi = "int", .cpp = "unsigned short" };
            return true;
        }
        if (base == "long long")
        {
            mapping = ScalarMapping { .ffi = "int64_t", .cpp = "int64_t" };
            return true;
        }
        if (base == "unsigned long long")
        {
            mapping = ScalarMapping { .ffi = "uint64_t", .cpp = "uint64_t" };
            return true;
        }
        if (base == "size_t" || base == "wxUIntPtr")
        {
            mapping = ScalarMapping { .ffi = "size_t", .cpp = "size_t" };
            return true;
        }
        if (base == "intptr_t" || base == "wxIntPtr")
        {
            mapping = ScalarMapping { .ffi = "TIntPtr", .cpp = "intptr_t" };
            return true;
        }
        if (base == "int64_t" || base == "wxLongLong" || base == "wxFileOffset")
        {
            mapping = ScalarMapping { .ffi = "TInt64", .cpp = "int64_t" };
            return true;
        }
        if (base == "uint8_t" || base == "wxByte" || base == "wxUint8")
        {
            mapping = ScalarMapping { .ffi = "TUInt8", .cpp = "uint8_t" };
            return true;
        }
        if (base == "uint16_t" || base == "wxUint16")
        {
            mapping = ScalarMapping { .ffi = "TUInt16", .cpp = "uint16_t" };
            return true;
        }
        if (base == "uint32_t" || base == "wxUint32")
        {
            mapping = ScalarMapping { .ffi = "TUInt32", .cpp = "uint32_t" };
            return true;
        }
        if (base == "unsigned char" || base == "wxUint8")
        {
            mapping = ScalarMapping { .ffi = "TUInt8", .cpp = "uint8_t" };
            return true;
        }
        // wxWidgets platform scalar aliases (wx/msw/wx.rc and wx/msw/winundef.h spell the
        // Windows types this way in public declarations).
        if (base == "WXUINT")
        {
            mapping = ScalarMapping { .ffi = "unsigned", .cpp = "unsigned" };
            return true;
        }
        if (base == "WXDWORD")
        {
            mapping = ScalarMapping { .ffi = "unsigned long", .cpp = "unsigned long" };
            return true;
        }
        if (base == "WXWORD" || base == "WXUSHORT")
        {
            mapping = ScalarMapping { .ffi = "int", .cpp = "unsigned short" };
            return true;
        }
        if (base == "WXLONG")
        {
            mapping = ScalarMapping { .ffi = "long", .cpp = "long" };
            return true;
        }
        if (base == "WXLPARAM" || base == "WXLRESULT")
        {
            mapping = ScalarMapping { .ffi = "TIntPtr", .cpp = "intptr_t" };
            return true;
        }
        if (base == "WXWPARAM")
        {
            mapping = ScalarMapping { .ffi = "size_t", .cpp = "size_t" };
            return true;
        }
        if (base == "double")
        {
            mapping = ScalarMapping { .ffi = "double", .cpp = "double" };
            return true;
        }
        if (base == "float")
        {
            mapping = ScalarMapping { .ffi = "float", .cpp = "float" };
            return true;
        }
        if (base == "char")
        {
            mapping = ScalarMapping { .ffi = "TChar", .cpp = "char" };
            return true;
        }
        if (base == "wxChar")
        {
            mapping = ScalarMapping { .ffi = "TChar", .cpp = "wxChar" };
            return true;
        }
        if (base == "time_t")
        {
            mapping = ScalarMapping { .ffi = "time_t", .cpp = "time_t" };
            return true;
        }
        if (base == "wxDateTime_t" || base == "wxUint16")
        {
            mapping = ScalarMapping { .ffi = "int", .cpp = "unsigned short" };
            return true;
        }
        return false;
    }

    // Scalar pointer parameters are out-parameters by convention. The mapping only records
    // the T macro that tells a binding the pointer's intent.
    [[nodiscard]] bool MapScalarPointer(std::string_view base, std::string& ffi)
    {
        if (base == "int")
        {
            ffi = "TIntOut";
            return true;
        }
        if (base == "long")
        {
            ffi = "TLongOut";
            return true;
        }
        if (base == "double")
        {
            ffi = "TDoubleOut";
            return true;
        }
        if (base == "bool")
        {
            ffi = "TBoolOut";
            return true;
        }
        if (base == "unsigned" || base == "unsigned int")
        {
            ffi = "TUIntOut";
            return true;
        }
        if (base == "size_t")
        {
            ffi = "TSizeTOut";
            return true;
        }
        if (base == "WXDWORD" || base == "WXUINT")
        {
            ffi = "TUIntOut";
            return true;
        }
        if (base == "WXLPARAM")
        {
            ffi = "TInt64Out";
            return true;
        }
        if (base == "WXWPARAM")
        {
            ffi = "TSizeTOut";
            return true;
        }
        if (base == "int64_t" || base == "wxFileOffset" || base == "wxLongLong")
        {
            ffi = "TInt64Out";
            return true;
        }
        return false;
    }

    // Win32 handle typedefs used by the MSW-only members of public classes. They cross as an
    // opaque `void*`: the definition casts, so the C ABI stays a pointer even when the alias
    // is a pointer to an incomplete struct.
    [[nodiscard]] bool IsOpaqueHandleType(std::string_view base)
    {
        static const std::set<std::string_view> HANDLE_TYPES {
            "WXHDC",     "WXHWND",  "WXHMENU",     "WXHFONT",        "WXHBRUSH",   "WXHPEN",
            "WXHBITMAP", "WXHICON", "WXHINSTANCE", "WXHANDLE",       "WXHGLOBAL",  "WXHMONITOR",
            "WXHCURSOR", "WXHDROP", "WXHMETAFILE", "WXHENHMETAFILE", "WXHPALETTE", "WXHREGION",
            "WXHKEY",    "WXHDESK", "WXHWINSTA",   "WXHMODULE"
        };
        return HANDLE_TYPES.contains(base);
    }

    [[nodiscard]] std::string UniqueName(const std::string& base, std::set<std::string>& used_names)
    {
        std::string candidate = base;
        int suffix = 2;
        while (used_names.contains(candidate))
        {
            candidate = std::format("{}{}", base, suffix);
            ++suffix;
        }
        used_names.insert(candidate);
        return candidate;
    }

    struct MappedParameter
    {
        bool ok = false;
        std::string ffi_decl;  // declaration fragment, e.g. "TClass(wxString) label"
        std::string cpp_decl;  // definition fragment, e.g. "wxString* label"
        std::string call_arg;  // expression passed to the C++ member
        std::string review;    // non-empty when the mapping is a conservative assumption
    };

    struct ParameterContext
    {
        const WxHeaderIndex& index;
        const std::set<std::string>& model_classes;
        std::string declaring_class;  // qualifies a nested enum/typedef in a cast
        bool nullable = false;
        std::string string_shape;
        std::set<std::string> used_names;
    };

    // Defined below (the nested-type scope lookup); declared here so MapParameter can use it.
    [[nodiscard]] std::string TypeScopePrefix(const ParameterContext& context,
                                              const std::string& type_name);

    [[nodiscard]] bool KnowsClass(const ParameterContext& context, std::string_view base)
    {
        return context.model_classes.contains(std::string(base)) || IsKnownWxClassType(base) ||
               base.starts_with("kwx");
    }

    // True when a parameter's header default is a default construction of its own type
    // (`const wxBitmapBundle& icon = wxBitmapBundle{}`, `const wxString& text = wxString()`).
    // Such a parameter is genuinely omittable, so NULL can stand for "use the default": the
    // body substitutes the same default construction instead of dereferencing the pointer.
    // A default that is anything else (`= "name"`, `= wxID_ANY`, `= wxDefaultPosition`) is
    // NOT covered -- substituting `T()` there would silently pick a different value than the
    // header's default, which is worse than requiring the caller to pass it.
    [[nodiscard]] bool IsDefaultConstructedDefault(const CppParam& param, const std::string& base)
    {
        if (!param.has_default || base.empty())
        {
            return false;
        }
        std::string value;
        for (const char character: param.default_value)
        {
            if (std::isspace(static_cast<unsigned char>(character)) == 0)
            {
                value.push_back(character);
            }
        }
        return value == base + "{}" || value == base + "()";
    }

    [[nodiscard]] MappedParameter MapParameter(const TypeInfo& info, const std::string& name,
                                               ParameterContext& context,
                                               bool default_constructed = false)
    {
        MappedParameter mapped;
        const std::string param_name = name.empty() ? "value" : name;
        const std::string unique_name = UniqueName(param_name, context.used_names);
        // A header default of `T()` makes the argument omittable, which for a class value
        // means "NULL selects the default" -- the same treatment a `nullable` annotation asks
        // for, so the two are folded together here.
        const bool nullable_parameter = context.nullable || default_constructed;

        // void* -- an opaque handle the caller owns.
        if (info.base == "void")
        {
            if (!info.is_pointer)
            {
                return mapped;
            }
            mapped.ok = true;
            mapped.ffi_decl = std::format("void* {}", unique_name);
            mapped.cpp_decl = std::format("void* {}", unique_name);
            mapped.call_arg = unique_name;
            return mapped;
        }

        // Text parameters.
        if (info.base == "char" || info.base == "wxChar")
        {
            if (!info.is_pointer)
            {
                return mapped;
            }
            mapped.ok = true;
            mapped.ffi_decl =
                std::format("{} {}", info.is_const ? "TString" : "TStringOut", unique_name);
            mapped.cpp_decl = std::format("char* {}", unique_name);
            mapped.call_arg = unique_name;
            return mapped;
        }

        // wxString is the one class with an explicit shape decision (plan §4.3).
        if (info.base == "wxString")
        {
            mapped.ok = true;
            if (context.string_shape == "TString")
            {
                mapped.ffi_decl = std::format("TString {}", unique_name);
                mapped.cpp_decl = std::format("char* {}", unique_name);
                mapped.call_arg = unique_name;
                return mapped;
            }
            mapped.ffi_decl = std::format("TClass(wxString) {}", unique_name);
            mapped.cpp_decl = std::format("wxString* {}", unique_name);
            if (nullable_parameter && !info.is_pointer)
            {
                mapped.call_arg = std::format("({0} ? *{0} : wxString())", unique_name);
                mapped.review = "nullable-string-parameter";
            }
            else
            {
                mapped.call_arg = info.is_pointer ? unique_name : std::format("*{}", unique_name);
            }
            return mapped;
        }

        // Geometry aggregates expand into scalars. A const reference to one is an input
        // value; a non-const reference is an out-parameter and is not expanded.
        if (!info.is_pointer && !info.is_template && (!info.is_reference || info.is_const))
        {
            if (info.base == "wxPoint" || info.base == "wxRealPoint")
            {
                const std::string x_name = UniqueName("x", context.used_names);
                const std::string y_name = UniqueName("y", context.used_names);
                mapped.ok = true;
                mapped.ffi_decl = std::format("TPoint({}, {})", x_name, y_name);
                mapped.cpp_decl = std::format("int {}, int {}", x_name, y_name);
                mapped.call_arg = std::format("{}({}, {})", info.base, x_name, y_name);
                return mapped;
            }
            if (info.base == "wxSize")
            {
                const std::string width_name = UniqueName("width", context.used_names);
                const std::string height_name = UniqueName("height", context.used_names);
                mapped.ok = true;
                mapped.ffi_decl = std::format("TSize({}, {})", width_name, height_name);
                mapped.cpp_decl = std::format("int {}, int {}", width_name, height_name);
                mapped.call_arg = std::format("wxSize({}, {})", width_name, height_name);
                return mapped;
            }
            if (info.base == "wxRect")
            {
                const std::string left_name = UniqueName("left", context.used_names);
                const std::string top_name = UniqueName("top", context.used_names);
                const std::string width_name = UniqueName("width", context.used_names);
                const std::string height_name = UniqueName("height", context.used_names);
                mapped.ok = true;
                mapped.ffi_decl = std::format("TRect({}, {}, {}, {})", left_name, top_name,
                                              width_name, height_name);
                mapped.cpp_decl = std::format("int {}, int {}, int {}, int {}", left_name, top_name,
                                              width_name, height_name);
                mapped.call_arg = std::format("wxRect({}, {}, {}, {})", left_name, top_name,
                                              width_name, height_name);
                return mapped;
            }
        }
        if (info.is_pointer && (info.base == "wxPoint" || info.base == "wxSize" ||
                                info.base == "wxRect" || info.base == "wxRealPoint"))
        {
            mapped.ok = true;
            mapped.ffi_decl = std::format("TClass({}) {}", info.base, unique_name);
            mapped.cpp_decl = std::format("{}* {}", info.base, unique_name);
            mapped.call_arg = unique_name;
            mapped.review = std::format("aggregate-pointer:{}", info.base);
            return mapped;
        }

        // Byte buffers.
        if (info.base == "unsigned char" && info.is_pointer)
        {
            mapped.ok = true;
            mapped.ffi_decl =
                std::format("{} {}", info.is_const ? "TBytesIn" : "TBytesOut", unique_name);
            mapped.cpp_decl = std::format("unsigned char* {}", unique_name);
            mapped.call_arg = unique_name;
            return mapped;
        }

        // Win32 handles.
        if (IsOpaqueHandleType(info.base))
        {
            mapped.ok = true;
            mapped.ffi_decl = std::format("void* {}", unique_name);
            mapped.cpp_decl = std::format("void* {}", unique_name);
            mapped.call_arg = std::format("static_cast<{}>({})", info.base, unique_name);
            mapped.review = std::format("opaque-handle:{}", info.base);
            return mapped;
        }

        // An unknown Win32-dialect pointer (WXMSG, WXHMENU-like platform structs) crosses
        // as an opaque handle and is cast back at the call site.
        if (info.is_pointer && info.base.starts_with("WX") && !info.is_template && !info.is_nested)
        {
            mapped.ok = true;
            mapped.ffi_decl = std::format("void* {}", unique_name);
            mapped.cpp_decl = std::format("void* {}", unique_name);
            mapped.call_arg = std::format("static_cast<{}*>({})", info.base, unique_name);
            mapped.review = std::format("opaque-platform-pointer:{}", info.base);
            return mapped;
        }

        // Wide text is not representable as UTF-8 text without a conversion decision.
        if (info.base == "wchar_t" && info.is_pointer)
        {
            mapped.ok = true;
            mapped.ffi_decl = std::format("void* {}", unique_name);
            mapped.cpp_decl = std::format("void* {}", unique_name);
            mapped.call_arg = std::format("static_cast<{}wchar_t*>({})",
                                          info.is_const ? "const " : "", unique_name);
            mapped.review = "wide-text-parameter";
            return mapped;
        }

        // A non-const scalar reference is an in/out parameter.
        if (info.is_reference && !info.is_const)
        {
            std::string ffi;
            if (MapScalarPointer(info.base, ffi))
            {
                if (info.base == "int")
                {
                    ffi = "TIntInOut";
                }
                ScalarMapping scalar;
                std::ignore = MapScalar(info.base, scalar);
                mapped.ok = true;
                mapped.ffi_decl = std::format("{} {}", ffi, unique_name);
                mapped.cpp_decl = std::format("{}* {}", scalar.cpp, unique_name);
                mapped.call_arg = std::format("*{}", unique_name);
                return mapped;
            }
        }

        // Scalar pointer (out-parameter).
        if (info.is_pointer)
        {
            std::string ffi;
            if (MapScalarPointer(info.base, ffi))
            {
                ScalarMapping scalar;
                std::ignore = MapScalar(info.base, scalar);
                mapped.ok = true;
                mapped.ffi_decl = std::format("{} {}", ffi, unique_name);
                mapped.cpp_decl = std::format("{}* {}", scalar.cpp, unique_name);
                mapped.call_arg = unique_name;
                return mapped;
            }
        }

        // Scalar value.
        ScalarMapping scalar;
        if (!info.is_pointer && !info.is_reference && MapScalar(info.base, scalar))
        {
            mapped.ok = true;
            mapped.ffi_decl = std::format("{} {}", scalar.ffi, unique_name);
            mapped.cpp_decl = std::format("{} {}", scalar.cpp, unique_name);
            mapped.call_arg =
                info.base == "bool" ? std::format("{} != 0", unique_name) : unique_name;
            return mapped;
        }

        // Anything the model or the known-type table calls a class is a borrowed pointer.
        const bool is_class =
            info.is_template || info.is_nested ? false : KnowsClass(context, info.base);
        if (is_class)
        {
            mapped.ok = true;
            mapped.ffi_decl = std::format("TClass({}) {}", info.base, unique_name);
            mapped.cpp_decl = std::format("{}* {}", info.base, unique_name);
            if (nullable_parameter)
            {
                mapped.call_arg = info.is_pointer ?
                                      unique_name :
                                      std::format("({0} ? *{0} : {1}())", unique_name, info.base);
                mapped.review = std::format("nullable-parameter:{}", info.base);
            }
            else
            {
                mapped.call_arg = info.is_pointer ? unique_name : std::format("*{}", unique_name);
            }
            return mapped;
        }

        // An unknown wx type passed by value is almost always an enum; a pointer or reference
        // to one is almost always a class. Both are reported so the decision is reviewed.
        if (!info.is_template && !info.is_nested && info.base.starts_with("wx"))
        {
            mapped.ok = true;
            if (info.is_pointer || info.is_reference)
            {
                mapped.ffi_decl = std::format("TClass({}) {}", info.base, unique_name);
                mapped.cpp_decl = std::format("{}* {}", info.base, unique_name);
                mapped.call_arg = info.is_pointer ? unique_name : std::format("*{}", unique_name);
                mapped.review = std::format("assumed-class:{}", info.base);
                return mapped;
            }
            mapped.ffi_decl = std::format("int {}", unique_name);
            mapped.cpp_decl = std::format("int {}", unique_name);
            // A type named inside the class body is reachable as a member of that class
            // (wxOwnerDrawn::wxODAction); a namespace-scope enum (wxWindowVariant) is not.
            mapped.call_arg =
                std::format("static_cast<{}{}>({})", TypeScopePrefix(context, info.base), info.base,
                            unique_name);
            mapped.review = std::format("assumed-enum:{}", info.base);
            return mapped;
        }

        // A nested enum or typedef of the declaring class arrives here as a bare name
        // (`wxDateTime::Calendar` -> `Calendar`, `wxColourBase::ChannelType` ->
        // `ChannelType`). A by-value, non-template identifier is emitted as an int with an
        // explicitly qualified cast and reported.
        if (!info.is_template && !info.is_nested && !info.is_pointer && !info.is_reference)
        {
            mapped.ok = true;
            mapped.ffi_decl = std::format("int {}", unique_name);
            mapped.cpp_decl = std::format("int {}", unique_name);
            mapped.call_arg =
                std::format("static_cast<{}{}>({})", TypeScopePrefix(context, info.base), info.base,
                            unique_name);
            mapped.review = std::format("assumed-enum:{}", info.base);
            return mapped;
        }

        return mapped;
    }

    enum class ReturnShape
    {
        unsupported,
        void_,
        bool_,
        scalar,
        assumed_enum,
        longlong_value,
        string_value,
        string_pointer,
        char_text,
        class_value,
        class_pointer,
        class_reference,
        bytes_pointer,
        opaque_pointer
    };

    struct MappedReturn
    {
        ReturnShape shape = ReturnShape::unsupported;
        std::string ffi_return;      // == void / TBool / TClass(wxString) / TClassOwned(wxSize) ...
        std::string cpp_return;      // definition return type
        std::string owner_type;      // class type for TClassOwned allocation
        bool returns_const = false;  // the C++ return is const-qualified
        std::string review;
    };

    struct ReturnContext
    {
        const WxHeaderIndex& index;
        const std::set<std::string>& model_classes;
        bool owned_by_annotation = false;
        std::optional<bool> owned;
        std::string string_shape;
    };

    [[nodiscard]] bool KnowsClass(const ReturnContext& context, std::string_view base)
    {
        return context.model_classes.contains(std::string(base)) || IsKnownWxClassType(base) ||
               base.starts_with("kwx");
    }

    [[nodiscard]] MappedReturn MapReturn(const TypeInfo& info, const ReturnContext& context)
    {
        MappedReturn mapped;

        if (info.base == "void")
        {
            if (info.is_pointer)
            {
                mapped.shape = ReturnShape::opaque_pointer;
                mapped.ffi_return = "void*";
                mapped.cpp_return = "void*";
                // `const void*` cannot convert to the declared `void*`; the body strips const.
                mapped.returns_const = info.is_const;
                return mapped;
            }
            mapped.shape = ReturnShape::void_;
            mapped.ffi_return = "void";
            mapped.cpp_return = "void";
            return mapped;
        }

        if (info.base == "char" || info.base == "wxChar")
        {
            if (!info.is_pointer)
            {
                return mapped;
            }
            mapped.shape = ReturnShape::char_text;
            mapped.ffi_return = "TString";
            mapped.cpp_return = "char*";
            return mapped;
        }

        if (info.base == "wxString")
        {
            mapped.ffi_return = "TClass(wxString)";
            if (context.string_shape == "TString")
            {
                mapped.shape = ReturnShape::char_text;
                mapped.ffi_return = "TString";
                mapped.cpp_return = "char*";
                return mapped;
            }
            mapped.cpp_return = "wxString*";
            mapped.shape =
                info.is_pointer ? ReturnShape::string_pointer : ReturnShape::string_value;
            return mapped;
        }

        if (info.base == "unsigned char" && info.is_pointer)
        {
            mapped.shape = ReturnShape::bytes_pointer;
            mapped.ffi_return = info.is_const ? "TBytesIn" : "TBytesOut";
            mapped.cpp_return = "unsigned char*";
            return mapped;
        }

        // Win32 handles.
        if (IsOpaqueHandleType(info.base))
        {
            mapped.shape = ReturnShape::opaque_pointer;
            mapped.ffi_return = "void*";
            mapped.cpp_return = "void*";
            mapped.review = std::format("opaque-handle:{}", info.base);
            return mapped;
        }

        // wxLongLong/wxULongLong are class-typed 64-bit integers; the FFI crosses them as
        // TInt64 and the body reads GetValue().
        if (info.base == "wxLongLong" || info.base == "wxULongLong")
        {
            mapped.shape = ReturnShape::longlong_value;
            mapped.ffi_return = "TInt64";
            mapped.cpp_return = "int64_t";
            return mapped;
        }

        ScalarMapping scalar;
        if (!info.is_pointer && !info.is_reference && MapScalar(info.base, scalar))
        {
            mapped.shape = info.base == "bool" ? ReturnShape::bool_ : ReturnShape::scalar;
            mapped.ffi_return = scalar.ffi;
            mapped.cpp_return = scalar.cpp;
            return mapped;
        }

        // An enum type the headers declare crosses as an int. Without this the `wx*` fall-back
        // below would classify it as an unknown class and emit an unusable `wxAccStatus*`.
        if (!info.is_template && !info.is_nested && !info.is_pointer && !info.is_reference &&
            context.index.enum_types.contains(info.base))
        {
            mapped.shape = ReturnShape::assumed_enum;
            mapped.ffi_return = "int";
            mapped.cpp_return = "int";
            return mapped;
        }

        const bool is_class =
            info.is_template || info.is_nested ? false : KnowsClass(context, info.base);
        if (is_class || (!info.is_template && !info.is_nested && info.base.starts_with("wx")))
        {
            if (!is_class)
            {
                mapped.review = std::format("assumed-class:{}", info.base);
            }
            mapped.owner_type = info.base;
            mapped.returns_const = info.is_const;
            const bool owned = context.owned.value_or(false);

            if (info.is_pointer)
            {
                mapped.shape = ReturnShape::class_pointer;
                mapped.ffi_return = owned ? std::format("TClassOwned({})", info.base) :
                                            std::format("TClass({})", info.base);
                mapped.cpp_return = std::format("{}*", info.base);
                return mapped;
            }

            // A returned reference points at storage the callee still owns, which is the
            // borrowed contract; the exported pointer is non-const by ABI.
            if (info.is_reference)
            {
                mapped.shape = ReturnShape::class_reference;
                mapped.ffi_return = std::format("TClass({})", info.base);
                mapped.cpp_return = std::format("{}*", info.base);
                return mapped;
            }

            // A by-value class return cannot borrow: there is no object to point at, so the
            // wrapper must allocate and the result is owned (plan §6.3: a body that allocates
            // is never declared TClass). `ownership borrowed` is therefore not expressible
            // here and is reported instead of silently violated.
            if (context.owned.has_value() && !context.owned.value())
            {
                mapped.review = std::format("borrowed-value-return-upgraded:{}", info.base);
            }
            mapped.shape = ReturnShape::class_value;
            mapped.ffi_return = std::format("TClassOwned({})", info.base);
            mapped.cpp_return = std::format("{}*", info.base);
            return mapped;
        }

        if (!info.is_template && !info.is_nested && info.base.starts_with("wx"))
        {
            mapped.shape = ReturnShape::assumed_enum;
            mapped.ffi_return = "int";
            mapped.cpp_return = "int";
            mapped.review = std::format("assumed-enum:{}", info.base);
            return mapped;
        }

        if (info.is_pointer && !info.is_template && !info.is_nested)
        {
            mapped.shape = ReturnShape::opaque_pointer;
            mapped.ffi_return = "void*";
            // The declaration is an opaque handle; the definition keeps the real pointer
            // type so no cast is needed and the C++ compiler still checks the call.
            mapped.cpp_return = info.text;
            mapped.review = std::format("opaque-pointer-return:{}", info.base);
            return mapped;
        }

        // A nested enum of the declaring class arrives here as a bare name
        // (`wxDateTime::Country`); it crosses as an int with an explicit cast.
        if (!info.is_template && !info.is_nested && !info.is_pointer && !info.is_reference)
        {
            mapped.shape = ReturnShape::assumed_enum;
            mapped.ffi_return = "int";
            mapped.cpp_return = "int";
            mapped.review = std::format("assumed-enum:{}", info.base);
            return mapped;
        }

        mapped.review = std::format("unrepresentable-return:{}", info.text);
        return mapped;
    }

    // ---------------------------------------------------------------------
    // Nested-type scope lookup
    // ---------------------------------------------------------------------
    //
    // A bare type name in a member declaration (`Calendar` in wxDateTime, `ChannelType` in
    // wxColourBase, `wxODAction` in wxOwnerDrawn) is a type declared inside the class body;
    // a name like `wxWindowVariant` is a namespace-scope enum. The cast a generated body
    // needs differs, so the class body (and each wx base body) is searched for the
    // declaration. This is a text search, not a parser: the header index has already decided
    // what the class is, and the only question here is which scope makes the name visible.

    using HeaderLines = std::vector<std::string>;

    [[nodiscard]] const HeaderLines& CachedHeaderLines(const std::string& path)
    {
        static std::map<std::string, HeaderLines> cache;
        const std::map<std::string, HeaderLines>::const_iterator found = cache.find(path);
        if (found != cache.end())
        {
            return found->second;
        }

        HeaderLines lines;
        std::ifstream input(path);
        std::string line;
        while (std::getline(input, line))
        {
            lines.push_back(line);
        }
        return cache.emplace(path, std::move(lines)).first->second;
    }

    // The class body text, from the opening brace on the class's declaration line to its
    // matching closing brace.
    [[nodiscard]] std::string ClassBodyText(const std::string& header_path, int class_line)
    {
        const HeaderLines& lines = CachedHeaderLines(header_path);
        if (class_line < 1 || static_cast<size_t>(class_line) > lines.size())
        {
            return {};
        }

        std::string text;
        int depth = 0;
        bool started = false;
        for (size_t index = static_cast<size_t>(class_line) - 1; index < lines.size(); ++index)
        {
            for (const char character: lines[index])
            {
                if (character == '{')
                {
                    ++depth;
                    started = true;
                }
                else if (character == '}')
                {
                    --depth;
                }
                if (started)
                {
                    text.push_back(character);
                }
            }
            text.push_back('\n');
            if (started && depth <= 0)
            {
                break;
            }
        }
        return text;
    }

    [[nodiscard]] bool ContainsWord(const std::string& text, const std::string& word)
    {
        size_t position = text.find(word);
        while (position != std::string::npos)
        {
            const bool left_ok =
                position == 0 ||
                (std::isalnum(static_cast<unsigned char>(text[position - 1])) == 0 &&
                 text[position - 1] != '_');
            const size_t end = position + word.size();
            const bool right_ok =
                end >= text.size() ||
                (std::isalnum(static_cast<unsigned char>(text[end])) == 0 && text[end] != '_');
            if (left_ok && right_ok)
            {
                return true;
            }
            position = text.find(word, position + 1);
        }
        return false;
    }

    [[nodiscard]] bool BodyDeclaresType(const std::string& body, const std::string& type_name)
    {
        if (body.empty())
        {
            return false;
        }
        return ContainsWord(body, "enum " + type_name) ||
               ContainsWord(body, "struct " + type_name) ||
               ContainsWord(body, "class " + type_name) ||
               ContainsWord(body, "typedef " + type_name) || ContainsWord(body, type_name + ";");
    }

    // True when `type_name` is declared inside `class_name`'s body or the body of one of its
    // wx bases, i.e. when `class_name::type_name` is the spelling a body must use.
    [[nodiscard]] bool IsTypeMemberOfClassHierarchy(const WxHeaderIndex& index,
                                                    const std::string& class_name,
                                                    const std::string& type_name)
    {
        std::vector<std::string> pending { class_name };
        std::set<std::string> visited;
        while (!pending.empty())
        {
            const std::string current = pending.front();
            pending.erase(pending.begin());
            if (!visited.insert(current).second)
            {
                continue;
            }
            const std::map<std::string, WxHeaderClass>::const_iterator found =
                index.classes.find(current);
            if (found == index.classes.end())
            {
                continue;
            }
            const std::string body =
                ClassBodyText(ToForwardSlashPath(fs::path(index.root) / found->second.header),
                              found->second.line);
            if (BodyDeclaresType(body, type_name))
            {
                return true;
            }
            pending.insert(pending.end(), found->second.bases.begin(), found->second.bases.end());
        }
        return false;
    }

    // The spelling a generated body must use for a type named in a member declaration.
    [[nodiscard]] std::string TypeScopePrefix(const ParameterContext& context,
                                              const std::string& type_name)
    {
        if (IsTypeMemberOfClassHierarchy(context.index, context.declaring_class, type_name))
        {
            return context.declaring_class + "::";
        }
        return {};
    }

    // ---------------------------------------------------------------------
    // Overload naming table (plan §4.3)
    // ---------------------------------------------------------------------
    //
    // The first overload of a member keeps its name. Every later overload appends a suffix
    // with no separator, following the two precedents the plan names:
    //
    //   wxDC_FromDIP(int) / wxDC_FromDIPSize(wxSize)
    //   wxFile_Create(...) ctor / wxFile_CreateOnDisk(...) member
    //
    // A rule matches on the discriminator: either the base type of one of the overload's
    // parameters, or the literal `ctor-collision` for a member whose name collides with the
    // constructor export. An `overload-suffix` annotation always wins over this table.

    struct OverloadRule
    {
        std::string_view class_name;
        std::string_view member;
        std::string_view discriminator;
        std::string_view suffix;
    };

    constexpr std::array<OverloadRule, 3> OVERLOAD_RULES { {
        { .class_name = "wxDC",
          .member = "FromDIP",
          .discriminator = "wxSize",
          .suffix = "FromDIPSize" },
        { .class_name = "wxGraphicsContext",
          .member = "FromDIP",
          .discriminator = "wxSize",
          .suffix = "FromDIPSize" },
        { .class_name = "wxFile",
          .member = "Create",
          .discriminator = "ctor-collision",
          .suffix = "OnDisk" },
    } };

    [[nodiscard]] std::string LookupOverloadSuffix(const std::string& class_name,
                                                   const std::string& member,
                                                   const std::vector<CppParam>& params,
                                                   bool ctor_collision)
    {
        for (const OverloadRule& rule: OVERLOAD_RULES)
        {
            if (rule.class_name != class_name || rule.member != member)
            {
                continue;
            }
            if (rule.discriminator == "ctor-collision")
            {
                if (ctor_collision)
                {
                    return std::string(rule.suffix);
                }
                continue;
            }
            for (const CppParam& param: params)
            {
                const TypeInfo info = AnalyzeType(param.type);
                if (info.base == rule.discriminator)
                {
                    return std::string(rule.suffix);
                }
            }
        }
        return {};
    }

    // ---------------------------------------------------------------------
    // Emission
    // ---------------------------------------------------------------------

    struct EmittedFunction
    {
        std::string member;
        std::string c_name;
        std::string declaration;  // one or more LF-terminated lines, no trailing blank line
        std::string definition;   // the complete EXPORT definition
    };

    struct FunctionBuild
    {
        bool ok = false;
        EmittedFunction function;
        std::string skip_reason;  // unrepresentable-* / unparsed-declaration / variadic
        std::string review;       // conservative assumptions, joined with ';'
    };

    // Break a call-shaped line at commas so a generated declaration stays under WRAP_WIDTH.
    [[nodiscard]] std::string WrapCall(const std::string& prefix,
                                       const std::vector<std::string>& pieces, size_t indent)
    {
        if (pieces.empty())
        {
            return prefix + "()";
        }

        std::string result;
        std::string line = prefix + "(";
        size_t current_length = line.size();
        for (size_t index = 0; index < pieces.size(); ++index)
        {
            std::string piece = pieces[index];
            piece += (index + 1 == pieces.size()) ? ")" : ", ";
            if (current_length + piece.size() > WRAP_WIDTH && current_length > indent)
            {
                result += TrimRight(line);
                result += "\n";
                result += std::string(indent, ' ');
                line.clear();
                current_length = indent;
            }
            line += piece;
            current_length += piece.size();
        }
        result += line;
        return result;
    }

    [[nodiscard]] std::string JoinCallArgs(const std::vector<MappedParameter>& parameters)
    {
        std::string arguments;
        for (size_t index = 0; index < parameters.size(); ++index)
        {
            if (index != 0)
            {
                arguments += ", ";
            }
            arguments += parameters[index].call_arg;
        }
        return arguments;
    }

    // Build one declaration/definition pair. `is_ctor` selects the constructor export shape:
    // the wrapper allocates and the result is owned.
    [[nodiscard]] FunctionBuild
        BuildFunction(const std::string& class_name, const WxHeaderMember& member, bool is_ctor,
                      const std::string& export_name, const Annotation* annotation,
                      const WxHeaderIndex& index, const std::set<std::string>& model_classes)
    {
        FunctionBuild build;

        CppFunction function;
        if (!ParseMemberSignature(member, function))
        {
            build.skip_reason = "unparsed-declaration";
            return build;
        }
        if (function.is_deleted)
        {
            build.skip_reason = "deleted-declaration";
            return build;
        }
        if (function.is_variadic)
        {
            build.skip_reason = "variadic-parameters";
            return build;
        }

        bool is_static = member.kind == "static-method";
        std::string string_shape;
        bool nullable = false;
        std::optional<bool> owned;
        if (annotation != nullptr)
        {
            if (annotation->receiver == "static")
            {
                is_static = true;
            }
            else if (annotation->receiver == "self")
            {
                is_static = false;
            }
            string_shape = annotation->string_shape;
            nullable = annotation->nullable.value_or(false);
            owned = annotation->owned;
        }

        ParameterContext parameter_context { .index = index,
                                             .model_classes = model_classes,
                                             .declaring_class = class_name,
                                             .nullable = nullable,
                                             .string_shape = string_shape };

        std::vector<MappedParameter> parameters;
        std::vector<std::string> ffi_pieces;
        std::vector<std::string> cpp_pieces;
        std::vector<std::string> reviews;

        // A constructor is a factory: it has no self parameter and allocates its result.
        const bool wants_self = !is_static && !is_ctor;
        if (wants_self)
        {
            ffi_pieces.push_back(std::format("TSelf({}) pObject", class_name));
            cpp_pieces.push_back(std::format("{}* pObject", class_name));
        }

        for (const CppParam& param: function.params)
        {
            const TypeInfo info = AnalyzeType(param.type);
            MappedParameter mapped = MapParameter(info, param.name, parameter_context,
                                                  IsDefaultConstructedDefault(param, info.base));
            if (!mapped.ok)
            {
                build.skip_reason = std::format("unrepresentable-parameter:{}", info.text);
                return build;
            }
            if (!mapped.review.empty())
            {
                reviews.push_back(mapped.review);
            }
            ffi_pieces.push_back(mapped.ffi_decl);
            cpp_pieces.push_back(mapped.cpp_decl);
            parameters.push_back(std::move(mapped));
        }

        MappedReturn return_mapping;
        if (is_ctor)
        {
            return_mapping.shape = ReturnShape::class_value;
            return_mapping.ffi_return = std::format("TClass({})", class_name);
            return_mapping.cpp_return = std::format("{}*", class_name);
        }
        else
        {
            const ReturnContext return_context { .index = index,
                                                 .model_classes = model_classes,
                                                 .owned = owned,
                                                 .string_shape = string_shape };
            const TypeInfo info = AnalyzeType(function.return_type);
            return_mapping = MapReturn(info, return_context);
            if (return_mapping.shape == ReturnShape::unsupported)
            {
                build.skip_reason = return_mapping.review.empty() ?
                                        std::format("unrepresentable-return:{}", info.text) :
                                        return_mapping.review;
                return build;
            }
            if (!return_mapping.review.empty())
            {
                reviews.push_back(return_mapping.review);
            }
        }

        const std::string arguments = JoinCallArgs(parameters);
        std::string call;
        if (is_static)
        {
            call = std::format("{}::{}({})", class_name, function.name, arguments);
        }
        else
        {
            call = std::format("pObject->{}({})", function.name, arguments);
        }

        std::vector<std::string> body_lines;
        if (is_ctor)
        {
            body_lines.push_back(std::format("return new {}({});", class_name, arguments));
        }
        else
        {
            switch (return_mapping.shape)
            {
                case ReturnShape::void_:
                    body_lines.push_back(std::format("{};", call));
                    break;

                case ReturnShape::bool_:
                    body_lines.push_back(std::format("return {} ? 1 : 0;", call));
                    break;

                case ReturnShape::scalar:
                    body_lines.push_back(std::format("return {};", call));
                    break;

                case ReturnShape::assumed_enum:
                    body_lines.push_back(std::format("return static_cast<int>({});", call));
                    break;

                case ReturnShape::longlong_value:
                    body_lines.push_back(std::format("return {}.GetValue();", call));
                    break;

                case ReturnShape::string_value:
                    body_lines.push_back("wxString* result = new wxString();");
                    body_lines.push_back(std::format("*result = {};", call));
                    body_lines.push_back("return result;");
                    break;

                case ReturnShape::string_pointer:
                case ReturnShape::bytes_pointer:
                    body_lines.push_back(std::format("return {};", call));
                    break;

                case ReturnShape::char_text:
                    body_lines.push_back(std::format("const wxString result_text = {};", call));
                    body_lines.push_back("return ::wxStrdup(result_text.utf8_str());");
                    break;

                case ReturnShape::class_value:
                    body_lines.push_back(
                        std::format("return new {}({});", return_mapping.owner_type, call));
                    break;

                case ReturnShape::class_pointer:
                    body_lines.push_back(return_mapping.returns_const ?
                                             std::format("return const_cast<{}*>({});",
                                                         return_mapping.owner_type, call) :
                                             std::format("return {};", call));
                    break;

                case ReturnShape::class_reference:
                    body_lines.push_back(return_mapping.returns_const ?
                                             std::format("return const_cast<{}*>(&{});",
                                                         return_mapping.owner_type, call) :
                                             std::format("return &{};", call));
                    break;

                case ReturnShape::opaque_pointer:
                    body_lines.push_back(return_mapping.returns_const ?
                                             std::format("return const_cast<void*>({});", call) :
                                             std::format("return {};", call));
                    break;

                case ReturnShape::unsupported:
                    return build;
            }
        }

        const std::string declaration_prefix =
            std::format("{} {}", return_mapping.ffi_return, export_name);
        const std::string definition_prefix =
            std::format("    EXPORT {} {}", return_mapping.cpp_return, export_name);

        build.function.member = function.name;
        build.function.c_name = export_name;
        build.function.declaration = WrapCall(declaration_prefix, ffi_pieces, 4) + ";";

        std::string definition = WrapCall(definition_prefix, cpp_pieces, 8);
        definition += "\n    {\n";
        for (const std::string& body_line: body_lines)
        {
            definition += std::format("        {}\n", body_line);
        }
        definition += "    }";
        build.function.definition = std::move(definition);

        for (size_t index_value = 0; index_value < reviews.size(); ++index_value)
        {
            if (index_value != 0)
            {
                build.review += ";";
            }
            build.review += reviews[index_value];
        }

        build.ok = true;
        return build;
    }

    struct MemberOutcome
    {
        std::string member;
        std::string kind;
        std::string status;  // emit-defaults | needs-review | skipped | field | operator
        std::string detail;
    };

    struct ClassScan
    {
        size_t total_members = 0;    // own public function declarations
        size_t emitted = 0;          // declarations written to the generated header
        size_t unannotated = 0;      // emitted with no annotation row
        size_t annotated = 0;        // emitted with an annotation row
        size_t skipped = 0;          // representable but skipped by annotation
        size_t unrepresentable = 0;  // no faithful T-vocabulary mapping
    };

    struct ClassEmission
    {
        std::string declaration_block;
        std::string definition_block;
        std::vector<MemberOutcome> outcomes;
        ClassScan scan;
    };

    [[nodiscard]] bool IsFunctionKind(std::string_view kind)
    {
        return kind == "method" || kind == "static-method" || kind == "virtual-method" ||
               kind == "ctor" || kind == "dtor";
    }

    // The shared index classifies a destructor as a `ctor` because the name scan strips the
    // leading `~` before the kind test runs, so `~wxButton()` arrives with kind "ctor" and
    // name "wxButton". The declaration text is unambiguous, and surface-gen must not turn a
    // destructor into a factory export.
    [[nodiscard]] bool IsDestructorDeclaration(const WxHeaderMember& member)
    {
        if (member.kind == "dtor")
        {
            return true;
        }
        if (member.kind != "ctor")
        {
            return false;
        }
        const std::string text =
            Trim(member.declaration.empty() ? member.signature : member.declaration);
        return text.starts_with("~") || text.starts_with("virtual ~") ||
               text.starts_with("inline ~");
    }

    // Ordered index of the members that share a name, so an overload can be addressed as
    // `Name#2` in the annotation file.
    [[nodiscard]] long OverloadOrdinal(const std::vector<WxHeaderMember>& members, size_t position,
                                       const std::string& name)
    {
        long ordinal = 0;
        for (size_t index = 0; index <= position && index < members.size(); ++index)
        {
            if (members[index].name == name && !IsDestructorDeclaration(members[index]))
            {
                ++ordinal;
            }
        }
        return ordinal == 0 ? 1 : ordinal;
    }

    // One pure-virtual contract a class has to implement. `param_types` is the normalized
    // parameter-type list, so an overload is matched by shape and not only by name.
    struct PureVirtualContract
    {
        std::string name;
        std::vector<std::string> param_types;
    };

    [[nodiscard]] std::string NormalizeTypeText(std::string_view text)
    {
        std::string normalized;
        for (const char character: text)
        {
            if (std::isspace(static_cast<unsigned char>(character)) == 0)
            {
                normalized.push_back(character);
            }
        }
        return normalized;
    }

    // Every pure virtual the class or a resolvable base declares, whether the declaration is in
    // a public section or not: an abstract class can hide the contract it imposes. A template
    // base (`wxScrolled<wxPanel>`) does not resolve through the index, so its contracts are
    // invisible and the class is treated as concrete -- the documented long-standing case.
    void CollectPureVirtualContracts(const WxHeaderIndex& index, const WxHeaderClass& header_class,
                                     std::vector<PureVirtualContract>& contracts,
                                     std::set<std::string>& visited, int depth)
    {
        if (depth > 16 || !visited.insert(header_class.name).second)
        {
            return;
        }
        for (const std::vector<WxHeaderMember>* const member_list:
             { &header_class.members, &header_class.non_public })
        {
            for (const WxHeaderMember& member: *member_list)
            {
                if (!IsFunctionKind(member.kind) || IsDestructorDeclaration(member))
                {
                    continue;
                }
                CppFunction parsed_member;
                if (!ParseMemberSignature(member, parsed_member) || !parsed_member.is_pure)
                {
                    continue;
                }
                PureVirtualContract contract { .name = member.name };
                for (const CppParam& param: parsed_member.params)
                {
                    contract.param_types.push_back(NormalizeTypeText(param.type));
                }
                contracts.push_back(std::move(contract));
            }
        }
        for (const std::string& base: header_class.bases)
        {
            const WxHeaderClass* const base_class = FindWxHeaderClass(index, base);
            if (base_class != nullptr)
            {
                CollectPureVirtualContracts(index, *base_class, contracts, visited, depth + 1);
            }
        }
    }

    enum class OverrideState
    {
        unknown,      // no declaration of that shape is reachable (a template base hides it)
        implemented,  // the most-derived declaration of that shape is not pure
        still_pure    // the most-derived declaration of that shape is still `= 0`
    };

    // The most-derived declaration of `contract` at or below `header_class`. Walking from the
    // derived end is what makes an override visible: a base's pure declaration must not be read
    // when the class in between re-declares the same function without `= 0`.
    [[nodiscard]] OverrideState FindOverrideState(const WxHeaderIndex& index,
                                                  const WxHeaderClass& header_class,
                                                  const PureVirtualContract& contract, int depth)
    {
        if (depth > 16)
        {
            return OverrideState::unknown;
        }
        for (const std::vector<WxHeaderMember>* const member_list:
             { &header_class.members, &header_class.non_public })
        {
            for (const WxHeaderMember& member: *member_list)
            {
                if (!IsFunctionKind(member.kind) || IsDestructorDeclaration(member))
                {
                    continue;
                }
                if (member.name != contract.name)
                {
                    continue;
                }
                CppFunction parsed_member;
                if (!ParseMemberSignature(member, parsed_member))
                {
                    continue;
                }
                if (parsed_member.params.size() != contract.param_types.size())
                {
                    continue;
                }
                bool types_match = true;
                for (size_t index_value = 0; index_value < contract.param_types.size();
                     ++index_value)
                {
                    const std::string type =
                        NormalizeTypeText(parsed_member.params[index_value].type);
                    if (type.empty())
                    {
                        continue;
                    }
                    if (type != contract.param_types[index_value])
                    {
                        types_match = false;
                        break;
                    }
                }
                if (!types_match)
                {
                    continue;
                }
                return parsed_member.is_pure ? OverrideState::still_pure :
                                               OverrideState::implemented;
            }
        }
        for (const std::string& base: header_class.bases)
        {
            const WxHeaderClass* const base_class = FindWxHeaderClass(index, base);
            if (base_class == nullptr)
            {
                continue;
            }
            const OverrideState state = FindOverrideState(index, *base_class, contract, depth + 1);
            if (state != OverrideState::unknown)
            {
                return state;
            }
        }
        return OverrideState::unknown;
    }

    // True when the class must not be instantiated: a pure virtual it declares, or one a base
    // declares for it, has no implementation at or below it. Reading the base chain without
    // checking for an override in between mis-reports every fully-overriding class as abstract
    // (that is why wxCHMHelpController and wxBestHelpController had no constructor export).
    [[nodiscard]] bool IsAbstractClass(const WxHeaderIndex& index,
                                       const WxHeaderClass& header_class)
    {
        std::vector<PureVirtualContract> contracts;
        std::set<std::string> visited;
        CollectPureVirtualContracts(index, header_class, contracts, visited, 0);
        for (const PureVirtualContract& contract: contracts)
        {
            if (FindOverrideState(index, header_class, contract, 0) != OverrideState::implemented)
            {
                return true;
            }
        }
        return false;
    }

    void BuildClassEmission(const std::string& class_name, const WxHeaderClass& header_class,
                            const WxHeaderIndex& index, const std::set<std::string>& model_classes,
                            const std::map<std::string, std::string>& model_parents,
                            const std::set<std::string>& model_exports,
                            const AnnotationTable& annotations, ClassEmission& emission)
    {
        std::string parent;
        const std::map<std::string, std::string>::const_iterator parent_iter =
            model_parents.find(class_name);
        if (parent_iter != model_parents.end())
        {
            parent = parent_iter->second;
        }
        if (parent.empty() && !header_class.bases.empty())
        {
            parent = header_class.bases.front();
        }

        std::string block =
            "// ---------------------------------------------------------------------------\n";
        block += std::format("// {} -- {}\n", class_name, header_class.header);
        block +=
            "// ---------------------------------------------------------------------------\n\n";
        block += parent.empty() ? std::format("TClassDef({})", class_name) :
                                  std::format("TClassDefExtend({}, {})", class_name, parent);

        // A class with a pure virtual member is abstract: `new Class()` cannot compile, so
        // its constructor exports are suppressed. The pure virtual is often inherited, not
        // declared in this block (wxStaticTextBase inherits the abstract contract), so the
        // check walks the base chain the index knows.
        const bool is_abstract = IsAbstractClass(index, header_class);

        std::vector<EmittedFunction> functions;
        bool has_constructor_export = false;
        bool emitted_constructor_export = false;
        bool declared_destructor = false;
        for (const WxHeaderMember& member: header_class.members)
        {
            if (member.kind != "ctor" || IsDestructorDeclaration(member) || is_abstract)
            {
                continue;
            }
            CppFunction parsed_ctor;
            if (!ParseMemberSignature(member, parsed_ctor) || !parsed_ctor.all_params_defaulted)
            {
                // A constructor that is not fully defaulted is exported as <Class>_Create.
                has_constructor_export = true;
            }
        }

        // Constructors first, then the root destructor, then the remaining declarations in
        // header order. `emit_default_ctor` is set only when an annotation asks for a
        // CreateDefault the header does not already provide.
        bool emit_default_ctor = false;
        bool has_default_ctor_export = false;
        int ctor_variant = 0;
        for (size_t position = 0; position < header_class.members.size(); ++position)
        {
            const WxHeaderMember& member = header_class.members[position];
            if (member.kind == "field")
            {
                emission.outcomes.push_back(MemberOutcome {
                    .member = member.name,
                    .kind = member.kind,
                    .status = "field",
                    .detail = "public data member; an accessor shape is a Phase 6 decision" });
                continue;
            }
            if (member.kind == "operator")
            {
                emission.outcomes.push_back(
                    MemberOutcome { .member = member.name,
                                    .kind = member.kind,
                                    .status = "operator",
                                    .detail = "needs a named equivalent (plan §6.0)" });
                continue;
            }
            if (!IsFunctionKind(member.kind))
            {
                continue;
            }
            ++emission.scan.total_members;

            const long ordinal = OverloadOrdinal(header_class.members, position, member.name);
            const Annotation* const annotation =
                FindAnnotation(annotations, class_name, member.name, ordinal);
            const bool is_dtor = IsDestructorDeclaration(member);

            if (is_dtor)
            {
                declared_destructor = true;
                // A destructor export belongs to the hierarchy root; a derived class inherits
                // it (plan §6.3).
                if (parent.empty() && !model_exports.contains(std::format("{}_Delete", class_name)))
                {
                    const std::string export_name = std::format("{}_Delete", class_name);
                    EmittedFunction function;
                    function.member = "Delete";
                    function.c_name = export_name;
                    function.declaration =
                        std::format("void {}(TSelf({}) pObject);", export_name, class_name);
                    function.definition = std::format(
                        "    EXPORT void {}({}* pObject)\n    {{\n        delete pObject;\n    }}",
                        export_name, class_name);
                    functions.push_back(std::move(function));
                }
                continue;
            }

            if (annotation != nullptr && !annotation->skip_reason.empty())
            {
                ++emission.scan.skipped;
                emission.outcomes.push_back(MemberOutcome { .member = member.name,
                                                            .kind = member.kind,
                                                            .status = "skipped",
                                                            .detail = annotation->skip_reason });
                continue;
            }

            if (is_abstract && member.kind == "ctor")
            {
                ++emission.scan.skipped;
                emission.outcomes.push_back(MemberOutcome { .member = member.name,
                                                            .kind = member.kind,
                                                            .status = "skipped",
                                                            .detail = "abstract-class" });
                continue;
            }

            CppFunction parsed;
            const bool parsed_ok = ParseMemberSignature(member, parsed);

            std::string suffix;
            if (annotation != nullptr && !annotation->overload_suffix.empty())
            {
                suffix = annotation->overload_suffix;
            }
            else
            {
                const bool ctor_collision = parsed_ok && !is_dtor && member.kind != "ctor" &&
                                            member.name == "Create" && has_constructor_export;
                if (parsed_ok)
                {
                    suffix = LookupOverloadSuffix(class_name, member.name, parsed.params,
                                                  ctor_collision);
                }
                // A member named Create collides with the constructor export of the same
                // class; the generic suffix is documented with the overload table above.
                if (suffix.empty() && ctor_collision)
                {
                    suffix = ordinal > 1 ? std::format("OnExisting{}", ordinal) : "OnExisting";
                }
            }

            std::string export_name;
            if (member.kind == "ctor" && !is_dtor)
            {
                // A constructor whose parameters all have defaults is the CreateDefault
                // export (plan §3); every other constructor variant keeps the Create name
                // with its variant number. A CreateDefault the header does not have can
                // still be requested through the annotation file.
                const bool all_defaulted = parsed_ok && parsed.all_params_defaulted;
                if (all_defaulted && suffix.empty())
                {
                    export_name = std::format("{}_CreateDefault", class_name);
                    has_default_ctor_export = true;
                }
                else
                {
                    ++ctor_variant;
                    if (suffix.empty() && ctor_variant > 1)
                    {
                        suffix = std::to_string(ctor_variant);
                    }
                    export_name = std::format("{}_Create{}", class_name, suffix);
                }
                if (!all_defaulted && annotation != nullptr && annotation->force_default_ctor)
                {
                    emit_default_ctor = true;
                }
            }
            else
            {
                if (suffix.empty() && ordinal > 1)
                {
                    suffix = std::to_string(ordinal);
                }
                export_name = std::format("{}_{}{}", class_name, member.name, suffix);
            }

            const bool build_skipped = model_exports.contains(export_name);
            if (build_skipped)
            {
                // A hand-written wrapper already publishes this symbol; emitting it again
                // would fail the link with a duplicate definition.
                emission.outcomes.push_back(MemberOutcome { .member = member.name,
                                                            .kind = member.kind,
                                                            .status = "skipped",
                                                            .detail = "hand-written export" });
                continue;
            }
            const FunctionBuild build =
                BuildFunction(class_name, member, member.kind == "ctor" && !is_dtor, export_name,
                              annotation, index, model_classes);
            if (!build.ok)
            {
                ++emission.scan.unrepresentable;
                emission.outcomes.push_back(MemberOutcome {
                    .member = member.name,
                    .kind = member.kind,
                    .status = "skipped",
                    .detail = build.skip_reason == "unparsed-declaration" ?
                                  std::format("unparsed-declaration: {}", member.declaration) :
                                  build.skip_reason });
                continue;
            }

            functions.push_back(build.function);
            if (member.kind == "ctor" && !is_dtor)
            {
                emitted_constructor_export = true;
            }
            ++emission.scan.emitted;
            if (annotation == nullptr)
            {
                ++emission.scan.unannotated;
                emission.outcomes.push_back(MemberOutcome {
                    .member = member.name,
                    .kind = member.kind,
                    .status = build.review.empty() ? "emit-defaults" : "needs-review",
                    .detail = build.review });
            }
            else
            {
                ++emission.scan.annotated;
                if (annotation->hook)
                {
                    emission.outcomes.push_back(
                        MemberOutcome { .member = member.name,
                                        .kind = member.kind,
                                        .status = "hook",
                                        .detail = "hook family is Phase 6.2; call wrapper only" });
                }
            }
        }

        if (emit_default_ctor && has_constructor_export && !has_default_ctor_export &&
            !model_exports.contains(std::format("{}_CreateDefault", class_name)))
        {
            const std::string export_name = std::format("{}_CreateDefault", class_name);
            EmittedFunction function;
            function.member = "CreateDefault";
            function.c_name = export_name;
            function.declaration = std::format("TClass({}) {}();", class_name, export_name);
            function.definition =
                std::format("    EXPORT {}* {}()\n    {{\n        return new {}();\n    }}",
                            class_name, export_name, class_name);
            functions.push_back(std::move(function));
            emitted_constructor_export = true;
        }

        // A caller that can allocate must be able to free. For a class with no base the
        // hierarchy-root rule above never fires -- it keys off a declared destructor, and these
        // classes declare none -- so the export is emitted here with a plain `delete`, exactly
        // as every modal dialog is disposed of (wxMessageDialog_Delete in
        // src/wx_messagedialog.cpp). A polymorphic delete is not at risk: no base means nothing
        // to slice through. A hand-written Delete suppresses this one through model_exports, or
        // the symbol would be defined twice.
        if (parent.empty() && emitted_constructor_export && !declared_destructor &&
            !model_exports.contains(std::format("{}_Delete", class_name)))
        {
            const std::string export_name = std::format("{}_Delete", class_name);
            EmittedFunction function;
            function.member = "Delete";
            function.c_name = export_name;
            function.declaration =
                std::format("void {}(TSelf({}) pObject);", export_name, class_name);
            function.definition = std::format(
                "    EXPORT void {}({}* pObject)\n    {{\n        delete pObject;\n    }}",
                export_name, class_name);
            functions.push_back(std::move(function));
        }

        std::string definitions;
        for (size_t index_value = 0; index_value < functions.size(); ++index_value)
        {
            // The class-def line is its own paragraph; every declaration after it starts on
            // a new line, and a blank line separates adjacent definitions.
            block += "\n";
            if (index_value != 0)
            {
                definitions += "\n";
            }
            block += functions[index_value].declaration;
            definitions += functions[index_value].definition;
        }
        emission.declaration_block = block;
        emission.definition_block = definitions;
    }

    // ---------------------------------------------------------------------
    // File assembly
    // ---------------------------------------------------------------------

    struct GeneratedTree
    {
        std::string classes_header;
        std::string constants_header;
        std::string classes_impl;
        std::string constants_impl;
    };

    // The generated constant companion: integer declarations in the public header (C99-clean;
    // a pointer-valued constant has no C spelling of wxString and is declared by the language
    // bindings), and every EXPORT body in the companion translation unit.

    [[nodiscard]] std::string BuildBanner(std::string_view title, const std::string& digest,
                                          size_t class_count)
    {
        std::string banner;
        banner += "// Code generated by kwxgen surface-gen -- DO NOT EDIT.\n";
        banner += std::format("// {}\n", title);
        banner += "//\n";
        banner +=
            "// Regenerate with the command documented in kwxgen/README.md (`surface-gen`).\n";
        banner += std::format("// Input digest: {}\n", digest);
        banner += std::format("// Classes: {} from the --classes file\n", class_count);
        banner += "\n";
        return banner;
    }

    // True when `child` is `parent` or lives below it. Both paths are canonicalized so a
    // relative --decl-out is classified the same way on every machine.
    [[nodiscard]] bool IsPathInside(const fs::path& child, const fs::path& parent)
    {
        std::error_code error_code;
        const fs::path canonical_child = fs::weakly_canonical(child, error_code);
        error_code.clear();
        const fs::path canonical_parent = fs::weakly_canonical(parent, error_code);
        const fs::path relative_path = canonical_child.lexically_relative(canonical_parent);
        if (relative_path.empty())
        {
            return false;
        }
        return *relative_path.begin() != "..";
    }

    [[nodiscard]] std::string Percentage(size_t part, size_t total)
    {
        if (total == 0)
        {
            return "0.00";
        }
        std::ostringstream percentage;
        percentage.imbue(std::locale::classic());
        std::ignore = percentage.setf(std::ios::fixed);
        percentage.precision(2);
        percentage << (static_cast<double>(part) * 100.0) / static_cast<double>(total);
        return percentage.str();
    }

    // Split `Member#3` into its name and ordinal. A plain name yields ordinal 0.
    void SplitAnnotationMember(const std::string& member, std::string& name, long& ordinal)
    {
        ordinal = 0;
        const size_t hash = member.find('#');
        if (hash == std::string::npos)
        {
            name = member;
            return;
        }
        name = member.substr(0, hash);
        const std::string ordinal_text = member.substr(hash + 1);
        long parsed = 0;
        for (const char character: ordinal_text)
        {
            if (std::isdigit(static_cast<unsigned char>(character)) == 0)
            {
                return;
            }
            parsed = (parsed * 10) + (character - '0');
        }
        ordinal = parsed;
    }

    // ---------------------------------------------------------------------
    // Constant exports (plan Phase 4)
    // ---------------------------------------------------------------------
    //
    // Every integer and string enumerator the wx headers declare becomes one EXPORT body,
    // plus the object-like macros named in the committed `src/kwx_constant_macros.txt`
    // (samples use several of them as values -- wxSB_SUNKEN, wxSTC_LEX_CPP). Class-scoped
    // enumerators are exported as `expwxCLASS_VALUE`; a global enumerator keeps the existing
    // "drop the wx prefix" convention (`wxACCEL_ALT` -> `expwxACCEL_ALT`). The companion is
    // read back by `ParseDefs`, so the model, every emitter and the generated constant table
    // see one export set. `--check` covers it like the class files.

    constexpr std::string_view GEN_DEFS_HEADER = "kwx_defs_gen.h";
    constexpr std::string_view GEN_DEFS_IMPL = "kwx_defs_gen.cpp";
    constexpr std::string_view MACRO_LIST = "src/kwx_constant_macros.txt";

    struct ConstantExport
    {
        std::string export_name;
        std::string expression;
        std::string header;
        bool is_string = false;
        // A macro defined in a configuration branch is exported unconditionally with a
        // `#if defined(NAME)` value-or-default body, which is the repository's existing
        // convention for feature-gated values (src/kwx_defs.cpp, wxWEBVIEW_*).
        bool guarded = false;
    };

    struct ConstantScan
    {
        size_t enumerator_candidates = 0;
        size_t class_enumerators = 0;
        size_t conditional_classes = 0;
        size_t macro_candidates = 0;
        size_t emitted = 0;
        size_t skipped_existing = 0;
        size_t skipped_excluded = 0;
        size_t skipped_header = 0;
        size_t unresolved_macros = 0;
    };

    struct ConstantEmission
    {
        std::string header_declarations;
        std::string implementations;
        std::string includes;
        ConstantScan scan;
    };

    // A global enumerator is exported only when its name follows the wxWidgets convention
    // `wx` + an upper-case identifier; a lower-case tail is a class name the scanner matched
    // (wxGCDC) or a project-local macro, never a value table entry.
    [[nodiscard]] bool IsUpperWxIdentifier(std::string_view name)
    {
        if (name.size() < 5 || !name.starts_with("wx") ||
            std::isupper(static_cast<unsigned char>(name[2])) == 0)
        {
            return false;
        }
        for (const char character: name.substr(3))
        {
            if (std::isupper(static_cast<unsigned char>(character)) == 0 &&
                std::isdigit(static_cast<unsigned char>(character)) == 0 && character != '_')
            {
                return false;
            }
        }
        return true;
    }

    [[nodiscard]] std::string StripWxPrefix(std::string_view name)
    {
        return name.starts_with("wx") ? std::string(name.substr(2)) : std::string(name);
    }

    // Headers whose values `kwx_wrapper.h` does not already pull in. Including a header from
    // the index directly is unsafe: private headers are not self-contained and the
    // generic/platform variants redeclare classes the canonical header already defines. The
    // extra set is therefore explicit and short.
    constexpr std::string_view EXTRA_INCLUDES[] = {
        "wx/generic/splash.h",
        "wx/stc/stc.h",
    };

    // A generic-implementation header redeclares the class its canonical header already
    // defines on this platform (`wx/generic/bmpcbox.h` vs `wx/msw/bmpcbox.h`), so only the
    // two that carry values no canonical header exposes are included.
    [[nodiscard]] bool IsIncludableValueHeader(std::string_view header)
    {
        if (!header.contains("/generic/"))
        {
            return true;
        }
        return header == "wx/generic/splash.h";
    }

    // `wx/generic/grid.h` is imported by `wx/grid.h`, so its values (wxGRID_VALUE_*) are
    // visible without a second include, while a direct include would be redundant.
    [[nodiscard]] bool IsReferenceableHeader(std::string_view header)
    {
        return IsIncludableValueHeader(header) || header == "wx/generic/grid.h";
    }

    // A value declared only in a platform-implementation or private header is not exported:
    // referencing it would break every other platform, and the index deliberately keeps the
    // canonical declaration as the surface. No demanded constant lives in one.
    [[nodiscard]] bool IsExportableHeader(std::string_view header)
    {
        if (header.empty())
        {
            return false;
        }
        // Build-configuration headers. Their macros describe how wxWidgets was compiled
        // (`wxUSE_*`), which plan §3 lists as `non-portable`, and including one redefines the
        // macros after setup.h and warns on every build.
        if (header == "wx/setup.h" || header == "wx/setup_inc.h" || header == "wx/chkconf.h" ||
            header.ends_with("/setup.h") || header.ends_with("/chkconf.h"))
        {
            return false;
        }
        static constexpr std::string_view PRIVATE_HEADERS[] = {
            "wx/fmappriv.h", "wx/private/", "wx/msw/", "wx/gtk/", "wx/osx/",   "wx/qt/",
            "wx/univ/",      "wx/motif/",   "wx/dfb/", "wx/x11/", "wx/cocoa/",
        };
        for (const std::string_view prefix: PRIVATE_HEADERS)
        {
            if (header.starts_with(prefix))
            {
                return false;
            }
        }
        return !header.contains("/private/");
    }

    [[nodiscard]] bool IsIdentifierChar(char character)
    {
        return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_';
    }

    // True when every occurrence of `identifier` in `header_text` sits inside a preprocessor
    // conditional branch. A platform alternative inside one `enum` (`#ifdef __WXMAC__`) is
    // therefore skipped while the unconditional members of that enum are kept.
    [[nodiscard]] bool IsValueConditional(const std::string& header_text,
                                          const std::string& identifier)
    {
        bool found = false;
        size_t position = 0;
        while ((position = header_text.find(identifier, position)) != std::string::npos)
        {
            const bool left_boundary =
                position == 0 || !IsIdentifierChar(header_text[position - 1]);
            const size_t after = position + identifier.size();
            const bool right_boundary =
                after >= header_text.size() || !IsIdentifierChar(header_text[after]);
            if (left_boundary && right_boundary)
            {
                found = true;
                if (!IsWxHeaderOffsetConditional(header_text, position))
                {
                    return false;
                }
            }
            position = after;
        }
        // Not found at all, or found only inside a conditional: nothing portable to emit.
        std::ignore = found;
        return true;
    }

    [[nodiscard]] std::string TrimBoth(std::string_view text)
    {
        const size_t first = text.find_first_not_of(" \t\r\n");
        if (first == std::string_view::npos)
        {
            return {};
        }
        return TrimRight(text.substr(first));
    }

    // `include/gen/kwx_exclusions.tsv`: `class<TAB>member<TAB>reason<TAB>note`. Only the
    // symbol column matters here; the reason vocabulary and non-empty notes are enforced by
    // the exclusion policy check.
    void LoadExcludedSymbols(const fs::path& exclusions_path, std::set<std::string>& symbols)
    {
        std::string text;
        if (!ReadFileText(exclusions_path, text))
        {
            return;
        }
        std::istringstream lines(text);
        std::string line;
        while (std::getline(lines, line))
        {
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }
            const size_t first_tab = line.find('\t');
            if (line.empty() || line.starts_with('#'))
            {
                continue;
            }
            if (first_tab == std::string::npos)
            {
                continue;
            }
            const size_t second_tab = line.find('\t', first_tab + 1);
            if (second_tab == std::string::npos)
            {
                continue;
            }
            const std::string symbol = line.substr(first_tab + 1, second_tab - first_tab - 1);
            if (!symbol.empty())
            {
                symbols.insert(symbol);
            }
        }
    }

    // Export names already hand-declared in `include/kwx_constants.h`. They must not be
    // emitted twice, and they are the constants `src/kwx_defs.cpp` implements.
    void LoadDeclaredConstantExports(const fs::path& header_path, std::set<std::string>& names)
    {
        std::string text;
        if (!ReadFileText(header_path, text))
        {
            return;
        }
        constexpr std::string_view MARKER = "WXFFI_EXPORT(";
        size_t position = text.find(MARKER);
        while (position != std::string::npos)
        {
            const size_t comma = text.find(',', position + MARKER.size());
            if (comma == std::string::npos)
            {
                break;
            }
            size_t scan = comma + 1;
            while (scan < text.size() && (text[scan] == ' ' || text[scan] == '\t'))
            {
                ++scan;
            }
            const size_t name_begin = scan;
            while (scan < text.size() &&
                   (std::isalnum(static_cast<unsigned char>(text[scan])) != 0 || text[scan] == '_'))
            {
                ++scan;
            }
            if (scan > name_begin)
            {
                names.insert(text.substr(name_begin, scan - name_begin));
            }
            position = text.find(MARKER, scan);
        }
    }

    // Every identifier a header under `root` names immediately before a '('. Comments are not
    // stripped: a false positive here only means "do not re-emit a symbol that already exists",
    // and the model supplies the authoritative name list this is intersected with.
    void CollectDeclaredNames(const fs::path& root, std::set<std::string>& names)
    {
        std::error_code walk_error;
        for (const fs::directory_entry& entry: fs::recursive_directory_iterator(
                 root, fs::directory_options::skip_permission_denied, walk_error))
        {
            if (walk_error)
            {
                break;
            }
            if (!entry.is_regular_file() || entry.path().extension() != ".h")
            {
                continue;
            }
            std::string text;
            if (!ReadFileText(entry.path(), text))
            {
                continue;
            }
            size_t position = 0;
            while (position < text.size())
            {
                if (!IsIdentifierChar(text[position]) ||
                    std::isdigit(static_cast<unsigned char>(text[position])) != 0)
                {
                    ++position;
                    continue;
                }
                const size_t begin = position;
                while (position < text.size() && IsIdentifierChar(text[position]))
                {
                    ++position;
                }
                size_t after = position;
                while (after < text.size() &&
                       std::isspace(static_cast<unsigned char>(text[after])) != 0)
                {
                    ++after;
                }
                if (after < text.size() && text[after] == '(')
                {
                    names.insert(text.substr(begin, position - begin));
                }
            }
        }
    }

    [[nodiscard]] bool ReadMacroList(const fs::path& path, std::vector<std::string>& names)
    {
        std::string text;
        if (!ReadFileText(path, text))
        {
            return false;
        }
        std::istringstream lines(text);
        std::string line;
        while (std::getline(lines, line))
        {
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }
            if (line.empty() || line.starts_with('#'))
            {
                continue;
            }
            names.push_back(line);
        }
        std::ranges::sort(names);
        names.erase(std::unique(names.begin(), names.end()), names.end());
        return true;
    }

    struct MacroDefinition
    {
        bool found = false;
        bool function_like = false;
        bool is_string = false;
        bool ambiguous = false;  // defined more than once: the value is configuration-dependent
        std::string body;
    };

    [[nodiscard]] MacroDefinition FindMacroDefinition(const fs::path& wx_root,
                                                      const std::string& relative_header,
                                                      const std::string& name)
    {
        MacroDefinition definition;
        std::string text;
        if (!ReadFileText(wx_root / relative_header, text))
        {
            return definition;
        }
        std::istringstream lines(text);
        std::string line;
        while (std::getline(lines, line))
        {
            const size_t define_pos = line.find("#define");
            if (define_pos == std::string::npos)
            {
                continue;
            }
            size_t scan = define_pos + 7;
            while (scan < line.size() && (line[scan] == ' ' || line[scan] == '\t'))
            {
                ++scan;
            }
            const size_t name_begin = scan;
            while (scan < line.size() &&
                   (std::isalnum(static_cast<unsigned char>(line[scan])) != 0 || line[scan] == '_'))
            {
                ++scan;
            }
            if (line.substr(name_begin, scan - name_begin) != name)
            {
                continue;
            }
            if (definition.found)
            {
                // A second definition means at least one preprocessor branch changes the
                // value. Exporting the first branch would publish a wrong constant, so the
                // generator refuses and the symbol belongs in the exclusion ledger.
                definition.ambiguous = true;
                return definition;
            }
            definition.found = true;
            definition.function_like = scan < line.size() && line[scan] == '(';
            std::string body = scan < line.size() ? line.substr(scan) : std::string();
            while (!body.empty() && body.back() == '\\')
            {
                body.pop_back();
                std::string continuation;
                if (!std::getline(lines, continuation))
                {
                    break;
                }
                body += ' ';
                body += continuation;
            }
            const size_t comment = body.find("//");
            if (comment != std::string::npos)
            {
                body = body.substr(0, comment);
            }
            definition.body = TrimBoth(body);
            const std::string_view view(definition.body);
            definition.is_string = view.starts_with("wxT(\"") || view.starts_with("wxS(\"") ||
                                   view.starts_with("_T(\"") || view.starts_with("L\"") ||
                                   view.starts_with("\"");
            return definition;
        }
        return definition;
    }

    [[nodiscard]] ConstantEmission
        BuildConstantExports(const WxHeaderIndex& header_index,
                             const std::set<std::string>& model_classes,
                             const std::set<std::string>& existing_exports,
                             const fs::path& headers_dir, const fs::path& macro_list_path)
    {
        ConstantEmission emission;
        std::set<std::string> excluded_symbols;
        LoadExcludedSymbols(headers_dir / "gen" / "kwx_exclusions.tsv", excluded_symbols);

        std::map<std::string, ConstantExport> exports;
        std::set<std::string> used_headers;
        std::map<std::string, std::string> header_texts;

        const auto is_conditional =
            [&header_texts, &header_index](const std::string& symbol, const std::string& header)
        {
            std::string& text = header_texts[header];
            if (text.empty() && !header.empty())
            {
                std::string loaded;
                if (ReadFileText(fs::path(header_index.root) / header, loaded))
                {
                    text = std::move(loaded);
                }
            }
            return IsValueConditional(text, symbol);
        };

        const auto consider = [&](const std::string& symbol, const std::string& export_name,
                                  const std::string& expression, const std::string& header,
                                  bool is_string, bool guarded = false)
        {
            if (export_name.empty() || expression.empty())
            {
                return;
            }
            if (existing_exports.contains(export_name))
            {
                ++emission.scan.skipped_existing;
                return;
            }
            // A guarded macro does not include or name the declaring header: its body is
            // compiled only where the macro itself is defined, so a platform-implementation
            // header is fine.
            if (!guarded && (!IsExportableHeader(header) || !IsReferenceableHeader(header)))
            {
                ++emission.scan.skipped_header;
                return;
            }
            if (excluded_symbols.contains(symbol) || excluded_symbols.contains(export_name) ||
                excluded_symbols.contains(StripWxPrefix(symbol)))
            {
                ++emission.scan.skipped_excluded;
                return;
            }
            if (exports.contains(export_name))
            {
                return;
            }
            ConstantExport constant;
            constant.export_name = export_name;
            constant.expression = expression;
            constant.header = header;
            constant.is_string = is_string;
            constant.guarded = guarded;
            exports.emplace(export_name, std::move(constant));
        };

        // File-scope enumerators, in header-index order (which is stable).
        for (const auto& [name, enumerator]: header_index.enumerators)
        {
            if (!enumerator.declaring_class.empty() || !IsUpperWxIdentifier(name) ||
                enumerator.conditional || name.starts_with("wxEVT_"))
            {
                continue;
            }
            if (is_conditional(name, enumerator.header))
            {
                ++emission.scan.skipped_header;
                continue;
            }
            ++emission.scan.enumerator_candidates;
            consider(name, "expwx" + StripWxPrefix(name), name, enumerator.header, false);
        }

        // Class-scoped enumerators of every class the model wraps.
        for (const std::string& class_name: model_classes)
        {
            const WxHeaderClass* const header_class = FindWxHeaderClass(header_index, class_name);
            if (header_class == nullptr)
            {
                continue;
            }
            emission.scan.class_enumerators += header_class->enumerators.size();
            if (header_class->conditional)
            {
                ++emission.scan.conditional_classes;
                continue;
            }
            for (const std::string& value: header_class->enumerators)
            {
                if (value.empty() || std::isalpha(static_cast<unsigned char>(value[0])) == 0)
                {
                    continue;
                }
                if (is_conditional(value, header_class->header))
                {
                    ++emission.scan.skipped_header;
                    continue;
                }
                ++emission.scan.enumerator_candidates;
                consider(header_class->name + "::" + value,
                         "expwx" + StripWxPrefix(header_class->name) + "_" + value,
                         header_class->name + "::" + value, header_class->header, false);
            }
        }

        // Object-like macros the samples use as values (committed list). A listed name that
        // the headers do not define, or that expands to nothing or to a function-like body,
        // is counted and left for the exclusion ledger.
        std::vector<std::string> macro_names;
        if (!ReadMacroList(macro_list_path, macro_names))
        {
            std::println(stderr, "Error: cannot read the constant macro list '{}'",
                         ToForwardSlashPath(macro_list_path));
        }
        for (const std::string& name: macro_names)
        {
            const std::map<std::string, std::string>::const_iterator found =
                header_index.macros.find(name);
            if (found == header_index.macros.end())
            {
                // The committed list is curated, so a name the source tree does not spell can
                // still be a macro from a generated `setup.h`. The guarded body compiles only
                // where the macro exists, so exporting it is safe.
                ++emission.scan.macro_candidates;
                consider(name, "expwx" + StripWxPrefix(name), name, std::string(), false, true);
                continue;
            }
            ++emission.scan.macro_candidates;
            const MacroDefinition definition =
                FindMacroDefinition(fs::path(header_index.root), found->second, name);
            if (!definition.found || definition.function_like || definition.body.empty() ||
                definition.body == "\\")
            {
                ++emission.scan.unresolved_macros;
                continue;
            }
            // A macro defined in more than one branch has a configuration-dependent value; the
            // guarded body reads the macro itself, so it does not need the literal body.
            const bool guarded = definition.ambiguous || is_conditional(name, found->second) ||
                                 !IsExportableHeader(found->second) ||
                                 !IsReferenceableHeader(found->second);
            consider(name, "expwx" + StripWxPrefix(name), name, found->second,
                     definition.is_string && !definition.ambiguous, guarded);
        }

        bool first = true;
        for (const auto& [export_name, constant]: exports)
        {
            std::ignore = export_name;
            // A value from a build-config, private or platform header is exported with a
            // guarded body, so its header is never included: `#include <wx/setup_inc.h>`
            // redefines wxUSE_* after setup.h and warns on every build.
            if (IsIncludableValueHeader(constant.header) && IsExportableHeader(constant.header))
            {
                used_headers.insert(constant.header);
            }
            if (!constant.is_string)
            {
                emission.header_declarations +=
                    std::format("WXFFI_EXPORT(int, {})();\n", constant.export_name);
            }
            if (!first)
            {
                emission.implementations += '\n';
            }
            first = false;
            // A guarded (configuration-dependent) macro keeps ONE function definition and
            // guards only the returned value, so the parser sees exactly one ConstantDecl and
            // the exported surface is identical on every platform (the repository convention
            // in src/kwx_defs.cpp for the wxWEBVIEW_* family).
            if (constant.guarded && constant.is_string)
            {
                emission.implementations += std::format(
                    "    EXPORT wxString* {}()\n    {{\n#if defined({})\n        return new "
                    "wxString({});\n#else\n        return new wxString();\n#endif\n    }}",
                    constant.export_name, constant.expression, constant.expression);
            }
            else if (constant.guarded)
            {
                emission.implementations += std::format(
                    "    EXPORT int {}()\n    {{\n#if defined({})\n        return (int) ({});\n"
                    "#else\n        return 0;\n#endif\n    }}",
                    constant.export_name, constant.expression, constant.expression);
            }
            else if (constant.is_string)
            {
                emission.implementations += std::format(
                    "    EXPORT wxString* {}()\n    {{\n        return new wxString({});\n    }}",
                    constant.export_name, constant.expression);
            }
            else
            {
                emission.implementations +=
                    std::format("    EXPORT int {}()\n    {{\n        return (int) ({});\n    }}",
                                constant.export_name, constant.expression);
            }
        }
        emission.scan.emitted = exports.size();

        for (const std::string_view header: EXTRA_INCLUDES)
        {
            used_headers.insert(std::string(header));
        }
        for (const std::string& header: used_headers)
        {
            emission.includes += std::format("#include <{}>\n", header);
        }
        return emission;
    }

}  // namespace

int RunSurfaceGen(const SurfaceGenOptions& options)
{
    if (options.headers_dir.empty() || options.defs_file.empty())
    {
        std::println(stderr, "Error: 'surface-gen' requires --headers and --defs");
        return 1;
    }
    if (options.classes.empty())
    {
        std::println(stderr, "Error: 'surface-gen' requires --classes");
        return 1;
    }
    if (options.annotations.empty())
    {
        std::println(stderr, "Error: 'surface-gen' requires --annotations");
        return 1;
    }
    if (options.decl_out.empty() || options.impl_out.empty())
    {
        std::println(stderr, "Error: 'surface-gen' requires --decl-out and --impl-out");
        return 1;
    }

    std::string wx_error;
    const std::string wx_root = ResolveWxHeadersRoot(options.wx_headers, wx_error);
    if (wx_root.empty())
    {
        std::println(stderr, "Error: {}", wx_error);
        return 1;
    }
    std::println(stderr, "wxWidgets headers: {}", wx_root);
    const WxHeaderIndex& header_index = GetWxHeaderIndex(wx_root);
    std::println(stderr, "  index: {:L} classes", header_index.classes.size());

    std::vector<std::string> class_names;
    if (!ReadNameList(options.classes, class_names))
    {
        std::println(stderr, "Error: cannot read classes file '{}'", options.classes);
        return 1;
    }
    std::ranges::sort(class_names);
    class_names.erase(std::unique(class_names.begin(), class_names.end()), class_names.end());

    AnnotationTable annotations;
    std::vector<std::string> annotation_errors;
    if (!LoadAnnotations(options.annotations, annotations, annotation_errors))
    {
        for (const std::string& error: annotation_errors)
        {
            std::println(stderr, "Error: {}", error);
        }
        return 1;
    }
    if (!annotation_errors.empty())
    {
        for (const std::string& error: annotation_errors)
        {
            std::println(stderr, "Error: {}", error);
        }
        std::println(stderr, "surface-gen: {} annotation error(s)", annotation_errors.size());
        return 1;
    }
    std::println(stderr, "  annotations: {:L} rows from {}", annotations.size(),
                 options.annotations);

    std::println(stderr, "Parsing model...");
    const ParsedFFI model =
        LoadFfiModel(fs::path(options.headers_dir), fs::path(options.defs_file));

    std::set<std::string> model_classes;
    std::map<std::string, std::string> model_parents;
    for (const ClassInfo& class_info: model.classes)
    {
        model_classes.insert(class_info.name);
        if (!class_info.parent.empty())
        {
            model_parents[class_info.name] = class_info.parent;
        }
    }

    // One class block per class: a generated block inside the public include tree must never
    // restate a class the model already declares, because the parser merges the two blocks and
    // the C++ compiler then sees conflicting declarations. Writing outside that tree is the
    // review-only pilot mode and is reported per class.
    //
    // The model is parsed from the same include tree, so on the second run it already
    // contains every class this command generated on the first one. Those are ours, not
    // hand-written: read the block names back out of the declaration file and do not count
    // them as duplicates.
    std::set<std::string> previously_generated;
    {
        std::string previous_output;
        if (ReadFileText(fs::path(options.decl_out) / GEN_CLASSES_HEADER, previous_output))
        {
            constexpr std::string_view EXTEND = "TClassDefExtend(";
            constexpr std::string_view PLAIN = "TClassDef(";
            size_t position = 0;
            while ((position = previous_output.find("TClassDef", position)) != std::string::npos)
            {
                const bool is_extend =
                    previous_output.compare(position, EXTEND.size(), EXTEND) == 0;
                const size_t name_begin = position + (is_extend ? EXTEND.size() : PLAIN.size());
                if (previous_output.compare(position, is_extend ? EXTEND.size() : PLAIN.size(),
                                            is_extend ? EXTEND : PLAIN) != 0)
                {
                    ++position;
                    continue;
                }
                size_t name_end = name_begin;
                while (name_end < previous_output.size() &&
                       IsIdentifierChar(previous_output[name_end]))
                {
                    ++name_end;
                }
                if (name_end > name_begin)
                {
                    previously_generated.insert(
                        previous_output.substr(name_begin, name_end - name_begin));
                }
                position = name_end;
            }
        }
    }

    const bool output_inside_include_tree = IsPathInside(options.decl_out, options.headers_dir) ||
                                            IsPathInside(options.impl_out, options.headers_dir);
    bool duplicate_class = false;
    for (const std::string& class_name: class_names)
    {
        if (!model_classes.contains(class_name) || previously_generated.contains(class_name))
        {
            continue;
        }
        if (output_inside_include_tree)
        {
            std::println(stderr,
                         "Error: surface-gen would declare '{}' twice -- the model in {} already "
                         "declares it. Remove that hand-written block in the same change, or "
                         "write to a directory outside the include tree.",
                         class_name, options.headers_dir);
            duplicate_class = true;
        }
        else
        {
            std::println(stderr,
                         "  shadow: {} is already declared by the model; this output is "
                         "review-only",
                         class_name);
        }
    }
    if (duplicate_class)
    {
        return 1;
    }

    // Export names the hand-written headers declare. `surface-gen` never re-emits one: a
    // hand-written wrapper is authoritative (the same rule the constant exports follow), and a
    // second body is a duplicate-symbol link failure. This is how a class that gains a
    // constructor export here stays clear of the hand-written factory that already existed in
    // include/kwx_*_extra.h. Only identifiers the tree actually declares count, so a class the
    // model knows from `include/gen` alone does not suppress its own generated export.
    std::map<std::string, std::set<std::string>> model_exports;
    {
        // A name is hand-written when a header declares it and the generated directory does
        // not. Subtracting the generated names is what makes the decision idempotent: the
        // generated file is itself parsed by the model on the next run, so without the
        // subtraction every emitted export would look pre-existing and the second run would
        // emit nothing at all.
        std::set<std::string> declared;
        std::set<std::string> generated_names;
        CollectDeclaredNames(fs::path(options.headers_dir), declared);
        CollectDeclaredNames(fs::path(options.headers_dir) / "gen", generated_names);
        for (const ClassInfo& class_info: model.classes)
        {
            for (const FunctionDecl& method: class_info.methods)
            {
                const std::string export_name =
                    method.c_func_name.empty() ?
                        std::format("{}_{}", class_info.name, method.method_name) :
                        method.c_func_name;
                if (declared.contains(export_name) && !generated_names.contains(export_name))
                {
                    model_exports[class_info.name].insert(export_name);
                }
            }
        }
    }

    // Every annotation row must name something this run can see. A typo would otherwise
    // silently drop an ownership decision.
    for (const auto& [key, annotation]: annotations)
    {
        std::ignore = annotation;
        const std::string& class_name = key.first;
        if (class_name != "*" && std::ranges::find(class_names, class_name) == class_names.end())
        {
            std::println(stderr, "  annotation-out-of-scope: {}.{}", class_name, key.second);
            continue;
        }
        if (class_name == "*")
        {
            continue;
        }
        const WxHeaderClass* const header_class = FindWxHeaderClass(header_index, class_name);
        if (header_class == nullptr)
        {
            continue;
        }
        std::string member_name;
        long ordinal = 0;
        SplitAnnotationMember(key.second, member_name, ordinal);
        std::ignore = ordinal;
        if (member_name == "*")
        {
            continue;
        }
        const bool found = std::ranges::any_of(header_class->members,
                                               [&member_name](const WxHeaderMember& member)
                                               {
                                                   return member.name == member_name;
                                               });
        if (!found)
        {
            std::println(stderr, "Error: {}: annotation names unknown member '{}.{}'",
                         options.annotations, class_name, key.second);
            duplicate_class = true;
        }
    }
    if (duplicate_class)
    {
        return 1;
    }

    std::string classes_body;
    std::string impl_body;
    std::set<std::string> impl_headers;
    ClassScan total_scan;
    for (const std::string& class_name: class_names)
    {
        const WxHeaderClass* const header_class = FindWxHeaderClass(header_index, class_name);
        if (header_class == nullptr)
        {
            std::println(stderr, "Error: no wxWidgets header declares '{}'", class_name);
            return 1;
        }

        ClassEmission emission;
        std::set<std::string> class_model_exports;
        const std::map<std::string, std::set<std::string>>::const_iterator exports_iter =
            model_exports.find(class_name);
        if (exports_iter != model_exports.end())
        {
            class_model_exports = exports_iter->second;
        }
        BuildClassEmission(class_name, *header_class, header_index, model_classes, model_parents,
                           class_model_exports, annotations, emission);

        // A class whose members were all skipped contributes no body, so its header is not
        // pulled into the generated translation unit: several wx headers (wx/msw/mfc.h,
        // the unix GL canvas header) cannot be included on this platform at all.
        if (emission.scan.emitted != 0)
        {
            impl_headers.insert(header_class->header);
        }

        if (!classes_body.empty())
        {
            classes_body += "\n\n";
            impl_body += "\n\n";
        }
        classes_body += emission.declaration_block;
        impl_body += emission.definition_block;

        total_scan.total_members += emission.scan.total_members;
        total_scan.emitted += emission.scan.emitted;
        total_scan.unannotated += emission.scan.unannotated;
        total_scan.annotated += emission.scan.annotated;
        total_scan.skipped += emission.scan.skipped;
        total_scan.unrepresentable += emission.scan.unrepresentable;

        std::println("class\t{}\tmembers={}\temitted={}\tunannotated={}\tannotated={}\tskipped="
                     "{}\tunrepresentable={}",
                     class_name, emission.scan.total_members, emission.scan.emitted,
                     emission.scan.unannotated, emission.scan.annotated, emission.scan.skipped,
                     emission.scan.unrepresentable);

        for (const MemberOutcome& outcome: emission.outcomes)
        {
            std::println("needs-annotation\t{}\t{}\t{}\t{}\t{}", class_name, outcome.member,
                         outcome.kind, outcome.status, outcome.detail);
        }
    }

    std::set<std::string> existing_constant_exports;
    for (const ConstantDecl& constant: ParseDefsFile(options.defs_file))
    {
        existing_constant_exports.insert(constant.export_name);
    }
    LoadDeclaredConstantExports(fs::path(options.headers_dir) / "kwx_constants.h",
                                existing_constant_exports);

    const fs::path exclusions_path = fs::path(options.headers_dir) / "gen" / "kwx_exclusions.tsv";
    const fs::path macro_list_path = fs::path(MACRO_LIST);
    const ConstantEmission constant_emission =
        BuildConstantExports(header_index, model_classes, existing_constant_exports,
                             fs::path(options.headers_dir), macro_list_path);

    const std::string digest =
        ComputeInputDigest(DigestInputs { .wx_root = wx_root,
                                          .classes_path = options.classes,
                                          .annotations_path = options.annotations,
                                          .exclusions_path = exclusions_path.generic_string(),
                                          .macro_list_path = macro_list_path.generic_string() },
                           class_names);

    GeneratedTree tree;
    tree.classes_header =
        BuildBanner("Generated class blocks and declarations.", digest, class_names.size());
    tree.classes_header += "#pragma once\n";
    if (!classes_body.empty())
    {
        tree.classes_header += "\n" + classes_body + "\n";
    }

    tree.constants_header =
        BuildBanner("Generated constant declarations (plan Phase 4: every enumerator).", digest,
                    class_names.size());
    tree.constants_header += "#pragma once\n\n";
    tree.constants_header += "#include \"kwx_def.h\"\n\n";
    tree.constants_header +=
        "// Integer-valued constants. Pointer-valued (string) constants are declared by the\n";
    tree.constants_header += "// generated language bindings: C has no wxString type.\n";
    if (!constant_emission.header_declarations.empty())
    {
        tree.constants_header += "\n";
        tree.constants_header += constant_emission.header_declarations;
        tree.constants_header += "\n";
    }

    tree.classes_impl = BuildBanner("Generated EXPORT bodies for the class declarations.", digest,
                                    class_names.size());
    tree.classes_impl += "#include \"kwx_wrapper.h\"\n";
    // Class headers the wrapper set does not pull in. Emitted only for a class that has at
    // least one body; deterministic order so `--check` is stable.
    for (const std::string& header: impl_headers)
    {
        tree.classes_impl += std::format("#include <{}>\n", header);
    }
    tree.classes_impl += "\n";
    tree.classes_impl += "extern \"C\"\n{\n";
    tree.classes_impl += impl_body;
    tree.classes_impl += "\n}\n";

    tree.constants_impl = BuildBanner(
        "Generated EXPORT bodies for constants: every enumerator plus the committed macro list.",
        digest, class_names.size());
    tree.constants_impl += "#include \"kwx_wrapper.h\"\n\n";
    tree.constants_impl += constant_emission.includes;
    tree.constants_impl += "\nextern \"C\"\n{\n";
    tree.constants_impl += constant_emission.implementations;
    tree.constants_impl += "\n}\n";

    const std::vector<std::pair<fs::path, const std::string*>> outputs {
        { fs::path(options.decl_out) / GEN_CLASSES_HEADER, &tree.classes_header },
        { fs::path(options.decl_out) / GEN_DEFS_HEADER, &tree.constants_header },
        { fs::path(options.impl_out) / GEN_CLASSES_IMPL, &tree.classes_impl },
        { fs::path(options.impl_out) / GEN_DEFS_IMPL, &tree.constants_impl },
    };

    if (options.check)
    {
        bool stale = false;
        for (const auto& [path, expected]: outputs)
        {
            std::string actual;
            if (!ReadFileText(path, actual))
            {
                std::println(stderr, "surface-gen: missing: {}", ToForwardSlashPath(path));
                stale = true;
                continue;
            }
            if (actual != *expected)
            {
                std::println(stderr, "surface-gen: stale: {}", ToForwardSlashPath(path));
                stale = true;
            }
        }
        if (stale)
        {
            std::println(stderr,
                         "surface-gen: FAILED -- the generated surface is stale; regenerate with "
                         "the command in kwxgen/README.md");
            return 1;
        }
        std::println("surface-gen: current ({:L} classes, input digest {})", class_names.size(),
                     digest);
        return 0;
    }

    std::error_code directory_error;
    std::ignore = fs::create_directories(options.decl_out, directory_error);
    std::ignore = fs::create_directories(options.impl_out, directory_error);

    for (const auto& [path, expected]: outputs)
    {
        ConditionalFileWriter writer(path);
        writer << *expected;
        const bool written = writer.Flush();
        std::println(stderr, "  {} {}", written ? "wrote   " : "unchanged",
                     ToForwardSlashPath(path));
    }

    std::println(
        "surface-gen: constants: {} candidates ({} enumerators, {} macros), {} "
        "emitted, {} already hand-declared, {} excluded, {} unresolved macros; class "
        "enumerators {} in {} conditional classes",
        constant_emission.scan.enumerator_candidates + constant_emission.scan.macro_candidates,
        constant_emission.scan.enumerator_candidates, constant_emission.scan.macro_candidates,
        constant_emission.scan.emitted, constant_emission.scan.skipped_existing,
        constant_emission.scan.skipped_excluded, constant_emission.scan.unresolved_macros,
        constant_emission.scan.class_enumerators, constant_emission.scan.conditional_classes);

    std::println("surface-gen: classes={} members={} emitted={} unannotated={} annotated={} "
                 "skipped={} unrepresentable={}",
                 class_names.size(), total_scan.total_members, total_scan.emitted,
                 total_scan.unannotated, total_scan.annotated, total_scan.skipped,
                 total_scan.unrepresentable);
    if (total_scan.total_members != 0)
    {
        std::println("surface-gen: pilot coverage: {}/{} = {} % of members emitted without an "
                     "annotation",
                     total_scan.unannotated, total_scan.total_members,
                     Percentage(total_scan.unannotated, total_scan.total_members));
        std::println("surface-gen: emission coverage: {}/{} = {} % of members emitted",
                     total_scan.emitted, total_scan.total_members,
                     Percentage(total_scan.emitted, total_scan.total_members));
    }
    return 0;
}
