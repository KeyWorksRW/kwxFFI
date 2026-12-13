/////////////////////////////////////////////////////////////////////////////
// Purpose:   `kwxgen sample-gate` — the per-language sample compile gate
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#include "sample_gate.h"

#include "audit_samples.h"
#include "deno_check.h"
#include "emitter.h"
#include "file_writer.h"
#include "lang/lang_fortran.h"
#include "lang/lang_go.h"
#include "lang/lang_julia.h"
#include "lang/lang_luajit.h"
#include "lang/lang_rust.h"
#include "lang/lang_typescript.h"
#include "model.h"
#include "sample_scan.h"
#include "wx_header_index.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <locale>
#include <map>
#include <memory>
#include <optional>
#include <print>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <glaze/json.hpp>

#if defined(_WIN32)
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
#endif

namespace fs = std::filesystem;

namespace
{

    constexpr int SKIP_EXIT_CODE = 77;
    constexpr int DEFAULT_DIAGNOSTIC_LINES = 25;
    constexpr int DIAGNOSTIC_LINES_CEILING = 200;
    constexpr size_t TOTAL_PRINTED_DIAGNOSTIC_LINES = 1000;

    constexpr std::array<std::string_view, 6> GATE_LANGUAGES { "fortran", "go",   "julia",
                                                               "lua",     "rust", "typescript" };

    // -------------------------------------------------------------------------
    // Bounded diagnostics.  Per-sample output is capped by --compiler-lines, the whole run by
    // TOTAL_PRINTED_DIAGNOSTIC_LINES; the complete toolchain output always goes to
    // <out>/compiler_logs/ so a bounded stdout never hides a diagnostic.
    // -------------------------------------------------------------------------

    struct DiagnosticPrinter
    {
        size_t per_sample_limit = static_cast<size_t>(DEFAULT_DIAGNOSTIC_LINES);
        size_t total_limit = TOTAL_PRINTED_DIAGNOSTIC_LINES;
        size_t printed = 0;
        size_t suppressed = 0;
        fs::path log_dir;

        void Print(std::string_view line)
        {
            if (printed < total_limit)
            {
                std::println(stderr, "    {}", line);
                ++printed;
                return;
            }
            ++suppressed;
        }

        void ReportSuppressed() const
        {
            if (suppressed != 0)
            {
                std::println(stderr,
                             "    ({} more diagnostic line(s) suppressed; full output in {})",
                             suppressed, log_dir.generic_string());
            }
        }
    };

    // Writes the complete toolchain output to <out_root>/compiler_logs/<lang>_<label>.log with
    // CRLF normalised to LF.  Returns the absolute log path, or an empty path when the log
    // cannot be written.
    // NOLINTNEXTLINE(bugprone-identical-type-multi-param): lang/label are distinct key parts
    [[nodiscard]] fs::path WriteCompilerLog(const fs::path& out_root, std::string_view lang,
                                            std::string_view label, std::string_view output)
    {
        std::error_code error_code;
        const fs::path log_dir = fs::absolute(out_root / "compiler_logs", error_code);
        if (!fs::create_directories(log_dir, error_code) && error_code)
        {
            return {};
        }
        const fs::path log_path = log_dir / (std::string(lang) + "_" + std::string(label) + ".log");

        std::string normalised;
        normalised.reserve(output.size());
        for (const char character: output)
        {
            if (character != '\r')
            {
                normalised += character;
            }
        }

        std::ofstream log_file(log_path, std::ios::binary | std::ios::trunc);
        if (!log_file.is_open())
        {
            return {};
        }
        log_file << normalised;
        return log_path;
    }

    // -------------------------------------------------------------------------
    // Text helpers.  Comment, literal and `#if 0` stripping lives in `sample_scan` so both
    // sample instruments read the same input.
    // -------------------------------------------------------------------------

    [[nodiscard]] bool IsWordChar(char character)
    {
        return std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_';
    }

    [[nodiscard]] std::string TrimText(std::string_view text)
    {
        const size_t begin = text.find_first_not_of(" \t\r\n");
        if (begin == std::string_view::npos)
        {
            return {};
        }
        const size_t end = text.find_last_not_of(" \t\r\n");
        return std::string(text.substr(begin, end - begin + 1));
    }

    [[nodiscard]] std::vector<size_t> BuildLineStarts(std::string_view text)
    {
        std::vector<size_t> starts { 0 };
        for (size_t index = 0; index < text.size(); ++index)
        {
            if (text[index] == '\n')
            {
                starts.push_back(index + 1);
            }
        }
        return starts;
    }

    [[nodiscard]] size_t LineNumberAt(const std::vector<size_t>& line_starts, size_t position)
    {
        const std::vector<size_t>::const_iterator found =
            std::upper_bound(line_starts.begin(), line_starts.end(), position);
        if (found == line_starts.begin())
        {
            return 1;
        }
        return static_cast<size_t>(found - line_starts.begin());
    }

    [[nodiscard]] size_t SkipSpaces(std::string_view text, size_t position)
    {
        while (position < text.size() &&
               std::isspace(static_cast<unsigned char>(text[position])) != 0)
        {
            ++position;
        }
        return position;
    }

    [[nodiscard]] std::string ToLower(std::string_view text)
    {
        std::string lowered(text);
        for (char& character: lowered)
        {
            character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
        }
        return lowered;
    }

    // "WrapSizer" -> "wrap_sizer"; "AddTool2" -> "add_tool2"; "wxFrame" -> "wx_frame".
    [[nodiscard]] std::string SnakeCase(std::string_view text)
    {
        std::string result;
        for (size_t index = 0; index < text.size(); ++index)
        {
            const char character = text[index];
            const bool upper = std::isupper(static_cast<unsigned char>(character)) != 0;
            if (upper && index != 0)
            {
                const char previous = text[index - 1];
                const bool previous_lower =
                    std::islower(static_cast<unsigned char>(previous)) != 0 ||
                    std::isdigit(static_cast<unsigned char>(previous)) != 0;
                const bool next_lower =
                    index + 1 < text.size() &&
                    std::islower(static_cast<unsigned char>(text[index + 1])) != 0;
                if (previous_lower || (next_lower && previous != '_'))
                {
                    result += '_';
                }
            }
            result += static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
        }
        return result;
    }

    // "wxWrapSizer" -> "WrapSizer"
    [[nodiscard]] std::string WithoutWxPrefix(std::string_view class_name)
    {
        if (class_name.starts_with("wx"))
        {
            return std::string(class_name.substr(2));
        }
        return std::string(class_name);
    }

    // -------------------------------------------------------------------------
    // Adapter configuration (tests/sample_gate/<lang>.json)
    // -------------------------------------------------------------------------

    struct SampleGateAdapter
    {
        std::string language;
        std::vector<std::string> toolchain;          // candidate executable names
        std::vector<std::string> version_args;       // args that print the version
        std::vector<std::string> command;            // single command template, if any
        std::string compiler;                        // fortran: the compiler executable
        std::vector<std::string> compile_flags;      // fortran: gfortran flags
        std::vector<std::string> include_paths;      // extra include paths (go cgo)
        std::vector<std::string> clear_environment;  // environment names set empty for the child
        // Members the consumer's hand-written runtime supplies instead of a generated wrapper
        // (Go's wx/event.go implements EvtHandler.Bind/Unbind idiomatically).
        std::map<std::string, std::vector<std::string>> consumer_members;
        // Consumer-owned hand-written runtime files that the emitter deliberately does not
        // generate (Go's wx/types.go, event.go, app.go).  A real consumer build has
        // them, so the isolated gate package must stage the same files to be a fair test.
        // {kwx_root} in consumer_files_root expands to the current working directory.
        std::string consumer_files_root;
        std::vector<std::string> consumer_files;
        int skip_return_code = SKIP_EXIT_CODE;
        int compile_budget_seconds = 300;
        std::string module_layout;
        std::string notes;
    };

    // One generated Go reference, kept so the single package build can attribute a toolchain
    // line back to the sample whose file named it.
    struct GoReference
    {
        std::string sample;
        fs::path path;
    };

    // The outcome of the one `go build` a gate run performs.
    struct GoPackageResult
    {
        int exit_code = 0;
        bool timed_out = false;
        std::string output;
        std::map<std::string, std::vector<std::string>> failures;
        std::vector<std::string> unattributed;
        fs::path log_path;
    };

    [[nodiscard]] bool LoadAdapter(const fs::path& adapters_dir, const std::string& language,
                                   SampleGateAdapter& adapter)
    {
        const fs::path path = adapters_dir / (language + ".json");
        if (!fs::exists(path))
        {
            return false;
        }
        std::string buffer;
        const glz::error_ctx error =
            glz::read_file_json<glz::opts { .error_on_unknown_keys = false }>(
                adapter, path.string(), buffer);
        if (error)
        {
            std::println(stderr, "Error reading adapter '{}': {}", path.generic_string(),
                         glz::format_error(error, buffer));
            return false;
        }
        return true;
    }

    // -------------------------------------------------------------------------
    // Model index
    // -------------------------------------------------------------------------

    struct GateModel
    {
        std::unordered_set<std::string> class_names;
        std::unordered_map<std::string, std::string> parent_of;
        std::unordered_map<std::string, std::vector<std::string>> mixins_of;
        // class -> member -> first wrapper declaration
        std::map<std::string, std::map<std::string, const FunctionDecl*>> methods_of;
        std::map<std::string, const FunctionDecl*> method_owner_by_name;
        std::unordered_set<std::string> method_names;
        std::unordered_set<std::string> constants;
        std::unordered_set<std::string> events;
        std::unordered_set<std::string> keys;
    };

    [[nodiscard]] GateModel BuildGateModel(const ParsedFFI& ffi)
    {
        GateModel model;
        for (const auto& [child, parent]: ffi.parent_map)
        {
            model.parent_of[child] = parent;
            model.class_names.insert(child);
            if (!parent.empty())
            {
                model.class_names.insert(parent);
            }
        }
        for (const auto& [name, mixins]: ffi.mixin_map)
        {
            model.class_names.insert(name);
            model.mixins_of[name] = mixins;
        }
        for (const ClassInfo& cls: ffi.classes)
        {
            model.class_names.insert(cls.name);
            for (const FunctionDecl& function: cls.methods)
            {
                if (function.method_name.empty())
                {
                    continue;
                }
                model.methods_of[cls.name].emplace(function.method_name, &function);
                model.method_names.insert(function.method_name);
                model.method_owner_by_name.emplace(function.method_name, &function);
            }
        }
        for (const FunctionDecl& function: ffi.free_functions)
        {
            if (!function.method_name.empty())
            {
                model.method_names.insert(function.method_name);
            }
        }
        for (const ConstantDecl& constant: ffi.constants)
        {
            model.constants.insert(constant.constant_name);
            model.constants.insert(constant.export_name);
            if (constant.constant_name.starts_with("wx"))
            {
                model.constants.insert(constant.constant_name.substr(2));
            }
        }
        for (const EventDecl& event: ffi.events)
        {
            model.events.insert(event.event_name);
        }
        for (const KeyDecl& key: ffi.keys)
        {
            model.keys.insert(key.key_name);
        }
        return model;
    }

    // Receiver class, then its parents, then its mixins (breadth first, deterministic).
    [[nodiscard]] std::vector<std::string> ClassChain(const GateModel& model,
                                                      const std::string& class_name)
    {
        std::vector<std::string> chain;
        std::set<std::string> seen;
        std::vector<std::string> pending { class_name };
        while (!pending.empty())
        {
            std::string current = pending.front();  // NOLINT(misc-const-correctness): popped below
            pending.erase(pending.begin());
            if (current.empty() || !seen.insert(current).second)
            {
                continue;
            }
            chain.push_back(current);
            const std::unordered_map<std::string, std::string>::const_iterator parent =
                model.parent_of.find(current);
            if (parent != model.parent_of.end())
            {
                pending.push_back(parent->second);
            }
            const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixins =
                model.mixins_of.find(current);
            if (mixins != model.mixins_of.end())
            {
                pending.insert(pending.end(), mixins->second.begin(), mixins->second.end());
            }
        }
        return chain;
    }

    // A macro parameter such as `TSize(width, height)` expands to more than one C argument.
    [[nodiscard]] size_t ParamArity(const Param& param)
    {
        if (param.macro_name.empty() || param.macro_arg.empty())
        {
            return 1;
        }
        size_t count = 1;
        for (const char character: param.macro_arg)
        {
            if (character == ',')
            {
                ++count;
            }
        }
        return count;
    }

    [[nodiscard]] bool HasSelfParam(const FunctionDecl& function)
    {
        return !function.params.empty() && function.params.front().macro_name == "TSelf";
    }

    [[nodiscard]] size_t ExpandedArity(const FunctionDecl& function)
    {
        size_t arity = 0;
        for (const Param& param: function.params)
        {
            arity += ParamArity(param);
        }
        return arity;
    }

    [[nodiscard]] std::string JoinedParamTypes(const FunctionDecl& function)
    {
        std::string joined;
        for (const Param& param: function.params)
        {
            if (!joined.empty())
            {
                joined += ", ";
            }
            joined += param.raw_type;
        }
        return joined;
    }

    // -------------------------------------------------------------------------
    // Sample scanning
    // -------------------------------------------------------------------------

    struct Occurrence
    {
        std::string kind;  // class | method | constant | event | key
        std::string symbol;
        std::string receiver;
        std::string location;
        size_t argc = 0;
        bool blocking = false;
        bool constructed = false;
        std::string note;
    };

    [[nodiscard]] std::string ReceiverNameBefore(const std::string& text, size_t position)
    {
        size_t scan = position;
        while (scan > 0 && std::isspace(static_cast<unsigned char>(text[scan - 1])) != 0)
        {
            --scan;
        }
        const size_t end = scan;
        while (scan > 0 && IsWordChar(text[scan - 1]))
        {
            --scan;
        }
        return text.substr(scan, end - scan);
    }

    // Name of the wx class whose temporary is called at `position` when the text before the
    // operator ends in `wxClass(...)` — `wxSizerFlags(100).Centre(` must resolve to
    // wxSizerFlags, otherwise a real missing member would be filed as advisory.
    [[nodiscard]] std::string TemporaryReceiverClass(const std::string& text, size_t position,
                                                     const WxHeaderIndex& header_index)
    {
        size_t scan = position;
        while (scan > 0 && std::isspace(static_cast<unsigned char>(text[scan - 1])) != 0)
        {
            --scan;
        }
        if (scan == 0 || text[scan - 1] != ')')
        {
            return {};
        }
        // Walk back to the matching '(' and take the identifier before it.
        int depth = 0;
        size_t open = scan - 1;
        for (; open > 0; --open)
        {
            const char character = text[open - 1];
            if (character == ')')
            {
                ++depth;
            }
            else if (character == '(')
            {
                if (depth == 0)
                {
                    break;
                }
                --depth;
            }
        }
        if (open == 0)
        {
            return {};
        }
        size_t end = open - 1;
        while (end > 0 && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0)
        {
            --end;
        }
        size_t begin = end;
        while (begin > 0 && IsWordChar(text[begin - 1]))
        {
            --begin;
        }
        const std::string candidate = text.substr(begin, end - begin);
        if (header_index.classes.contains(candidate))
        {
            return candidate;
        }
        return {};
    }

    [[nodiscard]] size_t CountArguments(const std::string& text, size_t open_paren)
    {
        int depth = 0;
        bool in_string = false;
        size_t count = 0;
        bool saw_content = false;
        for (size_t index = open_paren; index < text.size(); ++index)
        {
            const char character = text[index];
            if (in_string)
            {
                if (character == '\\')
                {
                    ++index;
                }
                else if (character == '"')
                {
                    in_string = false;
                }
                continue;
            }
            if (character == '"')
            {
                in_string = true;
                saw_content = true;
                continue;
            }
            if (character == '(' || character == '[' || character == '{')
            {
                ++depth;
                if (depth == 1 && character == '(')
                {
                    continue;
                }
                saw_content = true;
                continue;
            }
            if (character == ')' || character == ']' || character == '}')
            {
                --depth;
                if (depth == 0)
                {
                    return saw_content ? count + 1 : 0;
                }
                continue;
            }
            if (depth == 1 && character == ',')
            {
                ++count;
                continue;
            }
            if (depth == 1 && std::isspace(static_cast<unsigned char>(character)) == 0)
            {
                saw_content = true;
            }
        }
        return 0;
    }

    // A class token is a construction site when it is followed by `(` (`wxFrame(nullptr, ...)`)
    // or preceded by `new` (`new wxMenu;`).  A mere declarator (`wxSizer * const sizer`) is not.
    [[nodiscard]] bool IsConstructionSite(const std::string& text, size_t token_begin,
                                          size_t token_end)
    {
        const size_t after = SkipSpaces(text, token_end);
        if (after < text.size() && text[after] == '(')
        {
            return true;
        }
        size_t before = token_begin;
        while (before > 0 && std::isspace(static_cast<unsigned char>(text[before - 1])) != 0)
        {
            --before;
        }
        if (before >= 3 && text.compare(before - 3, 3, "new") == 0)
        {
            return true;
        }
        return false;
    }

    void AddOccurrence(std::vector<Occurrence>& occurrences, const Occurrence& occurrence)
    {
        for (const Occurrence& existing: occurrences)
        {
            if (existing.kind == occurrence.kind && existing.symbol == occurrence.symbol &&
                existing.receiver == occurrence.receiver &&
                existing.location == occurrence.location)
            {
                return;
            }
        }
        occurrences.push_back(occurrence);
    }

    void ScanSampleText(const std::string& text, const std::string& file_label,
                        const WxHeaderIndex& header_index,
                        const std::vector<kwxgen::sample_scan::ReceiverDecl>& receiver_types,
                        std::vector<Occurrence>& occurrences)
    {
        const std::vector<size_t> line_starts = BuildLineStarts(text);
        // The brace block the scan is currently inside, so a declaration is only used for a call
        // in a block that can see it (see ReceiverTypeAt).
        std::vector<size_t> call_blocks;

        // Instance member calls and factory calls.
        for (size_t position = 0; position + 1 < text.size(); ++position)
        {
            if (text[position] == '{')
            {
                call_blocks.push_back(position);
            }
            else if (text[position] == '}' && !call_blocks.empty())
            {
                call_blocks.pop_back();
            }
            const bool arrow = text[position] == '-' && text[position + 1] == '>';
            const bool is_member_operator = text[position] == '.';
            if (!arrow && !is_member_operator)
            {
                continue;
            }
            if (is_member_operator && position > 0 &&
                (std::isdigit(static_cast<unsigned char>(text[position - 1])) != 0 ||
                 text[position - 1] == '.'))
            {
                continue;
            }
            const size_t scan = SkipSpaces(text, position + (arrow ? 2 : 1));
            if (scan >= text.size() ||
                !(std::isalpha(static_cast<unsigned char>(text[scan])) != 0 || text[scan] == '_'))
            {
                continue;
            }
            size_t name_end = scan;
            while (name_end < text.size() && IsWordChar(text[name_end]))
            {
                ++name_end;
            }
            const std::string member = text.substr(scan, name_end - scan);
            const size_t open = SkipSpaces(text, name_end);
            if (open >= text.size() || text[open] != '(')
            {
                continue;
            }

            std::string receiver;
            const std::string name = ReceiverNameBefore(text, position);
            if (!name.empty() && name != "this")
            {
                receiver = kwxgen::sample_scan::ReceiverTypeAt(receiver_types, name, position,
                                                               call_blocks);
            }
            if (receiver.empty())
            {
                receiver = TemporaryReceiverClass(text, position, header_index);
            }

            Occurrence occurrence;
            occurrence.kind = "method";
            occurrence.symbol = member;
            occurrence.receiver = receiver;
            occurrence.location =
                file_label + ":" + std::to_string(LineNumberAt(line_starts, position));
            occurrence.argc = CountArguments(text, open);
            occurrence.blocking = !receiver.empty();
            occurrence.note = occurrence.blocking ? std::string() : "receiver type unknown";
            AddOccurrence(occurrences, occurrence);
        }

        // Static calls: `wxClass::Member(`.
        for (size_t position = 0; position + 2 < text.size(); ++position)
        {
            if (text[position] != 'w' || text[position + 1] != 'x')
            {
                continue;
            }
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
            const std::string class_name = text.substr(position, end - position);
            if (!header_index.classes.contains(class_name))
            {
                continue;
            }
            size_t scan = SkipSpaces(text, end);
            if (scan + 1 >= text.size() || text[scan] != ':' || text[scan + 1] != ':')
            {
                continue;
            }
            scan = SkipSpaces(text, scan + 2);
            if (scan >= text.size() ||
                !(std::isalpha(static_cast<unsigned char>(text[scan])) != 0 || text[scan] == '_'))
            {
                continue;
            }
            size_t name_end = scan;
            while (name_end < text.size() && IsWordChar(text[name_end]))
            {
                ++name_end;
            }
            const std::string member = text.substr(scan, name_end - scan);
            const size_t open = SkipSpaces(text, name_end);
            if (open >= text.size() || text[open] != '(')
            {
                continue;
            }
            Occurrence occurrence;
            occurrence.kind = "method";
            occurrence.symbol = member;
            occurrence.receiver = class_name;
            occurrence.location =
                file_label + ":" + std::to_string(LineNumberAt(line_starts, position));
            occurrence.argc = CountArguments(text, open);
            occurrence.blocking = false;
            occurrence.note = "static call: target-language spelling is adapter-owned";
            AddOccurrence(occurrences, occurrence);
        }

        // Class tokens and constants.
        for (size_t position = 0; position + 2 < text.size(); ++position)
        {
            if (text[position] != 'w' || text[position + 1] != 'x')
            {
                continue;
            }
            if (position > 0 && IsWordChar(text[position - 1]))
            {
                continue;
            }
            const bool class_like =
                std::isupper(static_cast<unsigned char>(text[position + 2])) != 0;
            size_t end = position + 2;
            while (end < text.size() && IsWordChar(text[end]))
            {
                ++end;
            }
            if (end == position + 2)
            {
                continue;
            }
            const std::string token = text.substr(position, end - position);
            const size_t token_begin = position;
            position = end - 1;

            const size_t after = SkipSpaces(text, end);
            const bool scoped =
                after + 1 < text.size() && text[after] == ':' && text[after + 1] == ':';

            Occurrence occurrence;
            occurrence.location =
                file_label + ":" + std::to_string(LineNumberAt(line_starts, position));

            if (class_like && header_index.classes.contains(token))
            {
                occurrence.kind = "class";
                occurrence.symbol = token;
                occurrence.blocking = !scoped;
                occurrence.constructed = !scoped && IsConstructionSite(text, token_begin, end);
                occurrence.note = scoped ? "class used as a scope" : std::string();
                AddOccurrence(occurrences, occurrence);
                continue;
            }

            bool all_upper = true;
            for (size_t index = 2; index < token.size(); ++index)
            {
                if (std::islower(static_cast<unsigned char>(token[index])) != 0)
                {
                    all_upper = false;
                    break;
                }
            }
            if (!all_upper || token.size() < 5)
            {
                continue;
            }
            occurrence.kind = token.starts_with("wxEVT_") ? "event" : "constant";
            occurrence.symbol = token;
            occurrence.blocking = false;
            occurrence.note = "constants are owned by audit-samples";
            AddOccurrence(occurrences, occurrence);
        }

        // WXK_* and EVT_*(...) are advisory for the same reason.
        for (size_t position = 0; position + 4 < text.size(); ++position)
        {
            const bool key_token = text.compare(position, 4, "WXK_") == 0;
            const bool event_macro = text.compare(position, 4, "EVT_") == 0;
            if (!key_token && !event_macro)
            {
                continue;
            }
            if (position > 0 && IsWordChar(text[position - 1]))
            {
                continue;
            }
            size_t end = position + 4;
            while (end < text.size() && IsWordChar(text[end]))
            {
                ++end;
            }
            if (end == position + 4)
            {
                continue;
            }
            Occurrence occurrence;
            occurrence.kind = key_token ? "key" : "event";
            occurrence.symbol = text.substr(position, end - position);
            occurrence.location =
                file_label + ":" + std::to_string(LineNumberAt(line_starts, position));
            occurrence.blocking = false;
            occurrence.note = key_token ? "keys are owned by audit-samples" :
                                          "event-table macro; use Bind with the wxEVT_* id";
            AddOccurrence(occurrences, occurrence);
            position = end - 1;
        }
    }

    // -------------------------------------------------------------------------
    // Generated binding index
    // -------------------------------------------------------------------------

    struct GeneratedTree
    {
        fs::path root;
        std::vector<std::pair<fs::path, std::string>> files;
        std::map<std::string, std::string> by_name;  // file name -> contents
        std::string all_text;

        [[nodiscard]] const std::string* FileNamed(const std::string& name) const
        {
            const std::map<std::string, std::string>::const_iterator found = by_name.find(name);
            return found == by_name.end() ? nullptr : &found->second;
        }
    };

    [[nodiscard]] GeneratedTree IndexGeneratedTree(const fs::path& root)
    {
        GeneratedTree tree;
        tree.root = root;
        std::error_code error_code;
        if (!fs::exists(root, error_code))
        {
            return tree;
        }
        for (const fs::directory_entry& entry: fs::recursive_directory_iterator(
                 root, fs::directory_options::skip_permission_denied, error_code))
        {
            if (!entry.is_regular_file(error_code))
            {
                continue;
            }
            const std::string name = entry.path().filename().string();
            if (!entry.path().extension().empty() && entry.path().extension() != ".ts" &&
                entry.path().extension() != ".go" && entry.path().extension() != ".rs" &&
                entry.path().extension() != ".jl" && entry.path().extension() != ".lua" &&
                entry.path().extension() != ".f90")
            {
                continue;
            }
            const std::ifstream input(entry.path(), std::ios::binary);
            if (!input.is_open())
            {
                continue;
            }
            std::ostringstream buffer;
            buffer << input.rdbuf();
            std::string text = buffer.str();
            tree.by_name.emplace(name, text);
            tree.all_text += text;
            tree.files.emplace_back(entry.path(), std::move(text));
        }
        return tree;
    }

    // `--only-sample` accepts one name or a comma-separated list (the cheap per-PR subset
    // runs one invocation per language over several samples).
    [[nodiscard]] bool SampleMatchesOnlyList(const std::string& only_list,
                                             const std::string& sample)
    {
        size_t start = 0;
        while (start <= only_list.size())
        {
            const size_t separator = only_list.find(',', start);
            const std::string candidate = TrimText(only_list.substr(
                start, separator == std::string::npos ? std::string::npos : separator - start));
            if (!candidate.empty() && candidate == sample)
            {
                return true;
            }
            if (separator == std::string::npos)
            {
                break;
            }
            start = separator + 1;
        }
        return false;
    }

    // -------------------------------------------------------------------------
    // Per-language naming and presence
    // -------------------------------------------------------------------------

    [[nodiscard]] std::string TsFactoryName(const std::string& class_name,
                                            const std::string& method_name)
    {
        // The TypeScript emitter names a factory from the C constructor's semantic suffix:
        // wxBrush_CreateDefault -> createWxBrushDefault, wxFrame_Create -> createWxFrame.
        std::string suffix = method_name;
        if (suffix.starts_with("Create"))
        {
            suffix = suffix.substr(6);
        }
        return "createWx" + WithoutWxPrefix(class_name) + suffix;
    }

    [[nodiscard]] std::string TsClassFile(const std::string& class_name)
    {
        return class_name + "_gen.ts";
    }

    [[nodiscard]] std::string GoTypeName(const std::string& class_name)
    {
        return WithoutWxPrefix(class_name);
    }

    [[nodiscard]] std::string RustModuleName(const std::string& class_name)
    {
        return SnakeCase(WithoutWxPrefix(class_name));
    }

    [[nodiscard]] std::string JuliaClassFile(const std::string& class_name)
    {
        return "wx" + ToLower(WithoutWxPrefix(class_name)) + "_gen.jl";
    }

    [[nodiscard]] std::string LuaClassFile(const std::string& class_name)
    {
        return "wx" + ToLower(WithoutWxPrefix(class_name)) + "_gen.lua";
    }

    [[nodiscard]] std::string FortranProcedure(const std::string& class_name,
                                               const std::string& member)
    {
        return "wx_" + SnakeCase(WithoutWxPrefix(class_name)) + "_" + SnakeCase(member);
    }

    [[nodiscard]] std::string FortranModule(const std::string& class_name)
    {
        // Must match FortranClassModuleName: wx_string is the hand-written string runtime,
        // so the generated wxString wrappers live in wx_string_methods; wx_app is the
        // conventional consumer lifecycle module, so the wrappers live in wx_app_methods.
        if (class_name == "wxString")
        {
            return "wx_string_methods";
        }
        if (class_name == "wxApp")
        {
            return "wx_app_methods";
        }
        return "wx_" + SnakeCase(WithoutWxPrefix(class_name));
    }

    // The derived type declared for a class in kwx_types_*.f90.
    [[nodiscard]] std::string FortranTypeName(const std::string& class_name)
    {
        return "wx" + ToLower(WithoutWxPrefix(class_name)) + "_t";
    }

    // Where the Fortran type `<lower>_t` is declared (kwx_types_*.f90).
    struct FortranTypeIndex
    {
        std::map<std::string, std::string> module_of_type;
    };

    [[nodiscard]] FortranTypeIndex BuildFortranTypeIndex(const GeneratedTree& tree)
    {
        FortranTypeIndex index;
        for (const auto& [path, text]: tree.files)
        {
            if (!path.filename().string().starts_with("kwx_types"))
            {
                continue;
            }
            // module <name>
            const size_t module_position = text.find("module ");
            if (module_position == std::string::npos)
            {
                continue;
            }
            size_t module_end = module_position + 7;
            while (module_end < text.size() && IsWordChar(text[module_end]))
            {
                ++module_end;
            }
            const std::string module_name =
                text.substr(module_position + 7, module_end - module_position - 7);
            for (size_t scan = 0;;)
            {
                scan = text.find(":: ", scan);
                if (scan == std::string::npos)
                {
                    break;
                }
                const size_t begin = scan + 3;
                size_t end = begin;
                while (end < text.size() && IsWordChar(text[end]))
                {
                    ++end;
                }
                const std::string type_name = text.substr(begin, end - begin);
                if (type_name.ends_with("_t"))
                {
                    index.module_of_type.emplace(type_name, TrimText(module_name));
                }
                scan = end;
            }
        }
        return index;
    }

    [[nodiscard]] bool ContainsToken(const std::string& text, const std::string& needle)
    {
        return text.find(needle) != std::string::npos;
    }

    // Does the generated binding export this member (or factory) for the declaring class?
    // `c_func` is the C export the model names for the member; the dynamic backends (Julia,
    // Lua) expose that name directly, so it is the anchor they are checked against.
    struct MemberQuery
    {
        std::string language;
        std::string class_name;
        std::string member;
        std::string c_func;
        bool factory = false;
    };

    [[nodiscard]] bool BindingExportsMember(const MemberQuery& query, const GeneratedTree& tree)
    {
        const std::string& language = query.language;
        const std::string& class_name = query.class_name;
        const std::string& member = query.member;
        const std::string& c_func = query.c_func;
        const bool factory = query.factory;
        if (language == "typescript")
        {
            const std::string* file = tree.FileNamed(TsClassFile(class_name));
            if (file == nullptr)
            {
                return false;
            }
            if (factory)
            {
                // A factory may live in the class module or in kwx_helpers_gen.ts (wxString).
                return ContainsToken(tree.all_text, TsFactoryName(class_name, member) + "(");
            }
            return ContainsToken(*file, " " + member + "(");
        }
        if (language == "go")
        {
            if (factory)
            {
                // The emitter names a plain constructor New<Type> and a named one
                // New<Type><Suffix> (CreateDefault -> NewIconDefault).
                const std::string suffix = member.starts_with("Create") ? member.substr(6) : member;
                return ContainsToken(tree.all_text,
                                     "func New" + GoTypeName(class_name) + suffix + "(");
            }
            return ContainsToken(tree.all_text,
                                 "func (o *" + GoTypeName(class_name) + ") " + member + "(");
        }
        if (language == "rust")
        {
            const std::string* sys_file = tree.FileNamed("sys.rs");
            if (sys_file != nullptr && !c_func.empty() &&
                ContainsToken(*sys_file, "pub fn " + c_func + "("))
            {
                return true;
            }
            const std::string* file = tree.FileNamed(RustModuleName(class_name) + ".rs");
            if (file == nullptr)
            {
                return false;
            }
            return ContainsToken(*file, "pub fn " + SnakeCase(member) + "(");
        }
        if (language == "julia")
        {
            const std::string* file = tree.FileNamed("classes_gen.jl");
            if (file == nullptr)
            {
                return false;
            }
            const std::string symbol = c_func.empty() ? member : c_func;
            // Julia emits a parameterless factory as the short form `symbol() = ccall(...)`,
            // so both the long `function symbol(` and the short `symbol(` spellings count.
            return ContainsToken(*file, "function " + symbol + "(") ||
                   ContainsToken(*file, "\n" + symbol + "(");
        }
        if (language == "lua")
        {
            const std::string* file = tree.FileNamed("kwxffi_gen.lua");
            const std::string symbol = c_func.empty() ? member : c_func;
            return (file != nullptr && ContainsToken(*file, symbol)) ||
                   ContainsToken(tree.all_text, symbol);
        }
        if (language == "fortran")
        {
            return ContainsToken(tree.all_text,
                                 "public :: " +
                                     FortranProcedure(class_name, factory ? "Create" : member)) ||
                   ContainsToken(tree.all_text, FortranProcedure(class_name, member));
        }
        return true;
    }

    // The exclusion ledger is the authority `audit-samples --require-zero` uses: a demanded
    // symbol with a ledger row is not a surface gap. `sample-gate` reads the same ledger so the
    // two instruments cannot disagree about a `language-native` spelling (`wxString.empty`), a
    // template class (`wxCustomBackgroundWindow`) or an `internal`/`platform-absent` member.
    // The lookup walks the same class chain as the gate's own member resolution.
    struct ExclusionRows
    {
        std::map<std::pair<std::string, std::string>, std::string> rows;
    };

    [[nodiscard]] ExclusionRows LoadExclusionRows(const fs::path& path)
    {
        ExclusionRows ledger;
        std::ifstream input(path);
        if (!input.is_open())
        {
            return ledger;
        }
        std::string line;
        while (std::getline(input, line))
        {
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }
            if (line.empty() || line.starts_with('#'))
            {
                continue;
            }
            const size_t first_tab = line.find('\t');
            const size_t second_tab = (first_tab == std::string::npos) ?
                                          std::string::npos :
                                          line.find('\t', first_tab + 1);
            if (second_tab == std::string::npos)
            {
                continue;
            }
            const std::string class_name = line.substr(0, first_tab);
            const std::string member = line.substr(first_tab + 1, second_tab - first_tab - 1);
            ledger.rows[{ class_name, member }] = "excluded";
        }
        return ledger;
    }

    [[nodiscard]] bool IsExcludedInChain(const ExclusionRows& ledger, const GateModel& model,
                                         const std::string& class_name, const std::string& member)
    {
        std::vector<std::string> pending { class_name };
        std::set<std::string> visited;
        while (!pending.empty())
        {
            std::string current = pending.front();  // NOLINT(misc-const-correctness)
            pending.erase(pending.begin());
            if (current.empty() || !visited.insert(current).second)
            {
                continue;
            }
            if (ledger.rows.contains({ current, member }) || ledger.rows.contains({ current, "*" }))
            {
                return true;
            }
            const std::unordered_map<std::string, std::string>::const_iterator parent =
                model.parent_of.find(current);
            if (parent != model.parent_of.end() && !parent->second.empty())
            {
                pending.push_back(parent->second);
            }
            const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixins =
                model.mixins_of.find(current);
            if (mixins != model.mixins_of.end())
            {
                pending.insert(pending.end(), mixins->second.begin(), mixins->second.end());
            }
        }
        return ledger.rows.contains({ "*", member });
    }

    // The wx headers decide whether a demanded name is a real surface gap or a sample-local
    // / STL member on a wx-typed variable.  The audit command makes the same distinction
    // (`uncertain` vs `c-surface`); the gate must not turn `vector::push_back` on a
    // wxArrayString-typed local into a missing export.
    struct HeaderMemberCache
    {
        const WxHeaderIndex& index;
        std::map<std::string, std::set<std::string>> members_of;

        [[nodiscard]] bool Declares(const std::string& class_name, const std::string& member)
        {
            std::set<std::string>& members = members_of[class_name];
            if (members.empty())
            {
                for (const WxOwnedMember& owned: CollectPublicMembers(index, class_name))
                {
                    members.insert(owned.member->name);
                }
            }
            return members.contains(member);
        }
    };

    // -------------------------------------------------------------------------
    // Demand
    // -------------------------------------------------------------------------

    enum class DemandStatus
    {
        resolved,
        missing_class,
        missing_member,
        missing_export
    };

    struct DemandItem
    {
        std::string kind;       // class | member | factory
        std::string symbol;     // C++ member or class name
        std::string receiver;   // demanded class
        std::string declaring;  // class that declares the wrapper
        std::string location;
        std::string c_func_name;
        const FunctionDecl* declaration = nullptr;
        DemandStatus status = DemandStatus::resolved;
        // A demanded symbol the exclusion ledger classifies (language-native, non-portable,
        // internal, platform-absent, deprecated-dead) is not a surface gap. It is skipped when
        // the reference is emitted, exactly as `audit-samples --require-zero` accepts it.
        bool excluded = false;
        std::string detail;
        size_t argc_at_call_site = 0;
    };

    struct SampleDemand
    {
        std::string sample;
        std::vector<DemandItem> items;
        std::vector<Occurrence> notes;
    };

    // -------------------------------------------------------------------------
    // Reference emission
    // -------------------------------------------------------------------------

    [[nodiscard]] std::string MakePlaceholders(size_t count, const std::string& placeholder)
    {
        std::string list;
        for (size_t index = 0; index < count; ++index)
        {
            if (!list.empty())
            {
                list += ", ";
            }
            list += placeholder;
        }
        return list;
    }

    [[nodiscard]] std::string EmitTypeScriptReference(const SampleDemand& demand,
                                                      const GeneratedTree& tree)
    {
        std::ostringstream out;
        // The global locale groups thousands (_gate_m1,000), which is not an identifier.
        out.imbue(std::locale::classic());
        out << "// kwxgen sample-gate reference for sample \"" << demand.sample << "\".\n";
        out << "// Generated file: the sample is the source of truth, not this file.\n";
        out << "// Every demanded class and member is named below; a missing binding\n";
        out << "// fails `deno check` with the symbol in the diagnostic.\n\n";

        std::set<std::string> classes;
        std::map<std::string, std::string> factory_names;  // short class name -> factory
        for (const DemandItem& item: demand.items)
        {
            if (item.excluded)
            {
                continue;
            }
            if (item.kind == "class" && item.status != DemandStatus::missing_class)
            {
                classes.insert(item.symbol);
            }
            if (item.kind == "factory")
            {
                factory_names[WithoutWxPrefix(item.receiver)] =
                    TsFactoryName(item.receiver, item.symbol);
            }
        }
        // A factory the class module does not export lives in the shared helpers module.
        std::set<std::string> helper_factories;
        for (const auto& [short_name, factory_name]: factory_names)
        {
            // Only an actual export counts: a class module may *call* the shared helper
            // (`wxString_gen.ts` calls `createWxString` in every string-taking method)
            // without exporting it, and importing it from there fails `deno check`.
            const std::string* class_file = tree.FileNamed("wx" + short_name + "_gen.ts");
            if (class_file == nullptr ||
                !ContainsToken(*class_file, "export function " + factory_name + "("))
            {
                helper_factories.insert(short_name);
            }
        }
        for (const std::string& class_name: classes)
        {
            std::string names = class_name;
            const std::string short_name = WithoutWxPrefix(class_name);
            const std::map<std::string, std::string>::const_iterator factory =
                factory_names.find(short_name);
            if (factory != factory_names.end() && !helper_factories.contains(short_name))
            {
                names += ", " + factory->second;
            }
            out << "import { " << names << " } from \"./" << TsClassFile(class_name) << "\";\n";
        }
        for (const std::string& short_name: helper_factories)
        {
            out << "import { " << factory_names[short_name]
                << " } from \"./kwx_helpers_gen.ts\";\n";
        }
        out << "\n";

        size_t counter = 0;
        for (const DemandItem& item: demand.items)
        {
            if (item.excluded)
            {
                continue;
            }
            out << "// " << item.kind << " " << item.receiver;
            if (item.kind != "class")
            {
                out << "." << item.symbol;
            }
            out << " at " << item.location;
            if (item.declaration != nullptr)
            {
                out << " params: " << JoinedParamTypes(*item.declaration);
            }
            out << "\n";

            if (item.kind == "class")
            {
                if (item.status == DemandStatus::missing_class)
                {
                    out << "declare const _gate_c" << counter++ << ": " << item.symbol
                        << ";  // MISSING class\n";
                }
                else
                {
                    out << "declare const _gate_c" << counter++ << ": " << item.symbol << ";\n";
                }
                continue;
            }

            if (item.kind == "factory")
            {
                const size_t arity =
                    item.declaration != nullptr ? ExpandedArity(*item.declaration) : 0;
                out << "const _gate_f" << counter++ << " = "
                    << TsFactoryName(item.receiver, item.symbol) << "("
                    << MakePlaceholders(arity, "null as any") << ");\n";
                continue;
            }

            size_t arity = 0;
            if (item.declaration != nullptr)
            {
                arity = ExpandedArity(*item.declaration);
                if (HasSelfParam(*item.declaration))
                {
                    --arity;
                }
            }
            const std::string receiver_type =
                item.status == DemandStatus::missing_class ? item.receiver : item.receiver;
            out << "declare const _gate_o" << counter << ": " << receiver_type << ";\n";
            out << "_gate_o" << counter++ << "." << item.symbol << "("
                << MakePlaceholders(arity, "null as any") << ");\n";
        }

        if (!demand.notes.empty())
        {
            out << "\n// Advisory (not gated by this phase):\n";
            for (const Occurrence& note: demand.notes)
            {
                out << "// NOTE " << note.kind << " " << note.symbol << " at " << note.location;
                if (!note.note.empty())
                {
                    out << " (" << note.note << ")";
                }
                out << "\n";
            }
        }
        return out.str();
    }

    // A Go identifier fragment for a sample name: anything outside [A-Za-z0-9_] becomes '_',
    // a leading digit is escaped with '_', and an empty name becomes "sample".
    [[nodiscard]] std::string GoIdentifierFragment(std::string_view text)
    {
        std::string fragment;
        fragment.reserve(text.size() + 1);
        for (const char character: text)
        {
            const bool valid =
                std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_';
            fragment += (valid ? character : '_');
        }
        if (fragment.empty())
        {
            return "sample";
        }
        if (std::isdigit(static_cast<unsigned char>(fragment.front())) != 0)
        {
            fragment = "_" + fragment;
        }
        return fragment;
    }

    [[nodiscard]] std::string EmitGoReference(const SampleDemand& demand,
                                              std::string_view identifier_namespace)
    {
        // Every emitted identifier carries the sample's namespace so several references can
        // share one Go package without redeclaring _gate_m<n>.
        const std::string prefix = "_gate_" + GoIdentifierFragment(identifier_namespace);
        std::ostringstream out;
        // The global locale groups thousands (_gate_m1,000), which is not an identifier.
        out.imbue(std::locale::classic());
        out << "package wx\n\n// kwxgen sample-gate reference for sample \"" << demand.sample
            << "\".\n// Generated file: the sample is the source of truth, not this file.\n\n";
        out << "import \"unsafe\"\n\nvar _ = unsafe.Pointer(nil)\n\n";

        size_t counter = 0;
        for (const DemandItem& item: demand.items)
        {
            if (item.excluded)
            {
                continue;
            }
            out << "// " << item.kind << " " << item.receiver;
            if (item.kind != "class")
            {
                out << "." << item.symbol;
            }
            out << " at " << item.location << "\n";
            if (item.kind == "class")
            {
                out << "var " << prefix << "_t" << counter++ << " *" << GoTypeName(item.symbol)
                    << "\n";
                continue;
            }
            if (item.kind == "factory")
            {
                // Name the factory the same way BindingExportsMember detected it: a plain
                // constructor is New<Type>, a named one is New<Type><Suffix>
                // (CreateDefault -> NewBrushDefault).  The demand stores the model method
                // name, so strip the Create prefix exactly as the detector does.
                const std::string suffix =
                    item.symbol.starts_with("Create") ? item.symbol.substr(6) : item.symbol;
                out << "var " << prefix << "_f" << counter++ << " = New"
                    << GoTypeName(item.receiver) << suffix << "\n";
                continue;
            }
            out << "var " << prefix << "_m" << counter++ << " = (*" << GoTypeName(item.receiver)
                << ")." << item.symbol << "\n";
        }
        return out.str();
    }

    [[nodiscard]] std::string EmitRustReference(const SampleDemand& demand)
    {
        std::ostringstream out;
        // The global locale groups thousands (_gate_m1,000), which is not an identifier.
        out.imbue(std::locale::classic());
        out << "// kwxgen sample-gate reference for sample \"" << demand.sample << "\".\n";
        out << "// Generated file: the sample is the source of truth, not this file.\n\n";
        out << "#![allow(non_snake_case, dead_code, unused_variables, unused_imports)]\n\n";
        out << "use std::os::raw::*;\n\n";
        out << "#[allow(dead_code)]\npub fn sample_gate_check() {\n";

        size_t counter = 0;
        for (const DemandItem& item: demand.items)
        {
            if (item.excluded)
            {
                continue;
            }
            out << "    // " << item.kind << " " << item.receiver;
            if (item.kind != "class")
            {
                out << "." << item.symbol;
            }
            out << " at " << item.location << "\n";
            if (item.kind == "class")
            {
                out << "    let _gate_t" << counter++
                    << ": Option<crate::" << RustModuleName(item.symbol)
                    << "::" << WithoutWxPrefix(item.symbol) << "> = None;\n";
                continue;
            }
            if (item.c_func_name.empty())
            {
                out << "    let _gate_m" << counter++ << " = crate::sys::" << item.receiver << "_"
                    << item.symbol << ";\n";
                continue;
            }
            out << "    let _gate_m" << counter++ << " = crate::sys::" << item.c_func_name << ";\n";
        }
        out << "}\n";
        return out.str();
    }

    [[nodiscard]] std::string JuliaSymbolName(const DemandItem& item)
    {
        if (!item.c_func_name.empty())
        {
            return item.c_func_name;
        }
        if (item.kind == "class")
        {
            return item.receiver + "_Create";
        }
        return item.receiver + "_" + item.symbol;
    }

    [[nodiscard]] std::string EmitJuliaReference(const SampleDemand& demand)
    {
        std::ostringstream out;
        // The global locale groups thousands (_gate_m1,000), which is not an identifier.
        out.imbue(std::locale::classic());
        out << "# kwxgen sample-gate reference for sample \"" << demand.sample << "\".\n";
        out << "# Generated file: the sample is the source of truth, not this file.\n\n";
        out << "libkwxFFI = \"kwxFFI\"\n";
        out << "include(joinpath(@__DIR__, \"classes_gen.jl\"))\n\n";

        for (const DemandItem& item: demand.items)
        {
            if (item.excluded)
            {
                continue;
            }
            const std::string symbol = JuliaSymbolName(item);
            out << "# " << item.kind << " " << item.receiver;
            if (item.kind != "class")
            {
                out << "." << item.symbol;
            }
            out << " at " << item.location << "\n";
            out << "@assert isdefined(@__MODULE__, :" << symbol << ") \"MISSING " << symbol
                << " for " << item.receiver;
            if (item.kind != "class")
            {
                out << "." << item.symbol;
            }
            out << " (" << item.location << ")\"\n";
            if (item.declaration != nullptr && item.kind != "class")
            {
                out << "@assert length(first(methods(" << symbol
                    << ")).sig.parameters) - 1 == " << (ExpandedArity(*item.declaration))
                    << " \"ARITY " << symbol << " for " << item.receiver << "." << item.symbol
                    << " (" << item.location << ")\"\n";
            }
            out << "\n";
        }
        out << "println(\"sample-gate julia reference OK\")\n";
        return out.str();
    }

    [[nodiscard]] std::string EmitLuaReference(const SampleDemand& demand,
                                               const std::string& library_path)
    {
        std::ostringstream out;
        // The global locale groups thousands (_gate_m1,000), which is not an identifier.
        out.imbue(std::locale::classic());
        out << "-- kwxgen sample-gate reference for sample \"" << demand.sample << "\".\n";
        out << "-- Generated file: the sample is the source of truth, not this file.\n\n";
        // The declarations live in kwxffi_gen; the symbols come from the shared library the
        // gate links against. `ffi.C` does not resolve a library loaded after start-up on this
        // LuaJIT/Windows build, so the reference indexes the `ffi.load` handle directly.
        const std::string library = library_path.empty() ? "kwxFFI" : library_path;
        out << "local ffi = require(\"ffi\")\n";
        out << "require(\"kwxffi_gen\")\n";
        out << "local C = ffi.load([[" << library << "]])\n\n";
        for (const DemandItem& item: demand.items)
        {
            if (item.excluded)
            {
                continue;
            }
            const std::string symbol = JuliaSymbolName(item);
            out << "assert(C." << symbol << " ~= nil, \"MISSING " << symbol << " for "
                << item.receiver;
            if (item.kind != "class")
            {
                out << "." << item.symbol;
            }
            out << " (" << item.location << ")\")\n";
        }
        out << "print(\"sample-gate lua reference OK\")\n";
        return out.str();
    }

    // Fortran dummy declaration for one wrapper parameter.
    [[maybe_unused]] [[nodiscard]] std::string
        FortranDummyDeclaration(const Param& param, size_t index, const FortranTypeIndex& types,
                                const GateModel& model)
    {
        const std::string name = "p" + std::to_string(index);

        if (param.macro_name == "TString")
        {
            return "character(len=*), intent(in) :: " + name;
        }
        if (param.macro_name == "TClass" && param.macro_arg == "wxString" && !param.is_class_out)
        {
            // The wrapper takes the text, not a wxString object.  A TClassOut(wxString) is the
            // opposite direction: the caller passes a wxString the callee fills, so it falls
            // through to the class-typed branch below.
            return "character(len=*), intent(in) :: " + name;
        }
        if (param.macro_name == "TSize" || param.macro_name == "TPoint" ||
            param.macro_name == "TRect" || param.macro_name == "TColorRGB")
        {
            return "integer(c_int), intent(in) :: " + name;
        }
        if (param.macro_name == "TClass" || param.macro_name == "TClassOwned" ||
            param.macro_name == "TClassDef" || param.macro_name == "TSelf")
        {
            const std::string type_name = FortranTypeName(param.macro_arg);
            const std::map<std::string, std::string>::const_iterator found =
                types.module_of_type.find(type_name);
            if (found == types.module_of_type.end())
            {
                return "type(c_ptr), intent(in) :: " + name;
            }
            return "class(" + type_name + "), intent(in) :: " + name;
        }
        if (param.raw_type == "double" || param.raw_type == "TDouble")
        {
            return "real(c_double), intent(in) :: " + name;
        }
        if (param.raw_type == "TBool")
        {
            return "logical, intent(in) :: " + name;
        }
        if (param.raw_type == "size_t")
        {
            return "integer(c_size_t), intent(in) :: " + name;
        }
        if (param.raw_type == "int" || param.raw_type == "TInt" || param.raw_type == "long" ||
            param.raw_type == "short" || param.raw_type == "unsigned" ||
            param.raw_type == "TUInt8" || param.raw_type == "TChar")
        {
            return "integer(c_int), intent(in) :: " + name;
        }
        std::ignore = model;
        return "type(c_ptr), intent(in) :: " + name;
    }

    [[nodiscard]] std::string EmitFortranReference(const SampleDemand& demand,
                                                   const FortranTypeIndex& types,
                                                   const GateModel& model)
    {
        std::ostringstream out;
        // The global locale groups thousands (_gate_m1,000), which is not an identifier.
        out.imbue(std::locale::classic());
        out << "! kwxgen sample-gate reference for sample \"" << demand.sample << "\".\n";
        out << "! Generated file: the sample is the source of truth, not this file.\n";

        // The binding modules themselves are compiled first; this reference only has to prove
        // that every demanded wrapper is exported. Naming each one in a `use ... only:` list is
        // a compile-time existence check, and it avoids inventing dummy calls whose types would
        // have to track the wrapper's own signature generator.
        std::map<std::string, std::set<std::string>> module_procedures;
        for (const DemandItem& item: demand.items)
        {
            if (item.excluded || item.kind == "class")
            {
                continue;
            }
            const std::string declaring = item.declaring.empty() ? item.receiver : item.declaring;
            module_procedures[FortranModule(declaring)].insert(
                FortranProcedure(declaring, item.symbol));
        }

        out << "program kwx_sample_gate\n";
        out << "    use, intrinsic :: iso_c_binding\n";
        for (const auto& [module, procedures]: module_procedures)
        {
            out << "    use " << module << ", only: ";
            bool first = true;
            for (const std::string& procedure: procedures)
            {
                if (!first)
                {
                    out << ", ";
                }
                out << procedure;
                first = false;
            }
            out << "\n";
        }
        out << "    implicit none\n";
        out << "end program kwx_sample_gate\n";
        std::ignore = types;
        std::ignore = model;
        return out.str();
    }

    // -------------------------------------------------------------------------
    // Toolchain handling
    // -------------------------------------------------------------------------

    [[nodiscard]] bool ExecutableExists(const std::string& name)
    {
        if (name.empty())
        {
            return false;
        }
        std::error_code error_code;
        if (fs::exists(name, error_code))
        {
            return true;
        }
        const char* const path_env = std::getenv("PATH");
        if (path_env != nullptr)
        {
            const std::string paths(path_env);
            size_t start = 0;
            while (start <= paths.size())
            {
                const size_t separator = paths.find(';', start);
                const std::string directory = paths.substr(
                    start, separator == std::string::npos ? std::string::npos : separator - start);
                if (!directory.empty())
                {
                    if (fs::exists(fs::path(directory) / name, error_code) ||
                        fs::exists(fs::path(directory) / (name + ".exe"), error_code) ||
                        fs::exists(fs::path(directory) / (name + ".cmd"), error_code) ||
                        fs::exists(fs::path(directory) / (name + ".bat"), error_code))
                    {
                        return true;
                    }
                }
                if (separator == std::string::npos)
                {
                    break;
                }
                start = separator + 1;
            }
        }
#if defined(_WIN32)
        // A Store AppExecutionAlias (julia.exe is a 0-byte reparse point) is not a regular
        // file to std::filesystem on every toolchain; `where` resolves it through the shell.
        const std::string probe = "where " + name + " >nul 2>&1";
        return std::system(probe.c_str()) == 0;
#else
        return false;
#endif
    }

    [[nodiscard]] std::string Quote(const std::string& text)
    {
        return "\"" + text + "\"";
    }

    struct EnvironmentGuard
    {
        std::vector<std::pair<std::string, std::string>> saved;

        explicit EnvironmentGuard(const std::vector<std::string>& names)
        {
#if defined(_WIN32)
            for (const std::string& name: names)
            {
                const char* const value = std::getenv(name.c_str());
                saved.emplace_back(name, value == nullptr ? std::string() : std::string(value));
                std::ignore = _putenv_s(name.c_str(), "");
            }
#else
            for (const std::string& name: names)
            {
                const char* const value = std::getenv(name.c_str());
                saved.emplace_back(name, value == nullptr ? std::string() : std::string(value));
                std::ignore = setenv(name.c_str(), "", 1);
            }
#endif
        }

        ~EnvironmentGuard()
        {
#if defined(_WIN32)
            for (const auto& [name, value]: saved)
            {
                std::ignore = _putenv_s(name.c_str(), value.c_str());
            }
#else
            for (const auto& [name, value]: saved)
            {
                if (value.empty())
                {
                    std::ignore = unsetenv(name.c_str());
                }
                else
                {
                    std::ignore = setenv(name.c_str(), value.c_str(), 1);
                }
            }
#endif
        }
    };

    struct CommandResult
    {
        int exit_code = -1;
        std::string output;
    };

    [[nodiscard]] CommandResult RunCommand(const std::string& command)
    {
        CommandResult result;
        const fs::path log_path = fs::temp_directory_path() / "kwxgen_sample_gate.log";
        const std::string full_command = command + " > " + Quote(log_path.string()) + " 2>&1";
#if defined(_WIN32)
        const int exit_code = std::system(("\"" + full_command + "\"").c_str());
#else
        const int exit_code = std::system(full_command.c_str());
#endif
        result.exit_code = exit_code;
        std::ifstream input(log_path, std::ios::binary);
        if (input.is_open())
        {
            std::ostringstream buffer;
            buffer << input.rdbuf();
            result.output = buffer.str();
        }
        std::error_code error_code;
        std::ignore = fs::remove(log_path, error_code);
        return result;
    }

    // A process that cannot hang the gate.  No shell is involved: the program and its
    // arguments are passed to CreateProcessW directly and the child's stdout/stderr go to a
    // log file, so there is no cmd.exe quote parsing to get wrong.  The child is killed when
    // it exceeds the budget; exit_code is then TIMEOUT_EXIT_CODE so the caller can report
    // SKIP(<toolchain>) instead of failing the gate for a toolchain that never finished.
    // On POSIX the budget is not enforced (std::system); the repository's deno wrapper has
    // the same property.
    constexpr int TIMEOUT_EXIT_CODE = -2;

    [[nodiscard]] CommandResult RunProcessWithBudget(const std::string& program,
                                                     const std::string& arguments,
                                                     const fs::path& working_directory,
                                                     int budget_seconds)
    {
#if defined(_WIN32)
        CommandResult result;
        static unsigned long long invocation_counter = 0;
        ++invocation_counter;
        const fs::path log_path = fs::temp_directory_path() /
                                  ("kwxgen_sample_gate_" + std::to_string(GetCurrentProcessId()) +
                                   "_" + std::to_string(invocation_counter) + ".log");

        const std::wstring wide_program(program.begin(), program.end());
        const std::wstring wide_arguments(arguments.begin(), arguments.end());
        std::wstring command_line = L"\"" + wide_program + L"\"";
        if (!wide_arguments.empty())
        {
            command_line += L" " + wide_arguments;
        }
        const std::string working_text = working_directory.string();
        const std::wstring wide_working_directory(working_text.begin(), working_text.end());

        SECURITY_ATTRIBUTES security_attributes {};
        security_attributes.nLength = sizeof(security_attributes);
        security_attributes.bInheritHandle = TRUE;
        const std::string log_text = log_path.string();
        const std::wstring wide_log(log_text.begin(), log_text.end());
        HANDLE log_handle =
            CreateFileW(wide_log.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                        &security_attributes, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (log_handle == INVALID_HANDLE_VALUE)
        {
            result.exit_code = TIMEOUT_EXIT_CODE;
            result.output = "cannot open the gate log file ('" + log_text + "', error " +
                            std::to_string(GetLastError()) + ")";
            return result;
        }

        STARTUPINFOW startup_info {};
        startup_info.cb = sizeof(startup_info);
        startup_info.dwFlags = STARTF_USESTDHANDLES;
        startup_info.hStdOutput = log_handle;
        startup_info.hStdError = log_handle;
        startup_info.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        PROCESS_INFORMATION process_info {};
        if (CreateProcessW(nullptr, command_line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                           nullptr, wide_working_directory.c_str(), &startup_info,
                           &process_info) == 0)
        {
            std::ignore = CloseHandle(log_handle);
            result.exit_code = TIMEOUT_EXIT_CODE;
            result.output =
                "CreateProcessW failed (" + std::to_string(GetLastError()) + ") for " + program;
            return result;
        }
        const DWORD waited =
            WaitForSingleObject(process_info.hProcess, static_cast<DWORD>(budget_seconds) * 1000U);
        if (waited == WAIT_TIMEOUT)
        {
            std::ignore = TerminateProcess(process_info.hProcess, 1);
            std::ignore = WaitForSingleObject(process_info.hProcess, 5000);
            result.exit_code = TIMEOUT_EXIT_CODE;
            result.output = "timeout after " + std::to_string(budget_seconds) + " s";
        }
        else
        {
            DWORD child_exit = 0;
            std::ignore = GetExitCodeProcess(process_info.hProcess, &child_exit);
            result.exit_code = static_cast<int>(child_exit);
        }
        std::ignore = CloseHandle(process_info.hThread);
        std::ignore = CloseHandle(process_info.hProcess);
        std::ignore = CloseHandle(log_handle);

        const std::ifstream input(log_path, std::ios::binary);
        if (input.is_open())
        {
            std::ostringstream buffer;
            buffer << input.rdbuf();
            result.output = buffer.str();
        }
        std::error_code remove_error;
        std::ignore = fs::remove(log_path, remove_error);
        return result;
#else
        std::ignore = budget_seconds;
        std::string command = Quote(program);
        if (!arguments.empty())
        {
            command += " " + arguments;
        }
        if (!working_directory.empty())
        {
            command = "cd " + Quote(working_directory.string()) + " && " + command;
        }
        return RunCommand(command);
#endif
    }

    // Resolve an executable name to a full path.  A Store AppExecutionAlias (julia.exe is a
    // 0-byte reparse point) is not a regular file to std::filesystem on every toolchain, and
    // CreateProcessW rejects the relative name, so `where` supplies the real path.
    [[nodiscard]] std::string ResolveExecutablePath(const std::string& name)
    {
        std::error_code error_code;
        if (fs::exists(name, error_code) && fs::is_regular_file(name, error_code))
        {
            return fs::absolute(name, error_code).string();
        }
#if defined(_WIN32)
        const CommandResult result = RunCommand("where " + name);
        if (result.exit_code == 0)
        {
            std::istringstream stream(result.output);
            std::string line;
            while (std::getline(stream, line))
            {
                const std::string trimmed = TrimText(line);
                if (!trimmed.empty())
                {
                    return trimmed;
                }
            }
        }
        return name;
#else
        const CommandResult result = RunCommand("command -v " + name);
        if (result.exit_code == 0)
        {
            const std::string trimmed = TrimText(result.output);
            if (!trimmed.empty())
            {
                return trimmed;
            }
        }
        return name;
#endif
    }

    [[nodiscard]] std::vector<std::string> CompilerErrorLines(const std::string& output,
                                                              size_t limit)
    {
        std::vector<std::string> lines;
        std::istringstream stream(output);
        std::string line;
        while (std::getline(stream, line) && lines.size() < limit)
        {
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }
            if (line.find("rror") != std::string::npos || line.find("ERROR") != std::string::npos ||
                line.find("MISSING") != std::string::npos ||
                line.find("ARITY") != std::string::npos ||
                line.find("not found") != std::string::npos ||
                line.find("undefined") != std::string::npos)
            {
                lines.push_back(line);
            }
        }
        return lines;
    }

    // -------------------------------------------------------------------------
    // Fortran build driver: base modules once, then the demanded class modules.
    // -------------------------------------------------------------------------

    [[nodiscard]] bool BuildFortranModules(const fs::path& source_dir, const fs::path& module_dir,
                                           const std::string& compiler,
                                           const std::vector<std::string>& flags,
                                           const std::vector<std::string>& file_names, int passes,
                                           std::string& failure_output)
    {
        std::error_code error_code;
        std::ignore = fs::create_directories(module_dir, error_code);

        std::vector<std::string> pending = file_names;
        for (int pass = 0; pass < passes && !pending.empty(); ++pass)
        {
            std::vector<std::string> failed;
            for (const std::string& file_name: pending)
            {
                std::string arguments;
                for (const std::string& flag: flags)
                {
                    arguments += flag + " ";
                }
                // `-c` is required: without it gfortran tries to link each module and fails.
                arguments +=
                    "-c -J " + Quote(module_dir.string()) + " -I " + Quote(module_dir.string()) +
                    " " + Quote((source_dir / file_name).string()) + " -o " +
                    Quote((module_dir / (fs::path(file_name).stem().string() + ".o")).string());
                const CommandResult result =
                    RunProcessWithBudget(compiler, arguments, source_dir, 120);
                if (result.exit_code != 0)
                {
                    failed.push_back(file_name);
                    failure_output = result.output;
                }
            }
            pending = failed;
        }
        if (!pending.empty())
        {
            std::println(stderr, "  fortran: {} module file(s) did not compile", pending.size());
            failure_output = failure_output.substr(0, 2000);
            return false;
        }
        return true;
    }

    // Builds one Go package for the whole run and attributes the toolchain's output back to
    // the sample whose reference filename the line names.  `-gcflags=-e` removes the
    // compiler's 10-error cutoff: without it later references would never be diagnosed and
    // attribution would silently report them as passing.
    [[nodiscard]] GoPackageResult BuildGoPackage(const std::vector<GoReference>& references,
                                                 const SampleGateAdapter& adapter,
                                                 const fs::path& out_root,
                                                 const std::string& toolchain_exe,
                                                 size_t diagnostic_limit)
    {
        GoPackageResult result;
        if (references.empty())
        {
            return result;
        }

        // A deterministic package: nothing from an earlier run may survive the rebuild.
        std::error_code error_code;
        const fs::path package = out_root / "go_package";
        fs::remove_all(package, error_code);
        fs::create_directories(package, error_code);

        // Phase 1 removed stale references before generation, so every *.go here belongs to
        // this run's --only-sample selection.
        const fs::path references_dir = references.front().path.parent_path();
        for (const fs::directory_entry& entry: fs::directory_iterator(references_dir, error_code))
        {
            if (entry.is_regular_file(error_code) && entry.path().extension() == ".go")
            {
                std::ignore = fs::copy_file(entry.path(), package / entry.path().filename(),
                                            fs::copy_options::overwrite_existing, error_code);
            }
        }

        if (!adapter.consumer_files_root.empty())
        {
            std::string support_root = adapter.consumer_files_root;
            const size_t marker = support_root.find("{kwx_root}");
            if (marker != std::string::npos)
            {
                support_root.replace(marker, std::string("{kwx_root}").size(),
                                     fs::current_path().generic_string());
            }
            for (const std::string& file_name: adapter.consumer_files)
            {
                const fs::path source = fs::path(support_root) / file_name;
                if (!fs::exists(source))
                {
                    std::println(stderr,
                                 "warning: go gate support file '{}' not found; the "
                                 "generated package may not compile",
                                 source.generic_string());
                    continue;
                }
                std::ignore = fs::copy_file(source, package / file_name,
                                            fs::copy_options::overwrite_existing, error_code);
            }
        }

        {
            std::ofstream module_file(package / "go.mod", std::ios::binary | std::ios::trunc);
            module_file << "module samplegate\n\ngo 1.21\n";
        }

        std::string flags;
        for (const std::string& include_path: adapter.include_paths)
        {
            std::string resolved = include_path;
            const size_t marker = resolved.find("{kwx_root}");
            if (marker != std::string::npos)
            {
                resolved.replace(marker, std::string("{kwx_root}").size(),
                                 fs::current_path().generic_string());
            }
            if (!flags.empty())
            {
                flags += " ";
            }
            flags += "-I" + resolved;
        }

        CommandResult build;
        {
            const EnvironmentGuard guard(adapter.clear_environment);
            if (!flags.empty())
            {
#if defined(_WIN32)
                std::ignore = _putenv_s("CGO_CFLAGS", flags.c_str());
#else
                std::ignore = setenv("CGO_CFLAGS", flags.c_str(), 1);
#endif
            }
            build = RunProcessWithBudget(toolchain_exe, "build -gcflags=-e ./...", package,
                                         adapter.compile_budget_seconds);
        }

        result.exit_code = build.exit_code;
        result.output = build.output;
        if (result.exit_code == TIMEOUT_EXIT_CODE)
        {
            result.timed_out = true;
            return result;
        }
        if (result.exit_code == 0)
        {
            return result;
        }

        // Attribution uses the exact reference filename, which Phase 1 makes unique per
        // sample; every other line is package-level and is charged to no sample.
        std::istringstream raw_output(result.output);
        std::string raw_line;
        while (std::getline(raw_output, raw_line))
        {
            const std::string line = TrimText(raw_line);
            if (line.empty())
            {
                continue;
            }
            bool attributed = false;
            for (const GoReference& reference: references)
            {
                if (line.contains("sample_gate_" + reference.sample + "_sample_gate_gen.go"))
                {
                    std::vector<std::string>& sample_lines = result.failures[reference.sample];
                    // The print path never shows more than diagnostic_limit lines for a
                    // single sample; the complete output goes to the log below.
                    if (sample_lines.size() < diagnostic_limit)
                    {
                        sample_lines.push_back(line);
                    }
                    attributed = true;
                    break;
                }
            }
            if (!attributed)
            {
                result.unattributed.push_back(line);
            }
        }
        result.log_path = WriteCompilerLog(out_root, "go", "package", result.output);
        return result;
    }

}  // namespace

// -------------------------------------------------------------------------
// Command
// -------------------------------------------------------------------------

int RunSampleGate(const SampleGateOptions& options)
{
    const fs::path headers_dir(options.headers_dir);
    const fs::path defs_file(options.defs_file);
    std::error_code absolute_error;
    const fs::path out_root = fs::absolute(options.out_dir, absolute_error);

    // --compiler-lines is clamped to a sane range once; the ceiling keeps a pathological value
    // from flooding stdout.
    const size_t diagnostic_limit =
        std::clamp<size_t>(static_cast<size_t>(std::max(options.compiler_lines, 1)),
                           static_cast<size_t>(1), static_cast<size_t>(DIAGNOSTIC_LINES_CEILING));

    if (options.lang.empty())
    {
        std::println(stderr, "Error: 'sample-gate' requires --lang");
        return 1;
    }
    const bool known_language =
        std::ranges::find(GATE_LANGUAGES, std::string_view(options.lang)) != GATE_LANGUAGES.end();
    if (!known_language)
    {
        std::println(stderr, "Error: unknown language '{}'", options.lang);
        return 1;
    }
    if (options.sample_dirs.empty())
    {
        std::println(stderr, "Error: 'sample-gate' requires at least one --samples directory");
        return 1;
    }
    if (options.out_dir.empty())
    {
        std::println(stderr, "Error: 'sample-gate' requires --out");
        return 1;
    }

    SampleGateAdapter adapter;
    adapter.language = options.lang;
    bool adapter_loaded = LoadAdapter(options.adapters_dir, options.lang, adapter);
    if (!adapter_loaded)
    {
        // Fall back to the adapter next to the executable's tree, then to built-in names.
        const fs::path executable_relative =
            fs::current_path() / ".." / "tests" / "sample_gate" / (options.lang + ".json");
        adapter_loaded = LoadAdapter(executable_relative.parent_path(), options.lang, adapter);
    }
    if (!adapter_loaded)
    {
        std::println(stderr,
                     "warning: adapter tests/sample_gate/{}.json not found; using built-in "
                     "toolchain names",
                     options.lang);
        adapter.language = options.lang;
        if (options.lang == "typescript")
        {
            adapter.toolchain = { "deno" };
        }
        else if (options.lang == "rust")
        {
            adapter.toolchain = { "cargo" };
        }
        else if (options.lang == "go")
        {
            adapter.toolchain = { "go" };
        }
        else if (options.lang == "julia")
        {
            adapter.toolchain = { "julia" };
        }
        else if (options.lang == "lua")
        {
            adapter.toolchain = { "luajit" };
        }
        else
        {
            adapter.toolchain = { "gfortran" };
            adapter.compiler = "gfortran";
        }
    }

    // Toolchain probe.  The adapter lists candidate names; --toolchain wins.
    std::string toolchain_exe = options.toolchain;
    if (toolchain_exe.empty())
    {
        for (const std::string& candidate: adapter.toolchain)
        {
            if (ExecutableExists(candidate))
            {
                toolchain_exe = ResolveExecutablePath(candidate);
                break;
            }
        }
    }
    if (toolchain_exe.empty())
    {
        std::println("SKIP({}: toolchain '{}' not found)", options.lang,
                     adapter.toolchain.empty() ? "unknown" : adapter.toolchain.front());
        return SKIP_EXIT_CODE;
    }
    if (adapter.compiler.empty())
    {
        adapter.compiler = toolchain_exe;
    }

    std::string wx_error;
    const std::string wx_root = ResolveWxHeadersRoot(std::string(), wx_error);
    if (wx_root.empty())
    {
        std::println(stderr, "Error: {}", wx_error);
        return 1;
    }
    const WxHeaderIndex& header_index = GetWxHeaderIndex(wx_root);

    std::println(stderr, "Parsing model...");
    const ParsedFFI parsed_ffi = LoadFfiModel(headers_dir, defs_file);
    const GateModel model = BuildGateModel(parsed_ffi);
    const ExclusionRows exclusions = LoadExclusionRows(headers_dir / "gen" / "kwx_exclusions.tsv");

    // The Lua gate runs under a standalone luajit.exe, so its reference must load the shared
    // library explicitly; a consumer executable links kwxFFI statically instead.
    std::string kwx_library_path;
    {
        const fs::path library_dir =
            fs::absolute(headers_dir).parent_path() / "lib" / "shared" / "Release";
        constexpr std::array<std::string_view, 3> LIBRARY_NAMES {
            "kwxFFI.dll",
            "libkwxFFI.so",
            "libkwxFFI.dylib",
        };
        for (const std::string_view name: LIBRARY_NAMES)
        {
            const fs::path candidate = library_dir / name;
            if (fs::exists(candidate))
            {
                kwx_library_path = candidate.generic_string();
                break;
            }
        }
    }

    // The backend's own view of what it wraps.
    std::vector<std::unique_ptr<LanguageEmitter>> emitters;
    emitters.push_back(std::make_unique<FortranEmitter>());
    emitters.push_back(std::make_unique<GoEmitter>());
    emitters.push_back(std::make_unique<JuliaEmitter>());
    emitters.push_back(std::make_unique<LuaJITEmitter>());
    emitters.push_back(std::make_unique<RustEmitter>());
    emitters.push_back(std::make_unique<TypeScriptEmitter>());
    LanguageEmitter* emitter = nullptr;
    for (const std::unique_ptr<LanguageEmitter>& candidate: emitters)
    {
        if (candidate->Name() == options.lang)
        {
            emitter = candidate.get();
            break;
        }
    }
    if (emitter == nullptr)
    {
        std::println(stderr, "Error: no emitter for '{}'", options.lang);
        return 1;
    }

    const CoverageInfo coverage = emitter->Coverage(parsed_ffi);
    std::unordered_set<std::string> wrapped(coverage.wrapped_classes.begin(),
                                            coverage.wrapped_classes.end());
    const std::unordered_set<std::string> consumer_provided(
        coverage.consumer_provided_classes.begin(), coverage.consumer_provided_classes.end());
    wrapped.insert(consumer_provided.begin(), consumer_provided.end());

    // Generate the bindings the reference is compiled against.
    std::error_code error_code;
    const fs::path language_dir = fs::absolute(out_root / options.lang, error_code);
    fs::create_directories(language_dir, error_code);
    if (error_code)
    {
        std::println(stderr, "Error: cannot create '{}': {}", language_dir.string(),
                     error_code.message());
        return 1;
    }
    // Remove references left behind by an earlier run into the same --out: the Go package
    // later copies every *.go in this directory, so a stale reference would redeclare a sample
    // that is no longer selected.
    {
        std::error_code cleanup_error;
        for (const fs::directory_entry& entry: fs::directory_iterator(language_dir, cleanup_error))
        {
            if (!entry.is_regular_file(cleanup_error))
            {
                continue;
            }
            if (entry.path().filename().string().starts_with("sample_gate_"))
            {
                std::ignore = fs::remove(entry.path(), cleanup_error);
            }
        }
    }
    emitter->Generate(parsed_ffi, language_dir);
    // The app/runtime surface is a separate command, so the gate must compose both: generated
    // API files reference app-output types and converters (e.g. Go's Size/Point/Rect and their
    // pointer converters) that the API tree alone does not provide.
    emitter->GenerateApp(parsed_ffi, language_dir);
    const GeneratedTree tree = IndexGeneratedTree(language_dir);
    const FortranTypeIndex fortran_types =
        options.lang == "fortran" ? BuildFortranTypeIndex(tree) : FortranTypeIndex {};

    // The Fortran base modules (raw bind(C) interfaces, derived types, the string runtime) are
    // the same for every sample, so they are built once per gate run.
    const fs::path fortran_module_dir = out_root / "fortran_modules";
    std::vector<std::string> fortran_base_files;
    bool fortran_base_ready = true;
    if (options.lang == "fortran" && options.compile)
    {
        for (const auto& [path, text]: tree.files)
        {
            const std::string name = path.filename().string();
            if (name.starts_with("kwxffi_") || name.starts_with("kwx_types_"))
            {
                fortran_base_files.push_back(name);
            }
        }
        fortran_base_files.push_back("wx_string.f90");
        std::ranges::sort(fortran_base_files);
        fortran_base_files.erase(std::unique(fortran_base_files.begin(), fortran_base_files.end()),
                                 fortran_base_files.end());
        std::string build_error;
        if (!BuildFortranModules(language_dir, fortran_module_dir, adapter.compiler,
                                 adapter.compile_flags, fortran_base_files, 4, build_error))
        {
            std::println(stderr, "  fortran: base modules failed to compile");
            for (const std::string& line: CompilerErrorLines(build_error, diagnostic_limit))
            {
                std::println(stderr, "    {}", line);
            }
            std::ignore = WriteCompilerLog(out_root, options.lang, "base", build_error);
            fortran_base_ready = false;
        }
    }

    // Scan the samples.
    struct SampleSource
    {
        std::string sample;
        std::vector<Occurrence> occurrences;
    };
    std::map<std::string, SampleSource> samples;
    {
        std::error_code scan_error;
        for (const std::string& root_text: options.sample_dirs)
        {
            const fs::path root(root_text);
            if (!fs::exists(root, scan_error))
            {
                std::println(stderr, "Error: sample directory '{}' does not exist", root_text);
                return 1;
            }
            for (const fs::directory_entry& entry: fs::recursive_directory_iterator(
                     root, fs::directory_options::skip_permission_denied, scan_error))
            {
                if (!entry.is_regular_file(scan_error))
                {
                    continue;
                }
                const std::string extension = entry.path().extension().string();
                if (extension != ".cpp" && extension != ".c" && extension != ".h" &&
                    extension != ".hpp")
                {
                    continue;
                }
                const std::string sample = entry.path().parent_path().filename().string();
                if (!options.only_sample.empty() &&
                    !SampleMatchesOnlyList(options.only_sample, sample))
                {
                    continue;
                }
                const std::ifstream input(entry.path(), std::ios::binary);
                if (!input.is_open())
                {
                    continue;
                }
                std::ostringstream buffer;
                buffer << input.rdbuf();
                const std::string text = kwxgen::sample_scan::StripComments(
                    kwxgen::sample_scan::StripDisabledBlocks(buffer.str()));
                const std::vector<kwxgen::sample_scan::ReceiverDecl> receivers =
                    kwxgen::sample_scan::CollectReceiverTypes(
                        text,
                        [&header_index](std::string_view class_name)
                        {
                            return header_index.classes.contains(std::string(class_name));
                        });
                SampleSource& source = samples[sample];
                source.sample = sample;
                ScanSampleText(text, entry.path().generic_string(), header_index, receivers,
                               source.occurrences);
            }
        }
    }

    if (samples.empty())
    {
        std::println(stderr, "Error: no sample sources found under --samples");
        return 1;
    }

    size_t total_missing = 0;
    size_t total_members = 0;
    size_t total_classes = 0;
    size_t failed_samples = 0;
    size_t compiled_samples = 0;
    std::vector<GoReference> go_references;
    // One printer for the whole run: per-sample output is bounded by --compiler-lines and the
    // run by TOTAL_PRINTED_DIAGNOSTIC_LINES, so a green or red gate keeps stdout readable.
    DiagnosticPrinter diagnostic_printer { .per_sample_limit = diagnostic_limit,
                                           .log_dir = out_root / "compiler_logs" };
    std::vector<std::string> missing_lines;
    HeaderMemberCache header_members { .index = header_index };

    for (auto& [sample_name, source]: samples)
    {
        std::vector<Occurrence> occurrences = source.occurrences;
        std::vector<Occurrence> notes;
        std::ranges::sort(
            occurrences,
            [](const Occurrence& left, const Occurrence& right)
            {
                return std::tie(left.kind, left.symbol, left.receiver, left.location) <
                       std::tie(right.kind, right.symbol, right.receiver, right.location);
            });

        SampleDemand demand;
        demand.sample = sample_name;

        std::set<std::string> emitted_classes;
        std::set<std::tuple<std::string, std::string, std::string>> emitted_members;

        for (const Occurrence& occurrence: occurrences)
        {
            if (!occurrence.blocking)
            {
                notes.push_back(occurrence);
                continue;
            }
            if (occurrence.kind == "class")
            {
                if (!emitted_classes.insert(occurrence.symbol).second)
                {
                    continue;
                }
                DemandItem item;
                item.kind = "class";
                item.symbol = occurrence.symbol;
                item.receiver = occurrence.symbol;
                item.location = occurrence.location;
                ++total_classes;
                if (!model.class_names.contains(occurrence.symbol))
                {
                    item.status = DemandStatus::missing_class;
                    item.detail = "declared in the wx headers, absent from the model";
                }
                else if (!wrapped.contains(occurrence.symbol))
                {
                    item.status = DemandStatus::missing_class;
                    item.detail = "class is not wrapped by " + options.lang;
                }
                // Anchor the class in the backends that are probed through the C export
                // names (Julia, Lua): prefer the constructor, else any exported member the
                // class reaches along its chain. A class the sample only names as a parameter
                // type (wxPaintEvent) has no constructor, and its parent's members still prove
                // the type is reachable.
                bool anchor_found = false;
                for (const std::string& chain_class: ClassChain(model, occurrence.symbol))
                {
                    const std::map<std::string,
                                   std::map<std::string, const FunctionDecl*>>::const_iterator
                        class_entry = model.methods_of.find(chain_class);
                    if (class_entry == model.methods_of.end())
                    {
                        continue;
                    }
                    for (const auto& [name, function]: class_entry->second)
                    {
                        const std::string expected = occurrence.symbol + "_Create";
                        if (function->c_func_name == expected)
                        {
                            item.c_func_name = expected;
                            anchor_found = true;
                            break;
                        }
                        if (item.c_func_name.empty())
                        {
                            item.c_func_name = function->c_func_name;
                        }
                    }
                    if (anchor_found)
                    {
                        break;
                    }
                }
                if (item.status == DemandStatus::missing_class &&
                    IsExcludedInChain(exclusions, model, occurrence.symbol, occurrence.symbol))
                {
                    item.status = DemandStatus::resolved;
                    item.excluded = true;
                    item.detail.clear();
                }
                if (item.status == DemandStatus::missing_class)
                {
                    missing_lines.push_back("MISSING " + sample_name + " " + options.lang +
                                            " class " + occurrence.symbol + " at " +
                                            occurrence.location + ": " + item.detail);
                }
                demand.items.push_back(item);
                continue;
            }

            if (occurrence.kind != "method")
            {
                notes.push_back(occurrence);
                continue;
            }

            const std::string key =
                occurrence.receiver + "." + occurrence.symbol + "|" + occurrence.location;
            if (!emitted_members
                     .insert({ occurrence.receiver, occurrence.symbol, occurrence.location })
                     .second)
            {
                continue;
            }
            std::ignore = key;

            DemandItem item;
            item.kind = "member";
            item.symbol = occurrence.symbol;
            item.receiver = occurrence.receiver;
            item.location = occurrence.location;
            item.argc_at_call_site = occurrence.argc;
            ++total_members;

            bool found_declaration = false;
            for (const std::string& candidate: ClassChain(model, occurrence.receiver))
            {
                const std::map<std::string,
                               std::map<std::string, const FunctionDecl*>>::const_iterator
                    class_entry = model.methods_of.find(candidate);
                if (class_entry == model.methods_of.end())
                {
                    continue;
                }
                const std::map<std::string, const FunctionDecl*>::const_iterator member =
                    class_entry->second.find(occurrence.symbol);
                if (member == class_entry->second.end())
                {
                    continue;
                }
                item.declaration = member->second;
                item.declaring = candidate;
                item.c_func_name = member->second->c_func_name;
                found_declaration = true;
                break;
            }

            if (!found_declaration)
            {
                const std::map<std::string, const FunctionDecl*>::const_iterator elsewhere =
                    model.method_owner_by_name.find(occurrence.symbol);
                if (elsewhere == model.method_owner_by_name.end() &&
                    !header_members.Declares(occurrence.receiver, occurrence.symbol))
                {
                    // Neither the model nor the wx headers declare this name on the receiver:
                    // a sample-local helper or an STL member reached through a wx-typed
                    // variable.  The audit files this as `uncertain`; so does the gate.
                    notes.push_back(occurrence);
                    continue;
                }
                item.status = DemandStatus::missing_member;
                item.declaring = occurrence.receiver;
                if (elsewhere != model.method_owner_by_name.end())
                {
                    item.detail = "declared only on " + elsewhere->second->class_name + " (" +
                                  elsewhere->second->c_func_name + ")";
                }
                else
                {
                    item.detail = "declared in the wx headers, no wrapper for this member";
                }
                item.c_func_name = "";
            }
            else
            {
                const bool exported =
                    BindingExportsMember(MemberQuery { .language = options.lang,
                                                       .class_name = item.declaring,
                                                       .member = item.symbol,
                                                       .c_func = item.c_func_name,
                                                       .factory = false },
                                         tree);
                if (!exported)
                {
                    item.status = DemandStatus::missing_export;
                    item.detail = "model has " + item.c_func_name + ", " + options.lang +
                                  " does not export it";
                }
            }

            if (item.status != DemandStatus::resolved)
            {
                const std::string consumer_class =
                    item.declaring.empty() ? occurrence.receiver : item.declaring;
                const std::map<std::string, std::vector<std::string>>::const_iterator consumer =
                    adapter.consumer_members.find(consumer_class);
                if (consumer != adapter.consumer_members.end() &&
                    std::ranges::find(consumer->second, occurrence.symbol) !=
                        consumer->second.end())
                {
                    item.status = DemandStatus::resolved;
                    item.excluded = true;
                    item.detail.clear();
                }
            }
            if (item.status != DemandStatus::resolved &&
                IsExcludedInChain(exclusions, model, occurrence.receiver, occurrence.symbol))
            {
                item.status = DemandStatus::resolved;
                item.excluded = true;
                item.detail.clear();
            }
            if (item.status != DemandStatus::resolved)
            {
                missing_lines.push_back("MISSING " + sample_name + " " + options.lang + " member " +
                                        occurrence.receiver + "." + occurrence.symbol + " at " +
                                        occurrence.location + ": " + item.detail);
            }
            demand.items.push_back(item);
        }

        // Factories: only for a class the sample actually constructs, and only when the
        // model has a constructor for it.  `CreateStatusBar` and friends are `Create*`
        // members, not factories, so enumerating `is_constructor` would invent exports.
        std::set<std::string> constructed_classes;
        for (const Occurrence& occurrence: occurrences)
        {
            if (occurrence.kind == "class" && occurrence.blocking && occurrence.constructed)
            {
                constructed_classes.insert(occurrence.symbol);
            }
        }
        for (const std::string& class_name: constructed_classes)
        {
            const std::map<std::string, std::map<std::string, const FunctionDecl*>>::const_iterator
                class_entry = model.methods_of.find(class_name);
            if (class_entry == model.methods_of.end())
            {
                continue;
            }
            // The backend deliberately omits this class because the target runtime supplies an
            // equivalent, so no generated factory exists to assert.
            if (consumer_provided.contains(class_name))
            {
                continue;
            }
            // The sample only needs *a* factory for the class: prefer the class's plain
            // constructor, then any constructor the backend actually exports (a named
            // alternative such as `CreateByName` is a legitimate factory).
            const FunctionDecl* constructor = nullptr;
            const FunctionDecl* exported_constructor = nullptr;
            for (const auto& [name, function]: class_entry->second)
            {
                if (!function->is_constructor)
                {
                    continue;
                }
                if (constructor == nullptr || name == "Create")
                {
                    constructor = function;
                }
                if (exported_constructor == nullptr &&
                    BindingExportsMember(MemberQuery { .language = options.lang,
                                                       .class_name = class_name,
                                                       .member = name,
                                                       .c_func = function->c_func_name,
                                                       .factory = true },
                                         tree))
                {
                    exported_constructor = function;
                }
            }
            if (constructor == nullptr)
            {
                continue;
            }
            DemandItem item;
            item.kind = "factory";
            item.symbol =
                (exported_constructor != nullptr ? exported_constructor : constructor)->method_name;
            item.declaration = exported_constructor != nullptr ? exported_constructor : constructor;
            item.receiver = class_name;
            item.declaring = class_name;
            item.location = "construction of " + class_name;
            item.c_func_name = item.declaration->c_func_name;
            ++total_members;
            if (exported_constructor == nullptr)
            {
                item.status = DemandStatus::missing_export;
                item.detail = "model has " + constructor->c_func_name + ", " + options.lang +
                              " does not export a factory for " + class_name;
                missing_lines.push_back("MISSING " + sample_name + " " + options.lang +
                                        " factory " + class_name + "." + constructor->method_name +
                                        ": " + item.detail);
            }
            demand.items.push_back(item);
        }

        demand.notes = notes;

        // Emit the reference source.
        std::string reference;
        std::string extension;
        if (options.lang == "typescript")
        {
            reference = EmitTypeScriptReference(demand, tree);
            extension = ".ts";
        }
        else if (options.lang == "go")
        {
            reference = EmitGoReference(demand, sample_name);
            extension = "_sample_gate_gen.go";
        }
        else if (options.lang == "rust")
        {
            reference = EmitRustReference(demand);
            extension = ".rs";
        }
        else if (options.lang == "julia")
        {
            reference = EmitJuliaReference(demand);
            extension = ".jl";
        }
        else if (options.lang == "lua")
        {
            reference = EmitLuaReference(demand, kwx_library_path);
            extension = ".lua";
        }
        else
        {
            reference = EmitFortranReference(demand, fortran_types, model);
            extension = ".f90";
        }

        const fs::path reference_path = language_dir / ("sample_gate_" + sample_name + extension);
        {
            std::ofstream output(reference_path, std::ios::binary | std::ios::trunc);
            if (!output.is_open())
            {
                std::println(stderr, "Error: cannot write '{}'", reference_path.string());
                return 1;
            }
            output << reference;
        }

        const size_t sample_missing = static_cast<size_t>(
            std::ranges::count_if(demand.items,
                                  [](const DemandItem& item)
                                  {
                                      return item.status != DemandStatus::resolved;
                                  }));
        const size_t sample_total = demand.items.size();
        if (!options.compile || sample_missing != 0)
        {
            if (sample_missing != 0)
            {
                ++failed_samples;
                total_missing += sample_missing;
                std::println("  [FAIL] {} ({}/{} symbols resolved)", sample_name,
                             sample_total - sample_missing, sample_total);
            }
            else
            {
                std::println("  [ok]   {} ({} symbols resolved)", sample_name, sample_total);
            }
        }

        if (!options.compile)
        {
            continue;
        }
        if (sample_missing != 0)
        {
            // The reference cannot compile by construction; the missing lines above are the
            // precise report.  Do not pay for the toolchain.
            continue;
        }

        ++compiled_samples;
        if (options.lang == "go")
        {
            // One package build covers every selected sample, so carry the reference to the
            // package step instead of compiling it here.
            go_references.push_back({ sample_name, reference_path });
            continue;
        }
        CommandResult result;
        if (options.lang == "typescript")
        {
            WriteDenoCheckShim(language_dir);
            const DenoCheckResult deno =
                RunDenoCheck(reference_path, language_dir / "deno.jsonc", toolchain_exe);
            result.exit_code = deno.success ? 0 : 1;
            result.output = deno.output;
        }
        else if (options.lang == "julia")
        {
            // julia.exe is a Store execution alias on Windows: the shell resolves it while
            // CreateProcessW does not, so the dynamic backends run through the shell.  Both
            // are fast enough that a compile budget is not a concern.
            result = RunCommand(Quote(toolchain_exe) + " " + Quote(reference_path.string()));
        }
        else if (options.lang == "lua")
        {
            result =
                RunCommand("cd " + Quote(language_dir.string()) + " && " + Quote(toolchain_exe) +
                           " " + Quote(reference_path.filename().string()));
        }
        else if (options.lang == "rust")
        {
            // Append the reference module to the crate and cargo-check it.
            const fs::path crate = out_root / (options.lang + "_crate");
            fs::create_directories(crate, error_code);
            fs::copy(language_dir / "src", crate / "src",
                     fs::copy_options::recursive | fs::copy_options::overwrite_existing,
                     error_code);
            std::ignore = fs::copy_file(language_dir / "Cargo.toml", crate / "Cargo.toml",
                                        fs::copy_options::overwrite_existing, error_code);
            fs::copy_file(reference_path, crate / "src" / "sample_gate_ref.rs",
                          fs::copy_options::overwrite_existing, error_code);
            {
                std::ofstream lib_file(crate / "src" / "lib.rs", std::ios::binary | std::ios::app);
                lib_file << "\npub mod sample_gate_ref;\n";
            }
            const EnvironmentGuard guard(adapter.clear_environment);
            result = RunProcessWithBudget(toolchain_exe, "check --quiet", crate,
                                          adapter.compile_budget_seconds);
        }
        else if (options.lang == "fortran")
        {
            const fs::path module_dir = fortran_module_dir;
            std::vector<std::string> class_files;
            // Every module the reference uses, plus its ancestors, then a retry pass.
            std::set<std::string> needed;
            for (const DemandItem& item: demand.items)
            {
                const std::string class_name =
                    item.declaring.empty() ? item.receiver : item.declaring;
                for (const std::string& candidate: ClassChain(model, class_name))
                {
                    needed.insert(FortranModule(candidate) + ".f90");
                }
                needed.insert(FortranModule(item.receiver) + ".f90");
            }
            for (const std::string& file_name: needed)
            {
                // Only the base string runtime is pre-built; class wrappers such as
                // wx_string_client_data.f90 / wx_string_tokenizer.f90 must still be compiled.
                if (tree.FileNamed(file_name) != nullptr && file_name != "wx_string.f90")
                {
                    class_files.push_back(file_name);
                }
            }
            std::ranges::sort(class_files);

            std::string build_error;
            if (!fortran_base_ready)
            {
                result.exit_code = 1;
                result.output = "fortran base modules failed to compile";
            }
            else if (!BuildFortranModules(language_dir, module_dir, adapter.compiler,
                                          adapter.compile_flags, class_files, 3, build_error))
            {
                std::println(stderr, "  fortran: class modules failed to compile");
                for (const std::string& line: CompilerErrorLines(build_error, diagnostic_limit))
                {
                    std::println(stderr, "    {}", line);
                }
                std::ignore = WriteCompilerLog(out_root, options.lang, sample_name, build_error);
                result.exit_code = 1;
                result.output = build_error;
            }
            else
            {
                std::string command = Quote(adapter.compiler);
                for (const std::string& flag: adapter.compile_flags)
                {
                    command += " " + flag;
                }
                std::string reference_arguments;
                for (const std::string& flag: adapter.compile_flags)
                {
                    reference_arguments += flag + " ";
                }
                reference_arguments += "-c -I " + Quote(module_dir.string()) + " -J " +
                                       Quote(module_dir.string()) + " -o " +
                                       Quote((module_dir / "sample_gate_ref.o").string()) + " " +
                                       Quote(reference_path.string());
                result = RunProcessWithBudget(adapter.compiler, reference_arguments, language_dir,
                                              adapter.compile_budget_seconds);
            }
        }

        if (result.exit_code != 0)
        {
            ++failed_samples;
            ++total_missing;
            std::println("  [FAIL] {} ({}) toolchain reported an error", sample_name, options.lang);
            const std::vector<std::string> diagnostics =
                CompilerErrorLines(result.output, diagnostic_limit);
            if (diagnostics.empty())
            {
                std::istringstream raw_output(result.output);
                std::string raw_line;
                size_t printed = 0;
                while (std::getline(raw_output, raw_line) && printed < diagnostic_limit)
                {
                    diagnostic_printer.Print(TrimText(raw_line));
                    ++printed;
                }
                if (result.output.empty())
                {
                    diagnostic_printer.Print("(no diagnostic output; exit code " +
                                             std::to_string(result.exit_code) + ")");
                }
            }
            for (const std::string& line: diagnostics)
            {
                diagnostic_printer.Print(line);
            }
            missing_lines.push_back("MISSING " + sample_name + " " + options.lang +
                                    " compile: toolchain rejected the reference (see diagnostics)");
        }
        else
        {
            std::println("  [PASS] {} ({})", sample_name, options.lang);
        }
    }

    if (options.compile && !go_references.empty())
    {
        const GoPackageResult go_package =
            BuildGoPackage(go_references, adapter, out_root, toolchain_exe, diagnostic_limit);

        if (go_package.timed_out)
        {
            std::println("SKIP(go: cgo build of the generated package did not finish within "
                         "{} s)",
                         adapter.compile_budget_seconds);
            return SKIP_EXIT_CODE;
        }

        if (go_package.exit_code == 0)
        {
            for (const GoReference& reference: go_references)
            {
                std::println("  [PASS] {} (go)", reference.sample);
            }
        }
        else if (!go_package.failures.empty())
        {
            // Per-sample attribution: a reference whose filename appears in the toolchain
            // output failed; every other reference is sound as far as the build can tell.
            for (const GoReference& reference: go_references)
            {
                const std::map<std::string, std::vector<std::string>>::const_iterator
                    sample_failures = go_package.failures.find(reference.sample);
                if (sample_failures == go_package.failures.end() || sample_failures->second.empty())
                {
                    std::println("  [PASS] {} (go)", reference.sample);
                    continue;
                }
                std::println("  [FAIL] {} (go) toolchain reported an error", reference.sample);
                ++failed_samples;
                ++total_missing;
                missing_lines.push_back("MISSING " + reference.sample +
                                        " go compile: toolchain rejected the reference (see "
                                        "diagnostics)");
                size_t printed_lines = 0;
                for (const std::string& line: sample_failures->second)
                {
                    if (printed_lines >= diagnostic_limit)
                    {
                        break;
                    }
                    diagnostic_printer.Print(line);
                    ++printed_lines;
                }
                diagnostic_printer.suppressed += sample_failures->second.size() - printed_lines;
            }
            if (!go_package.log_path.empty())
            {
                std::println("    log: {}", go_package.log_path.generic_string());
            }
        }
        else
        {
            // No line named a reference, so the package itself was rejected.  That is not
            // evidence that any reference is sound: charge every selected sample.
            std::println("  [FAIL] go (generated binding package)");
            size_t printed_lines = 0;
            for (const std::string& line: go_package.unattributed)
            {
                if (printed_lines >= diagnostic_limit)
                {
                    break;
                }
                diagnostic_printer.Print(line);
                ++printed_lines;
            }
            diagnostic_printer.suppressed += go_package.unattributed.size() - printed_lines;
            for (const GoReference& reference: go_references)
            {
                ++failed_samples;
                ++total_missing;
                missing_lines.push_back("MISSING " + reference.sample +
                                        " go compile: the generated binding package was rejected");
            }
            if (!go_package.log_path.empty())
            {
                std::println("    log: {}", go_package.log_path.generic_string());
            }
        }
    }
    diagnostic_printer.ReportSuppressed();

    std::println("");
    for (const std::string& line: missing_lines)
    {
        std::println("{}", line);
    }
    std::println("sample-gate: {} — {} sample(s), {} class(es), {} member(s), {} compiled, {} "
                 "failed",
                 failed_samples == 0 ? "PASS" : "FAILED", samples.size(), total_classes,
                 total_members, compiled_samples, failed_samples);
    if (failed_samples != 0)
    {
        return 1;
    }
    return 0;
}
