/////////////////////////////////////////////////////////////////////////////
// Purpose:   `generate --wx_surface` manifest recorder (JSON schema 1)
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#include "surface_json.h"

#include "diagnostics.h"
#include "file_writer.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <set>
#include <system_error>

namespace fs = std::filesystem;

// ---------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------

[[nodiscard]] static std::string ForwardSlash(const fs::path& path)
{
    return path.lexically_normal().generic_string();
}

[[nodiscard]] static bool ReadFileBytes(const fs::path& path, std::string& content)
{
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open())
    {
        return false;
    }
    content.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    return true;
}

static void AppendJsonString(std::string& out, std::string_view text)
{
    out.push_back('"');
    for (const char character: text)
    {
        const unsigned char byte = static_cast<unsigned char>(character);
        switch (character)
        {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\b':
                out += "\\b";
                break;
            case '\f':
                out += "\\f";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (byte < 0x20U)
                {
                    static constexpr char HEX_DIGITS[] = "0123456789abcdef";
                    out += "\\u00";
                    out.push_back(HEX_DIGITS[byte >> 4U]);
                    out.push_back(HEX_DIGITS[byte & 0x0FU]);
                }
                else
                {
                    out.push_back(character);
                }
                break;
        }
    }
    out.push_back('"');
}

static void AppendStringArray(std::string& out, const std::vector<std::string>& values)
{
    out.push_back('[');
    for (std::size_t index = 0; index < values.size(); ++index)
    {
        if (index > 0)
        {
            out += ", ";
        }
        AppendJsonString(out, values[index]);
    }
    out.push_back(']');
}

[[nodiscard]] static std::string JoinForFingerprint(const std::vector<std::string>& values)
{
    std::string joined;
    for (const std::string& value: values)
    {
        joined += value;
        joined.push_back('\x1f');
    }
    return joined;
}

// ---------------------------------------------------------------------
// FNV-1a/64 (same construction as surface_gen.cpp ComputeInputDigest)
// ---------------------------------------------------------------------

constexpr std::uint64_t FNV_OFFSET_BASIS = 0xcbf29ce484222325ULL;
constexpr std::uint64_t FNV_PRIME = 0x100000001b3ULL;
constexpr std::string_view NUL_SEPARATOR { "\0", 1 };

static void HashText(std::uint64_t& hash_value, std::string_view text)
{
    for (const char character: text)
    {
        hash_value ^= static_cast<std::uint64_t>(static_cast<unsigned char>(character));
        hash_value *= FNV_PRIME;
    }
}

[[nodiscard]] static std::string ToHex16(std::uint64_t value)
{
    static constexpr char HEX_DIGITS[] = "0123456789abcdef";
    std::string hex_text(16, '0');
    for (std::size_t index = 0; index < 16; ++index)
    {
        hex_text[15 - index] = HEX_DIGITS[(value >> (index * 4U)) & 0x0FU];
    }
    return hex_text;
}

void SurfaceRecorder::SetDigestInputs(fs::path headers_dir, fs::path defs_file)
{
    m_headers_dir = std::move(headers_dir);
    m_defs_file = std::move(defs_file);
}

void SurfaceRecorder::BeginFile(std::string relative_path)
{
    m_current_file = std::move(relative_path);
    m_pending.clear();
}

void SurfaceRecorder::EndFile(std::string_view file_text)
{
    std::size_t search_from = 0;
    for (const PendingAnchor& pending: m_pending)
    {
        const std::size_t position = file_text.find(pending.anchor, search_from);
        if (position == std::string_view::npos)
        {
            ReportDiagnostic(DiagnosticSeverity::error, "wx surface: cannot locate \"" +
                                                            pending.anchor + "\" in " +
                                                            m_current_file);
            m_failed = true;
            continue;
        }

        const int line = static_cast<int>(std::count(
                             file_text.begin(),
                             file_text.begin() + static_cast<std::ptrdiff_t>(position), '\n')) +
                         1;

        switch (pending.kind)
        {
            case AnchorKind::ctor:
                m_classes[pending.class_index].ctors[pending.item_index].line = line;
                break;
            case AnchorKind::method:
                m_classes[pending.class_index].methods[pending.item_index].line = line;
                break;
            case AnchorKind::constant:
                m_constants[pending.item_index].line = line;
                break;
            case AnchorKind::event:
                m_events[pending.item_index].line = line;
                break;
            case AnchorKind::key:
                m_keys[pending.item_index].line = line;
                break;
            case AnchorKind::free_item:
                m_free[pending.item_index].line = line;
                break;
            case AnchorKind::helper:
                m_helpers.items[pending.item_index].line = line;
                break;
            case AnchorKind::app:
                m_app.items[pending.item_index].line = line;
                break;
        }

        search_from = position + pending.anchor.size();
    }
    m_pending.clear();
    m_current_file.clear();
}

std::size_t SurfaceRecorder::FindOrAddClass(const std::string& class_name)
{
    const std::map<std::string, std::size_t>::const_iterator found = m_class_index.find(class_name);
    if (found != m_class_index.end())
    {
        return found->second;
    }

    SurfaceClass cls;
    cls.name = class_name;
    cls.order = m_next_class_order++;
    m_classes.push_back(std::move(cls));
    const std::size_t index = m_classes.size() - 1;
    m_class_index.emplace(class_name, index);
    return index;
}

std::size_t SurfaceRecorder::PendingClassIndex(const std::string& class_name)
{
    const std::map<std::string, std::size_t>::const_iterator found = m_class_index.find(class_name);
    if (found != m_class_index.end())
    {
        return found->second;
    }
    return FindOrAddClass(class_name);
}

void SurfaceRecorder::AddClass(SurfaceClass cls)
{
    const std::size_t index = FindOrAddClass(cls.name);
    SurfaceClass& stored = m_classes[index];
    stored.cpp = std::move(cls.cpp);
    stored.file = std::move(cls.file);
    stored.parent = std::move(cls.parent);
    stored.mixins = std::move(cls.mixins);
    stored.kind = std::move(cls.kind);
    stored.dispose = std::move(cls.dispose);
    stored.notes = std::move(cls.notes);
}

void SurfaceRecorder::AddCtor(const std::string& class_name, SurfaceMethod method)
{
    const std::size_t class_index = PendingClassIndex(class_name);
    SurfaceClass& cls = m_classes[class_index];
    m_record_fingerprints.push_back("ctor\x1f" + class_name + "\x1f" + method.name + "\x1f" +
                                    method.cpp + "\x1f" + method.kind + "\x1f" +
                                    JoinForFingerprint(method.params) + method.ret);
    PendingAnchor pending;
    pending.kind = AnchorKind::ctor;
    pending.class_index = class_index;
    pending.item_index = cls.ctors.size();
    pending.anchor = method.anchor;
    cls.ctors.push_back(std::move(method));
    m_pending.push_back(std::move(pending));
}

void SurfaceRecorder::AddMethod(const std::string& class_name, SurfaceMethod method)
{
    const std::size_t class_index = PendingClassIndex(class_name);
    SurfaceClass& cls = m_classes[class_index];
    m_record_fingerprints.push_back("method\x1f" + class_name + "\x1f" + method.name + "\x1f" +
                                    method.cpp + "\x1f" + method.from + "\x1f" +
                                    JoinForFingerprint(method.params) + method.ret);
    PendingAnchor pending;
    pending.kind = AnchorKind::method;
    pending.class_index = class_index;
    pending.item_index = cls.methods.size();
    pending.anchor = method.anchor;
    cls.methods.push_back(std::move(method));
    m_pending.push_back(std::move(pending));
}

void SurfaceRecorder::AddRaw(const std::string& class_name, std::string symbol)
{
    const std::size_t class_index = PendingClassIndex(class_name);
    std::vector<std::string>& raw_symbols = m_classes[class_index].raw;
    if (std::ranges::find(raw_symbols, symbol) == raw_symbols.end())
    {
        raw_symbols.push_back(std::move(symbol));
    }
}

void SurfaceRecorder::AddClassNote(const std::string& class_name, std::string note)
{
    const std::size_t class_index = PendingClassIndex(class_name);
    std::vector<std::string>& notes = m_classes[class_index].notes;
    if (std::ranges::find(notes, note) == notes.end())
    {
        notes.push_back(std::move(note));
    }
}

void SurfaceRecorder::SetGroupFile(std::string_view group, std::string file)
{
    if (group == "constants")
    {
        m_constants_file = std::move(file);
    }
    else if (group == "events")
    {
        m_events_file = std::move(file);
    }
    else if (group == "keys")
    {
        m_keys_file = std::move(file);
    }
}

void SurfaceRecorder::AddGroupItem(std::vector<SurfaceItem>& items, AnchorKind kind,
                                   SurfaceItem item)
{
    m_record_fingerprints.push_back(std::string(kind == AnchorKind::constant ? "constant" :
                                                kind == AnchorKind::event    ? "event" :
                                                                               "key") +
                                    "\x1f" + item.name + "\x1f" + item.usage + "\x1f" + item.form +
                                    "\x1f" + item.type);
    PendingAnchor pending;
    pending.kind = kind;
    pending.class_index = 0;
    pending.item_index = items.size();
    pending.anchor = item.anchor;
    items.push_back(std::move(item));
    m_pending.push_back(std::move(pending));
}

void SurfaceRecorder::AddConstant(SurfaceItem item)
{
    AddGroupItem(m_constants, AnchorKind::constant, std::move(item));
}

void SurfaceRecorder::AddEvent(SurfaceItem item)
{
    AddGroupItem(m_events, AnchorKind::event, std::move(item));
}

void SurfaceRecorder::AddKey(SurfaceItem item)
{
    AddGroupItem(m_keys, AnchorKind::key, std::move(item));
}

void SurfaceRecorder::AddFree(SurfaceFreeFunction item)
{
    m_record_fingerprints.push_back("free\x1f" + item.name + "\x1f" +
                                    JoinForFingerprint(item.params) + item.ret);
    PendingAnchor pending;
    pending.kind = AnchorKind::free_item;
    pending.class_index = 0;
    pending.item_index = m_free.size();
    pending.anchor = item.anchor;
    m_free.push_back(std::move(item));
    m_pending.push_back(std::move(pending));
}

void SurfaceRecorder::SetHelperGroup(std::string file, std::vector<std::string> notes)
{
    m_helpers.file = std::move(file);
    m_helpers.origin = "helper";
    m_helpers.notes = std::move(notes);
}

void SurfaceRecorder::AddHelper(SurfaceLayerItem item)
{
    m_record_fingerprints.push_back("helper\x1f" + item.name + "\x1f" +
                                    JoinForFingerprint(item.params) + item.ret);
    PendingAnchor pending;
    pending.kind = AnchorKind::helper;
    pending.class_index = 0;
    pending.item_index = m_helpers.items.size();
    pending.anchor = item.anchor;
    m_helpers.items.push_back(std::move(item));
    m_pending.push_back(std::move(pending));
}

void SurfaceRecorder::SetAppGroup(std::string file, std::vector<std::string> notes)
{
    m_app.file = std::move(file);
    m_app.origin = "app";
    m_app.notes = std::move(notes);
}

void SurfaceRecorder::AddApp(SurfaceLayerItem item)
{
    m_record_fingerprints.push_back("app\x1f" + item.name + "\x1f" +
                                    JoinForFingerprint(item.params) + item.ret);
    PendingAnchor pending;
    pending.kind = AnchorKind::app;
    pending.class_index = 0;
    pending.item_index = m_app.items.size();
    pending.anchor = item.anchor;
    m_app.items.push_back(std::move(item));
    m_pending.push_back(std::move(pending));
}

void SurfaceRecorder::AddAppFile(std::string relative_path)
{
    if (std::ranges::find(m_app_files, relative_path) == m_app_files.end())
    {
        m_app_files.push_back(std::move(relative_path));
    }
}

void SurfaceRecorder::AddSkip(SurfaceSkip skip)
{
    m_record_fingerprints.push_back("skip\x1f" + skip.class_name + "\x1f" + skip.member + "\x1f" +
                                    skip.reason);
    m_skipped.push_back(std::move(skip));
}

SurfaceCounts SurfaceRecorder::GetCounts() const
{
    SurfaceCounts counts;
    counts.classes = m_classes.size();
    for (const SurfaceClass& cls: m_classes)
    {
        counts.methods += cls.methods.size();
    }
    counts.constants = m_constants.size();
    counts.events = m_events.size();
    counts.keys = m_keys.size();
    counts.free = m_free.size();
    counts.helpers = m_helpers.items.size();
    counts.app = m_app.items.size();
    counts.skipped = m_skipped.size();
    return counts;
}

std::string SurfaceRecorder::BuildJson(std::size_t errors, std::size_t warnings) const
{
    // ---- digest ---------------------------------------------------------
    std::uint64_t hash_value = FNV_OFFSET_BASIS;
    HashText(hash_value, "schema:1");
    HashText(hash_value, NUL_SEPARATOR);
    HashText(hash_value, m_lang);
    HashText(hash_value, NUL_SEPARATOR);
    HashText(hash_value, m_profile);
    HashText(hash_value, NUL_SEPARATOR);
    HashText(hash_value, m_lib);
    HashText(hash_value, NUL_SEPARATOR);
    HashText(hash_value, m_generator_version);
    HashText(hash_value, NUL_SEPARATOR);

    std::string defs_text;
    if (!m_defs_file.empty() && ReadFileBytes(m_defs_file, defs_text))
    {
        HashText(hash_value, defs_text);
    }
    else
    {
        HashText(hash_value, "<missing>");
    }
    HashText(hash_value, NUL_SEPARATOR);

    std::vector<fs::path> header_files;
    if (!m_headers_dir.empty())
    {
        std::error_code walk_error;
        for (const fs::directory_entry& entry: fs::recursive_directory_iterator(
                 m_headers_dir, fs::directory_options::skip_permission_denied, walk_error))
        {
            if (walk_error)
            {
                break;
            }
            if (entry.is_regular_file() && entry.path().extension() == ".h")
            {
                header_files.push_back(entry.path());
            }
        }
        std::ranges::sort(header_files,
                          [this](const fs::path& left, const fs::path& right)
                          {
                              return ForwardSlash(left.lexically_relative(m_headers_dir)) <
                                     ForwardSlash(right.lexically_relative(m_headers_dir));
                          });
    }
    for (const fs::path& header_file: header_files)
    {
        HashText(hash_value, ForwardSlash(header_file.lexically_relative(m_headers_dir)));
        HashText(hash_value, NUL_SEPARATOR);
        std::string header_text;
        if (ReadFileBytes(header_file, header_text))
        {
            HashText(hash_value, header_text);
        }
        HashText(hash_value, NUL_SEPARATOR);
    }

    for (const std::string& fingerprint: m_record_fingerprints)
    {
        HashText(hash_value, fingerprint);
        HashText(hash_value, NUL_SEPARATOR);
    }

    // App-surface files exist outside the generated tree, so they are never discovered by the
    // walk below; they still change the emitted binding, so fold them into the digest here.
    for (const std::string& app_file: m_app_files)
    {
        HashText(hash_value, app_file);
        HashText(hash_value, NUL_SEPARATOR);
    }

    // ---- generated files ------------------------------------------------
    std::vector<std::string> generated_files;
    if (!m_out_root.empty())
    {
        std::error_code walk_error;
        for (const fs::directory_entry& entry: fs::recursive_directory_iterator(
                 m_out_root, fs::directory_options::skip_permission_denied, walk_error))
        {
            if (walk_error)
            {
                break;
            }
            if (!entry.is_regular_file())
            {
                continue;
            }
            if (!HasGeneratedBanner(entry.path()) || HasAppSurfaceBanner(entry.path()))
            {
                continue;
            }
            generated_files.push_back(ForwardSlash(entry.path().lexically_relative(m_out_root)));
        }
        std::ranges::sort(generated_files);
    }

    // ---- stable ordering ------------------------------------------------
    std::vector<SurfaceClass> classes = m_classes;
    std::ranges::stable_sort(classes,
                             [](const SurfaceClass& left, const SurfaceClass& right)
                             {
                                 if (left.name != right.name)
                                 {
                                     return left.name < right.name;
                                 }
                                 return left.order < right.order;
                             });
    for (SurfaceClass& cls: classes)
    {
        std::ranges::stable_sort(cls.methods,
                                 [](const SurfaceMethod& left, const SurfaceMethod& right)
                                 {
                                     return left.line < right.line;
                                 });
    }

    // A class whose binding inherits members exposes its ancestor's dispose identifier even
    // when it writes no destructor of its own.  Resolve that over the records already emitted
    // (never by re-deriving a name): an empty dispose follows `parent` until a recorded class
    // supplies one.
    if (m_inherit_dispose)
    {
        std::map<std::string, std::string> dispose_by_name;
        std::map<std::string, std::string> parent_by_name;
        for (const SurfaceClass& cls: classes)
        {
            if (!cls.dispose.empty())
            {
                dispose_by_name.emplace(cls.name, cls.dispose);
            }
            parent_by_name.emplace(cls.name, cls.parent);
        }
        for (SurfaceClass& cls: classes)
        {
            if (!cls.dispose.empty())
            {
                continue;
            }
            std::string ancestor = cls.parent;
            for (int depth = 0; depth < 64 && !ancestor.empty(); ++depth)
            {
                const std::map<std::string, std::string>::const_iterator dispose_iter =
                    dispose_by_name.find(ancestor);
                if (dispose_iter != dispose_by_name.end())
                {
                    cls.dispose = dispose_iter->second;
                    break;
                }
                const std::map<std::string, std::string>::const_iterator parent_iter =
                    parent_by_name.find(ancestor);
                if (parent_iter == parent_by_name.end())
                {
                    break;
                }
                ancestor = parent_iter->second;
            }
        }
    }

    std::vector<SurfaceItem> constants = m_constants;
    std::vector<SurfaceItem> events = m_events;
    std::vector<SurfaceItem> keys = m_keys;
    std::ranges::stable_sort(constants,
                             [](const SurfaceItem& left, const SurfaceItem& right)
                             {
                                 return left.line < right.line;
                             });
    std::ranges::stable_sort(events,
                             [](const SurfaceItem& left, const SurfaceItem& right)
                             {
                                 return left.line < right.line;
                             });
    std::ranges::stable_sort(keys,
                             [](const SurfaceItem& left, const SurfaceItem& right)
                             {
                                 return left.line < right.line;
                             });

    std::vector<SurfaceSkip> skipped = m_skipped;
    std::ranges::sort(skipped,
                      [](const SurfaceSkip& left, const SurfaceSkip& right)
                      {
                          if (left.class_name != right.class_name)
                          {
                              return left.class_name < right.class_name;
                          }
                          return left.member < right.member;
                      });

    const SurfaceCounts counts = GetCounts();

    // ---- document -------------------------------------------------------
    std::string out;
    out.reserve(64U * 1024U);
    out += "{\n";
    out += "  \"schema\": 1,\n";
    out += "  \"lang\": ";
    AppendJsonString(out, m_lang);
    out += ",\n  \"profile\": ";
    AppendJsonString(out, m_profile);
    out += ",\n  \"lib\": ";
    AppendJsonString(out, m_lib);
    out += ",\n  \"kwxgen\": ";
    AppendJsonString(out, m_generator_version);
    out += ",\n  \"digest\": ";
    AppendJsonString(out, ToHex16(hash_value));
    out += ",\n  \"errors\": " + std::to_string(errors);
    out += ",\n  \"warnings\": " + std::to_string(warnings);
    out += ",\n  \"counts\": { \"classes\": " + std::to_string(counts.classes) +
           ", \"methods\": " + std::to_string(counts.methods) +
           ", \"constants\": " + std::to_string(counts.constants) +
           ", \"events\": " + std::to_string(counts.events) +
           ", \"keys\": " + std::to_string(counts.keys) +
           ", \"free\": " + std::to_string(counts.free) +
           ", \"helpers\": " + std::to_string(counts.helpers) +
           ", \"app\": " + std::to_string(counts.app) +
           ", \"skipped\": " + std::to_string(counts.skipped) + " },\n";
    out += "  \"files\": ";
    AppendStringArray(out, generated_files);
    out += ",\n  \"appFiles\": ";
    AppendStringArray(out, m_app_files);
    out += ",\n";

    constexpr auto append_method = [](std::string& buffer, const SurfaceMethod& method)
    {
        buffer += "{ \"name\": ";
        AppendJsonString(buffer, method.name);
        if (!method.cpp.empty() && method.cpp != method.name)
        {
            buffer += ", \"cpp\": ";
            AppendJsonString(buffer, method.cpp);
        }
        if (!method.kind.empty())
        {
            buffer += ", \"kind\": ";
            AppendJsonString(buffer, method.kind);
        }
        buffer += ", \"params\": ";
        AppendStringArray(buffer, method.params);
        buffer += ", \"ret\": ";
        AppendJsonString(buffer, method.ret);
        buffer += ", \"line\": " + std::to_string(method.line);
        if (method.is_static)
        {
            buffer += ", \"static\": true";
        }
        if (!method.from.empty())
        {
            buffer += ", \"from\": ";
            AppendJsonString(buffer, method.from);
        }
        if (method.owned)
        {
            buffer += ", \"owned\": true";
        }
        if (!method.failure.empty())
        {
            buffer += ", \"failure\": ";
            AppendJsonString(buffer, method.failure);
        }
        if (!method.notes.empty())
        {
            buffer += ", \"notes\": ";
            AppendStringArray(buffer, method.notes);
        }
        buffer += " }";
    };

    // ---- classes --------------------------------------------------------
    out += "  \"classes\": [";
    if (classes.empty())
    {
        out += "],\n";
    }
    else
    {
        out += "\n";
        for (std::size_t class_index = 0; class_index < classes.size(); ++class_index)
        {
            const SurfaceClass& cls = classes[class_index];
            // One line per class record: `git diff` stays readable and JSON.parse stays cheap.
            std::string record;
            record += "{ \"name\": ";
            AppendJsonString(record, cls.name);
            if (!cls.cpp.empty() && cls.cpp != cls.name)
            {
                record += ", \"cpp\": ";
                AppendJsonString(record, cls.cpp);
            }
            record += ", \"file\": ";
            AppendJsonString(record, cls.file);
            if (!cls.parent.empty())
            {
                record += ", \"parent\": ";
                AppendJsonString(record, cls.parent);
            }
            if (!cls.mixins.empty())
            {
                record += ", \"mixins\": ";
                AppendStringArray(record, cls.mixins);
            }
            if (!cls.kind.empty())
            {
                record += ", \"kind\": ";
                AppendJsonString(record, cls.kind);
            }
            if (!cls.dispose.empty())
            {
                record += ", \"dispose\": ";
                AppendJsonString(record, cls.dispose);
            }
            if (!cls.notes.empty())
            {
                record += ", \"notes\": ";
                AppendStringArray(record, cls.notes);
            }
            record += ", \"ctors\": [";
            for (std::size_t index = 0; index < cls.ctors.size(); ++index)
            {
                if (index > 0)
                {
                    record += ", ";
                }
                append_method(record, cls.ctors[index]);
            }
            record += "], \"methods\": [";
            for (std::size_t index = 0; index < cls.methods.size(); ++index)
            {
                if (index > 0)
                {
                    record += ", ";
                }
                append_method(record, cls.methods[index]);
            }
            record += "]";
            if (!cls.raw.empty())
            {
                record += ", \"raw\": ";
                AppendStringArray(record, cls.raw);
            }
            record += " }";
            out += "    ";
            out += record;
            out += class_index + 1 == classes.size() ? "\n" : ",\n";
        }
        out += "  ],\n";
    }

    // ---- item groups ----------------------------------------------------
    constexpr auto append_item = [](std::string& buffer, const SurfaceItem& item)
    {
        buffer += "{ \"name\": ";
        AppendJsonString(buffer, item.name);
        buffer += ", \"usage\": ";
        AppendJsonString(buffer, item.usage.empty() ? item.name : item.usage);
        if (!item.form.empty())
        {
            buffer += ", \"form\": ";
            AppendJsonString(buffer, item.form);
        }
        if (!item.type.empty())
        {
            buffer += ", \"type\": ";
            AppendJsonString(buffer, item.type);
        }
        if (item.value.has_value())
        {
            buffer += ", \"value\": " + std::to_string(*item.value);
        }
        buffer += ", \"line\": " + std::to_string(item.line);
        if (!item.notes.empty())
        {
            buffer += ", \"notes\": ";
            AppendStringArray(buffer, item.notes);
        }
        buffer += " }";
    };

    const auto append_group = [&append_item](std::string& buffer, std::string_view member,
                                             const std::string& file,
                                             const std::vector<SurfaceItem>& items, bool last)
    {
        buffer += "  \"";
        buffer += member;
        buffer += "\": { \"file\": ";
        AppendJsonString(buffer, file);
        buffer += ", \"items\": [";
        if (items.empty())
        {
            buffer += "] }";
        }
        else
        {
            buffer += "\n";
            for (std::size_t index = 0; index < items.size(); ++index)
            {
                buffer += "    ";
                append_item(buffer, items[index]);
                buffer += index + 1 == items.size() ? "\n" : ",\n";
            }
            buffer += "  ] }";
        }
        buffer += last ? "\n" : ",\n";
    };

    append_group(out, "constants", m_constants_file, constants, false);
    append_group(out, "events", m_events_file, events, false);
    append_group(out, "keys", m_keys_file, keys, false);

    // ---- free functions -------------------------------------------------
    out += "  \"free\": { \"file\": ";
    AppendJsonString(out, m_free_file);
    out += ", \"items\": [";
    if (m_free.empty())
    {
        out += "]},\n";
    }
    else
    {
        out += "\n";
        for (std::size_t index = 0; index < m_free.size(); ++index)
        {
            const SurfaceFreeFunction& item = m_free[index];
            out += "    { \"name\": ";
            AppendJsonString(out, item.name);
            out += ", \"params\": ";
            AppendStringArray(out, item.params);
            out += ", \"ret\": ";
            AppendJsonString(out, item.ret);
            out += ", \"line\": " + std::to_string(item.line);
            // A backend that binds a class static as a package-level function writes it into
            // that class's file, so the group file would give the consumer wrong provenance.
            if (!item.file.empty() && item.file != m_free_file)
            {
                out += ", \"file\": ";
                AppendJsonString(out, item.file);
            }
            if (item.owned)
            {
                out += ", \"owned\": true";
            }
            if (!item.dispose.empty())
            {
                out += ", \"dispose\": ";
                AppendJsonString(out, item.dispose);
            }
            if (!item.failure.empty())
            {
                out += ", \"failure\": ";
                AppendJsonString(out, item.failure);
            }
            if (!item.notes.empty())
            {
                out += ", \"notes\": ";
                AppendStringArray(out, item.notes);
            }
            out += " }";
            out += index + 1 == m_free.size() ? "\n" : ",\n";
        }
        out += "  ]},\n";
    }

    // ---- hand-written layer (helpers / app) ------------------------------
    constexpr auto append_layer_group =
        [](std::string& buffer, std::string_view member, const SurfaceLayerGroup& group)
    {
        std::vector<SurfaceLayerItem> items = group.items;
        std::ranges::stable_sort(items,
                                 [](const SurfaceLayerItem& left, const SurfaceLayerItem& right)
                                 {
                                     return left.line < right.line;
                                 });
        buffer += "  \"";
        buffer += member;
        buffer += "\": { \"file\": ";
        AppendJsonString(buffer, group.file);
        buffer += ", \"origin\": ";
        AppendJsonString(buffer, group.origin);
        if (!group.notes.empty())
        {
            buffer += ", \"notes\": ";
            AppendStringArray(buffer, group.notes);
        }
        buffer += ", \"items\": [";
        if (items.empty())
        {
            buffer += "] }";
        }
        else
        {
            buffer += "\n";
            for (std::size_t index = 0; index < items.size(); ++index)
            {
                const SurfaceLayerItem& item = items[index];
                buffer += "    { \"name\": ";
                AppendJsonString(buffer, item.name);
                buffer += ", \"params\": ";
                AppendStringArray(buffer, item.params);
                buffer += ", \"ret\": ";
                AppendJsonString(buffer, item.ret);
                buffer += ", \"line\": " + std::to_string(item.line);
                if (item.owned)
                {
                    buffer += ", \"owned\": true";
                }
                if (!item.dispose.empty())
                {
                    buffer += ", \"dispose\": ";
                    AppendJsonString(buffer, item.dispose);
                }
                if (!item.summary.empty())
                {
                    buffer += ", \"summary\": ";
                    AppendJsonString(buffer, item.summary);
                }
                buffer += " }";
                buffer += index + 1 == items.size() ? "\n" : ",\n";
            }
            buffer += "  ] }";
        }
        buffer += ",\n";
    };

    if (!m_helpers.file.empty() || !m_helpers.items.empty())
    {
        append_layer_group(out, "helpers", m_helpers);
    }
    if (!m_app.file.empty() || !m_app.items.empty())
    {
        append_layer_group(out, "app", m_app);
    }

    // ---- skipped --------------------------------------------------------
    out += "  \"skipped\": [";
    if (skipped.empty())
    {
        out += "]\n";
    }
    else
    {
        out += "\n";
        for (std::size_t index = 0; index < skipped.size(); ++index)
        {
            out += "    { \"class\": ";
            AppendJsonString(out, skipped[index].class_name);
            if (!skipped[index].member.empty())
            {
                out += ", \"member\": ";
                AppendJsonString(out, skipped[index].member);
            }
            out += ", \"reason\": ";
            AppendJsonString(out, skipped[index].reason);
            out += " }";
            out += index + 1 == skipped.size() ? "\n" : ",\n";
        }
        out += "  ]\n";
    }

    out += "}\n";
    return out;
}

bool SurfaceRecorder::WriteFile(const fs::path& path, std::string_view content)
{
    std::error_code directory_error;
    if (!path.parent_path().empty())
    {
        fs::create_directories(path.parent_path(), directory_error);
        if (directory_error)
        {
            return false;
        }
    }

    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output.is_open())
    {
        return false;
    }
    output.write(content.data(), static_cast<std::streamsize>(content.size()));
    return output.good();
}

// Assert a backend's static table of its hand-written layer agrees with the text it emitted.
//
// The claim is made on anchors, never on names: every row records the leading text of the
// declaration it describes ("export function createWxString(", "func NewWxString(",
// "    function from_wxstring("), which is exactly the text EndFile() resolves to a line.  A
// declaration line in `file_text` is claimed by the row whose anchor — with its own leading
// whitespace removed — it starts with.  Extraction is identical for every language (drop the
// indentation, require one of `decl_prefixes`, drop the prefix), so no per-language naming
// knowledge enters the check.
//
// A line whose text after the prefix starts with '(' or ')' is skipped: a Go method receiver
// ("func (o *BaseObject) Ptr()") puts the identifier after the receiver, so such a line
// declares no top-level function of its own.
//
// A prefix is matched against the line exactly as emitted, indentation included, so a caller
// can distinguish a module procedure from an `interface` declaration indented one level deeper
// (Fortran) or an inner constructor inside a guarded struct (Julia).  Claiming, which follows,
// uses the line with its indentation removed, so an anchor may be written either way.
//
// Two conditions are reported as errors naming `file_label`, and make the function return false
// so the run fails instead of writing a manifest that has silently gone stale:
//   * a declaration candidate that no table row claims;
//   * a table row whose anchor does not occur in `file_text` at all.
bool CheckLayerTable(std::span<const LayerFunctionSpec> functions, std::string_view file_text,
                     std::span<const std::string_view> decl_prefixes, std::string_view file_label)
{
    // One emitted declaration line: the trimmed text used for claiming, plus the text after the
    // declaration prefix, which is all the unclaimed report needs to name the declaration.
    struct Candidate
    {
        std::string trimmed;
        std::string_view rest;
    };

    std::vector<Candidate> candidates;
    std::size_t line_start = 0;
    while (line_start <= file_text.size())
    {
        std::size_t line_end = file_text.find('\n', line_start);
        const bool last_line = line_end == std::string_view::npos;
        if (last_line)
        {
            line_end = file_text.size();
        }

        std::string_view line = file_text.substr(line_start, line_end - line_start);
        if (!line.empty() && line.back() == '\r')
        {
            line.remove_suffix(1);
        }

        // The prefix is matched against the emitted line, indentation included; the claiming
        // text below has its indentation removed.
        std::string_view matched_prefix;
        bool has_prefix = false;
        for (const std::string_view prefix: decl_prefixes)
        {
            if (line.starts_with(prefix))
            {
                matched_prefix = prefix;
                has_prefix = true;
                break;
            }
        }

        const std::size_t first_visible = line.find_first_not_of(" \t");
        std::string_view trimmed = line;
        if (first_visible != std::string_view::npos)
        {
            trimmed.remove_prefix(first_visible);
        }
        else
        {
            trimmed = std::string_view();
        }

        if (has_prefix)
        {
            const std::string_view rest = line.substr(matched_prefix.size());
            const bool receiver_form =
                !rest.empty() && (rest.front() == '(' || rest.front() == ')');
            if (!rest.empty() && !receiver_form)
            {
                candidates.emplace_back(Candidate { std::string(trimmed), rest });
            }
        }

        if (last_line)
        {
            break;
        }
        line_start = line_end + 1;
    }

    std::vector<std::string_view> anchors;
    anchors.reserve(functions.size());
    for (const LayerFunctionSpec& spec: functions)
    {
        std::string_view anchor = spec.anchor;
        const std::size_t anchor_start = anchor.find_first_not_of(" \t");
        anchor.remove_prefix(anchor_start == std::string_view::npos ? anchor.size() : anchor_start);
        anchors.push_back(anchor);
    }

    const std::string label(file_label);
    std::size_t diagnostic_count = 0;

    std::set<std::string> reported_lines;
    for (const Candidate& candidate: candidates)
    {
        bool claimed = false;
        for (const std::string_view anchor: anchors)
        {
            if (anchor.empty())
            {
                continue;
            }
            if (candidate.trimmed.starts_with(anchor))
            {
                claimed = true;
                break;
            }
        }
        if (claimed || !reported_lines.insert(candidate.trimmed).second)
        {
            continue;
        }

        std::size_t identifier_end = 0;
        while (identifier_end < candidate.rest.size())
        {
            const char character = candidate.rest[identifier_end];
            const bool is_name_character =
                std::isalnum(static_cast<unsigned char>(character)) != 0 || character == '_' ||
                character == '.' || character == '!';
            if (!is_name_character)
            {
                break;
            }
            ++identifier_end;
        }

        const std::string report_name = identifier_end == 0 ?
                                            candidate.trimmed :
                                            std::string(candidate.rest.substr(0, identifier_end));
        ReportDiagnostic(DiagnosticSeverity::error, "wx surface: " + label + " declares '" +
                                                        report_name +
                                                        "' which no table row records");
        ++diagnostic_count;
    }

    std::set<std::string_view> reported_rows;
    for (std::size_t index = 0; index < functions.size(); ++index)
    {
        const std::string_view anchor = anchors[index];
        if (anchor.empty() || file_text.find(anchor) != std::string_view::npos)
        {
            continue;
        }
        if (!reported_rows.insert(functions[index].name).second)
        {
            continue;
        }
        ReportDiagnostic(DiagnosticSeverity::error, "wx surface: " + label + " declares no '" +
                                                        std::string(functions[index].name) + "'");
        ++diagnostic_count;
    }

    return diagnostic_count == 0;
}
