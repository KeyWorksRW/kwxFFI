/////////////////////////////////////////////////////////////////////////////
// Purpose:   Shared lexical layer for `audit-samples` and `sample-gate`
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

// The two sample instruments read the same C++ sources, so they must agree on what is code.
// This module owns that decision — comment and literal blanking, `#if 0` removal, and the
// gate's block-chain receiver attribution. The audit keeps its own receiver model (see
// docs/decisions.md, "Sample-scan receiver visibility: two policies, deliberately"); only the
// lexical layer is shared, so a change here can no longer make the instruments disagree about
// the input itself.

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace kwxgen::sample_scan
{

    // Blank comment text and string/char literal interiors while preserving byte offsets and
    // newlines, so a position in the cleaned text maps to the same line in the original file.
    // The opening and closing quotes are kept; every other character of a literal becomes a
    // space. A raw string is blanked like an ordinary literal body (its delimiters and quotes
    // are preserved); that is the audit's pre-existing behaviour, kept byte for byte.
    [[nodiscard]] std::string StripComments(std::string_view text);

    // Blank `#if 0` regions while preserving byte offsets and line numbers. A sample keeps
    // optional code under `#if 0` (dataview.cpp gates a call to the wx 3.2
    // wxDataViewColumn::SetAsSortKey, which wxWidgets 3.3 no longer declares); scanning it as
    // demand reports a symbol the sample itself does not compile.
    [[nodiscard]] std::string StripDisabledBlocks(std::string_view text);

    // One declared name and the chain of brace blocks enclosing it (outermost first). A name
    // is visible at a call site when that chain is a prefix of the call site's chain -- so a
    // declaration in an enclosing block stays visible inside a nested one -- while a
    // declaration in a sibling function is not. The chain is empty for a file-scope global, a
    // function parameter (its parameter list precedes the body brace) and a class/struct
    // member. A file-wide last-wins map made one function's local shadow another's:
    // `wxImage image;` in a later handler was read as the `wxRichTextImage* image` of an
    // earlier one, so the gate demanded a wxRichTextImage wrapper for wxImage::GetType.
    struct ReceiverDecl
    {
        size_t position;
        std::vector<size_t> block_path;
        std::string name;
        std::string type;
    };

    // Answers "is this identifier a wx class?" so the caller supplies the header index and a
    // unit test can supply a fixed set.
    using IsWxClass = std::function<bool(std::string_view)>;

    // Every `<wxClass> [*&] [const] name` declaration and every `auto* name = new wxClass(`
    // declaration in the text, with the brace chain that encloses it.
    [[nodiscard]] std::vector<ReceiverDecl> CollectReceiverTypes(std::string_view text,
                                                                 const IsWxClass& is_wx_class);

    // The type to use for `name` at `call_position`: the nearest preceding declaration whose
    // block chain is a prefix of the call site's chain (see ReceiverDecl).
    [[nodiscard]] std::string ReceiverTypeAt(const std::vector<ReceiverDecl>& receiver_types,
                                             std::string_view name, size_t call_position,
                                             const std::vector<size_t>& call_path);

}  // namespace kwxgen::sample_scan
