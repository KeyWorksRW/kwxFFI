/////////////////////////////////////////////////////////////////////////////
// Purpose:   Shared, cached index over a wxWidgets headers tree
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

// One shared index of a wxWidgets headers tree, used by `kwxgen audit-samples`,
// `kwxgen member-inventory` and (later) `kwxgen surface-gen`.
//
// The index answers four questions:
//   * which wx classes exist, and which header declares each one;
//   * which public members each class declares (declaration-level, so overloads stay
//     separate — that is the set a binding must wrap or exclude one at a time);
//   * which enumerators the headers name (class-scoped and file-scoped);
//   * which object-like wx* macros exist.
//
// It is a text index, not a C++ front end: comments and literals are blanked, only
// `public:` members are kept, and preprocessor branches are all treated as present. That is
// the intended granularity for an audit tool — it must never depend on the build's
// configuration, because the same headers are audited on every platform the bindings ship to.

#include <cstddef>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

// One public member declaration. `kind` is one of:
//   method | static-method | virtual-method | ctor | dtor | operator | field
struct WxHeaderMember
{
    std::string name;  // "StartsWith", "wxString", "~wxString" -> "wxString",
                       // "operator=", "operator wxString", "m_data"
    std::string kind;
    std::string signature;    // whitespace-normalized declaration text (one line, capped)
    std::string declaration;  // the same text without the signature cap: a generator that
                              // emits a declaration needs the whole parameter list
    std::string header;       // path of the declaring header, forward slashes
    int line = 0;             // 1-based line number of the declaration
};

// One wx class block.
struct WxHeaderClass
{
    std::string name;
    std::string header;
    int line = 0;
    std::vector<std::string> bases;
    std::vector<WxHeaderMember> members;   // public declarations only
    std::vector<std::string> enumerators;  // public nested enum values
    bool conditional = false;              // the class itself sits in a #if branch
    // Function declarations from the non-public sections. They are not part of the wrapped
    // surface (`members`) but they decide whether the class is instantiable: abstractness is
    // about declaring *and overriding* a pure virtual, and wxStaticTextBase keeps both
    // WXGetVisibleLabel and its override in protected sections.
    std::vector<WxHeaderMember> non_public;
};

// One enumerator the headers name. `declaring_class` is empty for a file-scope enum value;
// `header` is the declaring header's path relative to the index root, forward slashes, so a
// generator that emits a reference can include exactly the header that declares the value.
struct WxEnumerator
{
    std::string declaring_class;
    std::string header;
    // True when the declaration sits inside any preprocessor conditional branch. Such a
    // value exists only in some build configurations, so a generator that must compile on
    // every platform skips it rather than publishing a value it cannot reference.
    bool conditional = false;
};

struct WxHeaderIndex
{
    std::string root;  // resolved headers root, forward slashes
    std::map<std::string, WxHeaderClass> classes;
    // Enumerator name -> declaring class and header (declaring class is empty for a
    // file-scope enum value).
    std::map<std::string, WxEnumerator> enumerators;
    // Object-like macro name -> declaring header.
    std::map<std::string, std::string> macros;
    // Names of the `enum`/`enum class` types the headers declare. A generator that maps a
    // return type needs this: an enumerator value is not a type name, so without the set a
    // `wxAccStatus GetState()` return would be classified as an unknown class and emitted as
    // `wxAccStatus*`.
    std::set<std::string> enum_types;
};

// Resolve the wxWidgets headers root, in this exact order:
//   1. `explicit_root` (the --wx-headers flag);
//   2. the KWX_WX_HEADERS environment variable;
//   3. build/_deps/wxwidgets-src/include below the current directory.
// Returns an empty string and fills `error` with a message that names all three sources
// when none of them resolves. A caller must never continue silently without an index.
[[nodiscard]] std::string ResolveWxHeadersRoot(const std::string& explicit_root,
                                               std::string& error);

// Load the index for `headers_root`, or return the cached one. The key is the canonical
// path, so two commands in one process share one parse.
const WxHeaderIndex& GetWxHeaderIndex(const std::string& headers_root);

// Best header declaration for a model class name. wxWidgets declares some classes only in a
// platform header or only as a `<name>Base`/`<name>MSW` implementation class, so the lookup
// is exact name, then `<name>MSW` (this repository targets MSW), then `<name>Base`. A base
// spelled `<name>Native` is a preprocessor alias for the platform class (`wxWindowNative` is
// `#define`d to `wxWindowMSW`), so it resolves through the same MSW fallback.
[[nodiscard]] const WxHeaderClass* FindWxHeaderClass(const WxHeaderIndex& index,
                                                     const std::string& class_name);

// One public member together with the class that declared it.
struct WxOwnedMember
{
    const WxHeaderMember* member = nullptr;
    std::string declaring_class;
};

// Every public member declaration reachable on `class_name`: its own members first, then
// each base class in declaration order, breadth-first, cycle-safe. Overloads stay separate.
// An ancestor's ctor/dtor declarations are excluded: C++ constructors and destructors are
// not inherited, so a base's ctor/dtor is not part of the derived class's surface.
[[nodiscard]] std::vector<WxOwnedMember> CollectPublicMembers(const WxHeaderIndex& index,
                                                              const std::string& class_name);

// Suggested exclusion reason (plan §3 vocabulary) for an unwrapped member, or an empty
// string when no mechanical rule applies. A suggestion is not an exclusion: only a row in
// include/gen/kwx_exclusions.tsv makes a member officially excluded.
[[nodiscard]] std::string SuggestExclusionReason(const WxHeaderMember& member,
                                                 const std::string& class_name);

// Path with forward slashes, which every report in this repository uses.
[[nodiscard]] std::string ToForwardSlashPath(const std::filesystem::path& path);

// True when `offset` in a wx header's raw text sits inside a preprocessor conditional branch
// (an include guard does not count). A value declared only in such a branch exists only in
// some build configurations; a generator that must compile on every platform skips it.
[[nodiscard]] bool IsWxHeaderOffsetConditional(const std::string& raw_text, size_t offset);
