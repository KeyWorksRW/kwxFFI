/////////////////////////////////////////////////////////////////////////////
// Purpose:   `kwxgen member-inventory` — exact per-class completeness
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#include "member_inventory.h"

#include "audit_samples.h"
#include "file_writer.h"
#include "model.h"
#include "wx_header_index.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <print>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace fs = std::filesystem;

namespace
{

    constexpr std::string_view STATUS_WRAPPED = "wrapped";
    constexpr std::string_view STATUS_EXCLUDED = "excluded";
    constexpr std::string_view STATUS_ABSENT = "absent";

    // The fixed exclusion vocabulary from plan §3. An absent row carries at most a *suggestion*
    // from this list; only include/gen/kwx_exclusions.tsv can make it an exclusion.
    [[nodiscard]] bool IsLegalReason(std::string_view reason)
    {
        return reason == "language-native" || reason == "non-portable" || reason == "internal" ||
               reason == "deprecated-dead" || reason == "platform-absent";
    }

    [[nodiscard]] bool IsFunctionMember(std::string_view kind)
    {
        return kind == "method" || kind == "static-method" || kind == "virtual-method" ||
               kind == "ctor" || kind == "dtor" || kind == "operator";
    }

    // `class TAB member TAB reason TAB note`
    struct ExclusionLedger
    {
        std::map<std::pair<std::string, std::string>, std::string> rows;

        // A ledger row records the status of a *declaration*, and `CollectPublicMembers` collects
        // the declarations a class inherits as well as its own. So the lookup walks the same chain
        // the header index and the model walk — the class itself, then its parent, then its
        // mixins, breadth-first, in the order `ModelLookup::For` uses — and returns the reason
        // recorded by the nearest chain class that has a row for `member`. `source_class` receives
        // that class so a caller can explain the attribution; the TSV gains no column for it.
        // At each chain class an exact `(class, member)` row is probed before that class's
        // `(class, "*")` wildcard, so a class-specific row always outranks a class wildcard; the
        // class wildcard lets one row cover a platform-implementation or unportable class whose
        // inherited and own declarations can never cross. The global `("*", member)` row remains
        // the very last resort, after every real chain class.
        [[nodiscard]] std::string LookupInChain(const ParsedFFI& parsed_ffi,
                                                const std::string& class_name,
                                                const std::string& member,
                                                std::string& source_class) const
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

                const std::pair<std::string, std::string> direct { current, member };
                const std::map<std::pair<std::string, std::string>, std::string>::const_iterator
                    found = rows.find(direct);
                if (found != rows.end())
                {
                    source_class = current;
                    return found->second;
                }

                const std::pair<std::string, std::string> class_wildcard { current, "*" };
                const std::map<std::pair<std::string, std::string>, std::string>::const_iterator
                    class_found = rows.find(class_wildcard);
                if (class_found != rows.end())
                {
                    source_class = current + "/*";
                    return class_found->second;
                }

                const std::unordered_map<std::string, std::string>::const_iterator parent_iter =
                    parsed_ffi.parent_map.find(current);
                if (parent_iter != parsed_ffi.parent_map.end() && !parent_iter->second.empty())
                {
                    pending.push_back(parent_iter->second);
                }
                const std::unordered_map<std::string, std::vector<std::string>>::const_iterator
                    mixin_iter = parsed_ffi.mixin_map.find(current);
                if (mixin_iter != parsed_ffi.mixin_map.end())
                {
                    pending.append_range(mixin_iter->second);
                }
            }

            const std::map<std::pair<std::string, std::string>, std::string>::const_iterator
                wildcard = rows.find({ "*", member });
            if (wildcard != rows.end())
            {
                source_class = "*";
                return wildcard->second;
            }
            source_class.clear();
            return {};
        }
    };

    [[nodiscard]] ExclusionLedger LoadExclusionLedger(const std::string& path)
    {
        ExclusionLedger ledger;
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
            const size_t third_tab = line.find('\t', second_tab + 1);
            const std::string reason = (third_tab == std::string::npos) ?
                                           line.substr(second_tab + 1) :
                                           line.substr(second_tab + 1, third_tab - second_tab - 1);
            if (IsLegalReason(reason))
            {
                ledger.rows[{ class_name, member }] = reason;
            }
        }
        return ledger;
    }

    // Reachable model surface of one class: its own methods, then its ancestors', then its
    // mixins'. `methods` maps a member name to every C export that wraps a declaration of it, in
    // the order include/ declares them, because §3 requires one export per distinct C signature.
    // Constructors are kept separately because the model names them Create/CreateDefault/...
    // instead of the class name.
    struct ClassModel
    {
        std::map<std::string, std::vector<std::string>> methods;
        std::vector<std::string> constructors;
    };

    struct ModelLookup
    {
        const ParsedFFI& parsed_ffi;
        std::map<std::string, ClassModel> cache;

        [[nodiscard]] const ClassModel& For(const std::string& class_name)
        {
            ClassModel& model = cache[class_name];
            if (!model.methods.empty())
            {
                return model;
            }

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

                for (const ClassInfo& class_info: parsed_ffi.classes)
                {
                    if (class_info.name != current)
                    {
                        continue;
                    }
                    for (const FunctionDecl& function: class_info.methods)
                    {
                        if (function.method_name.empty())
                        {
                            continue;
                        }
                        const std::string export_name = function.c_func_name.empty() ?
                                                            function.method_name :
                                                            function.c_func_name;
                        if (function.is_constructor)
                        {
                            model.constructors.push_back(export_name);
                        }
                        else
                        {
                            std::vector<std::string>& exports = model.methods[function.method_name];
                            if (std::ranges::find(exports, export_name) == exports.end())
                            {
                                exports.push_back(export_name);
                            }
                        }
                    }
                    break;
                }

                const std::unordered_map<std::string, std::string>::const_iterator parent_iter =
                    parsed_ffi.parent_map.find(current);
                if (parent_iter != parsed_ffi.parent_map.end() && !parent_iter->second.empty())
                {
                    pending.push_back(parent_iter->second);
                }
                const std::unordered_map<std::string, std::vector<std::string>>::const_iterator
                    mixin_iter = parsed_ffi.mixin_map.find(current);
                if (mixin_iter != parsed_ffi.mixin_map.end())
                {
                    pending.append_range(mixin_iter->second);
                }
            }

            std::ranges::sort(model.constructors);
            return model;
        }
    };

    // -------------------------------------------------------------------------------------
    // C signature shape
    // -------------------------------------------------------------------------------------
    // A declaration can cross the C ABI only when every parameter has a C spelling. The shape is
    // the parameter list with each type reduced to its C class, so two C++ overloads that collapse
    // to the same C call share one shape and therefore one export: `Find(char)`,
    // `Find(unsigned char)` and `Find(wxUniChar)` are all an int at the ABI. docs/expressiveness.md
    // §1-§3 is the decision record for this rule.

    // A token anywhere in the declaration that has no C representation. `wxScoped*Buffer` and
    // `wxWritable*Buffer` are deliberately absent: they are fine in a return position, where the
    // wrapper copies the bytes out, so they are rejected only inside the parameter list.
    constexpr std::string_view CXX_ONLY_TOKENS[] = {
        "operator",
        "template",
        "va_list",
        "= delete",
        "friend",
        "&&",
        "...",
        "std::",
        "iterator",
        "wxMBConv",
        "wchar_t",
        "wxChar",
        "wxUniCharRef",
        "wxCStrData",
        "wxFormatString",
        "wxStringCharType",
        "wxStringImpl",
        // A comparator callback is a C++ function pointer, which §3 lists as non-portable.
        // The token matters because wx/dynarray.h derives one overload from the other with the
        // macro spelling `Sort(CMPFUNCwxString)`, and a substring test for `wxString` would
        // otherwise classify that parameter as an expressible object.
        "CMPFUNC",
        "SCMPFUNC",
    };

    constexpr std::string_view CXX_ONLY_PARAM_TOKENS[] = {
        "wxScopedCharBuffer",
        "wxScopedWCharBuffer",
        "wxWritableCharBuffer",
        "wxWritableWCharBuffer",
    };

    [[nodiscard]] bool ContainsAny(std::string_view text, auto&& tokens)
    {
        for (const std::string_view token: tokens)
        {
            if (text.find(token) != std::string_view::npos)
            {
                return true;
            }
        }
        return false;
    }

    [[nodiscard]] std::string_view TrimView(std::string_view text)
    {
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())))
        {
            text.remove_prefix(1);
        }
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())))
        {
            text.remove_suffix(1);
        }
        return text;
    }

    // The surface expands these aggregates into scalar pairs (`const wxPoint&` becomes
    // `TPoint(x, y)`, two ints) instead of handing the object across. `CTypeClass` has no token
    // for a multi-scalar expansion, so they are deliberately not treated as object handles here:
    // claiming `objptr` would report a shape the emitted wrapper does not have. They stay
    // non-portable until the inventory learns the expansion.
    constexpr std::string_view EXPANDED_AGGREGATES[] = { "wxPoint", "wxRealPoint", "wxSize",
                                                         "wxRect" };

    // True when a parameter is a class type the C ABI receives as a borrowed `TClass(...)`
    // handle — a `void*` — whether the header spells it `T`, `const T&` or `T*`. The surface
    // generator makes exactly that choice for every class it knows (surface_gen.cpp, MapParameter:
    // "Anything the model or the known-type table calls a class is a borrowed pointer"), so
    // `const wxKeyEvent&` and `wxWindow*` parameters are expressible and must not be classified by
    // a `T*` test that only recognises the int/char/double pointees. Classifying references as
    // nothing left every class-reference parameter `excluded`/`non-portable` even where an export
    // demonstrably wraps it (`wxAcceleratorTable_GetEntry` takes the `wxKeyEvent` it was reported
    // to reject).
    //
    // The pointer form is gated behind the same second pass, because a wider rule lets a
    // declaration that was never expressible compete for an export that already had an owner.
    [[nodiscard]] bool IsClassHandleParameter(std::string_view type, const WxHeaderIndex& index,
                                              bool widen_class_params)
    {
        if (!widen_class_params)
        {
            return false;
        }
        std::string_view base = type;
        while (true)
        {
            if (base.starts_with("const "))
            {
                base.remove_prefix(6);
            }
            else if (base.starts_with("volatile "))
            {
                base.remove_prefix(9);
            }
            else
            {
                break;
            }
            base = TrimView(base);
        }
        while (!base.empty() && (base.back() == '*' || base.back() == '&'))
        {
            base.remove_suffix(1);
            base = TrimView(base);
        }
        if (base.starts_with("struct ") || base.starts_with("class "))
        {
            base = TrimView(base.substr(7));
        }
        if (base.empty() || !base.starts_with("wx") || ContainsAny(base, EXPANDED_AGGREGATES))
        {
            return false;
        }
        return FindWxHeaderClass(index, std::string(base)) != nullptr;
    }

    // Reduce one parameter to the C class it can be passed as. An empty result means "not
    // expressible in C"; a "void" parameter list is handled before this is called.
    [[nodiscard]] std::string_view CTypeClass(std::string_view type, const WxHeaderIndex& index,
                                              bool widen_class_params = true)
    {
        if (type.empty() || type == "void")
        {
            return {};
        }
        if (type.contains("wxString"))
        {
            return type.ends_with("*") ? "objptr" : "obj";
        }
        if (type.contains("*"))
        {
            if (type.contains("char"))
            {
                return "str";
            }
            if (type.contains("double"))
            {
                return "dblptr";
            }
            if (type.contains("wxULongLong_t"))
            {
                return "ullptr";
            }
            if (type.contains("wxLongLong_t"))
            {
                return "llptr";
            }
            if (type.contains("unsigned long"))
            {
                return "ulongptr";
            }
            if (type.contains("unsigned int"))
            {
                return "uintptr";
            }
            if (type.contains("long"))
            {
                return "longptr";
            }
            if (type.contains("int"))
            {
                return "intptr";
            }
            if (type.contains("bool"))
            {
                return "boolptr";
            }
            if (IsClassHandleParameter(type, index, widen_class_params))
            {
                return "objptr";
            }
            return {};
        }
        if (type.contains("size_t"))
        {
            return "uint";
        }
        if (type.contains("wxULongLong_t"))
        {
            return "ull";
        }
        if (type.contains("wxLongLong_t"))
        {
            return "ll";
        }
        if (type.contains("unsigned long"))
        {
            return "ulong";
        }
        if (type.contains("unsigned int"))
        {
            return "uint";
        }
        if (type.contains("long"))
        {
            return "long";
        }
        if (type.contains("double"))
        {
            return "double";
        }
        if (type == "char" || type == "unsigned char" || type == "int" || type == "bool" ||
            type == "wxUniChar" || type == "stripType" || type == "caseCompare")
        {
            return "int";
        }
        if (IsClassHandleParameter(type, index, widen_class_params))
        {
            return "objptr";
        }
        return {};
    }

    // Return the C shape of the declaration's parameter list, or false when a parameter has no C
    // spelling. The return type is not part of the shape: the wrapper always copies the result out
    // (a wxString or a scoped buffer becomes a dup'ed TString).
    [[nodiscard]] bool CSurfaceShape(std::string_view signature, std::string& shape,
                                     const WxHeaderIndex& index, bool widen_class_params = true)
    {
        if (ContainsAny(signature, CXX_ONLY_TOKENS))
        {
            return false;
        }

        const size_t open = signature.find('(');
        if (open == std::string_view::npos)
        {
            shape = "()";
            return true;
        }
        size_t close = std::string_view::npos;
        int depth = 0;
        for (size_t position = open; position < signature.size(); ++position)
        {
            if (signature[position] == '(')
            {
                ++depth;
            }
            else if (signature[position] == ')')
            {
                --depth;
                if (depth == 0)
                {
                    close = position;
                    break;
                }
            }
        }
        if (close == std::string_view::npos)
        {
            return false;
        }
        const std::string_view parameters = signature.substr(open + 1, close - open - 1);
        if (ContainsAny(parameters, CXX_ONLY_PARAM_TOKENS))
        {
            return false;
        }

        std::vector<std::string_view> parts;
        size_t start = 0;
        int part_depth = 0;
        for (size_t position = 0; position < parameters.size(); ++position)
        {
            const char current = parameters[position];
            if (current == '(' || current == '<')
            {
                ++part_depth;
            }
            else if (current == ')' || current == '>')
            {
                --part_depth;
            }
            else if (current == ',' && part_depth == 0)
            {
                parts.push_back(parameters.substr(start, position - start));
                start = position + 1;
            }
        }
        parts.push_back(parameters.substr(start));

        std::string result { "(" };
        bool first_part = true;
        for (std::string_view part: parts)
        {
            part = TrimView(part);
            if (part.empty() || part == "void")
            {
                continue;
            }
            // Drop a default argument, then the parameter name.
            if (const size_t equals = part.find('='); equals != std::string_view::npos)
            {
                part = TrimView(part.substr(0, equals));
            }
            while (!part.empty() &&
                   (std::isalnum(static_cast<unsigned char>(part.back())) || part.back() == '_'))
            {
                part.remove_suffix(1);
            }
            const std::string_view type_class =
                CTypeClass(TrimView(part), index, widen_class_params);
            if (type_class.empty())
            {
                return false;
            }
            if (!first_part)
            {
                result += ',';
            }
            first_part = false;
            result += type_class;
        }
        result += ')';
        shape = std::move(result);
        return true;
    }

    // `wx_header_index` classifies `virtual ~X()` as a constructor of X: the name it extracts
    // from the declaration is the class name, so the destructor test never runs (the same
    // leading-`~` rule surface_gen.cpp documents with IsDestructorDeclaration).  A destructor
    // declaration is recognised here by its leading `~` and pairs with the class's `_Delete`
    // export exactly like a `dtor`-kind member.
    [[nodiscard]] bool IsDestructorDeclaration(const WxHeaderMember& member)
    {
        return member.signature.starts_with("~") || member.signature.starts_with("virtual ~") ||
               member.signature.starts_with("inline ~");
    }

    enum class PairResult
    {
        wrapped,
        not_expressible,
        exhausted,
    };

    struct Pairing
    {
        PairResult result = PairResult::exhausted;
        std::string export_name;
    };

    // One pairing state per member name: the C shape already assigned to an export, and which
    // exports have been consumed. Repeated declarations of the same C shape reuse the export; a
    // new shape takes the next unconsumed export, in the order `include/` declares them.
    struct MemberState
    {
        std::map<std::string, std::string> shape_to_export;
        std::set<std::string> consumed;
    };

    // Pair one declaration with an export of the same member name, unless its parameter list has
    // no C spelling. Exports are tried in the order `include/` declares them.
    [[nodiscard]] Pairing PairDeclaration(const WxHeaderMember& member,
                                          const std::vector<std::string>& exports,
                                          MemberState& state, const WxHeaderIndex& index,
                                          bool widen_class_params)
    {
        std::string shape;
        if (!CSurfaceShape(member.signature, shape, index, widen_class_params))
        {
            return Pairing { .result = PairResult::not_expressible };
        }
        const std::map<std::string, std::string>::const_iterator known =
            state.shape_to_export.find(shape);
        if (known != state.shape_to_export.end())
        {
            return Pairing { .result = PairResult::wrapped, .export_name = known->second };
        }
        for (const std::string& export_name: exports)
        {
            if (state.consumed.insert(export_name).second)
            {
                state.shape_to_export.emplace(std::move(shape), export_name);
                return Pairing { .result = PairResult::wrapped, .export_name = export_name };
            }
        }
        return Pairing { .result = PairResult::exhausted };
    }

    struct InventoryRow
    {
        std::string class_name;
        std::string member;
        std::string kind;
        std::string declared;
        std::string wrapped_name;
        std::string status;
        std::string reason;
    };

    struct ClassStat
    {
        std::string class_name;
        size_t declared = 0;
        size_t wrapped = 0;
        size_t absent = 0;
    };

}  // namespace

int RunMemberInventory(const MemberInventoryOptions& options)
{
    if (options.out_path.empty())
    {
        std::println(stderr, "Error: 'member-inventory' requires --out");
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

    std::println(stderr, "Parsing model...");
    const ParsedFFI parsed_ffi =
        LoadFfiModel(fs::path(options.headers_dir), fs::path(options.defs_file));
    ModelLookup model_lookup { .parsed_ffi = parsed_ffi };

    std::vector<std::string> class_names;
    if (options.classes.empty() || options.classes == "demand")
    {
        // `audit-samples` writes the complete set of wx classes the samples name. Prefer it;
        // a ledger-only fallback keeps the command usable against an older demand directory.
        const fs::path demand_classes_path = fs::path(".private") / "demand" / "classes.txt";
        const fs::path ledger_path = fs::path(".private") / "demand" / "ledger.tsv";
        if (ReadNameList(demand_classes_path.generic_string(), class_names))
        {
            std::ranges::sort(class_names);
            class_names.erase(std::unique(class_names.begin(), class_names.end()),
                              class_names.end());
            std::println(stderr, "Demand set: {:L} classes from {}", class_names.size(),
                         demand_classes_path.generic_string());
        }
        else if (std::ifstream ledger(ledger_path); ledger.is_open())
        {
            std::string line;
            while (std::getline(ledger, line))
            {
                if (line.empty() || line.starts_with('#'))
                {
                    continue;
                }
                std::vector<std::string> columns;
                size_t start = 0;
                while (start <= line.size())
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
                if (columns.size() >= 4 && columns[2] == "class")
                {
                    class_names.push_back(columns[3]);
                }
            }
            std::ranges::sort(class_names);
            class_names.erase(std::unique(class_names.begin(), class_names.end()),
                              class_names.end());
            std::println(stderr, "Demand set: {:L} classes from {}", class_names.size(),
                         ledger_path.generic_string());
        }
        else
        {
            std::println(stderr,
                         "Warning: neither {} nor {} exists; inventorying every class in the "
                         "model",
                         demand_classes_path.generic_string(), ledger_path.generic_string());
            for (const ClassInfo& class_info: parsed_ffi.classes)
            {
                class_names.push_back(class_info.name);
            }
            std::ranges::sort(class_names);
        }
    }
    else
    {
        if (!ReadNameList(options.classes, class_names))
        {
            std::println(stderr, "Error: cannot read classes file '{}'", options.classes);
            return 1;
        }
        std::ranges::sort(class_names);
        class_names.erase(std::unique(class_names.begin(), class_names.end()), class_names.end());
    }

    if (class_names.empty())
    {
        std::println(stderr, "Error: no classes selected");
        return 1;
    }

    const ExclusionLedger exclusions = LoadExclusionLedger("include/gen/kwx_exclusions.tsv");

    std::vector<InventoryRow> rows;
    std::vector<ClassStat> stats;

    for (const std::string& class_name: class_names)
    {
        const WxHeaderClass* const header_class = FindWxHeaderClass(header_index, class_name);
        ClassStat stat;
        stat.class_name = class_name;

        if (header_class == nullptr)
        {
            rows.push_back(InventoryRow { .class_name = class_name,
                                          .member = "-",
                                          .kind = "class",
                                          .declared = "-",
                                          .wrapped_name = {},
                                          .status = std::string(STATUS_ABSENT),
                                          .reason = "platform-absent" });
            ++stat.absent;
            stats.push_back(stat);
            continue;
        }

        const ClassModel& model_surface = model_lookup.For(class_name);
        const std::vector<WxOwnedMember> members = CollectPublicMembers(header_index, class_name);

        // One C export covers exactly one C signature (§3, §4.3). A declaration whose C shape was
        // already paired reuses that export; a new shape consumes the next export of the same
        // member name; a declaration with no C spelling is excluded as non-portable.
        //
        // A suffixed overload export (`wxString_AppendStr`, `wxString_FindChar`) carries the suffix
        // in its model method name, so attribute each export to the longest header-declared member
        // name that prefixes it and leaves an upper-case suffix. That is the §4.3 table: the suffix
        // is a word (`Str`, `Len`, `Char`, `Copy`, ...), never an arbitrary tail.
        std::set<std::string> member_names;
        for (const WxOwnedMember& owned: members)
        {
            member_names.insert(owned.member->name);
        }
        std::map<std::string, std::vector<std::string>> attributed_exports;
        for (const auto& [method_name, export_names]: model_surface.methods)
        {
            std::string owner = method_name;
            if (!member_names.contains(owner))
            {
                std::string longest_prefix;
                for (const std::string& candidate: member_names)
                {
                    if (candidate.size() < owner.size() &&
                        (longest_prefix.empty() || candidate.size() > longest_prefix.size()) &&
                        owner.starts_with(candidate) &&
                        std::isupper(static_cast<unsigned char>(owner[candidate.size()])))
                    {
                        longest_prefix = candidate;
                    }
                }
                if (!longest_prefix.empty())
                {
                    owner = longest_prefix;
                }
            }
            std::vector<std::string>& target = attributed_exports[owner];
            target.append_range(export_names);
        }

        MemberState constructor_state;
        std::map<std::string, MemberState> member_states;

        // Two passes over the same declarations. Pass 1 pairs with the pre-widening shape rule (a
        // class parameter is not a handle), so every declaration that was expressible before the
        // class-handle rule landed claims its export first. Pass 2 re-runs only the declarations
        // pass 1 found not-expressible, with the widened rule, and can therefore only consume
        // exports nobody else wanted. Without the split a newly-expressible overload steals the
        // export of a declaration that already paired — `wxWindow::FromPhys(int, const
        // wxWindowBase*)` reduces to `(int,objptr)` and took `wxWindow_FromPhys` away from the
        // instance `FromPhys(int)`.
        struct PendingRow
        {
            const WxHeaderMember* member = nullptr;
            Pairing pairing;
        };
        std::vector<PendingRow> pending_rows(members.size());
        for (size_t position = 0; position < members.size(); ++position)
        {
            pending_rows[position].member = members[position].member;
            if (IsFunctionMember(pending_rows[position].member->kind))
            {
                ++stat.declared;
            }
        }

        for (const int pass: { 0, 1 })
        {
            const bool widen_class_params = (pass == 1);
            for (PendingRow& entry: pending_rows)
            {
                if (pass == 1 && entry.pairing.result != PairResult::not_expressible)
                {
                    continue;
                }
                const WxHeaderMember& member = *entry.member;
                const bool is_function = IsFunctionMember(member.kind);

                // Precedence: a real export always wins. Pairing is evaluated first, against a
                // trial copy of the pairing state, so a declaration that ends up excluded consumes
                // no export and does not shift the pairing of a later declaration of the same name;
                // the trial state is committed only when the declaration actually pairs with an
                // export. The exclusion ledger therefore only classifies declarations that no
                // export pairs with — a ledger row must never mask a wrapped member, or
                // `--require-covered` would hide a real export and §3 would carry a row for a
                // symbol that is in fact wrapped. The row may be recorded on a base class or mixin
                // (docs/decisions.md, "Member-inventory exclusion status is chain-scoped"), because
                // `CollectPublicMembers` collects the declarations this class inherits;
                // `ledger_source` names that class for diagnostics only and is deliberately not a
                // column of the TSV.
                Pairing pairing;
                if (member.kind == "dtor" ||
                    (member.kind == "ctor" && IsDestructorDeclaration(member)))
                {
                    const std::map<std::string, std::vector<std::string>>::const_iterator found =
                        model_surface.methods.find("Delete");
                    if (found != model_surface.methods.end() && !found->second.empty())
                    {
                        pairing.result = PairResult::wrapped;
                        pairing.export_name = found->second.front();
                    }
                }
                else if (member.kind == "ctor")
                {
                    MemberState trial = constructor_state;
                    pairing = PairDeclaration(member, model_surface.constructors, trial,
                                              header_index, widen_class_params);
                    if (pairing.result == PairResult::wrapped)
                    {
                        constructor_state = std::move(trial);
                    }
                }
                else if (member.kind == "static-method" && member.name == "Create")
                {
                    // A wx static factory named `Create` (wxConfigBase::Create) is exported as the
                    // class's `X_Create` factory, and the model classifies every Create-named
                    // export as a constructor. Pair the declaration with that export so the row
                    // reports what the surface actually wraps instead of reading as a gap.
                    const std::string export_name = class_name + "_Create";
                    if (std::ranges::find(model_surface.constructors, export_name) !=
                        model_surface.constructors.end())
                    {
                        pairing.result = PairResult::wrapped;
                        pairing.export_name = export_name;
                    }
                }
                else if (is_function)
                {
                    static const std::vector<std::string> NO_EXPORTS;
                    const std::map<std::string, std::vector<std::string>>::const_iterator found =
                        attributed_exports.find(member.name);
                    MemberState trial = member_states[member.name];
                    pairing = PairDeclaration(
                        member, found == attributed_exports.end() ? NO_EXPORTS : found->second,
                        trial, header_index, widen_class_params);
                    if (pairing.result == PairResult::wrapped)
                    {
                        member_states[member.name] = std::move(trial);
                    }
                }

                entry.pairing = pairing;
            }
        }

        for (const PendingRow& entry: pending_rows)
        {
            const WxHeaderMember& member = *entry.member;
            const bool is_function = IsFunctionMember(member.kind);
            InventoryRow row;
            row.class_name = class_name;
            row.member = member.name;
            row.kind = member.kind;
            row.declared = member.signature;

            // Side-effect free, and cheap: consult it only once pairing has had its say.
            std::string ledger_source;
            const std::string ledger_reason =
                exclusions.LookupInChain(parsed_ffi, class_name, member.name, ledger_source);

            if (entry.pairing.result == PairResult::wrapped)
            {
                row.status = std::string(STATUS_WRAPPED);
                row.wrapped_name = entry.pairing.export_name;
                if (is_function)
                {
                    ++stat.wrapped;
                }
            }
            else if (!ledger_reason.empty())
            {
                row.status = std::string(STATUS_EXCLUDED);
                row.reason = ledger_reason;
            }
            else if (entry.pairing.result == PairResult::not_expressible && is_function)
            {
                // The declaration uses a type with no C spelling (docs/expressiveness.md §2).
                row.status = std::string(STATUS_EXCLUDED);
                row.reason = "non-portable";
            }
            else
            {
                ++stat.absent;
                row.status = std::string(STATUS_ABSENT);
                row.reason = "unexplained";
            }

            rows.push_back(std::move(row));
        }

        stats.push_back(stat);
    }

    std::ranges::sort(rows,
                      [](const InventoryRow& left, const InventoryRow& right)
                      {
                          return std::tie(left.class_name, left.kind, left.member, left.declared) <
                                 std::tie(right.class_name, right.kind, right.member,
                                          right.declared);
                      });

    ConditionalFileWriter output(options.out_path);
    output << "# kwxgen member-inventory\n";
    output << "# class\tmember\tkind\tdeclared\twrapped_name\tstatus\treason\n";
    output << "# status: wrapped | excluded | absent\n";
    output << "# reason: an exclusion reason for `excluded`, a suggested reason for `absent`\n";
    for (const InventoryRow& row: rows)
    {
        output << row.class_name << '\t' << row.member << '\t' << row.kind << '\t' << row.declared
               << '\t' << row.wrapped_name << '\t' << row.status << '\t' << row.reason << '\n';
    }
    std::ignore = output.Flush();

    size_t total_declared = 0;
    size_t total_wrapped = 0;
    size_t absent_rows = 0;
    for (const ClassStat& stat: stats)
    {
        total_declared += stat.declared;
        total_wrapped += stat.wrapped;
        absent_rows += stat.absent;
        std::ostringstream percentage;
        percentage.imbue(std::locale::classic());
        const double wrapped_percentage =
            stat.declared == 0 ?
                0.0 :
                (static_cast<double>(stat.wrapped) * 100.0) / static_cast<double>(stat.declared);
        std::ignore = percentage.setf(std::ios::fixed);
        percentage.precision(2);
        percentage << wrapped_percentage;
        std::println("class\t{}\tdeclared={}\twrapped={}\tpct={}", stat.class_name, stat.declared,
                     stat.wrapped, percentage.str());
    }

    std::ostringstream total_percentage;
    total_percentage.imbue(std::locale::classic());
    const double overall = total_declared == 0 ? 0.0 :
                                                 (static_cast<double>(total_wrapped) * 100.0) /
                                                     static_cast<double>(total_declared);
    std::ignore = total_percentage.setf(std::ios::fixed);
    total_percentage.precision(2);
    total_percentage << overall;

    std::println("total\tclasses={}\tdeclared={}\twrapped={}\tpct={}\tabsent_rows={}",
                 class_names.size(), total_declared, total_wrapped, total_percentage.str(),
                 absent_rows);
    std::println("inventory: {}", options.out_path);

    if (!options.require_covered)
    {
        return 0;
    }

    if (absent_rows == 0)
    {
        std::println("member-inventory: OK — every public member is wrapped or excluded");
        return 0;
    }

    std::println("member-inventory: FAILED — {:L} public member declarations are neither wrapped "
                 "nor excluded (see {})",
                 absent_rows, options.out_path);
    return 1;
}
