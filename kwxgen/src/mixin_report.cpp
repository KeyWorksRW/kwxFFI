/////////////////////////////////////////////////////////////////////////////
// Purpose:   `kwxgen mixin-report` — measure drift in the hand-maintained mixin table
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#include "mixin_report.h"

#include "audit_samples.h"
#include "model.h"
#include "wx_header_index.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <format>
#include <fstream>
#include <map>
#include <print>
#include <set>
#include <string>
#include <system_error>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace mixin_report_detail
{

    // The index is text-level: a base reached through a class block is the name written after
    // the colon (a template base list collapses to the template name), so one hop can be a
    // name no header block declares. Depth 8 covers every wxWidgets chain while keeping a
    // pathological expansion from running away.
    constexpr size_t MAX_BASE_DEPTH = 8;

    struct HeaderBase
    {
        std::string header;
        int line = 0;
    };

    struct Candidate
    {
        std::string consumer;
        std::string mixin;
        std::string header;
        int line = 0;
    };

    [[nodiscard]] static std::unordered_map<std::string, const ClassInfo*>
        IndexModelClasses(const ParsedFFI& model)
    {
        std::unordered_map<std::string, const ClassInfo*> by_name;
        by_name.reserve(model.classes.size());
        for (const ClassInfo& class_info: model.classes)
        {
            by_name.emplace(class_info.name, &class_info);
        }
        return by_name;
    }

    // Parent name of a modelled class, preferring the parsed ClassInfo and falling back to
    // parent_map (which also carries names that are not classes in their own right).
    [[nodiscard]] static std::string
        ParentOf(const std::string& class_name,
                 const std::unordered_map<std::string, const ClassInfo*>& by_name,
                 const ParsedFFI& model)
    {
        const std::unordered_map<std::string, const ClassInfo*>::const_iterator class_iter =
            by_name.find(class_name);
        if (class_iter != by_name.end() && !class_iter->second->parent.empty())
        {
            return class_iter->second->parent;
        }
        const std::unordered_map<std::string, std::string>::const_iterator parent_iter =
            model.parent_map.find(class_name);
        if (parent_iter == model.parent_map.end())
        {
            return {};
        }
        return parent_iter->second;
    }

    // Mixins the model attributes to `class_name`: the mixin_map entry of the class itself and
    // of every ancestor on the single-parent chain. Cycle-safe.
    [[nodiscard]] static std::set<std::string>
        ModelReachableMixins(const std::string& class_name,
                             const std::unordered_map<std::string, const ClassInfo*>& by_name,
                             const ParsedFFI& model)
    {
        std::set<std::string> mixins;
        std::unordered_set<std::string> visited;
        std::string current = class_name;
        while (!current.empty() && visited.insert(current).second)
        {
            const std::unordered_map<std::string, std::vector<std::string>>::const_iterator
                mixin_iter = model.mixin_map.find(current);
            if (mixin_iter != model.mixin_map.end())
            {
                for (const std::string& mixin_name: mixin_iter->second)
                {
                    mixins.insert(mixin_name);
                }
            }
            current = ParentOf(current, by_name, model);
        }
        return mixins;
    }

    // Base classes the wx headers reach from `class_name`: breadth-first over
    // WxHeaderClass::bases, depth <= MAX_BASE_DEPTH, cycle-safe. Only names the index can
    // parse are recorded: a name the index cannot resolve can neither give a declaration
    // location nor be expanded further.
    [[nodiscard]] static std::map<std::string, HeaderBase>
        HeaderReachableBases(const WxHeaderIndex& header_index, const std::string& class_name)
    {
        struct Pending
        {
            std::string name;
            size_t depth = 0;
        };

        std::map<std::string, HeaderBase> reachable;
        std::unordered_set<std::string> visited;
        std::vector<Pending> pending;
        pending.push_back({ .name = class_name, .depth = 0 });
        visited.insert(class_name);

        for (size_t position = 0; position < pending.size(); ++position)
        {
            const Pending current = pending[position];
            if (current.depth >= MAX_BASE_DEPTH)
            {
                continue;
            }
            const WxHeaderClass* const header_class = FindWxHeaderClass(header_index, current.name);
            if (header_class == nullptr)
            {
                continue;
            }
            for (const std::string& base_name: header_class->bases)
            {
                if (!visited.insert(base_name).second)
                {
                    continue;
                }
                const WxHeaderClass* const base_class = FindWxHeaderClass(header_index, base_name);
                if (base_class == nullptr)
                {
                    continue;
                }
                reachable[base_name] =
                    HeaderBase { .header = base_class->header, .line = base_class->line };
                pending.push_back({ .name = base_name, .depth = current.depth + 1 });
            }
        }
        return reachable;
    }

}  // namespace mixin_report_detail

int RunMixinReport(const MixinReportOptions& options)
{
    using mixin_report_detail::Candidate;
    using mixin_report_detail::HeaderBase;
    using mixin_report_detail::HeaderReachableBases;
    using mixin_report_detail::IndexModelClasses;
    using mixin_report_detail::ModelReachableMixins;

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

    std::println(stderr, "Parsing model...");
    const ParsedFFI model =
        LoadFfiModel(fs::path(options.headers_dir), fs::path(options.defs_file));
    if (model.classes.empty())
    {
        std::println(stderr, "Error: no model classes parsed from {}",
                     (fs::path(options.headers_dir) / "kwx_classes.h").string());
        return 1;
    }

    const std::unordered_map<std::string, const ClassInfo*> by_name = IndexModelClasses(model);

    std::set<std::string> mixins;
    for (const ClassInfo& class_info: model.classes)
    {
        if (class_info.is_mixin)
        {
            mixins.insert(class_info.name);
        }
    }

    // A candidate is a mixin the headers reach from a modelled class but the model does not
    // link to it. Every candidate is evidence for review, never an error.
    std::vector<Candidate> candidates;
    for (const ClassInfo& class_info: model.classes)
    {
        const std::map<std::string, HeaderBase> header_bases =
            HeaderReachableBases(header_index, class_info.name);
        if (header_bases.empty())
        {
            continue;
        }
        const std::set<std::string> model_mixins =
            ModelReachableMixins(class_info.name, by_name, model);
        for (const auto& [base_name, base]: header_bases)
        {
            if (!mixins.contains(base_name) || model_mixins.contains(base_name))
            {
                continue;
            }
            candidates.push_back(Candidate { .consumer = class_info.name,
                                             .mixin = base_name,
                                             .header = base.header,
                                             .line = base.line });
        }
    }

    std::ranges::sort(candidates,
                      [](const Candidate& left, const Candidate& right)
                      {
                          if (left.consumer != right.consumer)
                          {
                              return left.consumer < right.consumer;
                          }
                          return left.mixin < right.mixin;
                      });

    // A phantom is a mixin_map name that names no parsed class: the link resolves against
    // nothing, so the inherited surface it promises cannot exist.
    std::set<std::string> phantoms;
    size_t link_count = 0;
    for (const auto& [consumer, mixin_names]: model.mixin_map)
    {
        link_count += mixin_names.size();
        if (!by_name.contains(consumer))
        {
            phantoms.insert(consumer);
        }
        for (const std::string& mixin_name: mixin_names)
        {
            if (!by_name.contains(mixin_name))
            {
                phantoms.insert(mixin_name);
            }
        }
    }

    std::string report;
    for (const Candidate& candidate: candidates)
    {
        report += std::format("MIXIN-CANDIDATE {}\t{}\t{}:{}\n", candidate.consumer,
                              candidate.mixin, candidate.header, candidate.line);
    }
    for (const std::string& phantom: phantoms)
    {
        report += std::format("MIXIN-PHANTOM {}\n", phantom);
    }
    report += std::format("MIXIN-SUMMARY mixins={} links={} candidates={}\n", mixins.size(),
                          link_count, candidates.size());

    std::print("{}", report);

    if (!options.out_path.empty())
    {
        const fs::path out_path(options.out_path);
        if (out_path.has_parent_path())
        {
            std::error_code directory_error;
            fs::create_directories(out_path.parent_path(), directory_error);
            if (directory_error)
            {
                std::println(stderr, "Error: cannot create {}: {}", out_path.parent_path().string(),
                             directory_error.message());
                return 1;
            }
        }
        std::ofstream output(out_path, std::ios::binary);
        if (!output.is_open())
        {
            std::println(stderr, "Error: cannot open output file {}", out_path.string());
            return 1;
        }
        output << report;
    }

    return 0;
}
