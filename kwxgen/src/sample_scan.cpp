/////////////////////////////////////////////////////////////////////////////
// Purpose:   Shared lexical layer for `audit-samples` and `sample-gate`
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#include "sample_scan.h"

#include <algorithm>
#include <cctype>
#include <utility>

namespace kwxgen::sample_scan
{

    [[nodiscard]] static bool IsWordChar(char character)
    {
        return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_';
    }

    [[nodiscard]] static std::string TrimText(std::string_view text)
    {
        const size_t begin = text.find_first_not_of(" \t\r\n");
        if (begin == std::string_view::npos)
        {
            return {};
        }
        const size_t end = text.find_last_not_of(" \t\r\n");
        return std::string(text.substr(begin, end - begin + 1));
    }

    [[nodiscard]] static size_t SkipSpaces(std::string_view text, size_t position)
    {
        while (position < text.size() &&
               std::isspace(static_cast<unsigned char>(text[position])) != 0)
        {
            ++position;
        }
        return position;
    }

    std::string StripComments(std::string_view text)
    {
        enum class State
        {
            code,
            line_comment,
            block_comment,
            string_literal,
            char_literal
        };

        std::string cleaned(text);
        State state = State::code;
        for (size_t index = 0; index < cleaned.size(); ++index)
        {
            const char current = cleaned[index];
            const char next = (index + 1 < cleaned.size()) ? cleaned[index + 1] : '\0';
            if (current == '\n')
            {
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
                        cleaned[index] = ' ';
                        state = State::line_comment;
                    }
                    else if (current == '/' && next == '*')
                    {
                        cleaned[index] = ' ';
                        cleaned[++index] = ' ';
                        state = State::block_comment;
                    }
                    else if (current == '"')
                    {
                        state = State::string_literal;
                    }
                    else if (current == '\'')
                    {
                        state = State::char_literal;
                    }
                    break;

                case State::line_comment:
                    cleaned[index] = ' ';
                    break;

                case State::block_comment:
                    if (current == '*' && next == '/')
                    {
                        cleaned[index] = ' ';
                        cleaned[++index] = ' ';
                        state = State::code;
                    }
                    else
                    {
                        cleaned[index] = ' ';
                    }
                    break;

                case State::string_literal:
                    if (current == '\\' && next != '\0')
                    {
                        cleaned[index] = ' ';
                        cleaned[++index] = ' ';
                    }
                    else if (current == '"')
                    {
                        state = State::code;
                    }
                    else
                    {
                        cleaned[index] = ' ';
                    }
                    break;

                case State::char_literal:
                    if (current == '\\' && next != '\0')
                    {
                        cleaned[index] = ' ';
                        cleaned[++index] = ' ';
                    }
                    else if (current == '\'')
                    {
                        state = State::code;
                    }
                    else
                    {
                        cleaned[index] = ' ';
                    }
                    break;
            }
        }
        return cleaned;
    }

    std::string StripDisabledBlocks(std::string_view text)
    {
        struct Frame
        {
            bool own_disabled;
            bool constant;
        };

        std::vector<Frame> frames;
        std::string cleaned(text);
        size_t line_begin = 0;
        while (line_begin <= cleaned.size())
        {
            size_t line_end = cleaned.find('\n', line_begin);
            if (line_end == std::string::npos)
            {
                line_end = cleaned.size();
            }
            const std::string trimmed =
                TrimText(std::string_view(cleaned).substr(line_begin, line_end - line_begin));
            bool was_disabled = false;
            for (const Frame& frame: frames)
            {
                was_disabled = was_disabled || frame.own_disabled;
            }

            if (trimmed.starts_with('#'))
            {
                size_t scan = 1;
                while (scan < trimmed.size() &&
                       std::isspace(static_cast<unsigned char>(trimmed[scan])) != 0)
                {
                    ++scan;
                }
                const size_t token_begin = scan;
                while (scan < trimmed.size() &&
                       std::isalpha(static_cast<unsigned char>(trimmed[scan])) != 0)
                {
                    ++scan;
                }
                const std::string token = trimmed.substr(token_begin, scan - token_begin);
                const std::string rest = TrimText(std::string_view(trimmed).substr(scan));

                if (token == "if" || token == "ifdef" || token == "ifndef")
                {
                    bool own_disabled = false;
                    bool constant = false;
                    if (token == "if")
                    {
                        if (rest == "0")
                        {
                            own_disabled = true;
                            constant = true;
                        }
                        else if (rest == "1")
                        {
                            constant = true;
                        }
                    }
                    frames.push_back(Frame { .own_disabled = own_disabled, .constant = constant });
                }
                else if (token == "else")
                {
                    if (!frames.empty() && frames.back().constant)
                    {
                        frames.back().own_disabled = !frames.back().own_disabled;
                    }
                }
                else if (token == "elif")
                {
                    if (!frames.empty() && frames.back().constant)
                    {
                        frames.back().own_disabled = rest != "1";
                    }
                }
                else if (token == "endif")
                {
                    if (!frames.empty())
                    {
                        frames.pop_back();
                    }
                }
            }

            bool now_disabled = false;
            for (const Frame& frame: frames)
            {
                now_disabled = now_disabled || frame.own_disabled;
            }
            if (was_disabled || now_disabled)
            {
                for (size_t index = line_begin; index < line_end; ++index)
                {
                    if (cleaned[index] != '\r')
                    {
                        cleaned[index] = ' ';
                    }
                }
            }

            if (line_end >= cleaned.size())
            {
                break;
            }
            line_begin = line_end + 1;
        }
        return cleaned;
    }

    // True when `brace` opens a class or struct body rather than a function body or a nested
    // block: the nearest class/struct keyword before it is on the same statement.
    [[nodiscard]] static bool IsClassBodyBrace(std::string_view text, size_t brace)
    {
        size_t walk = brace;
        while (walk > 0 && std::isspace(static_cast<unsigned char>(text[walk - 1])) != 0)
        {
            --walk;
        }
        if (walk > 0 && text[walk - 1] == ')')
        {
            return false;
        }
        size_t begin = walk;
        while (begin > 0 && text[begin - 1] != ';' && text[begin - 1] != '{' &&
               text[begin - 1] != '}')
        {
            --begin;
        }
        const std::string_view statement = text.substr(begin, walk - begin);
        return statement.find("class ") != std::string_view::npos ||
               statement.find("struct ") != std::string_view::npos;
    }

    std::vector<ReceiverDecl> CollectReceiverTypes(std::string_view text,
                                                   const IsWxClass& is_wx_class)
    {
        std::vector<ReceiverDecl> receiver_types;
        std::vector<size_t> blocks;
        for (size_t position = 0; position + 2 < text.size(); ++position)
        {
            if (text[position] == '{')
            {
                blocks.push_back(position);
                continue;
            }
            if (text[position] == '}')
            {
                if (!blocks.empty())
                {
                    blocks.pop_back();
                }
                continue;
            }

            if (text[position] == 'w' && text[position + 1] == 'x')
            {
                if (position > 0 && IsWordChar(text[position - 1]))
                {
                    continue;
                }
                size_t end = position + 2;
                while (end < text.size() && IsWordChar(text[end]))
                {
                    ++end;
                }
                if (end == position + 2 ||
                    std::isupper(static_cast<unsigned char>(text[position + 2])) == 0)
                {
                    continue;
                }
                const std::string class_name(text.substr(position, end - position));
                if (!is_wx_class(class_name))
                {
                    continue;
                }
                size_t scan = SkipSpaces(text, end);
                while (scan < text.size() && (text[scan] == '*' || text[scan] == '&'))
                {
                    scan = SkipSpaces(text, scan + 1);
                }
                if (text.compare(scan, 5, "const") == 0 && scan + 5 < text.size() &&
                    std::isspace(static_cast<unsigned char>(text[scan + 5])) != 0)
                {
                    scan = SkipSpaces(text, scan + 5);
                }
                if (scan >= text.size() ||
                    !(std::isalpha(static_cast<unsigned char>(text[scan])) != 0 ||
                      text[scan] == '_'))
                {
                    continue;
                }
                size_t name_end = scan;
                while (name_end < text.size() && IsWordChar(text[name_end]))
                {
                    ++name_end;
                }
                const std::string name(text.substr(scan, name_end - scan));
                const size_t after = SkipSpaces(text, name_end);
                if (after < text.size() &&
                    (text[after] == ';' || text[after] == '=' || text[after] == ',' ||
                     text[after] == ')' || text[after] == ':' || text[after] == '{'))
                {
                    // A class/struct member is reachable from every member function of the
                    // class.
                    std::vector<size_t> block_path = blocks;
                    if (!block_path.empty() && IsClassBodyBrace(text, block_path.back()))
                    {
                        block_path.clear();
                    }
                    receiver_types.push_back(ReceiverDecl { .position = position,
                                                            .block_path = std::move(block_path),
                                                            .name = name,
                                                            .type = class_name });
                }
                continue;
            }

            // `auto* const ruler = new wxStaticText(...)` — infer from the initializer. The
            // declaration is recorded with the brace chain that encloses the `new`, so the name
            // is visible in its own block tree and in no sibling function.
            if (text.compare(position, 4, "new ") != 0)
            {
                continue;
            }
            size_t scan = SkipSpaces(text, position + 4);
            size_t end = scan;
            while (end < text.size() && IsWordChar(text[end]))
            {
                ++end;
            }
            const std::string class_name(text.substr(scan, end - scan));
            const size_t after = SkipSpaces(text, end);
            if (after >= text.size() || text[after] != '(' || !is_wx_class(class_name))
            {
                continue;
            }
            // Walk back over `= ` to the declared name.
            size_t cursor = position;
            while (cursor > 0 && std::isspace(static_cast<unsigned char>(text[cursor - 1])) != 0)
            {
                --cursor;
            }
            if (cursor == 0 || text[cursor - 1] != '=')
            {
                continue;
            }
            --cursor;
            while (cursor > 0 && std::isspace(static_cast<unsigned char>(text[cursor - 1])) != 0)
            {
                --cursor;
            }
            size_t begin = cursor;
            while (begin > 0 && IsWordChar(text[begin - 1]))
            {
                --begin;
            }
            if (begin < cursor)
            {
                receiver_types.push_back(
                    ReceiverDecl { .position = position,
                                   .block_path = blocks,
                                   .name = std::string(text.substr(begin, cursor - begin)),
                                   .type = class_name });
            }
        }
        std::ranges::stable_sort(receiver_types, {}, &ReceiverDecl::position);
        return receiver_types;
    }

    std::string ReceiverTypeAt(const std::vector<ReceiverDecl>& receiver_types,
                               std::string_view name, size_t call_position,
                               const std::vector<size_t>& call_path)
    {
        std::string type;
        for (const ReceiverDecl& declaration: receiver_types)
        {
            if (declaration.position >= call_position)
            {
                break;
            }
            if (std::string_view(declaration.name) != name)
            {
                continue;
            }
            if (declaration.block_path.size() <= call_path.size() &&
                std::equal(declaration.block_path.begin(), declaration.block_path.end(),
                           call_path.begin()))
            {
                type = declaration.type;
            }
        }
        return type;
    }

}  // namespace kwxgen::sample_scan
