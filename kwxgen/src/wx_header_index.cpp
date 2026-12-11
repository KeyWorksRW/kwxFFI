/////////////////////////////////////////////////////////////////////////////
// Purpose:   Shared, cached index over a wxWidgets headers tree
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#include "wx_header_index.h"

#include "sample_scan.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace fs = std::filesystem;

// -------------------------------------------------------------------------
// Small text helpers
// -------------------------------------------------------------------------

[[nodiscard]] static bool IsIdentifierChar(char character)
{
    return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_';
}

[[nodiscard]] static bool IsIdentifier(std::string_view text)
{
    if (text.empty())
    {
        return false;
    }
    if (std::isalpha(static_cast<unsigned char>(text[0])) == 0 && text[0] != '_')
    {
        return false;
    }
    return std::ranges::all_of(text,
                               [](char character)
                               {
                                   return IsIdentifierChar(character);
                               });
}

// A macro name in this code base is upper case with underscores (WX_DECLARE_*, wxDECLARE_*
// is mixed case but starts with the wx prefix and contains an underscore).
[[nodiscard]] static bool LooksLikeMacroName(std::string_view name)
{
    // Skip the wx prefix when testing: every macro in this tree starts with it, and the
    // prefix itself is lower case.
    const size_t begin = name.starts_with("wx") ? 2 : 0;
    bool has_lower = false;
    for (size_t index = begin; index < name.size(); ++index)
    {
        if (std::islower(static_cast<unsigned char>(name[index])) != 0)
        {
            has_lower = true;
            break;
        }
    }
    if (has_lower)
    {
        return false;
    }
    return name.contains('_') || name == "NULL" || name == "EOF";
}

[[nodiscard]] static bool IsReservedWord(std::string_view text)
{
    static const std::unordered_set<std::string_view> RESERVED {
        "and",      "auto",        "bool",   "char",     "class",   "const",     "constexpr",
        "decltype", "default",     "delete", "double",   "else",    "enum",      "explicit",
        "extern",   "false",       "float",  "friend",   "inline",  "int",       "long",
        "mutable",  "namespace",   "new",    "noexcept", "nullptr", "operator",  "override",
        "private",  "protected",   "public", "register", "short",   "signed",    "sizeof",
        "static",   "static_cast", "struct", "template", "this",    "throw",     "true",
        "typedef",  "typename",    "union",  "unsigned", "using",   "virtual",   "void",
        "volatile", "wchar_t",     "while",  "size_t",   "int64_t", "uintptr_t", "wxUintPtr",
        "wxIntPtr", "wxByte",      "wxChar", "wxUChar"
    };
    return RESERVED.contains(text);
}

[[nodiscard]] static std::string CollapseWhitespace(std::string_view text)
{
    std::string collapsed;
    collapsed.reserve(text.size());
    bool pending_space = false;
    for (const char character: text)
    {
        if (std::isspace(static_cast<unsigned char>(character)) != 0)
        {
            pending_space = !collapsed.empty();
            continue;
        }
        if (pending_space)
        {
            collapsed.push_back(' ');
            pending_space = false;
        }
        collapsed.push_back(character);
    }
    return collapsed;
}

[[nodiscard]] static std::string NormalizeSignature(std::string_view text)
{
    std::string signature = CollapseWhitespace(text);
    constexpr size_t MAX_SIGNATURE_LENGTH = 240;
    if (signature.size() > MAX_SIGNATURE_LENGTH)
    {
        signature.resize(MAX_SIGNATURE_LENGTH);
        signature += "...";
    }
    return signature;
}

// -------------------------------------------------------------------------
// Header sanitizing
// -------------------------------------------------------------------------

// Blank everything that cannot contribute to a declaration while preserving byte offsets and
// line numbers: comments, string/character literals and preprocessor directive lines.
[[nodiscard]] static std::string SanitizeHeader(std::string_view text)
{
    enum class State
    {
        code,
        line_comment,
        block_comment,
        string_literal,
        char_literal
    };

    std::string cleaned(text.size(), ' ');
    State state = State::code;
    for (size_t index = 0; index < text.size(); ++index)
    {
        const char current = text[index];
        const char next = (index + 1 < text.size()) ? text[index + 1] : '\0';

        if (current == '\n')
        {
            cleaned[index] = '\n';
            if (state == State::line_comment)
            {
                state = State::code;
            }
            continue;
        }

        switch (state)
        {
            case State::code:
                if (current == '/' && next == '/')
                {
                    state = State::line_comment;
                }
                else if (current == '/' && next == '*')
                {
                    state = State::block_comment;
                    cleaned[index] = ' ';
                    cleaned[++index] = ' ';
                }
                else if (current == '"')
                {
                    state = State::string_literal;
                }
                else if (current == '\'')
                {
                    state = State::char_literal;
                }
                else
                {
                    cleaned[index] = current;
                }
                break;

            case State::line_comment:
                break;

            case State::block_comment:
                if (current == '*' && next == '/')
                {
                    state = State::code;
                    ++index;
                }
                break;

            case State::string_literal:
                if (current == '\\' && next != '\0')
                {
                    ++index;
                }
                else if (current == '"')
                {
                    state = State::code;
                }
                break;

            case State::char_literal:
                if (current == '\\' && next != '\0')
                {
                    ++index;
                }
                else if (current == '\'')
                {
                    state = State::code;
                }
                break;
        }
    }

    // Blank preprocessor directive lines. Declarations inside #if branches stay, so the index
    // describes the union of every platform configuration, which is what an audit needs.
    size_t line_begin = 0;
    while (line_begin < cleaned.size())
    {
        size_t line_end = cleaned.find('\n', line_begin);
        if (line_end == std::string::npos)
        {
            line_end = cleaned.size();
        }
        const size_t first = cleaned.find_first_not_of(" \t\r", line_begin);
        if (first != std::string::npos && first < line_end && cleaned[first] == '#')
        {
            for (size_t index = line_begin; index < line_end; ++index)
            {
                cleaned[index] = ' ';
            }
        }
        line_begin = line_end + 1;
    }

    return cleaned;
}

[[nodiscard]] static std::vector<size_t> BuildLineStarts(const std::string& text)
{
    std::vector<size_t> line_starts;
    line_starts.push_back(0);
    for (size_t index = 0; index < text.size(); ++index)
    {
        if (text[index] == '\n')
        {
            line_starts.push_back(index + 1);
        }
    }
    return line_starts;
}

[[nodiscard]] static int LineOf(const std::vector<size_t>& line_starts, size_t position)
{
    const std::vector<size_t>::const_iterator iter =
        std::upper_bound(line_starts.begin(), line_starts.end(), position);
    return static_cast<int>(std::distance(line_starts.begin(), iter));
}

// -------------------------------------------------------------------------
// Template argument stripping (class heads only)
// -------------------------------------------------------------------------

[[nodiscard]] static std::string StripTemplateArguments(std::string_view text)
{
    std::string stripped;
    stripped.reserve(text.size());
    int depth = 0;
    for (const char character: text)
    {
        if (character == '<')
        {
            ++depth;
        }
        else if (character == '>')
        {
            depth = std::max(0, depth - 1);
        }
        else if (depth == 0)
        {
            stripped.push_back(character);
        }
    }
    return stripped;
}

// -------------------------------------------------------------------------
// Class block parsing
// -------------------------------------------------------------------------

struct ClassHead
{
    std::string name;
    std::vector<std::string> bases;
    // A `struct` body starts public, a `class` body starts private. Getting this wrong loses
    // every member declared before the first access label -- wxHeaderButtonParams,
    // wxRendererVersion, wxGridSizesInfo, wxCmdLineEntryDesc and wxAuiDockLayoutInfo are
    // structs whose whole surface (constructor and data fields) precedes any `public:`.
    bool starts_public = false;
};

// Parse the text between the class/struct keyword and the opening brace. `starts_public` is
// true for a `struct` (the indexer only recognises `class` and `struct`).
[[nodiscard]] static bool ParseClassHead(std::string_view head_text, bool starts_public,
                                         ClassHead& head)
{
    head.starts_public = starts_public;

    const std::string stripped = StripTemplateArguments(head_text);

    size_t colon = std::string::npos;
    for (size_t index = 0; index < stripped.size(); ++index)
    {
        if (stripped[index] != ':')
        {
            continue;
        }
        const bool previous_colon = index > 0 && stripped[index - 1] == ':';
        const bool next_colon = index + 1 < stripped.size() && stripped[index + 1] == ':';
        if (!previous_colon && !next_colon)
        {
            colon = index;
            break;
        }
    }

    const std::string_view name_part = (colon == std::string::npos) ?
                                           std::string_view(stripped) :
                                           std::string_view(stripped).substr(0, colon);

    std::string name;
    size_t scan = 0;
    while (scan < name_part.size())
    {
        if (name_part[scan] != 'w' || scan + 2 >= name_part.size() || name_part[scan + 1] != 'x')
        {
            ++scan;
            continue;
        }
        if (scan > 0 && IsIdentifierChar(name_part[scan - 1]))
        {
            ++scan;
            continue;
        }
        size_t end = scan + 2;
        while (end < name_part.size() && IsIdentifierChar(name_part[end]))
        {
            ++end;
        }
        name = std::string(name_part.substr(scan, end - scan));
        scan = end;
    }

    if (name.size() < 3 || std::isupper(static_cast<unsigned char>(name[2])) == 0 ||
        LooksLikeMacroName(name))
    {
        return false;
    }

    head.name = name;
    head.bases.clear();
    if (colon == std::string::npos)
    {
        return true;
    }

    const std::string_view base_part = std::string_view(stripped).substr(colon + 1);
    scan = 0;
    while (scan < base_part.size())
    {
        if (base_part[scan] != 'w' || scan + 2 >= base_part.size() || base_part[scan + 1] != 'x')
        {
            ++scan;
            continue;
        }
        if (scan > 0 && IsIdentifierChar(base_part[scan - 1]))
        {
            ++scan;
            continue;
        }
        size_t end = scan + 2;
        while (end < base_part.size() && IsIdentifierChar(base_part[end]))
        {
            ++end;
        }
        if (end > scan + 2 && std::isupper(static_cast<unsigned char>(base_part[scan + 2])) != 0)
        {
            head.bases.emplace_back(base_part.substr(scan, end - scan));
        }
        scan = end;
    }

    return true;
}

// Locate the closing brace of the block that starts at `brace_pos`.
[[nodiscard]] static size_t FindBlockEnd(const std::string& text, size_t brace_pos)
{
    int depth = 0;
    for (size_t index = brace_pos; index < text.size(); ++index)
    {
        if (text[index] == '{')
        {
            ++depth;
        }
        else if (text[index] == '}')
        {
            --depth;
            if (depth == 0)
            {
                return index;
            }
        }
    }
    return std::string::npos;
}

// Names inside an enum block (class-scoped or file-scoped).
static void CollectEnumerators(const std::string& text, size_t brace_pos,
                               std::vector<std::string>& enumerators)
{
    const size_t block_end = FindBlockEnd(text, brace_pos);
    if (block_end == std::string::npos)
    {
        return;
    }

    const std::string_view body(text.data() + brace_pos + 1, block_end - brace_pos - 1);
    size_t start = 0;
    int depth = 0;
    for (size_t index = 0; index <= body.size(); ++index)
    {
        const bool at_end = index == body.size();
        if (!at_end && body[index] == '(')
        {
            ++depth;
        }
        else if (!at_end && body[index] == ')')
        {
            depth = std::max(0, depth - 1);
        }
        else if (at_end || (body[index] == ',' && depth == 0))
        {
            const std::string_view item = body.substr(start, index - start);
            start = index + 1;
            const size_t first = item.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos)
            {
                continue;
            }
            size_t end = first;
            while (end < item.size() && IsIdentifierChar(item[end]))
            {
                ++end;
            }
            const std::string name(item.substr(first, end - first));
            if (name.empty() || !IsIdentifier(name) || IsReservedWord(name))
            {
                continue;
            }
            enumerators.push_back(name);
        }
    }
}

// -------------------------------------------------------------------------
// Member parsing
// -------------------------------------------------------------------------

[[nodiscard]] static std::string OperatorName(std::string_view statement)
{
    const size_t position = statement.find("operator");
    if (position == std::string_view::npos)
    {
        return {};
    }
    size_t scan = position + 8;
    while (scan < statement.size() && statement[scan] == ' ')
    {
        ++scan;
    }
    if (scan >= statement.size())
    {
        return "operator";
    }

    const size_t begin = scan;
    if (statement[scan] == '(' && scan + 1 < statement.size() && statement[scan + 1] == ')')
    {
        return "operator()";
    }
    while (scan < statement.size() && statement[scan] != '(' && statement[scan] != ' ' &&
           statement[scan] != ')' && statement[scan] != ',')
    {
        ++scan;
    }
    if (scan == begin)
    {
        return {};
    }
    return "operator" + std::string(statement.substr(begin, scan - begin));
}

// Classify one complete declaration statement. Returns false when the statement is not a
// public member declaration we want to report (macro, typedef, friend, malformed).
[[nodiscard]] static bool BuildMember(const std::string& statement, const std::string& class_name,
                                      WxHeaderMember& member)
{
    const std::string text = CollapseWhitespace(statement);
    if (text.empty())
    {
        return false;
    }

    static constexpr std::string_view SKIPPED_PREFIXES[] = {
        "friend ",  "typedef ",    "using ",       "template ",        "static_assert", "wxDECLARE",
        "wxDEFINE", "wxIMPLEMENT", "WX_DECLARE",   "WX_DEFINE",        "class ",        "struct ",
        "union ",   "enum ",       "wxDEPRECATED", "wxDEPRECATED_MSG", "WXDLLIMPEXP"
    };
    for (const std::string_view prefix: SKIPPED_PREFIXES)
    {
        if (text.starts_with(prefix))
        {
            return false;
        }
    }
    if (text.contains("wxDECLARE_") || text.contains("WX_DECLARE_") ||
        text.contains("wxIMPLEMENT_") || text.contains("wxDEFINE_"))
    {
        return false;
    }

    const size_t open_paren = text.find('(');
    if (open_paren == std::string::npos)
    {
        // Field candidate: `Type name;`, `Type name[4];`, `Type name : 3;`.
        if (text.contains(')'))
        {
            return false;
        }
        std::string field_text = text;
        const size_t equals = field_text.find('=');
        if (equals != std::string::npos)
        {
            field_text.resize(equals);
        }
        const size_t bracket = field_text.find('[');
        if (bracket != std::string::npos)
        {
            field_text.resize(bracket);
        }
        std::vector<std::string> words;
        size_t scan = 0;
        while (scan < field_text.size())
        {
            if (!IsIdentifierChar(field_text[scan]))
            {
                ++scan;
                continue;
            }
            const size_t begin = scan;
            while (scan < field_text.size() && IsIdentifierChar(field_text[scan]))
            {
                ++scan;
            }
            words.emplace_back(field_text.substr(begin, scan - begin));
        }
        if (words.size() < 2)
        {
            return false;
        }
        const std::string& field_name = words.back();
        if (!IsIdentifier(field_name) || IsReservedWord(field_name) ||
            LooksLikeMacroName(field_name))
        {
            return false;
        }
        member.name = field_name;
        member.kind = "field";
        member.signature = NormalizeSignature(text);
        member.declaration = text;
        return true;
    }

    std::string name = OperatorName(text);
    if (name.empty())
    {
        const std::string prefix = text.substr(0, open_paren);
        const size_t end = prefix.find_last_not_of(" \t*&");
        if (end == std::string::npos)
        {
            return false;
        }
        size_t begin = end;
        while (begin > 0 && IsIdentifierChar(prefix[begin - 1]))
        {
            --begin;
        }
        name = prefix.substr(begin, (end - begin) + 1);
    }

    if (name.empty() || !IsIdentifier(name) || IsReservedWord(name) || LooksLikeMacroName(name))
    {
        return false;
    }

    std::string kind = "method";
    if (name == class_name)
    {
        kind = "ctor";
    }
    else if (text.starts_with("~" + name) || text.starts_with("virtual ~" + name) ||
             text.starts_with("inline ~" + name))
    {
        kind = "dtor";
    }
    else if (name.starts_with("operator"))
    {
        kind = "operator";
    }
    else if (text.starts_with("static "))
    {
        kind = "static-method";
    }
    else if (text.starts_with("virtual "))
    {
        kind = "virtual-method";
    }
    else if (name.starts_with('~'))
    {
        kind = "dtor";
        name.erase(0, 1);
    }

    member.name = name;
    member.kind = kind;
    member.signature = NormalizeSignature(text);
    member.declaration = text;
    return true;
}

// Walk a class body and collect its public member declarations, plus the function
// declarations from the non-public sections (they decide abstractness, never the surface).
static void ParseClassBody(const std::string& text, size_t body_begin, size_t body_end,
                           const std::vector<size_t>& line_starts, bool starts_public,
                           WxHeaderClass& header_class)
{
    bool is_public = starts_public;
    int paren_depth = 0;
    std::string statement;
    size_t statement_start = body_begin;

    size_t position = body_begin;
    while (position <= body_end && position < text.size())
    {
        const char character = text[position];

        if (statement.empty())
        {
            statement_start = position;
        }

        if (character == '(')
        {
            ++paren_depth;
        }
        else if (character == ')')
        {
            paren_depth = std::max(0, paren_depth - 1);
        }

        if (character == '{' && paren_depth == 0)
        {
            const size_t block_end = FindBlockEnd(text, position);
            if (block_end == std::string::npos)
            {
                return;
            }
            const std::string pending = CollapseWhitespace(statement);
            if (pending.starts_with("enum ") || pending == "enum")
            {
                if (is_public)
                {
                    CollectEnumerators(text, position, header_class.enumerators);
                }
            }
            else if (is_public && !pending.empty())
            {
                // An inline member definition: `void Foo() { ... }`. The signature is the
                // declaration; the block is the body.
                WxHeaderMember member;
                member.header = header_class.header;
                member.line = LineOf(line_starts, statement_start);
                if (BuildMember(statement, header_class.name, member))
                {
                    header_class.members.push_back(member);
                }
            }
            else if (!pending.empty())
            {
                // An inline member definition in a non-public section. Only the declaration is
                // kept, and only to decide whether the class is abstract.
                WxHeaderMember member;
                member.header = header_class.header;
                member.line = LineOf(line_starts, statement_start);
                if (BuildMember(statement, header_class.name, member))
                {
                    header_class.non_public.push_back(member);
                }
            }
            statement.clear();
            position = block_end + 1;
            continue;
        }

        if (character == ';' && paren_depth == 0)
        {
            if (is_public)
            {
                WxHeaderMember member;
                member.header = header_class.header;
                member.line = LineOf(line_starts, statement_start);
                if (BuildMember(statement, header_class.name, member))
                {
                    header_class.members.push_back(member);
                }
            }
            else
            {
                WxHeaderMember member;
                member.header = header_class.header;
                member.line = LineOf(line_starts, statement_start);
                if (BuildMember(statement, header_class.name, member))
                {
                    header_class.non_public.push_back(member);
                }
            }
            statement.clear();
            ++position;
            continue;
        }

        // A `}` that closes a brace-initialised default argument (`const NameForm& form =
        // {}`) belongs to the statement, not to the class body. Only a `}` at paren depth 0
        // can terminate the body, and the case that really ends the class is consumed above
        // when its brace opened a block. Without this guard wxDateTime was truncated at its
        // first `= {}` default argument (11 members instead of the full surface).
        if (character == '}' && paren_depth == 0)
        {
            break;
        }

        // A wx header can place an access label directly after a macro invocation that has
        // no trailing ';' (`WX_FORWARD_TO_SCROLL_HELPER()` in wx/generic/treectlg.h). The
        // statement is then not empty, and ignoring the label made every protected member
        // of that class look public.
        bool label_allowed = statement.empty();
        if (!label_allowed)
        {
            const std::string residue = CollapseWhitespace(statement);
            label_allowed = !residue.contains(';') && residue.ends_with(')');
        }
        if (label_allowed)
        {
            // Access label at the start of a statement?
            size_t scan = position;
            while (scan < body_end && std::isspace(static_cast<unsigned char>(text[scan])) != 0)
            {
                ++scan;
            }
            if (scan != position && statement.empty())
            {
                position = scan;
                continue;
            }
            size_t label_end = scan;
            while (label_end < body_end && IsIdentifierChar(text[label_end]))
            {
                ++label_end;
            }
            const std::string_view label(text.data() + scan, label_end - scan);
            size_t after_label = label_end;
            while (after_label < body_end &&
                   std::isspace(static_cast<unsigned char>(text[after_label])) != 0)
            {
                ++after_label;
            }
            if (after_label < body_end && text[after_label] == ':' &&
                (label == "public" || label == "private" || label == "protected") &&
                paren_depth == 0)
            {
                is_public = label == "public";
                position = after_label + 1;
                statement.clear();
                statement_start = position;
                continue;
            }
        }

        statement.push_back(character);
        ++position;
    }
}

// -------------------------------------------------------------------------
// File indexing
// -------------------------------------------------------------------------

// Platform directories that describe a different toolkit than the one this repository
// targets. They are skipped so a class that exists on several platforms is indexed from its
// canonical header (wx/*.h) or, when only a platform header declares it, from wx/msw/*.h.
[[nodiscard]] static bool IsForeignPlatformHeader(const std::string& relative_path)
{
    static constexpr std::string_view FOREIGN_PLATFORMS[] = { "wx/gtk/",  "wx/gtk1/", "wx/gtk2/",
                                                              "wx/gtk3/", "wx/osx/",  "wx/cocoa/",
                                                              "wx/qt/",   "wx/univ/", "wx/motif/",
                                                              "wx/dfb/",  "wx/x11/" };
    for (const std::string_view platform: FOREIGN_PLATFORMS)
    {
        if (relative_path.starts_with(platform))
        {
            return true;
        }
    }
    return false;
}

[[nodiscard]] static int HeaderPriority(const std::string& relative_path)
{
    if (relative_path.starts_with("wx/"))
    {
        const std::string remainder = relative_path.substr(3);
        if (!remainder.contains('/'))
        {
            return 0;  // canonical wx/foo.h
        }
        if (relative_path.starts_with("wx/msw/"))
        {
            return 1;  // the platform implementation for this build
        }
        return 3;  // wx/aui/, wx/ribbon/, wx/html/, ...
    }
    return 5;
}

static void CollectHeaderFiles(const fs::path& root, std::vector<fs::path>& files)
{
    std::error_code walk_error;
    for (const fs::directory_entry& entry: fs::recursive_directory_iterator(
             root, fs::directory_options::skip_permission_denied, walk_error))
    {
        if (walk_error)
        {
            break;
        }
        if (!entry.is_regular_file())
        {
            continue;
        }
        const fs::path& path = entry.path();
        if (path.extension() != ".h")
        {
            continue;
        }
        files.push_back(path);
    }

    std::ranges::sort(files,
                      [&root](const fs::path& left, const fs::path& right)
                      {
                          const std::string left_relative =
                              ToForwardSlashPath(left.lexically_relative(root));
                          const std::string right_relative =
                              ToForwardSlashPath(right.lexically_relative(root));
                          const int left_priority = HeaderPriority(left_relative);
                          const int right_priority = HeaderPriority(right_relative);
                          if (left_priority != right_priority)
                          {
                              return left_priority < right_priority;
                          }
                          return left_relative < right_relative;
                      });
}

// Object-like wx* macros, collected from the unsanitized file text.
static void CollectMacros(const std::string& raw_text, const std::string& header,
                          std::map<std::string, std::string>& macros)
{
    size_t line_begin = 0;
    while (line_begin < raw_text.size())
    {
        size_t line_end = raw_text.find('\n', line_begin);
        if (line_end == std::string::npos)
        {
            line_end = raw_text.size();
        }
        const std::string_view line(raw_text.data() + line_begin, line_end - line_begin);
        const size_t define_pos = line.find("#define");
        if (define_pos != std::string_view::npos)
        {
            size_t scan = define_pos + 7;
            while (scan < line.size() && (line[scan] == ' ' || line[scan] == '\t'))
            {
                ++scan;
            }
            const size_t begin = scan;
            while (scan < line.size() && IsIdentifierChar(line[scan]))
            {
                ++scan;
            }
            const std::string name(line.substr(begin, scan - begin));
            const bool object_like = scan >= line.size() || line[scan] != '(';
            if (object_like && name.size() >= 5 && name.starts_with("wx") &&
                std::isupper(static_cast<unsigned char>(name[2])) != 0 && !macros.contains(name))
            {
                macros[name] = header;
            }
        }
        line_begin = line_end + 1;
    }
}

// True when the byte range that starts at `offset` sits inside any preprocessor conditional
// branch. `--check`/generation use it to publish only the unconditional part of the header
// surface: a value under `#if wxUSE_X` (or `#ifdef __WXMAC__`) cannot be referenced from a
// translation unit built with another configuration, and the FFI surface is identical on
// every platform by design (plan §3 `non-portable`, docs/non_goals.md).
namespace
{
    struct DirectiveView
    {
        std::string_view keyword;  // "if", "ifdef", "ifndef", "endif", ...
    };

    // Classify one raw line's preprocessor directive, or return an empty keyword.
    [[nodiscard]] DirectiveView ReadDirective(std::string_view line)
    {
        // A directive starts with '#' as the first non-blank character. A '#' later in the
        // line belongs to a comment (`// see #define`) and must not be counted.
        size_t scan = 0;
        while (scan < line.size() &&
               (line[scan] == ' ' || line[scan] == '\t' || line[scan] == '\r'))
        {
            ++scan;
        }
        if (scan >= line.size() || line[scan] != '#')
        {
            return {};
        }
        ++scan;
        while (scan < line.size() && (line[scan] == ' ' || line[scan] == '\t'))
        {
            ++scan;
        }
        const size_t begin = scan;
        while (scan < line.size() && std::isalpha(static_cast<unsigned char>(line[scan])) != 0)
        {
            ++scan;
        }
        return { line.substr(begin, scan - begin) };
    }

    [[nodiscard]] bool IsConditionalKeyword(std::string_view keyword)
    {
        return keyword == "if" || keyword == "ifdef" || keyword == "ifndef";
    }

    // Find the include guard: a first directive `#ifndef NAME` whose matching `#endif` is the
    // last directive in the file. The guard encloses the whole file, so it must not count as
    // a conditional: every declaration would otherwise be "conditional".
    struct IncludeGuard
    {
        size_t body_begin = 0;  // first byte after the opening directive line
        size_t body_end = 0;    // first byte of the matching `#endif` line
        bool present = false;
    };

    [[nodiscard]] IncludeGuard FindIncludeGuard(const std::string& raw_text)
    {
        IncludeGuard guard;
        std::vector<std::pair<size_t, std::string_view>> directives;
        size_t line_begin = 0;
        while (line_begin < raw_text.size())
        {
            size_t line_end = raw_text.find('\n', line_begin);
            if (line_end == std::string::npos)
            {
                line_end = raw_text.size();
            }
            const DirectiveView view =
                ReadDirective(std::string_view(raw_text).substr(line_begin, line_end - line_begin));
            if (!view.keyword.empty())
            {
                directives.emplace_back(line_begin, view.keyword);
            }
            line_begin = line_end + 1;
        }
        if (directives.size() < 2 || directives.front().second != "ifndef")
        {
            return guard;
        }
        int depth = 0;
        for (size_t index = 0; index < directives.size(); ++index)
        {
            const std::string_view keyword = directives[index].second;
            if (IsConditionalKeyword(keyword))
            {
                ++depth;
            }
            else if (keyword == "endif")
            {
                --depth;
                if (depth == 0)
                {
                    // The guard's `#endif` must be the last directive of the file.
                    if (index + 1 != directives.size())
                    {
                        return guard;
                    }
                    guard.present = true;
                    guard.body_begin =
                        directives.front().first +
                        std::string_view(raw_text).substr(directives.front().first).find('\n') + 1;
                    guard.body_end = directives[index].first;
                    return guard;
                }
            }
        }
        return guard;
    }
}  // namespace

[[nodiscard]] bool IsWxHeaderOffsetConditional(const std::string& raw_text, size_t offset)
{
    const IncludeGuard guard = FindIncludeGuard(raw_text);
    if (!guard.present)
    {
        // No include guard recognized: scan the whole file.
        size_t scan_begin = 0;
        size_t scan_end = raw_text.size();
        int depth = 0;
        for (size_t line_begin = scan_begin; line_begin < scan_end && line_begin < offset;)
        {
            size_t line_end = raw_text.find('\n', line_begin);
            if (line_end == std::string::npos)
            {
                line_end = raw_text.size();
            }
            const DirectiveView view =
                ReadDirective(std::string_view(raw_text).substr(line_begin, line_end - line_begin));
            if (IsConditionalKeyword(view.keyword))
            {
                ++depth;
            }
            else if (view.keyword == "endif" && depth > 0)
            {
                --depth;
            }
            line_begin = line_end + 1;
        }
        return depth > 0;
    }

    if (offset < guard.body_begin || offset > guard.body_end)
    {
        return true;  // outside the guard body is not a place a declaration can live
    }

    int depth = 0;
    for (size_t line_begin = guard.body_begin; line_begin < guard.body_end && line_begin < offset;)
    {
        size_t line_end = raw_text.find('\n', line_begin);
        if (line_end == std::string::npos)
        {
            line_end = raw_text.size();
        }
        const DirectiveView view =
            ReadDirective(std::string_view(raw_text).substr(line_begin, line_end - line_begin));
        if (IsConditionalKeyword(view.keyword))
        {
            ++depth;
        }
        else if (view.keyword == "endif" && depth > 0)
        {
            --depth;
        }
        line_begin = line_end + 1;
    }
    return depth > 0;
}

static void IndexHeaderFile(const fs::path& path, const fs::path& root, WxHeaderIndex& index)
{
    const std::ifstream input(path, std::ios::binary);
    if (!input.is_open())
    {
        return;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    const std::string raw_text = buffer.str();

    const std::string relative = ToForwardSlashPath(path.lexically_relative(root));
    CollectMacros(raw_text, relative, index.macros);

    if (IsForeignPlatformHeader(relative))
    {
        return;
    }

    const std::string text = SanitizeHeader(kwxgen::sample_scan::StripDisabledBlocks(raw_text));
    const std::vector<size_t> line_starts = BuildLineStarts(text);

    size_t position = 0;
    while (position < text.size())
    {
        size_t line_end = text.find('\n', position);
        if (line_end == std::string::npos)
        {
            line_end = text.size();
        }

        size_t keyword = std::string::npos;
        const size_t first = text.find_first_not_of(" \t\r", position);
        if (first != std::string::npos && first < line_end)
        {
            const std::string_view line_view(text.data() + first, line_end - first);
            if (line_view.starts_with("class ") || line_view.starts_with("struct ") ||
                line_view == "class" || line_view == "struct")
            {
                keyword = first;
            }
            else if (line_view.starts_with("template"))
            {
                static constexpr std::string_view KEYWORDS[] = { " class ", " struct " };
                for (const std::string_view candidate: KEYWORDS)
                {
                    const size_t found = line_view.find(candidate);
                    if (found != std::string_view::npos)
                    {
                        keyword = first + found + 1;
                        break;
                    }
                }
            }
            else if (line_view.starts_with("enum"))
            {
                // Record the enum's own type name (`enum wxAccStatus {`, `enum class Kind :
                // int {`) so a return type can be told apart from a class. An anonymous enum
                // has no name and contributes nothing.
                const size_t head_end = text.find_first_of(";:{(", first);
                if (head_end != std::string::npos)
                {
                    size_t token_end = head_end;
                    while (token_end > first &&
                           std::isspace(static_cast<unsigned char>(text[token_end - 1])) != 0)
                    {
                        --token_end;
                    }
                    size_t token_begin = token_end;
                    while (token_begin > first && IsIdentifierChar(text[token_begin - 1]))
                    {
                        --token_begin;
                    }
                    const std::string enum_name = text.substr(token_begin, token_end - token_begin);
                    if (IsIdentifier(enum_name) && enum_name != "enum" && enum_name != "class" &&
                        enum_name != "struct")
                    {
                        index.enum_types.insert(enum_name);
                    }
                }

                const size_t brace = text.find_first_of(";{", first);
                if (brace != std::string::npos && text[brace] == '{')
                {
                    std::vector<std::string> enumerators;
                    CollectEnumerators(text, brace, enumerators);
                    for (const std::string& enumerator: enumerators)
                    {
                        if (!index.enumerators.contains(enumerator))
                        {
                            index.enumerators[enumerator] =
                                WxEnumerator { .declaring_class = std::string(),
                                               .header = relative,
                                               .conditional =
                                                   IsWxHeaderOffsetConditional(raw_text, brace) };
                        }
                    }
                    const size_t block_end = FindBlockEnd(text, brace);
                    if (block_end != std::string::npos)
                    {
                        position = block_end + 1;
                        continue;
                    }
                }
            }
        }

        if (keyword == std::string::npos)
        {
            position = line_end + 1;
            continue;
        }

        const size_t keyword_end = keyword + ((text[keyword] == 'c') ? 5 : 6);
        const size_t brace = text.find_first_of(";{}", keyword_end);
        if (brace == std::string::npos)
        {
            break;
        }
        if (text[brace] != '{')
        {
            position = line_end + 1;
            continue;
        }

        ClassHead head;
        // The keyword itself was consumed into `keyword`, so `text[keyword] == 's'` is the
        // `struct` case: a struct body starts in the public section.
        if (!ParseClassHead(std::string_view(text).substr(keyword_end, brace - keyword_end),
                            text[keyword] == 's', head))
        {
            position = line_end + 1;
            continue;
        }

        const size_t body_end = FindBlockEnd(text, brace);
        if (body_end == std::string::npos)
        {
            break;
        }

        if (!index.classes.contains(head.name))
        {
            WxHeaderClass header_class;
            header_class.name = head.name;
            header_class.header = relative;
            header_class.line = LineOf(line_starts, keyword);
            header_class.bases = head.bases;
            header_class.conditional = IsWxHeaderOffsetConditional(raw_text, keyword);
            ParseClassBody(text, brace + 1, body_end, line_starts, head.starts_public,
                           header_class);
            for (const std::string& enumerator: header_class.enumerators)
            {
                if (!index.enumerators.contains(enumerator))
                {
                    index.enumerators[enumerator] =
                        WxEnumerator { .declaring_class = head.name,
                                       .header = relative,
                                       .conditional = header_class.conditional };
                }
            }
            index.classes[head.name] = std::move(header_class);
        }

        position = body_end + 1;
    }
}

[[nodiscard]] static WxHeaderIndex BuildIndex(const std::string& headers_root)
{
    WxHeaderIndex index;
    index.root = headers_root;

    std::vector<fs::path> files;
    CollectHeaderFiles(fs::path(headers_root), files);
    for (const fs::path& path: files)
    {
        IndexHeaderFile(path, fs::path(headers_root), index);
    }

    return index;
}

// -------------------------------------------------------------------------
// Public API
// -------------------------------------------------------------------------

std::string ToForwardSlashPath(const fs::path& path)
{
    std::string text = path.generic_string();
    return text;
}

std::string ResolveWxHeadersRoot(const std::string& explicit_root, std::string& error)
{
    const char* const environment_root = std::getenv("KWX_WX_HEADERS");
    const std::string environment_value = environment_root ? environment_root : std::string();
    const fs::path fetchcontent_root = fs::path("build") / "_deps" / "wxwidgets-src" / "include";

    struct Candidate
    {
        std::string label;
        std::string value;
    };
    const Candidate candidates[] = {
        { "--wx-headers", explicit_root },
        { "KWX_WX_HEADERS", environment_value },
        { "FetchContent default", fetchcontent_root.generic_string() },
    };

    std::string attempted;
    for (const Candidate& candidate: candidates)
    {
        if (candidate.value.empty())
        {
            continue;
        }
        std::error_code path_error;
        const fs::path path(candidate.value);
        if (fs::is_directory(path / "wx", path_error))
        {
            return path.generic_string();
        }
        if (!attempted.empty())
        {
            attempted += "; ";
        }
        attempted += candidate.label + " '" + candidate.value + "'";
    }

    error = "Cannot locate the wxWidgets headers tree (a directory containing wx/wx.h). ";
    error += "Looked at: --wx-headers '" + explicit_root + "', KWX_WX_HEADERS '" +
             environment_value + "', and the FetchContent path '" +
             fetchcontent_root.generic_string() + "'.";
    if (!attempted.empty())
    {
        error += " Rejected: " + attempted + ".";
    }
    error += " Pass --wx-headers <dir> or set KWX_WX_HEADERS.";
    return {};
}

const WxHeaderIndex& GetWxHeaderIndex(const std::string& headers_root)
{
    static std::map<std::string, WxHeaderIndex> cache;
    std::error_code canonical_error;
    const fs::path canonical = fs::weakly_canonical(headers_root, canonical_error);
    const std::string key = canonical_error ? headers_root : canonical.generic_string();

    const std::map<std::string, WxHeaderIndex>::const_iterator found = cache.find(key);
    if (found != cache.end())
    {
        return found->second;
    }

    return cache.emplace(key, BuildIndex(headers_root)).first->second;
}

const WxHeaderClass* FindWxHeaderClass(const WxHeaderIndex& index, const std::string& class_name)
{
    if (class_name.empty())
    {
        return nullptr;
    }
    std::map<std::string, WxHeaderClass>::const_iterator found = index.classes.find(class_name);
    if (found != index.classes.end())
    {
        return &found->second;
    }
    found = index.classes.find(class_name + "MSW");
    if (found != index.classes.end())
    {
        return &found->second;
    }
    found = index.classes.find(class_name + "Base");
    if (found != index.classes.end())
    {
        return &found->second;
    }
    // `wxWindowNative` / `wxTopLevelWindowNative` are preprocessor aliases for the MSW class.
    static constexpr std::string_view NATIVE_SUFFIX = "Native";
    if (class_name.size() > NATIVE_SUFFIX.size() && class_name.ends_with(NATIVE_SUFFIX))
    {
        found = index.classes.find(class_name.substr(0, class_name.size() - NATIVE_SUFFIX.size()) +
                                   "MSW");
        if (found != index.classes.end())
        {
            return &found->second;
        }
    }

    // wxWidgets also names array classes through the `WX_DEFINE_*_ARRAY_*` macro family in
    // wx/dynarray.h (`WX_DEFINE_USER_EXPORTED_ARRAY_INT(int, wxArrayInt, ...)`), so the headers
    // never spell a class called `wxArrayInt`: the macro derives it from the shared
    // `wxBaseArray<T>` template, and those are the members a port can call. A text index cannot
    // expand a macro, so the demanded instances are listed here with the class they derive from.
    // Add an entry when `member-inventory` is asked about another generated array class.
    static constexpr std::pair<std::string_view, std::string_view> GENERATED_ARRAY_CLASSES[] = {
        { "wxArrayInt", "wxBaseArray" },
    };
    for (const auto& [generated_name, base_name]: GENERATED_ARRAY_CLASSES)
    {
        if (class_name == generated_name)
        {
            found = index.classes.find(std::string(base_name));
            if (found != index.classes.end())
            {
                return &found->second;
            }
        }
    }
    return nullptr;
}

std::vector<WxOwnedMember> CollectPublicMembers(const WxHeaderIndex& index,
                                                const std::string& class_name)
{
    std::vector<WxOwnedMember> members;
    std::vector<std::string> pending;
    std::set<std::string> visited;

    const WxHeaderClass* const root_class = FindWxHeaderClass(index, class_name);
    if (root_class == nullptr)
    {
        return members;
    }
    pending.push_back(root_class->name);

    size_t position = 0;
    while (position < pending.size())
    {
        const std::string current = pending[position];
        ++position;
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
        // C++ constructors and destructors are not inherited: a derived class does not declare
        // its ancestors' constructors, and it cannot be constructed or destroyed through them.
        // Only the demanded class's own ctor/dtor declarations are part of its surface, so
        // skip an ancestor's. `wx_header_index` classifies `virtual ~X()` as a `ctor` of X (the
        // extracted name is the class name), so this kind test also drops inherited destructor
        // declarations. Every other member kind -- static methods, virtuals, fields, operators
        // -- is inherited and stays.
        const bool is_demanded_class = (current == root_class->name);
        for (const WxHeaderMember& member: found->second.members)
        {
            if (!is_demanded_class && (member.kind == "ctor" || member.kind == "dtor"))
            {
                continue;
            }
            members.push_back(WxOwnedMember { .member = &member, .declaring_class = current });
        }
        for (const std::string& base: found->second.bases)
        {
            const WxHeaderClass* const base_class = FindWxHeaderClass(index, base);
            if (base_class)
            {
                pending.push_back(base_class->name);
            }
        }
    }

    return members;
}

std::string SuggestExclusionReason(const WxHeaderMember& member, const std::string& class_name)
{
    const std::string& name = member.name;

    if (member.kind == "operator" || name.starts_with("operator"))
    {
        return "non-portable";
    }
    if (name.starts_with("Do") || name.ends_with("Impl") || name.contains("MSW") ||
        name.contains("GTK") || name.contains("OSX") || (!class_name.empty() && name == class_name))
    {
        return "internal";
    }
    if (member.signature.contains("wxDEPRECATED"))
    {
        return "deprecated-dead";
    }
    if (member.signature.contains("wxVector<") || member.signature.contains("std::") ||
        member.signature.contains("wxStringTokenizer") || member.signature.starts_with("template"))
    {
        return "non-portable";
    }
    if (member.kind == "field")
    {
        return "non-portable";
    }
    return {};
}
