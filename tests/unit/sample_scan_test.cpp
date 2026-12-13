// Unit tests for the shared lexical layer (kwxgen::sample_scan).
//
// Three groups pin the behaviour both sample instruments now share:
//   (a) StripComments blanks comment text and string/char literal interiors while
//       preserving byte offsets and newline positions, so a reported line still maps to
//       the original sample;
//   (b) StripDisabledBlocks blanks the `#if 0` branch and the `#else` arm of `#if 1`
//       while leaving an ordinary `#ifndef`/`#endif` pair alone;
//   (c) receiver visibility is chain-scoped: a sibling function's declaration is not
//       used, an enclosing block's is, a class member is visible in every member
//       function, and an `auto` in one function is not visible in another.
//
// The receiver tests supply the wx-class predicate directly, so they need no header
// index.

#include "sample_scan.h"

#include <cstddef>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

static int failure_count = 0;

#define CHECK(condition)                                                                         \
    do                                                                                           \
    {                                                                                            \
        if (!(condition))                                                                        \
        {                                                                                        \
            std::cerr << "FAIL " << #condition << " at " << __FILE__ << ":" << __LINE__ << "\n"; \
            ++failure_count;                                                                     \
        }                                                                                        \
    } while (false)

#define CHECK_EQ(actual, expected)                                                              \
    do                                                                                          \
    {                                                                                           \
        if (!((actual) == (expected)))                                                          \
        {                                                                                       \
            std::cerr << "FAIL " << #actual << " == " << #expected << " at " << __FILE__ << ":" \
                      << __LINE__ << " (" << (actual) << " vs " << (expected) << ")\n";         \
            ++failure_count;                                                                    \
        }                                                                                       \
    } while (false)

// Assert the cleaned text has the same length as the input and a newline at exactly the same
// offsets, which is what keeps a reported line number valid.
static void CheckOffsetsAndNewlines(std::string_view original, const std::string& cleaned)
{
    if (cleaned.size() != original.size())
    {
        std::cerr << "FAIL cleaned size " << cleaned.size() << " != original size "
                  << original.size() << "\n";
        ++failure_count;
        return;
    }
    for (size_t index = 0; index < original.size(); ++index)
    {
        const bool original_newline = original[index] == '\n';
        const bool cleaned_newline = cleaned[index] == '\n';
        if (original_newline != cleaned_newline)
        {
            std::cerr << "FAIL newline mismatch at offset " << index << "\n";
            ++failure_count;
            return;
        }
    }
}

static void TestStripComments()
{
    // Every brace, parenthesis, comma and wx token in this input sits inside a string
    // literal, a char literal, a raw string or a comment. The stripped text must contain
    // none of them, and must keep its length and newline offsets.
    const std::string_view source =
        R"SRC(const char* text = "{ } ( , wxString";
char brace = '{';
char comma = ',';
const char* escaped = "a \" { } ( , wxEscaped";
const char* raw = R"({ } ( , wxRaw)";
// { } ( , wxComment
/* { } ( , wxBlock */
)SRC";

    const std::string cleaned = kwxgen::sample_scan::StripComments(source);

    CheckOffsetsAndNewlines(source, cleaned);

    CHECK_EQ(cleaned.find('{'), std::string::npos);
    CHECK_EQ(cleaned.find('}'), std::string::npos);
    CHECK_EQ(cleaned.find('('), std::string::npos);
    CHECK_EQ(cleaned.find(')'), std::string::npos);
    CHECK_EQ(cleaned.find(','), std::string::npos);
    CHECK_EQ(cleaned.find("wx"), std::string::npos);

    // The code around the literals is untouched, so the result is still parseable structure.
    CHECK(cleaned.find("const char* text = ") == 0);
    CHECK(cleaned.find("char brace = ") != std::string::npos);
}

static void TestStripDisabledBlocks()
{
    const std::string_view source =
        R"SRC(#ifndef FIXTURE_GUARD
int kept = 1;
#endif
#if 0
int dead = 2;
#else
int live = 3;
#endif
#if 1
int enabled = 4;
#else
int disabled = 5;
#endif
)SRC";

    const std::string cleaned = kwxgen::sample_scan::StripDisabledBlocks(source);

    CheckOffsetsAndNewlines(source, cleaned);

    // The ordinary header guard and the `#if 1` branch survive.
    CHECK(cleaned.find("FIXTURE_GUARD") != std::string::npos);
    CHECK(cleaned.find("kept") != std::string::npos);
    CHECK(cleaned.find("enabled") != std::string::npos);
    CHECK(cleaned.find("live") != std::string::npos);

    // The `#if 0` branch and the `#else` arm of `#if 1` are blanked.
    CHECK_EQ(cleaned.find("dead"), std::string::npos);
    CHECK_EQ(cleaned.find("disabled"), std::string::npos);
}

// The brace chain enclosing `position`: the offsets of the open braces still unclosed there.
static std::vector<size_t> BraceChainAt(std::string_view text, size_t position)
{
    std::vector<size_t> chain;
    for (size_t index = 0; index < position && index < text.size(); ++index)
    {
        if (text[index] == '{')
        {
            chain.push_back(index);
        }
        else if (text[index] == '}' && !chain.empty())
        {
            chain.pop_back();
        }
    }
    return chain;
}

static size_t PositionOf(std::string_view text, std::string_view needle)
{
    return text.find(needle);
}

static bool IsTestWxClass(std::string_view name)
{
    return name == "wxImage" || name == "wxRichTextImage" || name == "wxBoxSizer";
}

static void TestReceiverVisibility()
{
    const kwxgen::sample_scan::IsWxClass is_wx_class = IsTestWxClass;

    // (1) A declaration in a sibling function is not visible.
    {
        const std::string_view source = R"SRC(void First()
{
    wxImage image;
}
void Second()
{
    image.GetType();
}
)SRC";
        const std::vector<kwxgen::sample_scan::ReceiverDecl> receivers =
            kwxgen::sample_scan::CollectReceiverTypes(source, is_wx_class);
        const size_t call_position = PositionOf(source, "GetType");
        CHECK(call_position != std::string::npos);
        const std::vector<size_t> call_chain = BraceChainAt(source, call_position);
        CHECK(kwxgen::sample_scan::ReceiverTypeAt(receivers, "image", call_position, call_chain)
                  .empty());
    }

    // (2) A declaration in an enclosing block is visible inside a nested block.
    {
        const std::string_view source = R"SRC(void Handler()
{
    wxImage image;
    if (condition)
    {
        image.GetType();
    }
}
)SRC";
        const std::vector<kwxgen::sample_scan::ReceiverDecl> receivers =
            kwxgen::sample_scan::CollectReceiverTypes(source, is_wx_class);
        const size_t call_position = PositionOf(source, "GetType");
        CHECK(call_position != std::string::npos);
        const std::vector<size_t> call_chain = BraceChainAt(source, call_position);
        CHECK_EQ(kwxgen::sample_scan::ReceiverTypeAt(receivers, "image", call_position, call_chain),
                 std::string("wxImage"));
    }

    // (3) A class member is visible in every member function.
    {
        const std::string_view source = R"SRC(class Widget
{
    wxImage image;
    void A()
    {
        image.GetType();
    }
    void B()
    {
        image.GetType();
    }
};
)SRC";
        const std::vector<kwxgen::sample_scan::ReceiverDecl> receivers =
            kwxgen::sample_scan::CollectReceiverTypes(source, is_wx_class);

        const size_t first_call = PositionOf(source, "image.GetType");
        CHECK(first_call != std::string::npos);
        const size_t second_call = source.find("image.GetType", first_call + 1);
        CHECK(second_call != std::string::npos);

        const std::vector<size_t> first_chain = BraceChainAt(source, first_call);
        const std::vector<size_t> second_chain = BraceChainAt(source, second_call);
        CHECK_EQ(kwxgen::sample_scan::ReceiverTypeAt(receivers, "image", first_call, first_chain),
                 std::string("wxImage"));
        CHECK_EQ(kwxgen::sample_scan::ReceiverTypeAt(receivers, "image", second_call, second_chain),
                 std::string("wxImage"));
    }

    // (4) An `auto` inferred in one function is not visible in another.
    {
        const std::string_view source = R"SRC(void First()
{
    auto* sizer = new wxBoxSizer();
}
void Second()
{
    sizer.Add(nullptr);
}
)SRC";
        const std::vector<kwxgen::sample_scan::ReceiverDecl> receivers =
            kwxgen::sample_scan::CollectReceiverTypes(source, is_wx_class);
        const size_t call_position = PositionOf(source, "Add");
        CHECK(call_position != std::string::npos);
        const std::vector<size_t> call_chain = BraceChainAt(source, call_position);
        CHECK(kwxgen::sample_scan::ReceiverTypeAt(receivers, "sizer", call_position, call_chain)
                  .empty());
    }
}

int main()
{
    TestStripComments();
    TestStripDisabledBlocks();
    TestReceiverVisibility();

    if (failure_count != 0)
    {
        std::cerr << failure_count << " sample_scan check(s) failed\n";
        return 1;
    }

    std::cout << "All sample_scan checks passed\n";
    return 0;
}
