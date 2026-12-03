/////////////////////////////////////////////////////////////////////////////
// Purpose:   `kwxgen audit-samples` — the sample-driven demand ledger
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#include "audit_samples.h"

#include "class_parser.h"
#include "constants_parser.h"
#include "dedupe.h"
#include "defs_parser.h"
#include "emitter.h"
#include "events_parser.h"
#include "file_writer.h"
#include "keys_parser.h"
#include "lang/lang_common.h"
#include "lang/lang_fortran.h"
#include "lang/lang_go.h"
#include "lang/lang_julia.h"
#include "lang/lang_luajit.h"
#include "lang/lang_rust.h"
#include "lang/lang_typescript.h"
#include "profile.h"
#include "sample_scan.h"
#include "wx_header_index.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <fstream>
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

namespace fs = std::filesystem;

namespace
{

    constexpr std::array<std::string_view, 6> ALL_LANGUAGES { "fortran", "go",   "julia",
                                                              "lua",     "rust", "typescript" };

    // Deepest model parent chain walked while resolving a receiver. Guards against a malformed
    // parent map containing a cycle.
    constexpr int MAX_CLASS_CHAIN_DEPTH = 64;

    constexpr std::string_view OWNER_C_SURFACE = "c-surface";
    constexpr std::string_view OWNER_MODEL = "model";
    constexpr std::string_view OWNER_EMITTER = "emitter";
    constexpr std::string_view OWNER_HOOK = "hook";
    constexpr std::string_view OWNER_UNCERTAIN = "uncertain";
    constexpr std::string_view OWNER_LANGUAGE_NATIVE = "language-native";
    constexpr std::string_view OWNER_NON_PORTABLE = "non-portable";

    // Lower rank wins when one symbol is reported more than once for the same sample. A concrete
    // missing export outranks a weaker classification.
    [[nodiscard]] int OwnerRank(std::string_view owner)
    {
        if (owner == OWNER_C_SURFACE)
        {
            return 0;
        }
        if (owner == OWNER_MODEL)
        {
            return 1;
        }
        if (owner == OWNER_EMITTER)
        {
            return 2;
        }
        if (owner == OWNER_HOOK)
        {
            return 3;
        }
        if (owner == OWNER_UNCERTAIN)
        {
            return 4;
        }
        if (owner == OWNER_LANGUAGE_NATIVE)
        {
            return 5;
        }
        return 6;
    }

    // -------------------------------------------------------------------------
    // Text helpers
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

    [[nodiscard]] int LineNumberAt(const std::vector<size_t>& line_starts, size_t position)
    {
        const std::vector<size_t>::const_iterator iter =
            std::upper_bound(line_starts.begin(), line_starts.end(), position);
        return static_cast<int>(std::distance(line_starts.begin(), iter));
    }

    [[nodiscard]] std::vector<size_t> BuildLineStarts(std::string_view text)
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

    [[nodiscard]] size_t SkipSpaces(std::string_view text, size_t position)
    {
        while (position < text.size() &&
               std::isspace(static_cast<unsigned char>(text[position])) != 0)
        {
            ++position;
        }
        return position;
    }

    // -------------------------------------------------------------------------
    // Model surface
    // -------------------------------------------------------------------------

    struct ModelSurface
    {
        std::unordered_set<std::string>
            class_names;  // classes plus every parent named in parent_map
        std::unordered_map<std::string, std::string> parent_of;
        std::unordered_map<std::string, std::vector<std::string>> mixins_of;
        std::unordered_map<std::string, std::vector<const FunctionDecl*>> methods_of;
        std::unordered_set<std::string> method_names;  // every class method and free function name
        std::unordered_set<std::string> constants;  // constant_name, event_name, key_name, values
        std::unordered_set<std::string> events;     // "EVT_BUTTON"
        std::unordered_set<std::string> keys;       // "K_BACK"
        std::unordered_set<std::string> wrapped_classes_by_method_presence;
    };

    [[nodiscard]] ModelSurface BuildModelSurface(const ParsedFFI& ffi)
    {
        ModelSurface surface;

        for (const auto& [child, parent]: ffi.parent_map)
        {
            surface.parent_of[child] = parent;
            surface.class_names.insert(child);
            if (!parent.empty())
            {
                surface.class_names.insert(parent);
            }
        }
        for (const auto& [name, mixins]: ffi.mixin_map)
        {
            surface.class_names.insert(name);
            surface.mixins_of[name] = mixins;
        }
        for (const ClassInfo& cls: ffi.classes)
        {
            surface.class_names.insert(cls.name);
            std::vector<const FunctionDecl*>& methods = surface.methods_of[cls.name];
            for (const FunctionDecl& function: cls.methods)
            {
                methods.push_back(&function);
                if (!function.method_name.empty())
                {
                    surface.method_names.insert(function.method_name);
                }
            }
            if (!cls.methods.empty())
            {
                surface.wrapped_classes_by_method_presence.insert(cls.name);
            }
        }
        for (const FunctionDecl& function: ffi.free_functions)
        {
            if (!function.method_name.empty())
            {
                surface.method_names.insert(function.method_name);
            }
        }
        for (const ConstantDecl& constant: ffi.constants)
        {
            surface.constants.insert(constant.constant_name);
            surface.constants.insert(constant.export_name);
            if (constant.constant_name.starts_with("wx"))
            {
                surface.constants.insert(constant.constant_name.substr(2));
            }
        }
        for (const EventDecl& event: ffi.events)
        {
            surface.events.insert(event.event_name);
            surface.constants.insert(event.event_name);
        }
        for (const KeyDecl& key: ffi.keys)
        {
            surface.keys.insert(key.key_name);
            surface.constants.insert(key.key_name);
        }
        for (const auto& [name, value]: ffi.constant_values)
        {
            surface.constants.insert(name);
        }

        return surface;
    }

    // True when the model declares `method_name` on class_name, on one of its model ancestors, or
    // on a mixin it consumes. A call through a receiver whose type is known resolves only against
    // this chain: another class exposing the same method name is not evidence that this receiver
    // has the member, which is why a wrapped wxULongLong::ToULong must not mask the
    // wxString::ToULong gap. Only a valid declaration counts, because an invalid one is never
    // emitted by any backend.
    [[nodiscard]] bool IsMethodOnModelChain(const ModelSurface& surface,
                                            const std::string& class_name,
                                            const std::string& method_name)
    {
        std::string current_class = class_name;
        for (int depth = 0; depth < MAX_CLASS_CHAIN_DEPTH; ++depth)
        {
            const std::unordered_map<std::string, std::vector<const FunctionDecl*>>::const_iterator
                own_methods = surface.methods_of.find(current_class);
            if (own_methods != surface.methods_of.end())
            {
                for (const FunctionDecl* const function: own_methods->second)
                {
                    if (function->method_name == method_name && IsValidFunction(*function))
                    {
                        return true;
                    }
                }
            }

            const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixins =
                surface.mixins_of.find(current_class);
            if (mixins != surface.mixins_of.end())
            {
                for (const std::string& mixin_name: mixins->second)
                {
                    const std::unordered_map<std::string,
                                             std::vector<const FunctionDecl*>>::const_iterator
                        mixin_methods = surface.methods_of.find(mixin_name);
                    if (mixin_methods == surface.methods_of.end())
                    {
                        continue;
                    }
                    for (const FunctionDecl* const function: mixin_methods->second)
                    {
                        if (function->method_name == method_name && IsValidFunction(*function))
                        {
                            return true;
                        }
                    }
                }
            }

            const std::unordered_map<std::string, std::string>::const_iterator parent =
                surface.parent_of.find(current_class);
            if (parent == surface.parent_of.end() || parent->second.empty() ||
                parent->second == current_class)
            {
                break;
            }
            current_class = parent->second;
        }
        return false;
    }

    // -------------------------------------------------------------------------
    // Per-language native method allowlist
    // -------------------------------------------------------------------------

    struct NativeRule
    {
        std::string_view language;
        std::string_view owner_class;  // "*" matches any class
        std::string_view method;
    };

    // A method that has a first-class equivalent in the target language and is handled by the
    // generated runtime contract (plan §3 `language-native`). Deliberately small: only string
    // operations on a known wxString receiver, where the language's own string type does the job.
    constexpr NativeRule NATIVE_METHODS[] = {
        // TypeScript: String.prototype
        { "typescript", "wxString", "Upper" },
        { "typescript", "wxString", "Lower" },
        { "typescript", "wxString", "Trim" },
        { "typescript", "wxString", "StartsWith" },
        { "typescript", "wxString", "EndsWith" },
        { "typescript", "wxString", "Mid" },
        { "typescript", "wxString", "Find" },
        { "typescript", "wxString", "Replace" },
        { "typescript", "wxString", "BeforeFirst" },
        { "typescript", "wxString", "AfterFirst" },
        { "typescript", "wxString", "IsEmpty" },
        { "typescript", "wxString", "IsNumber" },

        // Rust: str methods
        { "rust", "wxString", "Upper" },
        { "rust", "wxString", "Lower" },
        { "rust", "wxString", "Trim" },
        { "rust", "wxString", "StartsWith" },
        { "rust", "wxString", "EndsWith" },
        { "rust", "wxString", "Find" },
        { "rust", "wxString", "Replace" },
        { "rust", "wxString", "IsEmpty" },

        // Go: strings package
        { "go", "wxString", "Upper" },
        { "go", "wxString", "Lower" },
        { "go", "wxString", "Trim" },
        { "go", "wxString", "StartsWith" },
        { "go", "wxString", "EndsWith" },
        { "go", "wxString", "Find" },
        { "go", "wxString", "Replace" },
        { "go", "wxString", "IsEmpty" },

        // Julia: Base string functions
        { "julia", "wxString", "Upper" },
        { "julia", "wxString", "Lower" },
        { "julia", "wxString", "Trim" },
        { "julia", "wxString", "StartsWith" },
        { "julia", "wxString", "EndsWith" },
        { "julia", "wxString", "Find" },
        { "julia", "wxString", "Replace" },
        { "julia", "wxString", "IsEmpty" },

        // LuaJIT: string library
        { "lua", "wxString", "Upper" },
        { "lua", "wxString", "Lower" },
        { "lua", "wxString", "Trim" },
        { "lua", "wxString", "Find" },
        { "lua", "wxString", "Replace" },
        { "lua", "wxString", "IsEmpty" },

        // Fortran has no native string methods: every wxString member is a real gap there.

        // Formatting.  wxString::Format is a variadic template in C++ and cannot take an argument
        // list across the C ABI, so every language formats with its own facility (template
        // strings, fmt.Sprintf, format!, string interpolation, string.format, internal WRITE).
        // docs/expressiveness.md §8 is the decision record.
        { "typescript", "wxString", "Format" },
        { "rust", "wxString", "Format" },
        { "go", "wxString", "Format" },
        { "julia", "wxString", "Format" },
        { "lua", "wxString", "Format" },
        { "fortran", "wxString", "Format" },
    };

    [[nodiscard]] bool IsLanguageNative(const std::string& language, const std::string& owner_class,
                                        const std::string& method)
    {
        for (const NativeRule& rule: NATIVE_METHODS)
        {
            if (rule.language != language || rule.method != method)
            {
                continue;
            }
            if (rule.owner_class == "*" || rule.owner_class == owner_class)
            {
                return true;
            }
        }
        return false;
    }

    // Borrowed wx-object accessors (a return of `wxX*` or `const wxX&`) that the sample corpus
    // declares itself and that **no wx header** declares under any class.
    // `CollectSampleDeclarations` records such a name in `borrowed_wx_accessors` so a wrapping hole
    // is not hidden by a same-named sample helper (GetDockArt shadows wxAuiManager::GetDockArt).
    // The names below were read from the declaration; none is a wx member, so the call executes the
    // sample's own code and a port reimplements the accessor instead of calling a wrapper. The
    // declaration line is the evidence, and the list is deliberately explicit rather than inferred
    // from the return type: a name that later becomes real wx demand must be removed here and
    // wrapped.
    [[nodiscard]] bool IsSampleLocalBorrowedAccessor(const std::string& method)
    {
        static const std::unordered_map<std::string, std::string_view> SAMPLE_LOCAL = {
            // `MyFrame::GetDockArt()` in aui/auidemo.cpp:1153 returns m_mgr.GetArtProvider();
            // wxAuiManager declares GetArtProvider, not GetDockArt.
            { "GetDockArt", "aui/auidemo.cpp:1153" },
            // `MyApp::GetDialer()` in dialup/nettest.cpp:61 (returns wxDialUpManager*).
            { "GetDialer", "dialup/nettest.cpp:61" },
            // `FontCanvas::GetTextFont()` at font/font.cpp:145 and the FontWindow forwarding
            // accessor at :172 (return const wxFont&).
            { "GetTextFont", "font/font.cpp:145" },
            // `MyApp::GetBackgroundBitmap()` in dragimag/dragimag.h:54 (returns const wxBitmap&).
            { "GetBackgroundBitmap", "dragimag/dragimag.h:54" },
            // `MyCanvas::GetDisplayList()` in dragimag/dragimag.h:94 (returns wxList&).
            { "GetDisplayList", "dragimag/dragimag.h:94" },
            // `ExecFrame::GetLogListBox()` in exec/exec.cpp:138 (returns wxListBox*).
            { "GetLogListBox", "exec/exec.cpp:138" },
            // `MyPanel::GetCal()` in calendar/calendar.cpp:91 (returns wxCalendarCtrlBase*).
            { "GetCal", "calendar/calendar.cpp:91" },
            // `MyCanvas::GetPngBitmap()` in image/canvas.h:25 (returns const wxBitmap&).
            { "GetPngBitmap", "image/canvas.h:25" },
            // `MyApp::GetTestFont()` in printing/printing.h:26 (returns wxFont&).
            { "GetTestFont", "printing/printing.h:26" },
            // `MyApp::GetPrinting()` in richtext/richtext.cpp:215 (returns wxRichTextPrinting*).
            { "GetPrinting", "richtext/richtext.cpp:215" },
            // `MyTreeItemData::GetDesc()` in treectrl/treetest.h:47 (returns const wxString&).
            { "GetDesc", "treectrl/treetest.h:47" },
            // `MyWizard::GetFirstPage()` in wizard/wizard.cpp:101 (returns wxWizardPage*);
            // wxWizard declares no GetFirstPage in wx 3.3.
            { "GetFirstPage", "wizard/wizard.cpp:101" },
            // `MyApp::CreateChildFrame()` in docview/docview.h:54 (returns wxFrame*).
            { "CreateChildFrame", "docview/docview.h:54" },
            // `MyApp::GetMainWindowEditMenu()` in docview/docview.h:60 (returns wxMenu*).
            { "GetMainWindowEditMenu", "docview/docview.h:60" },
            // `MyFrame::GetAdvancedHtmlHelpController()` in help/demo.cpp:110.
            { "GetAdvancedHtmlHelpController", "help/demo.cpp:110" },
            // `MyFrame::GetMSHtmlHelpController()` in help/demo.cpp:113.
            { "GetMSHtmlHelpController", "help/demo.cpp:113" },
            // `MyFrame::GetBestHelpController()` in help/demo.cpp:116.
            { "GetBestHelpController", "help/demo.cpp:116" },
            // `Node::Key()` in regtest/regtest.cpp:137 (returns wxRegKey&). wxUIAction::Key takes
            // (int,int,bool) and is unrelated; no sample calls it.
            { "Key", "regtest/regtest.cpp:137" },
            // `MyRichTextCtrl::FindTable()` in richtext/richtext.cpp:185; wxRichTextCtrl and
            // wxRichTextBuffer declare no FindTable in wx 3.3.
            { "FindTable", "richtext/richtext.cpp:185" },
            // `wxCodeReaderCallback::GetConstructorString()` in xti/codereadercallback.cpp:128;
            // it is a helper of the extended-RTTI sample, not a wx header member.
            { "GetConstructorString", "xti/codereadercallback.cpp:128" },
        };
        return SAMPLE_LOCAL.contains(method);
    }

    // A C++-only construct a sample names through a macro. Tagging these `non-portable` keeps the
    // ledger honest: they are not missing exports, they cannot cross a C boundary at all.
    [[nodiscard]] bool IsNonPortableMacro(std::string_view token)
    {
        static constexpr std::string_view PREFIXES[] = {
            "wxUSE_",         "wxDECLARE_",   "wxBEGIN_",
            "wxEND_",         "wxIMPLEMENT_", "wxDEFINE_",
            "wxHAS_",         "wxOVERRIDE",   "wxDEPRECATED",
            "wxCOMPILE_TIME", "wxCHECK",      "wxASSERT",
            "wxFAIL",         "wxLog",        "wxDELETE",
            "wxICON",         "wxBITMAP",     "wxCURSOR",
            "wxACCEL",        "wxCLASSINFO",  "wxDYNAMIC_CAST",
            "wxStaticCast",   "wxConstCast",  "wxDynamicCast",
            "wxTRACE",        "WX_"
        };
        if (token == "wxT" || token == "wxS" || token == "wxPrintf" || token == "wxWidgets")
        {
            return true;
        }
        for (const std::string_view prefix: PREFIXES)
        {
            if (token.starts_with(prefix))
            {
                return true;
            }
        }
        return false;
    }

    // Non-wx interfaces the samples reach through an unknown receiver: COM/ActiveX (including
    // the MSAA accessibility methods) and the C++ standard library's containers and exception
    // type. Plan section 3 classifies these `non-portable`, never a wx gap.
    [[nodiscard]] bool IsVettedNonWxMethod(std::string_view method, std::string_view& note)
    {
        if (method == "QueryInterface")
        {
            note = "COM interface method (IUnknown::QueryInterface)";
            return true;
        }
        if (method == "LoadInHelper")
        {
            // webview/cef_process_helper.cpp:53 calls CefScopedLibraryLoader::LoadInHelper.
            // CEF is a platform integration library, not part of wxWidgets.
            note = "CEF library loader, not a wxWidgets symbol";
            return true;
        }
        if (method.starts_with("get_acc") || method.starts_with("put_acc") ||
            method.starts_with("get_") || method.starts_with("put_"))
        {
            note = "COM/ActiveX accessor";
            return true;
        }
        static constexpr std::string_view STL_METHODS[] = {
            "pop_back", "pop_front", "push_front", "emplace_front", "shrink_to_fit", "capacity",
            "reserve", "what", "release", "get_allocator",
            // typetest/typetest.cpp:155 calls std::ofstream::close (lower case); wxFile uses
            // the capitalised Close(), which is exported.
            "close"
        };
        for (const std::string_view stl_method: STL_METHODS)
        {
            if (method == stl_method)
            {
                note = "C++ standard-library member";
                return true;
            }
        }
        return false;
    }

    // -------------------------------------------------------------------------
    // Sample sources
    // -------------------------------------------------------------------------

    struct SampleFile
    {
        std::string sample;
        fs::path path;
    };

    [[nodiscard]] bool IsSampleSource(const fs::path& path)
    {
        const std::string extension = path.extension().string();
        return extension == ".cpp" || extension == ".c" || extension == ".h" || extension == ".hpp";
    }

    [[nodiscard]] std::vector<SampleFile> CollectSampleFiles(const std::vector<std::string>& roots,
                                                             const std::string& only_sample)
    {
        std::vector<SampleFile> files;
        for (const std::string& root_text: roots)
        {
            const fs::path root(root_text);
            std::error_code walk_error;
            if (!fs::is_directory(root, walk_error))
            {
                std::println(stderr, "  Warning: sample directory '{}' does not exist", root_text);
                continue;
            }
            for (const fs::directory_entry& entry: fs::recursive_directory_iterator(
                     root, fs::directory_options::skip_permission_denied, walk_error))
            {
                if (walk_error)
                {
                    break;
                }
                if (!entry.is_regular_file() || !IsSampleSource(entry.path()))
                {
                    continue;
                }
                // The sample name is the immediate parent directory, which is how the Phase 0
                // baseline counted 98 sample directories (nested directories such as
                // `bitmaps` are their own sample).
                fs::path parent = entry.path().parent_path();
                std::string sample = parent.filename().string();
                if (parent == root)
                {
                    sample = root.filename().string();
                }
                if (!only_sample.empty() && sample != only_sample)
                {
                    continue;
                }
                files.push_back(SampleFile { .sample = sample, .path = entry.path() });
            }
        }

        std::ranges::sort(files,
                          [](const SampleFile& left, const SampleFile& right)
                          {
                              if (left.sample != right.sample)
                              {
                                  return left.sample < right.sample;
                              }
                              return left.path.generic_string() < right.path.generic_string();
                          });
        return files;
    }

    // -------------------------------------------------------------------------
    // Sample declarations
    // -------------------------------------------------------------------------

    // Names the sample corpus itself declares. A member of a class the corpus declares is
    // demand on the port, not on the library: `wxArtBrowserDialog` and `wxMediaPlayerFrame`
    // are sample-local types even though they carry the `wx` prefix, and
    // `GetSelectedBitmapSize` or `setFailed` are their members. Without this index the scanner
    // reads such a call through an unknown receiver as untyped wx demand and reports it as
    // `uncertain` (plan section 4.1: attribute by evidence, never by guesswork).
    struct SampleDeclarations
    {
        std::unordered_set<std::string> classes;
        std::unordered_set<std::string> functions;
        // Names whose declaration returns a wx object by pointer or reference. They are sample
        // declarations, but the name is the wx accessor they shadow, so the classifier must not
        // use them to suppress a row (see ReturnsWxBorrowedObject).
        std::unordered_set<std::string> borrowed_wx_accessors;
    };

    [[nodiscard]] bool IsIdentifierStart(char character)
    {
        return std::isalpha(static_cast<unsigned char>(character)) != 0 || character == '_';
    }

    // Reads one identifier at `position`; sets `end_position` past its last character.
    [[nodiscard]] std::string_view ReadIdentifier(std::string_view text, size_t position,
                                                  size_t& end_position)
    {
        size_t end = position;
        while (end < text.size() && IsWordChar(text[end]))
        {
            ++end;
        }
        end_position = end;
        return text.substr(position, end - position);
    }

    [[nodiscard]] size_t FindMatchingBrace(std::string_view text, size_t open_position)
    {
        int depth = 0;
        for (size_t position = open_position; position < text.size(); ++position)
        {
            if (text[position] == '{')
            {
                ++depth;
            }
            else if (text[position] == '}')
            {
                --depth;
                if (depth == 0)
                {
                    return position;
                }
            }
        }
        return std::string_view::npos;
    }

    [[nodiscard]] size_t FindMatchingParenthesis(std::string_view text, size_t open_position)
    {
        int depth = 0;
        for (size_t position = open_position; position < text.size(); ++position)
        {
            if (text[position] == '(')
            {
                ++depth;
            }
            else if (text[position] == ')')
            {
                --depth;
                if (depth == 0)
                {
                    return position;
                }
            }
        }
        return std::string_view::npos;
    }

    // Tokens that decorate a declaration before the name: the wx DLL import/export macros
    // (`class WXDLLIMPEXP_CORE wxArtBrowserDialog`), compiler attributes, and the class
    // `final` specifier.
    [[nodiscard]] bool IsDeclarationDecoration(std::string_view token)
    {
        return token.starts_with("WXDLL") || token.starts_with("WXEXPORT") ||
               token.starts_with("wxDL") || token.starts_with("WX_DECLARE") ||
               token == "__declspec" || token == "__attribute__" || token == "alignas" ||
               token == "final";
    }

    [[nodiscard]] size_t SkipDeclarationDecorations(std::string_view text, size_t position)
    {
        while (true)
        {
            position = SkipSpaces(text, position);
            if (position >= text.size() || !IsIdentifierStart(text[position]))
            {
                return position;
            }
            size_t token_end = position;
            const std::string_view token = ReadIdentifier(text, position, token_end);
            if (!IsDeclarationDecoration(token))
            {
                return position;
            }
            position = SkipSpaces(text, token_end);
            if ((token == "__declspec" || token == "__attribute__" || token == "alignas") &&
                position < text.size() && text[position] == '(')
            {
                const size_t closing = FindMatchingParenthesis(text, position);
                if (closing == std::string_view::npos)
                {
                    return position;
                }
                position = closing + 1;
            }
        }
    }

    // One `class`/`struct`/`union`/`enum` declaration whose keyword ends at `keyword_end`.
    // The name is recorded only when the corpus defines the type (a `{ ... }` body): a
    // forward declaration (`class WXDLLIMPEXP_FWD_CORE wxListCtrl;`) must not make a wx class
    // look sample-local, which would hide a real demand row.
    void CollectClassDefinition(std::string_view text, size_t keyword_end, bool is_enum,
                                SampleDeclarations& declarations,
                                std::vector<std::pair<size_t, size_t>>& bodies)
    {
        size_t scan = SkipSpaces(text, keyword_end);
        if (is_enum && scan < text.size() && IsIdentifierStart(text[scan]))
        {
            size_t token_end = scan;
            const std::string_view token = ReadIdentifier(text, scan, token_end);
            if (token == "class" || token == "struct")
            {
                scan = SkipSpaces(text, token_end);
            }
        }
        scan = SkipDeclarationDecorations(text, scan);
        if (scan >= text.size() || !IsIdentifierStart(text[scan]))
        {
            return;  // anonymous, or a keyword with no name
        }
        size_t name_end = scan;
        const std::string_view name = ReadIdentifier(text, scan, name_end);

        size_t probe = name_end;
        int parenthesis_depth = 0;
        size_t body_open = std::string_view::npos;
        while (probe < text.size())
        {
            const char character = text[probe];
            if (character == '(')
            {
                ++parenthesis_depth;
            }
            else if (character == ')')
            {
                if (parenthesis_depth == 0)
                {
                    return;  // an unmatched `)` means we are inside a function signature
                }
                --parenthesis_depth;
            }
            else if (parenthesis_depth == 0)
            {
                if (character == '{')
                {
                    body_open = probe;
                    break;
                }
                if (character == ';' || character == '=')
                {
                    return;  // a forward declaration, a variable, or an initializer
                }
            }
            ++probe;
        }
        if (body_open == std::string_view::npos)
        {
            return;
        }
        const size_t body_close = FindMatchingBrace(text, body_open);
        if (body_close == std::string_view::npos)
        {
            return;
        }
        declarations.classes.insert(std::string(name));
        bodies.emplace_back(body_open + 1, body_close);
    }

    // The identifier immediately before `end`, skipping trailing non-word characters.
    [[nodiscard]] std::string_view LastIdentifierBefore(std::string_view text, size_t begin,
                                                        size_t end)
    {
        size_t identifier_end = end;
        while (identifier_end > begin && !IsWordChar(text[identifier_end - 1]))
        {
            --identifier_end;
        }
        size_t identifier_begin = identifier_end;
        while (identifier_begin > begin && IsWordChar(text[identifier_begin - 1]))
        {
            --identifier_begin;
        }
        return text.substr(identifier_begin, identifier_end - identifier_begin);
    }

    // `typedef struct {...} Y;` and `typedef enum {...} Color;` (with or without a tag name).
    // Only a typedef of a class-like type names a sample-local type; an alias such as
    // `typedef wxDialog MyDialog;` aliases a wx class and must not hide its demand.
    void CollectTypedef(std::string_view text, size_t typedef_end, SampleDeclarations& declarations,
                        std::vector<std::pair<size_t, size_t>>& bodies)
    {
        const size_t scan = SkipSpaces(text, typedef_end);
        if (scan >= text.size() || !IsIdentifierStart(text[scan]))
        {
            return;
        }
        size_t keyword_end = scan;
        const std::string_view keyword = ReadIdentifier(text, scan, keyword_end);
        const bool is_enum = keyword == "enum";
        if (keyword != "struct" && keyword != "union" && keyword != "enum" && keyword != "class")
        {
            return;
        }

        int brace_depth = 0;
        int parenthesis_depth = 0;
        size_t statement_end = std::string_view::npos;
        for (size_t position = keyword_end; position < text.size(); ++position)
        {
            const char character = text[position];
            if (character == '{')
            {
                ++brace_depth;
            }
            else if (character == '}')
            {
                if (brace_depth > 0)
                {
                    --brace_depth;
                }
            }
            else if (character == '(')
            {
                ++parenthesis_depth;
            }
            else if (character == ')')
            {
                if (parenthesis_depth > 0)
                {
                    --parenthesis_depth;
                }
            }
            else if (character == ';' && brace_depth == 0 && parenthesis_depth == 0)
            {
                statement_end = position;
                break;
            }
        }
        if (statement_end == std::string_view::npos)
        {
            return;
        }

        size_t cursor = SkipSpaces(text, keyword_end);
        if (is_enum && cursor < text.size() && IsIdentifierStart(text[cursor]))
        {
            size_t token_end = cursor;
            const std::string_view token = ReadIdentifier(text, cursor, token_end);
            if (token == "class" || token == "struct")
            {
                cursor = SkipSpaces(text, token_end);
            }
        }
        cursor = SkipDeclarationDecorations(text, cursor);

        const size_t body_open = text.find('{', cursor);
        const size_t body_close =
            (body_open != std::string_view::npos && body_open < statement_end) ?
                FindMatchingBrace(text, body_open) :
                std::string_view::npos;
        if (body_close != std::string_view::npos && body_close < statement_end)
        {
            if (cursor < body_open && IsIdentifierStart(text[cursor]))
            {
                size_t tag_end = cursor;
                const std::string_view tag_name = ReadIdentifier(text, cursor, tag_end);
                if (tag_end <= body_open)
                {
                    declarations.classes.insert(std::string(tag_name));
                }
            }
            bodies.emplace_back(body_open + 1, body_close);
            const std::string_view alias =
                LastIdentifierBefore(text, body_close + 1, statement_end);
            if (!alias.empty())
            {
                declarations.classes.insert(std::string(alias));
            }
            return;
        }

        // No body: `typedef struct Foo Bar;` names the alias only. The tag is a forward
        // declaration, which does not make it sample-local.
        const std::string_view alias = LastIdentifierBefore(text, keyword_end, statement_end);
        if (!alias.empty() && alias != "const")
        {
            declarations.classes.insert(std::string(alias));
        }
    }

    [[nodiscard]] bool IsNonFunctionWord(std::string_view word)
    {
        static constexpr std::string_view WORDS[] = {
            "if",       "for",           "while",   "switch",   "return", "sizeof",
            "decltype", "static_assert", "catch",   "new",      "delete", "throw",
            "noexcept", "typeid",        "alignof", "operator", "do",     "else"
        };
        for (const std::string_view candidate: WORDS)
        {
            if (word == candidate)
            {
                return true;
            }
        }
        return false;
    }

    // A preprocessor macro spelled in upper case, optionally behind the `wx` prefix
    // (`wxDECLARE_EVENT_TABLE`). Such a token names a macro, never a function.
    [[nodiscard]] bool IsMacroLikeName(std::string_view name)
    {
        const std::string_view rest = name.starts_with("wx") ? name.substr(2) : name;
        if (rest.empty())
        {
            return false;
        }
        bool has_upper = false;
        for (const char character: rest)
        {
            if (std::islower(static_cast<unsigned char>(character)) != 0)
            {
                return false;
            }
            if (std::isupper(static_cast<unsigned char>(character)) != 0)
            {
                has_upper = true;
            }
        }
        return has_upper;
    }

    // True when the declaration immediately before `name_position` returns a wx class by
    // pointer or reference (`wxAuiDockArt* GetDockArt()`, `const wxFont& GetTextFont()`). Such
    // a declaration is a borrowed view into wx state, and its name is the wx accessor it
    // shadows, so it is not evidence that the name is the port's own helper. The names the plan
    // records as real wx demand reached through an untyped receiver (GetDockArt,
    // GetBackgroundBitmap, GetItem, GetLast, ...) stay rows this way.
    [[nodiscard]] bool ReturnsWxBorrowedObject(std::string_view text, size_t range_begin,
                                               size_t name_position,
                                               const WxHeaderIndex& header_index)
    {
        size_t declaration_begin = name_position;
        while (declaration_begin > range_begin)
        {
            const char character = text[declaration_begin - 1];
            if (character == ';' || character == '{' || character == '}')
            {
                break;
            }
            --declaration_begin;
        }
        size_t declaration_end = name_position;
        while (declaration_end > declaration_begin &&
               std::isspace(static_cast<unsigned char>(text[declaration_end - 1])) != 0)
        {
            --declaration_end;
        }
        if (declaration_end == declaration_begin ||
            (text[declaration_end - 1] != '*' && text[declaration_end - 1] != '&'))
        {
            return false;
        }
        for (size_t position = declaration_begin; position < declaration_end;)
        {
            if (!IsIdentifierStart(text[position]))
            {
                ++position;
                continue;
            }
            size_t word_end = position;
            const std::string_view word = ReadIdentifier(text, position, word_end);
            if (header_index.classes.contains(std::string(word)))
            {
                return true;
            }
            position = word_end;
        }
        return false;
    }

    // Identifiers at declaration position (brace depth zero within the range) immediately
    // followed by `(`. For a class body that is the member-declaration list; for the whole
    // file it is the file-scope function declarations. A call inside an inline body sits at a
    // positive depth, so it is not mistaken for a declaration.
    void CollectDeclaredFunctions(std::string_view text, size_t range_begin, size_t range_end,
                                  const WxHeaderIndex& header_index,
                                  SampleDeclarations& declarations)
    {
        int depth = 0;
        for (size_t position = range_begin; position < range_end; ++position)
        {
            const char character = text[position];
            if (character == '{')
            {
                ++depth;
                continue;
            }
            if (character == '}')
            {
                if (depth > 0)
                {
                    --depth;
                }
                continue;
            }
            if (depth != 0 || !IsIdentifierStart(character))
            {
                continue;
            }
            if (position > range_begin && IsWordChar(text[position - 1]))
            {
                continue;
            }
            size_t word_end = position;
            const std::string_view word = ReadIdentifier(text, position, word_end);
            const size_t after = SkipSpaces(text, word_end);
            if (after >= range_end || text[after] != '(')
            {
                continue;
            }
            if (IsNonFunctionWord(word) || IsMacroLikeName(word))
            {
                continue;
            }
            size_t before = position;
            while (before > range_begin &&
                   std::isspace(static_cast<unsigned char>(text[before - 1])) != 0)
            {
                --before;
            }
            if (before > range_begin)
            {
                const char previous = text[before - 1];
                if (previous == '.' || previous == '>' || previous == '~')
                {
                    continue;
                }
                if (previous == ':' && before >= range_begin + 2 && text[before - 2] == ':')
                {
                    continue;
                }
            }
            declarations.functions.insert(std::string(word));
            if (ReturnsWxBorrowedObject(text, range_begin, position, header_index))
            {
                declarations.borrowed_wx_accessors.insert(std::string(word));
            }
            position = word_end - 1;
        }
    }

    [[nodiscard]] SampleDeclarations CollectSampleDeclarations(const std::vector<SampleFile>& files,
                                                               const WxHeaderIndex& header_index)
    {
        SampleDeclarations declarations;
        std::vector<std::pair<size_t, size_t>> bodies;
        for (const SampleFile& file: files)
        {
            const std::ifstream input(file.path, std::ios::binary);
            if (!input.is_open())
            {
                continue;
            }
            std::ostringstream buffer;
            buffer << input.rdbuf();
            const std::string text = kwxgen::sample_scan::StripComments(
                kwxgen::sample_scan::StripDisabledBlocks(buffer.str()));
            const std::string_view view(text);

            bodies.clear();
            for (size_t position = 0; position + 3 < view.size(); ++position)
            {
                if (!IsIdentifierStart(view[position]))
                {
                    continue;
                }
                if (position > 0 && IsWordChar(view[position - 1]))
                {
                    continue;
                }
                size_t word_end = position;
                const std::string_view word = ReadIdentifier(view, position, word_end);
                if (word == "typedef")
                {
                    CollectTypedef(view, word_end, declarations, bodies);
                }
                else if (word == "class" || word == "struct" || word == "union" || word == "enum")
                {
                    CollectClassDefinition(view, word_end, word == "enum", declarations, bodies);
                }
                else if (word.starts_with("WX_PG_DECLARE_"))
                {
                    // wxPropertyGrid's property-class macros declare a class from their first
                    // argument, so `WX_PG_DECLARE_ARRAYSTRING_PROPERTY_WITH_VALIDATOR_WITH_DECL
                    // (wxDirsProperty, ...)` (propgrid/sampleprops.h:101) never reaches
                    // CollectClassDefinition. Recording the class makes its member calls
                    // (`wxDirsProperty::OnCustomStringEdit`, sampleprops.cpp:282) sample-local
                    // instead of a receiver known only to the scanner.
                    const size_t paren = SkipSpaces(view, word_end);
                    if (paren < view.size() && view[paren] == '(')
                    {
                        const size_t argument = SkipSpaces(view, paren + 1);
                        if (argument < view.size() && IsIdentifierStart(view[argument]))
                        {
                            size_t argument_end = argument;
                            const std::string_view class_name =
                                ReadIdentifier(view, argument, argument_end);
                            declarations.classes.insert(std::string(class_name));
                        }
                    }
                }
                else
                {
                    continue;
                }
                position = word_end - 1;
            }

            CollectDeclaredFunctions(view, 0, view.size(), header_index, declarations);
            for (const auto& [body_begin, body_end]: bodies)
            {
                CollectDeclaredFunctions(view, body_begin, body_end, header_index, declarations);
            }
        }
        return declarations;
    }

    // One variable declaration: `wxButton* ok = ...`, a parameter `wxCommandEvent& event`, or
    // a member.  `block_start` is the innermost enclosing `{` (0 outside every brace), so a
    // declaration's visibility to a call site can be checked.  The file-wide last-wins map is
    // kept alongside it: it is the pre-existing attribution and is the fallback when the
    // function-local declaration does not resolve the member, so this correction can never
    // turn a previously resolved call into a new row.
    struct ReceiverDecl
    {
        size_t position;
        size_t block_start;
        std::string name;
        std::string type;
    };

    struct ReceiverTypes
    {
        std::vector<ReceiverDecl> declarations;
        std::unordered_map<std::string, std::string> last_in_file;
    };

    [[nodiscard]] ReceiverTypes CollectReceiverTypes(const std::string& text,
                                                     const WxHeaderIndex& header_index)
    {
        ReceiverTypes types;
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
                position = end;
                continue;
            }
            const std::string type = text.substr(position, end - position);
            const bool is_class = header_index.classes.contains(type) || type.ends_with("Base");
            if (!is_class)
            {
                position = end;
                continue;
            }

            size_t scan = SkipSpaces(text, end);
            while (scan < text.size() && (text[scan] == '*' || text[scan] == '&'))
            {
                ++scan;
                scan = SkipSpaces(text, scan);
            }
            if (scan >= text.size() ||
                !(std::isalpha(static_cast<unsigned char>(text[scan])) != 0 || text[scan] == '_'))
            {
                position = end;
                continue;
            }
            size_t name_end = scan;
            while (name_end < text.size() && IsWordChar(text[name_end]))
            {
                ++name_end;
            }
            const std::string name = text.substr(scan, name_end - scan);
            const size_t after_name = SkipSpaces(text, name_end);
            const bool looks_like_function = after_name < text.size() && text[after_name] == '(' &&
                                             text.substr(scan, name_end - scan) != type;
            if (!looks_like_function && name != "std")
            {
                types.declarations.push_back(
                    ReceiverDecl { .position = position,
                                   .block_start = blocks.empty() ? 0 : blocks.back(),
                                   .name = name,
                                   .type = type });
                types.last_in_file[name] = type;
            }
            position = name_end;
        }
        std::ranges::stable_sort(types.declarations, {}, &ReceiverDecl::position);
        return types;
    }

    // The type a call site should use for `name`: the nearest preceding declaration that is
    // local to the call (in the same brace block, or a parameter of the function whose body is
    // that block).  A file-wide last-wins map picked a reused name from an unrelated function
    // or a later function: `wxColour col` used after a `wxDataViewColumn* col`, and a
    // `wxKeyEvent& event` parameter after a `wxDataViewEvent& event` handler.
    [[nodiscard]] std::string LocalReceiverTypeAt(const std::vector<ReceiverDecl>& declarations,
                                                  const std::string& name, size_t call_position,
                                                  size_t call_block, size_t signature_separator)
    {
        std::string type;
        for (const ReceiverDecl& declaration: declarations)
        {
            if (declaration.position >= call_position)
            {
                break;
            }
            if (declaration.name != name)
            {
                continue;
            }
            const bool same_block = declaration.block_start == call_block;
            const bool parameter = declaration.block_start == 0 &&
                                   declaration.position > signature_separator &&
                                   declaration.position < call_block;
            if (same_block || parameter)
            {
                type = declaration.type;
            }
        }
        return type;
    }

    // -------------------------------------------------------------------------
    // Occurrences
    // -------------------------------------------------------------------------

    struct Occurrence
    {
        std::string kind;  // class | method | constant | event | key
        std::string symbol;
        std::string receiver_class;           // function-local type, empty when unknown
        std::string fallback_receiver_class;  // pre-existing file-wide last-wins type
        std::string location;                 // file:line
        bool static_call = false;             // method reached through `wxClass::Member(`
    };

    // Names the sample source declares itself: an object-like `#define` or a value inside one
    // of its own `enum` blocks. Such a name is demand on the *port* (it declares the same
    // value), never on the library, so it must not become a ledger row.
    [[nodiscard]] std::unordered_set<std::string> CollectLocalDefinitions(const std::string& text)
    {
        std::unordered_set<std::string> names;
        size_t position = text.find("#define");
        while (position != std::string::npos)
        {
            size_t scan = position + 7;
            while (scan < text.size() && (text[scan] == ' ' || text[scan] == '\t'))
            {
                ++scan;
            }
            const size_t begin = scan;
            while (scan < text.size() &&
                   (std::isalnum(static_cast<unsigned char>(text[scan])) != 0 || text[scan] == '_'))
            {
                ++scan;
            }
            if (scan > begin)
            {
                names.insert(text.substr(begin, scan - begin));
            }
            position = text.find("#define", scan);
        }

        position = text.find("enum");
        while (position != std::string::npos)
        {
            const size_t brace = text.find('{', position);
            const size_t semicolon = text.find(';', position);
            if (brace == std::string::npos || (semicolon != std::string::npos && semicolon < brace))
            {
                position = text.find("enum", position + 4);
                continue;
            }
            const size_t close = text.find('}', brace);
            if (close == std::string::npos)
            {
                break;
            }
            const std::string body = text.substr(brace + 1, close - brace - 1);
            int depth = 0;
            size_t item_begin = 0;
            for (size_t scan = 0; scan <= body.size(); ++scan)
            {
                const char character = scan < body.size() ? body[scan] : ',';
                if (character == '(' || character == '<')
                {
                    ++depth;
                }
                else if ((character == ')' || character == '>') && depth > 0)
                {
                    --depth;
                }
                else if (character == ',' && depth == 0)
                {
                    size_t name_begin = item_begin;
                    while (name_begin < scan &&
                           (body[name_begin] == ' ' || body[name_begin] == '\t' ||
                            body[name_begin] == '\n' || body[name_begin] == '\r'))
                    {
                        ++name_begin;
                    }
                    size_t name_end = name_begin;
                    while (name_end < scan &&
                           (std::isalnum(static_cast<unsigned char>(body[name_end])) != 0 ||
                            body[name_end] == '_'))
                    {
                        ++name_end;
                    }
                    if (name_end > name_begin)
                    {
                        names.insert(body.substr(name_begin, name_end - name_begin));
                    }
                    item_begin = scan + 1;
                }
            }
            position = text.find("enum", close);
        }
        return names;
    }

    struct OccurrenceSet
    {
        // Deduplicate by (kind, symbol, receiver_class, call form) so one file cannot inflate the
        // ledger while `wxFoo::Bar()` and `obj.Bar()` stay distinguishable.
        std::map<std::tuple<std::string, std::string, std::string, bool>, Occurrence> items;

        void Add(const Occurrence& occurrence)
        {
            const std::tuple<std::string, std::string, std::string, bool> key {
                occurrence.kind, occurrence.symbol, occurrence.receiver_class,
                occurrence.static_call
            };
            if (!items.contains(key))
            {
                items.emplace(key, occurrence);
            }
        }
    };

    [[nodiscard]] std::string ReceiverNameBefore(const std::string& text, size_t operator_position)
    {
        size_t scan = operator_position;
        while (scan > 0 && std::isspace(static_cast<unsigned char>(text[scan - 1])) != 0)
        {
            --scan;
        }
        size_t end = scan;
        while (scan > 0 && IsWordChar(text[scan - 1]))
        {
            --scan;
        }
        return text.substr(scan, end - scan);
    }

    static void ScanMethodCalls(const std::string& text, const std::vector<size_t>& line_starts,
                                const ReceiverTypes& receiver_types, const std::string& file_label,
                                OccurrenceSet& occurrences)
    {
        static const std::unordered_set<std::string> BUILTIN = {
            "size",         "length", "c_str",     "data",    "begin",     "end",
            "first",        "second", "push_back", "empty",   "clear",     "append",
            "substr",       "find",   "insert",    "erase",   "at",        "front",
            "back",         "swap",   "resize",    "get",     "set",       "ToString",
            "Format",       "Printf", "reset",     "cbegin",  "cend",      "emplace",
            "emplace_back", "count",  "contains",  "replace", "to_string", "operator"
        };

        // Brace blocks, each with the last statement boundary before its `{`.  A parameter
        // declaration sits between that boundary and the body brace, so it is local to the
        // body even though it is not lexically inside it.
        std::vector<std::pair<size_t, size_t>> blocks;
        size_t last_separator = 0;

        for (size_t position = 0; position + 1 < text.size(); ++position)
        {
            if (text[position] == '{')
            {
                blocks.emplace_back(position, last_separator);
                last_separator = position;
                continue;
            }
            if (text[position] == '}')
            {
                if (!blocks.empty())
                {
                    blocks.pop_back();
                }
                last_separator = position;
                continue;
            }
            if (text[position] == ';')
            {
                last_separator = position;
                continue;
            }

            const bool arrow = text[position] == '-' && text[position + 1] == '>';
            const bool dot = text[position] == '.';
            if (!arrow && !dot)
            {
                continue;
            }
            if (dot && position > 0 &&
                (std::isdigit(static_cast<unsigned char>(text[position - 1])) != 0 ||
                 text[position - 1] == '.'))
            {
                continue;
            }
            if (position > 0 && !(IsWordChar(text[position - 1]) || text[position - 1] == ')' ||
                                  text[position - 1] == ']'))
            {
                continue;
            }

            size_t scan = SkipSpaces(text, position + (arrow ? 2 : 1));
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
            const std::string method = text.substr(scan, name_end - scan);
            const size_t after_name = SkipSpaces(text, name_end);
            if (after_name >= text.size() || text[after_name] != '(')
            {
                continue;
            }
            if (method == "operator")
            {
                continue;
            }

            std::string receiver_class;
            std::string fallback_receiver_class;
            const std::string receiver = ReceiverNameBefore(text, position);
            if (!receiver.empty() && receiver != "this")
            {
                const size_t call_block = blocks.empty() ? 0 : blocks.back().first;
                const size_t signature_separator = blocks.empty() ? 0 : blocks.back().second;
                receiver_class = LocalReceiverTypeAt(receiver_types.declarations, receiver,
                                                     position, call_block, signature_separator);
                const std::unordered_map<std::string, std::string>::const_iterator found =
                    receiver_types.last_in_file.find(receiver);
                if (found != receiver_types.last_in_file.end())
                {
                    fallback_receiver_class = found->second;
                }
            }

            if (BUILTIN.contains(method))
            {
                continue;
            }

            Occurrence occurrence;
            occurrence.kind = "method";
            occurrence.symbol = method;
            occurrence.receiver_class = receiver_class;
            occurrence.fallback_receiver_class = fallback_receiver_class;
            occurrence.location =
                file_label + ":" + std::to_string(LineNumberAt(line_starts, position));
            occurrences.Add(occurrence);
        }
    }

    // `wxClass::Member(` — a static call or a constructor.
    static void ScanStaticCalls(const std::string& text, const std::vector<size_t>& line_starts,
                                const std::string& file_label, OccurrenceSet& occurrences)
    {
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
            const size_t after_name = SkipSpaces(text, name_end);
            if (after_name >= text.size() || text[after_name] != '(')
            {
                continue;
            }
            Occurrence occurrence;
            occurrence.kind = "method";
            occurrence.symbol = member;
            occurrence.receiver_class = class_name;
            occurrence.static_call = true;
            occurrence.location = "static call at " + file_label + ":" +
                                  std::to_string(LineNumberAt(line_starts, position));
            occurrences.Add(occurrence);
        }
    }

    static void ScanClassTokens(const std::string& text, const std::vector<size_t>& line_starts,
                                const std::string& file_label, const WxHeaderIndex& header_index,
                                OccurrenceSet& occurrences)
    {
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
            const std::string token = text.substr(position, end - position);
            position = end - 1;
            if (!header_index.classes.contains(token))
            {
                continue;
            }
            Occurrence occurrence;
            occurrence.kind = "class";
            occurrence.symbol = token;
            occurrence.location =
                file_label + ":" + std::to_string(LineNumberAt(line_starts, position));
            occurrences.Add(occurrence);
        }
    }

    static void ScanConstants(const std::string& text, const std::vector<size_t>& line_starts,
                              const std::string& file_label, OccurrenceSet& occurrences)
    {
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
            if (std::isupper(static_cast<unsigned char>(text[position + 2])) == 0)
            {
                continue;
            }
            size_t end = position + 2;
            while (end < text.size() && IsWordChar(text[end]))
            {
                ++end;
            }
            const std::string token = text.substr(position, end - position);
            position = end - 1;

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

            Occurrence occurrence;
            occurrence.kind = token.starts_with("wxEVT_") ? "event" : "constant";
            occurrence.symbol = token;
            occurrence.location =
                file_label + ":" + std::to_string(LineNumberAt(line_starts, position));
            occurrences.Add(occurrence);
        }

        // WXK_* key codes (the sample spelling; the model names them K_*).
        for (size_t position = 0; position + 4 < text.size(); ++position)
        {
            if (text.compare(position, 4, "WXK_") != 0)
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
                continue;  // a bare `WXK_` is not a key name
            }
            Occurrence occurrence;
            occurrence.kind = "key";
            occurrence.symbol = text.substr(position, end - position);
            occurrence.location =
                file_label + ":" + std::to_string(LineNumberAt(line_starts, position));
            occurrences.Add(occurrence);
            position = end - 1;
        }

        // EVT_* macro invocations: the C++ event-table idiom, replaced by Bind in every port.
        for (size_t position = 0; position + 4 < text.size(); ++position)
        {
            if (text.compare(position, 4, "EVT_") != 0)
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
            const size_t after = SkipSpaces(text, end);
            if (after >= text.size() || text[after] != '(')
            {
                continue;
            }
            Occurrence occurrence;
            occurrence.kind = "event";
            occurrence.symbol = text.substr(position, end - position);
            occurrence.location =
                file_label + ":" + std::to_string(LineNumberAt(line_starts, position));
            occurrences.Add(occurrence);
            position = end - 1;
        }
    }

    // -------------------------------------------------------------------------
    // Resolution
    // -------------------------------------------------------------------------

    struct Resolution
    {
        std::string owner;
        std::string detail;
    };

    // One class that publicly declares a method name, with the declaration itself.
    struct HeaderMethodOwner
    {
        std::string class_name;
        const WxHeaderMember* member = nullptr;
    };

    // Every public method name the wx headers declare, keyed by name and carrying the class
    // that declares it. Used only when the call site offers no receiver type: when exactly one
    // class declares the name, the call can be attributed from the declaration itself rather
    // than left as a guess (plan section 4.1).
    using HeaderMethodOwners = std::unordered_map<std::string, std::vector<HeaderMethodOwner>>;

    [[nodiscard]] HeaderMethodOwners BuildHeaderMethodOwners(const WxHeaderIndex& index)
    {
        HeaderMethodOwners owners;
        for (const auto& [class_name, header_class]: index.classes)
        {
            for (const WxHeaderMember& member: header_class.members)
            {
                if (member.kind != "method" && member.kind != "static-method" &&
                    member.kind != "virtual-method")
                {
                    continue;
                }
                owners[member.name].push_back(
                    HeaderMethodOwner { .class_name = class_name, .member = &member });
            }
        }
        return owners;
    }

    // The one class declaring `name`, or nothing when no class or several classes do. A virtual
    // declaration is preferred so the owner is `hook`; its line number is the evidence.
    [[nodiscard]] std::optional<HeaderMethodOwner>
        UniqueHeaderMethodOwner(const HeaderMethodOwners& owners, const std::string& name)
    {
        const HeaderMethodOwners::const_iterator found = owners.find(name);
        if (found == owners.end() || found->second.empty())
        {
            return std::nullopt;
        }
        const std::string& class_name = found->second.front().class_name;
        const HeaderMethodOwner* chosen = &found->second.front();
        for (const HeaderMethodOwner& owner: found->second)
        {
            if (owner.class_name != class_name)
            {
                return std::nullopt;  // several classes declare it: no attribution
            }
            if (chosen->member->kind != "virtual-method" && owner.member->kind == "virtual-method")
            {
                chosen = &owner;
            }
        }
        return *chosen;
    }

    // Header declaration lookup with a per-class cache: CollectPublicMembers walks the whole
    // wx base chain, which must happen once per receiver class, not once per call site.
    struct HeaderMemberLookup
    {
        const WxHeaderIndex& index;
        std::map<std::string, std::map<std::string, WxOwnedMember>> cache;

        [[nodiscard]] const WxOwnedMember* Find(const std::string& class_name,
                                                const std::string& member)
        {
            std::map<std::string, WxOwnedMember>& members = cache[class_name];
            if (members.empty())
            {
                for (const WxOwnedMember& owned: CollectPublicMembers(index, class_name))
                {
                    members.emplace(owned.member->name, owned);
                }
            }
            const std::map<std::string, WxOwnedMember>::const_iterator found = members.find(member);
            return found == members.end() ? nullptr : &found->second;
        }
    };

    // Header declaration of a member on a class or one of its wx bases, with the declaring
    // class and line. Empty when no wx header declares it.
    [[nodiscard]] const WxHeaderMember* HeaderDeclaringMember(HeaderMemberLookup& lookup,
                                                              const std::string& class_name,
                                                              const std::string& member,
                                                              std::string& declaring_class)
    {
        const WxOwnedMember* const owned = lookup.Find(class_name, member);
        if (owned == nullptr)
        {
            return nullptr;
        }
        declaring_class = owned->declaring_class;
        return owned->member;
    }

    [[nodiscard]] bool SurfaceHasClass(const std::unordered_set<std::string>& wrapped,
                                       const std::unordered_set<std::string>& consumer_provided,
                                       const std::string& class_name)
    {
        return wrapped.contains(class_name) || consumer_provided.contains(class_name);
    }

}  // namespace

// -------------------------------------------------------------------------
// Shared model loader
// -------------------------------------------------------------------------

ParsedFFI LoadFfiModel(const fs::path& headers_dir, const fs::path& defs_file)
{
    ParsedFFI parsed_ffi;

    const fs::path events_file = headers_dir / "kwx_events.h";
    if (fs::exists(events_file))
    {
        parsed_ffi.events = ParseEvents(events_file);
    }
    const fs::path keys_file = headers_dir / "kwx_keys.h";
    if (fs::exists(keys_file))
    {
        parsed_ffi.keys = ParseKeys(keys_file);
    }
    if (fs::exists(defs_file))
    {
        parsed_ffi.constants = ParseDefs(defs_file);
    }
    const fs::path constants_file = headers_dir / "kwx_constants.h";
    if (fs::exists(constants_file))
    {
        ConstantsFileResult constants_result = ParseConstants(constants_file);
        parsed_ffi.free_functions = std::move(constants_result.free_functions);
        for (ConstantDecl& constant: constants_result.constants)
        {
            parsed_ffi.constants.push_back(std::move(constant));
        }
    }
    const fs::path classes_file = headers_dir / "kwx_classes.h";
    if (fs::exists(classes_file))
    {
        ClassParseResult classes_result = ParseClasses(classes_file);
        parsed_ffi.classes = std::move(classes_result.classes);
        parsed_ffi.parent_map = std::move(classes_result.parent_map);
        parsed_ffi.mixin_map = std::move(classes_result.mixin_map);
        for (FunctionDecl& function: classes_result.free_functions)
        {
            parsed_ffi.free_functions.push_back(std::move(function));
        }
    }

    std::ignore = RemoveDuplicateFunctions(parsed_ffi);
    return parsed_ffi;
}

bool ReadNameList(const std::string& path, std::vector<std::string>& names)
{
    std::ifstream input(path);
    if (!input.is_open())
    {
        return false;
    }
    std::string line;
    while (std::getline(input, line))
    {
        const std::string trimmed = TrimText(line);
        if (trimmed.empty() || trimmed.starts_with('#'))
        {
            continue;
        }
        names.push_back(trimmed);
    }
    return true;
}

// -------------------------------------------------------------------------
// Command
// -------------------------------------------------------------------------

int RunAuditSamples(const AuditOptions& options)
{
    const fs::path headers_dir(options.headers_dir);
    const fs::path defs_file(options.defs_file);

    std::string wx_error;
    const std::string wx_root = ResolveWxHeadersRoot(options.wx_headers, wx_error);
    if (wx_root.empty())
    {
        std::println(stderr, "Error: {}", wx_error);
        return 1;
    }
    std::println(stderr, "wxWidgets headers: {}", wx_root);
    const WxHeaderIndex& header_index = GetWxHeaderIndex(wx_root);
    std::println(stderr, "  index: {:L} classes, {:L} enumerators, {:L} macros",
                 header_index.classes.size(), header_index.enumerators.size(),
                 header_index.macros.size());

    std::println(stderr, "Parsing model...");
    const ParsedFFI parsed_ffi = LoadFfiModel(headers_dir, defs_file);
    const ModelSurface surface = BuildModelSurface(parsed_ffi);

    std::vector<std::string> languages = options.languages;
    if (languages.empty())
    {
        for (const std::string_view language: ALL_LANGUAGES)
        {
            languages.emplace_back(language);
        }
    }

    // The backend surface as each emitter itself reports it. Class-level differences are real
    // (kSkipStruct/consumer-provided classes); method-level differences cannot exist while
    // `coverage --require-parity` passes, so method resolution stays name-based.
    const ParsedFFI profiled_ffi = ApplyProfile(parsed_ffi, "full");
    struct BackendSurface
    {
        std::unordered_set<std::string> wrapped;
        std::unordered_set<std::string> consumer_provided;
    };
    std::map<std::string, BackendSurface> backends;
    {
        std::vector<std::unique_ptr<LanguageEmitter>> emitters;
        emitters.push_back(std::make_unique<FortranEmitter>());
        emitters.push_back(std::make_unique<GoEmitter>());
        emitters.push_back(std::make_unique<JuliaEmitter>());
        emitters.push_back(std::make_unique<LuaJITEmitter>());
        emitters.push_back(std::make_unique<RustEmitter>());
        emitters.push_back(std::make_unique<TypeScriptEmitter>());
        for (const std::string& language: languages)
        {
            for (const std::unique_ptr<LanguageEmitter>& emitter: emitters)
            {
                if (emitter->Name() != language)
                {
                    continue;
                }
                const CoverageInfo coverage = emitter->Coverage(profiled_ffi);
                BackendSurface& backend = backends[language];
                backend.wrapped.insert(coverage.wrapped_classes.begin(),
                                       coverage.wrapped_classes.end());
                backend.consumer_provided.insert(coverage.consumer_provided_classes.begin(),
                                                 coverage.consumer_provided_classes.end());
            }
        }
    }

    // Optional dedupe ledger (created by Phase 8; absence is an empty ledger).
    std::unordered_set<std::string> excluded_symbols;
    {
        std::ifstream exclusions("include/gen/kwx_exclusions.tsv");
        std::string line;
        while (std::getline(exclusions, line))
        {
            const std::string trimmed = TrimText(line);
            if (trimmed.empty() || trimmed.starts_with('#'))
            {
                continue;
            }
            const size_t first_tab = trimmed.find('\t');
            const size_t second_tab = (first_tab == std::string::npos) ?
                                          std::string::npos :
                                          trimmed.find('\t', first_tab + 1);
            if (second_tab == std::string::npos)
            {
                continue;
            }
            excluded_symbols.insert(
                TrimText(trimmed.substr(first_tab + 1, second_tab - first_tab - 1)));
        }
        if (!excluded_symbols.empty())
        {
            std::println(stderr, "  exclusions: {:L} entries from include/gen/kwx_exclusions.tsv",
                         excluded_symbols.size());
        }
    }

    const std::vector<SampleFile> files =
        CollectSampleFiles(options.sample_dirs, options.only_sample);
    std::set<std::string> scanned_samples;
    for (const SampleFile& file: files)
    {
        scanned_samples.insert(file.sample);
    }
    std::println(stderr, "Scanning {:L} source files in {:L} samples...", files.size(),
                 scanned_samples.size());

    // First pass: the types and functions the corpus declares itself, shared lexical layer and
    // `--only-sample` filtering included (CollectSampleFiles already applied the filter).
    const SampleDeclarations sample_declarations = CollectSampleDeclarations(files, header_index);
    std::println(stderr, "  sample declarations: {:L} classes, {:L} functions",
                 sample_declarations.classes.size(), sample_declarations.functions.size());

    struct RowKey
    {
        std::string sample;
        std::string language;
        std::string kind;
        std::string symbol;
        bool operator<(const RowKey& other) const
        {
            return std::tie(sample, language, kind, symbol) <
                   std::tie(other.sample, other.language, other.kind, other.symbol);
        }
    };
    struct Row
    {
        std::string owner;
        std::string detail;
    };
    std::map<RowKey, Row> rows;

    const auto add_row = [&rows](const std::string& sample, const std::string& language,
                                 const std::string& kind, const std::string& symbol,
                                 const std::string& owner, const std::string& detail)
    {
        const RowKey key { .sample = sample, .language = language, .kind = kind, .symbol = symbol };
        std::map<RowKey, Row>::iterator found = rows.find(key);
        if (found == rows.end())
        {
            rows.emplace(key, Row { .owner = owner, .detail = detail });
            return;
        }
        if (OwnerRank(owner) < OwnerRank(found->second.owner))
        {
            found->second.owner = owner;
            found->second.detail = detail;
        }
    };

    // Classifier closures -------------------------------------------------
    HeaderMemberLookup header_lookup { .index = header_index };
    const HeaderMethodOwners header_method_owners = BuildHeaderMethodOwners(header_index);
    const auto classify_method = [&](const std::string& language,
                                     const Occurrence& occurrence) -> std::optional<Resolution>
    {
        const std::string& method = occurrence.symbol;

        // Prefer the function-local declaration only when the model resolves the member on that
        // class; otherwise keep the pre-existing file-wide attribution.  That fixes a reused local
        // name (wxColour col vs wxDataViewColumn* col) without turning a call whose local class
        // merely inherits the member in the header into a new row.
        std::string receiver = occurrence.receiver_class;
        if (!receiver.empty() && !IsMethodOnModelChain(surface, receiver, method) &&
            !occurrence.fallback_receiver_class.empty())
        {
            receiver = occurrence.fallback_receiver_class;
        }

        if (!receiver.empty())
        {
            // A type the sample corpus declares itself (`wxArtBrowserDialog`,
            // `wxMediaPlayerFrame`): its members are the port's own code, not wx demand. A
            // forward declaration never reaches this set, so a wx class stays a wx class.
            if (sample_declarations.classes.contains(receiver))
            {
                return std::nullopt;
            }

            // A known receiver type binds the call to that class's chain; a wrapper on some other
            // class is not evidence that this receiver has the member.
            if (IsMethodOnModelChain(surface, receiver, method))
            {
                return std::nullopt;
            }

            if (IsLanguageNative(language, receiver, method))
            {
                return Resolution { .owner = std::string(OWNER_LANGUAGE_NATIVE),
                                    .detail = occurrence.location };
            }

            std::string declaring_class;
            const WxHeaderMember* const member =
                HeaderDeclaringMember(header_lookup, receiver, method, declaring_class);
            if (member != nullptr)
            {
                const std::string owner = (member->kind == "virtual-method") ?
                                              std::string(OWNER_HOOK) :
                                          (member->kind == "operator" || member->kind == "field") ?
                                              std::string(OWNER_NON_PORTABLE) :
                                              std::string(OWNER_C_SURFACE);
                return Resolution { .owner = owner,
                                    .detail = occurrence.location + " declared on " +
                                              declaring_class + ":" +
                                              std::to_string(member->line) };
            }
            // The receiver type is known but no wx header declares the member. When the receiver
            // class itself exists only in the headers, that class-level gap is the real finding
            // (plan section 4.1, e.g. wxScrolledCanvas has no model block).
            const std::map<std::string, WxHeaderClass>::const_iterator header_class =
                header_index.classes.find(receiver);
            if (!surface.class_names.contains(receiver) &&
                header_class != header_index.classes.end())
            {
                return Resolution { .owner = std::string(OWNER_C_SURFACE),
                                    .detail = occurrence.location + " " + receiver +
                                              " declared in " + header_class->second.header + ":" +
                                              std::to_string(header_class->second.line) +
                                              ", absent from the model" };
            }
            // The receiver type is known but no wx header declares the member: a sample-local
            // helper or an STL member on a custom type. It needs triage, not a wrapper.
            return Resolution { .owner = std::string(OWNER_UNCERTAIN),
                                .detail = occurrence.location + " not declared on " + receiver };
        }

        // The receiver type is unknown (a chained temporary, a macro expansion), so membership
        // anywhere in the model is the only evidence the call site offers.
        if (surface.method_names.contains(method))
        {
            return std::nullopt;
        }

        // A function the corpus declares itself, on no wx header and in no model class, is the
        // port's own helper (`setFailed`, `UploadReport`), not library demand. A declaration that
        // returns a wx object by pointer or reference is excluded: its name is the wx accessor it
        // shadows (`GetDockArt`, `GetTextFont`), which the plan records as real wx demand.
        // A wx-object accessor the corpus itself declares is normally kept as demand, because
        // its name may be the wx accessor it shadows (GetDockArt). When no wx header declares the
        // name at all, the sample's own accessor is the only implementation: a port reimplements
        // it, so the call is not a library gap. The declaration evidence is in the table above.
        if (IsSampleLocalBorrowedAccessor(method))
        {
            return std::nullopt;
        }

        if (sample_declarations.functions.contains(method) &&
            !sample_declarations.borrowed_wx_accessors.contains(method) &&
            !header_method_owners.contains(method) && !surface.method_names.contains(method))
        {
            return std::nullopt;
        }

        // A name the plan records as never-wx (COM/ActiveX, the standard library) outranks a
        // same-named declaration on an internal wx class: `what` is std::exception::what, not
        // wxDbgHelpDLL::what, and `get_acc*` are MSAA accessors, not wx methods.
        std::string_view note;
        if (IsVettedNonWxMethod(method, note))
        {
            return Resolution { .owner = std::string(OWNER_NON_PORTABLE),
                                .detail = occurrence.location + " " + std::string(note) };
        }

        // Exactly one wx class declares the name: attribute the call to that declaration instead
        // of leaving a guess. The class and line are the evidence.
        const std::optional<HeaderMethodOwner> header_owner =
            UniqueHeaderMethodOwner(header_method_owners, method);
        if (header_owner.has_value() && header_owner->member != nullptr)
        {
            const std::string owner = (header_owner->member->kind == "virtual-method") ?
                                          std::string(OWNER_HOOK) :
                                          std::string(OWNER_C_SURFACE);
            return Resolution { .owner = owner,
                                .detail = occurrence.location + " declared on " +
                                          header_owner->class_name + ":" +
                                          std::to_string(header_owner->member->line) };
        }

        return Resolution { .owner = std::string(OWNER_UNCERTAIN),
                            .detail = occurrence.location + " receiver type unknown" };
    };

    const auto classify_constant = [&](const Occurrence& occurrence) -> std::optional<Resolution>
    {
        const std::string& token = occurrence.symbol;

        if (occurrence.kind == "key")
        {
            // "WXK_BACK" -> "K_BACK"
            const std::string key_name = "K_" + token.substr(4);
            if (surface.keys.contains(key_name))
            {
                return std::nullopt;
            }
            return Resolution { .owner = std::string(OWNER_C_SURFACE),
                                .detail =
                                    occurrence.location + " no expK_* export for " + key_name };
        }

        if (occurrence.kind == "event" && !token.starts_with("wxEVT_"))
        {
            // EVT_*(...) macro invocation: the event-table idiom.
            const std::string event_name = token;
            if (surface.events.contains(event_name))
            {
                return Resolution { .owner = std::string(OWNER_NON_PORTABLE),
                                    .detail = occurrence.location +
                                              " event-table macro; use Bind with the wxEVT_* id" };
            }
            return Resolution { .owner = std::string(OWNER_NON_PORTABLE),
                                .detail = occurrence.location + " event-table macro" };
        }

        const std::string stripped = token.substr(2);
        if (surface.constants.contains(token) || surface.constants.contains(stripped) ||
            surface.constants.contains("EVT_" + stripped) ||
            surface.constants.contains("exp" + token) || surface.constants.contains("exp_" + token))
        {
            return std::nullopt;
        }

        if (occurrence.kind == "event")
        {
            return Resolution { .owner = std::string(OWNER_C_SURFACE),
                                .detail =
                                    occurrence.location + " no expwx" + stripped + " export" };
        }

        // A wx-prefixed all-upper token can also be a class name (`wxURL`, `wxGCDC`). A
        // class reference is reported by the class scanner; treating it as a missing
        // constant would be a false gap.
        if (surface.class_names.contains(token))
        {
            return std::nullopt;
        }

        if (IsNonPortableMacro(token))
        {
            return Resolution { .owner = std::string(OWNER_NON_PORTABLE),
                                .detail = occurrence.location + " C++-only macro" };
        }

        if (header_index.macros.contains(token) || header_index.enumerators.contains(token) ||
            header_index.enumerators.contains(stripped))
        {
            return Resolution { .owner = std::string(OWNER_C_SURFACE),
                                .detail =
                                    occurrence.location + " declared in wx headers, not exported" };
        }

        return Resolution { .owner = std::string(OWNER_UNCERTAIN),
                            .detail = occurrence.location + " not in the model or the wx headers" };
    };

    // A demanded class with no block of its own: it cannot cross the boundary unchanged, or
    // the surface already serves it under another name. Plan §3 classifies a C++ template
    // or a private container type as `non-portable`; the note names the concrete handle a
    // port uses instead. Every row here is also listed in docs/non_goals.md so the decision
    // stays reviewable, and the class row never reads as a C-surface gap.
    struct ClassAttribution
    {
        std::string_view class_name;
        std::string_view owner;
        std::string_view note;
    };

    constexpr ClassAttribution CLASS_ATTRIBUTIONS[] = {
        // Served by a concrete handle under another name (src/wx_numvalidator.cpp).
        { "wxFloatingPointValidator", OWNER_NON_PORTABLE,
          "C++ template; use wxMakeFloatingPointValidator / wxFloatingPointValidator_*" },
        // wxIntegerValidator is a concrete wrapped class now (the unsigned instantiation), so
        // it is no longer a template row here: the class is in the model and every backend
        // wraps it.
        // C++-only templates the samples name in C++ positions: a member, a base class,
        // or a callback parameter type. There is no cross-boundary object to wrap.
        { "wxSharedPtr", OWNER_NON_PORTABLE,
          "C++ template; only used as a C++ member or callback parameter type" },
        { "wxObjectDataPtr", OWNER_NON_PORTABLE, "C++ template; only used as a C++ member" },
        { "wxScrolled", OWNER_NON_PORTABLE,
          "C++ template used as a base class; a port derives from wxScrolledWindow" },
        { "wxCustomBackgroundWindow", OWNER_NON_PORTABLE, "C++ template used as a base class" },
        { "wxDocParentFrameAny", OWNER_NON_PORTABLE,
          "C++ template used to instantiate a doc-view frame; use wxDocParentFrame" },
        { "wxDocChildFrameAny", OWNER_NON_PORTABLE,
          "C++ template used to instantiate a doc-view child frame; use wxDocChildFrame" },
        // The extended-RTTI / property system does not exist in this configuration:
        // wxUSE_EXTENDED_RTTI is 0 in wx/msw/setup.h, so wx/xti*.h declares no class and the
        // linked library carries no such symbol. docs/non_goals.md records the same fact.
        { "wxPropertyInfo", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxPropertyAccessor", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxTypeInfo", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxClassTypeInfo", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxCustomTypeInfo", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxEventSourceTypeInfo", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxDynamicClassInfo", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxDynamicObject", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxHandlerInfo", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxObjectWriter", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxObjectWriterCallback", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxObjectWriterFunctor", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxObjectReaderCallback", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxObjectRuntimeReaderCallback", OWNER_NON_PORTABLE,
          "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxObjectXmlReader", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxObjectXmlWriter", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
        { "wxStringToAnyHashMap", OWNER_NON_PORTABLE, "extended RTTI; wxUSE_EXTENDED_RTTI is 0" },
    };

    const auto classify_class = [&](const std::string& language,
                                    const Occurrence& occurrence) -> std::optional<Resolution>
    {
        const std::string& class_name = occurrence.symbol;
        for (const ClassAttribution& attribution: CLASS_ATTRIBUTIONS)
        {
            if (attribution.class_name == class_name)
            {
                return Resolution { .owner = std::string(attribution.owner),
                                    .detail =
                                        occurrence.location + " " + std::string(attribution.note) };
            }
        }
        if (!surface.class_names.contains(class_name))
        {
            return Resolution { .owner = std::string(OWNER_C_SURFACE),
                                .detail = occurrence.location +
                                          " declared in wx headers, absent from the model" };
        }

        const std::map<std::string, BackendSurface>::const_iterator backend =
            backends.find(language);
        if (backend != backends.end() &&
            !SurfaceHasClass(backend->second.wrapped, backend->second.consumer_provided,
                             class_name))
        {
            const bool has_methods =
                surface.wrapped_classes_by_method_presence.contains(class_name);
            return Resolution { .owner = has_methods ? std::string(OWNER_EMITTER) :
                                                       std::string(OWNER_MODEL),
                                .detail = occurrence.location + " not wrapped by " + language };
        }
        return std::nullopt;
    };

    // Scan ---------------------------------------------------------------
    std::set<std::string> instance_method_symbols;
    std::set<std::string> named_classes;
    for (const SampleFile& file: files)
    {
        std::ifstream input(file.path, std::ios::binary);
        if (!input.is_open())
        {
            continue;
        }
        std::ostringstream buffer;
        buffer << input.rdbuf();
        const std::string text = kwxgen::sample_scan::StripComments(
            kwxgen::sample_scan::StripDisabledBlocks(buffer.str()));
        const std::vector<size_t> line_starts = BuildLineStarts(text);
        const std::string file_label = file.path.generic_string();

        OccurrenceSet occurrences;
        ScanClassTokens(text, line_starts, file_label, header_index, occurrences);
        ScanConstants(text, line_starts, file_label, occurrences);
        const ReceiverTypes receiver_types = CollectReceiverTypes(text, header_index);
        ScanMethodCalls(text, line_starts, receiver_types, file_label, occurrences);
        ScanStaticCalls(text, line_starts, file_label, occurrences);
        const std::unordered_set<std::string> local_definitions = CollectLocalDefinitions(text);

        for (const auto& [key, occurrence]: occurrences.items)
        {
            std::ignore = key;

            if (occurrence.kind == "method" && !occurrence.static_call)
            {
                instance_method_symbols.insert(occurrence.symbol);
            }
            if (occurrence.kind == "class")
            {
                named_classes.insert(occurrence.symbol);
            }

            // One classification for the symbol plus one per language where the answer differs.
            for (const std::string& language: languages)
            {
                std::optional<Resolution> resolution;
                if (occurrence.kind == "class")
                {
                    resolution = classify_class(language, occurrence);
                }
                else if (occurrence.kind == "method")
                {
                    resolution = classify_method(language, occurrence);
                }
                else
                {
                    resolution = classify_constant(occurrence);
                }

                if (!resolution.has_value())
                {
                    continue;
                }
                if ((occurrence.kind == "constant" || occurrence.kind == "event" ||
                     occurrence.kind == "key") &&
                    local_definitions.contains(occurrence.symbol))
                {
                    continue;  // the sample declares it itself: not a library gap
                }
                if (excluded_symbols.contains(occurrence.symbol) ||
                    excluded_symbols.contains(
                        occurrence.symbol.substr(occurrence.symbol.starts_with("wx") ? 2 : 0)))
                {
                    continue;
                }
                add_row(file.sample, language, occurrence.kind, occurrence.symbol,
                        resolution->owner, resolution->detail);
            }
        }
    }

    // Write --------------------------------------------------------------
    std::error_code directory_error;
    fs::create_directories(options.out_dir, directory_error);
    if (directory_error)
    {
        std::println(stderr, "Error: cannot create output directory '{}': {}", options.out_dir,
                     directory_error.message());
        return 1;
    }

    const fs::path ledger_path = fs::path(options.out_dir) / "ledger.tsv";
    ConditionalFileWriter ledger(ledger_path);
    ledger << "# kwxgen audit-samples demand ledger\n";
    ledger << "# sample\tlang\tkind\tsymbol\towner\tdetail\n";
    for (const auto& [key, row]: rows)
    {
        ledger << key.sample << '\t' << key.language << '\t' << key.kind << '\t' << key.symbol
               << '\t' << row.owner << '\t' << row.detail << '\n';
    }
    std::ignore = ledger.Flush();

    // The complete demand class set: every real wx class the samples name, resolved or not.
    // `member-inventory --classes demand` reads this file, so it inventories the classes the
    // samples actually use rather than only the ones the ledger reports as missing.
    const fs::path classes_path = fs::path(options.out_dir) / "classes.txt";
    ConditionalFileWriter class_writer(classes_path);
    class_writer << "# wx classes named by the sample sources (kwxgen audit-samples)\n";
    for (const std::string& class_name: named_classes)
    {
        class_writer << class_name << '\n';
    }
    std::ignore = class_writer.Flush();

    // Aggregates ---------------------------------------------------------
    std::set<std::string> samples;
    std::map<std::string, std::set<std::string>> symbols_by_kind;
    std::map<std::string, size_t> rows_by_owner;
    std::map<std::string, std::set<std::string>> samples_by_symbol;
    for (const auto& [key, row]: rows)
    {
        samples.insert(key.sample);
        symbols_by_kind[key.kind].insert(key.symbol);
        ++rows_by_owner[row.owner];
        samples_by_symbol[key.kind + "|" + key.symbol].insert(key.sample);
    }

    std::ostringstream summary;
    summary.imbue(std::locale::classic());
    summary << "# Sample demand audit\n\n";
    summary << "Generated by `kwxgen audit-samples` over " << scanned_samples.size() << " samples, "
            << languages.size() << " language(s).\n\n";
    summary << "Only unresolved symbols reach this report: a symbol that resolves to the model\n"
               "or the selected backend is not demand. `uncertain` means the receiver type could\n"
               "not be inferred (method) or the token is neither in the model nor in the wx\n"
               "headers; it needs triage rather than an automatic wrapper.\n\n";

    summary << "## Distinct unresolved symbols\n\n";
    summary << "| kind | symbols |\n|---|---|\n";
    for (const auto& [kind, symbols]: symbols_by_kind)
    {
        summary << "| " << kind << " | " << symbols.size() << " |\n";
    }

    // The numbers the plan's baselines were measured with: method names called through a
    // receiver (`obj.Method(`) and classes that are declared in the wx headers but absent
    // from the model. Static member calls (`wxClass::Member(`) and classes that exist in the
    // model but are wrapped by no backend are reported separately, because the Phase 0 rough
    // ledger never counted them.
    size_t instance_method_gaps = 0;
    for (const std::string& symbol: symbols_by_kind["method"])
    {
        if (instance_method_symbols.contains(symbol))
        {
            ++instance_method_gaps;
        }
    }
    std::set<std::string> c_surface_class_symbols;
    for (const auto& [key, row]: rows)
    {
        if (key.kind == "class" && row.owner == OWNER_C_SURFACE)
        {
            c_surface_class_symbols.insert(key.symbol);
        }
    }
    summary << "\n## Baseline reproduction\n\n";
    summary << "| measure | value | Phase 0 / plan 1.3 baseline |\n|---|---|---|\n";
    summary << "| samples scanned | " << scanned_samples.size() << " | 98 |\n";
    summary << "| method names (instance calls) | " << instance_method_gaps << " | 476 |\n";
    summary << "| classes absent from the model | " << c_surface_class_symbols.size()
            << " | 150 |\n";
    summary << "| constants | " << symbols_by_kind["constant"].size() << " | 452 |\n";
    summary << "| method names (static calls included) | " << symbols_by_kind["method"].size()
            << " | - |\n";
    summary << "| classes in the model but wrapped by no backend | "
            << (symbols_by_kind["class"].size() - c_surface_class_symbols.size()) << " | - |\n";
    summary << "| event macros / ids | " << symbols_by_kind["event"].size() << " | - |\n";
    summary << "| key codes | " << symbols_by_kind["key"].size() << " | - |\n";
    summary << "\n## Rows by owner\n\n| owner | rows |\n|---|---|\n";
    for (const auto& [owner, count]: rows_by_owner)
    {
        summary << "| " << owner << " | " << count << " |\n";
    }

    summary << "\n## Top 100 symbols\n\n| kind | symbol | samples |\n|---|---|---|\n";
    std::vector<std::pair<std::string, size_t>> top_symbols;
    for (const auto& [symbol_key, sample_set]: samples_by_symbol)
    {
        top_symbols.emplace_back(symbol_key, sample_set.size());
    }
    std::ranges::sort(
        top_symbols,
        [](const std::pair<std::string, size_t>& left, const std::pair<std::string, size_t>& right)
        {
            if (left.second != right.second)
            {
                return left.second > right.second;
            }
            return left.first < right.first;
        });
    const size_t top_limit = std::min<size_t>(top_symbols.size(), 100);
    for (size_t index = 0; index < top_limit; ++index)
    {
        const std::string& symbol_key = top_symbols[index].first;
        const size_t separator = symbol_key.find('|');
        summary << "| " << symbol_key.substr(0, separator) << " | "
                << symbol_key.substr(separator + 1) << " | " << top_symbols[index].second << " |\n";
    }

    // Regression self-test ----------------------------------------------
    size_t regressions_total = 0;
    size_t regressions_found = 0;
    std::vector<std::string> regression_failures;
    if (!options.only_sample.empty())
    {
        summary << "\n## Regression self-test\n\nSkipped: `--only-sample` was used.\n";
    }
    else if (fs::exists(options.regression_file))
    {
        std::ifstream regression_input(options.regression_file);
        std::string line;
        while (std::getline(regression_input, line))
        {
            const std::string trimmed = TrimText(line);
            if (trimmed.empty() || trimmed.starts_with('#'))
            {
                continue;
            }
            std::vector<std::string> columns;
            size_t start = 0;
            while (start <= trimmed.size())
            {
                const size_t tab = trimmed.find('\t', start);
                if (tab == std::string::npos)
                {
                    columns.push_back(trimmed.substr(start));
                    break;
                }
                columns.push_back(trimmed.substr(start, tab - start));
                start = tab + 1;
            }
            if (columns.size() < 5)
            {
                continue;
            }
            ++regressions_total;
            const std::string& sample = columns[0];
            const std::string& language = columns[1];
            const std::string& kind = columns[2];
            const std::string& symbol = columns[3];
            const std::string& expectation = columns[4];

            const RowKey key {
                .sample = sample, .language = language, .kind = kind, .symbol = symbol
            };
            const std::map<RowKey, Row>::const_iterator found = rows.find(key);
            bool matched = false;
            if (expectation == "gap")
            {
                matched = found != rows.end() && found->second.owner != OWNER_LANGUAGE_NATIVE &&
                          found->second.owner != OWNER_NON_PORTABLE;
            }
            else if (expectation == "resolved")
            {
                matched = found == rows.end() || found->second.owner == OWNER_LANGUAGE_NATIVE ||
                          found->second.owner == OWNER_NON_PORTABLE;
            }
            if (matched)
            {
                ++regressions_found;
            }
            else
            {
                regression_failures.push_back(sample + "/" + language + " " + kind + " " + symbol +
                                              " (expected " + expectation + ")");
            }
        }

        summary << "\n## Regression self-test\n\n";
        summary << "Rediscovered " << regressions_found << " of " << regressions_total
                << " rows in " << options.regression_file << ".\n";
        if (!regression_failures.empty())
        {
            summary << "\nFailures:\n";
            for (const std::string& failure: regression_failures)
            {
                summary << "- " << failure << "\n";
            }
        }
    }

    const fs::path summary_path = fs::path(options.out_dir) / "summary.md";
    ConditionalFileWriter summary_writer(summary_path);
    summary_writer << summary.str();
    std::ignore = summary_writer.Flush();

    // Console report -----------------------------------------------------
    std::println("samples: {:L} (with gaps: {:L})", scanned_samples.size(), samples.size());
    for (const auto& [kind, symbols]: symbols_by_kind)
    {
        std::println("unresolved {}: {:L}", kind, symbols.size());
    }
    std::println("unresolved method (instance calls only): {:L}", instance_method_gaps);
    std::println("unresolved class (absent from the model): {:L}", c_surface_class_symbols.size());
    std::println("ledger rows: {:L}", rows.size());
    std::println("demand classes: {:L} ({})", named_classes.size(), classes_path.generic_string());
    std::println("ledger: {}", ledger_path.generic_string());
    std::println("summary: {}", summary_path.generic_string());

    bool self_test_ok = true;
    if (regressions_total != 0)
    {
        std::println("Regression self-test: {:L}/{:L} rediscovered", regressions_found,
                     regressions_total);
        for (const std::string& failure: regression_failures)
        {
            std::println(stderr, "  REGRESSION SELF-TEST: {}", failure);
        }
        // The plan's rule: the tool must rediscover at least 80 % of the fixture. Anything
        // less means the audit is wrong, not the history.
        self_test_ok = (regressions_found * 10U) >= (regressions_total * 8U);
    }

    if (!options.require_zero)
    {
        return self_test_ok ? 0 : 1;
    }

    size_t gap_rows = 0;
    size_t printed = 0;
    constexpr size_t MAX_PRINTED_GAPS = 40;
    for (const auto& [key, row]: rows)
    {
        if (row.owner == OWNER_LANGUAGE_NATIVE || row.owner == OWNER_NON_PORTABLE)
        {
            continue;
        }
        ++gap_rows;
        if (printed < MAX_PRINTED_GAPS)
        {
            std::println(stderr, "  GAP {} {} {} {}: {} ({})", key.sample, key.language, key.kind,
                         key.symbol, row.owner, row.detail);
            ++printed;
        }
    }

    if (gap_rows != 0 || !self_test_ok)
    {
        std::println("audit-samples: FAILED — {:L} unresolved symbol rows (see {})", gap_rows,
                     ledger_path.generic_string());
        return 1;
    }

    std::println("audit-samples: OK — every sample symbol resolves or is language-native");
    return 0;
}
