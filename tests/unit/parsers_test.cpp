// Parser unit tests for kwxgen.
//
// The fixtures pin the guard-insensitive parser semantics: preprocessor guards
// are skipped rather than evaluated, so a declaration inside an inactive-guard
// region still appears in the parsed model. The export collector test pins the
// sorted, deduplicated symbol set.

#include "class_parser.h"
#include "constants_parser.h"
#include "dedupe.h"
#include "exports_gen.h"
#include "model.h"
#include "profile.h"
#include "wx_header_index.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <string>
#include <unordered_map>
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

// Free functions parsed from a constants header carry the name in method_name;
// c_func_name is only populated by the class parser.
[[nodiscard]] static bool HasFreeFunction(const std::vector<FunctionDecl>& functions,
                                          const std::string& function_name)
{
    return std::ranges::any_of(functions,
                               [&function_name](const FunctionDecl& function)
                               {
                                   return function.method_name == function_name;
                               });
}

[[nodiscard]] static const ClassInfo* FindClass(const std::vector<ClassInfo>& classes,
                                                const std::string& class_name)
{
    for (const ClassInfo& class_info: classes)
    {
        if (class_info.name == class_name)
        {
            return &class_info;
        }
    }
    return nullptr;
}

[[nodiscard]] static bool HasConstant(const std::vector<ConstantDecl>& constants,
                                      const std::string& export_name,
                                      const std::string& constant_name)
{
    return std::ranges::any_of(constants,
                               [&export_name, &constant_name](const ConstantDecl& constant)
                               {
                                   return constant.export_name == export_name &&
                                          constant.constant_name == constant_name;
                               });
}

[[nodiscard]] static bool ContainsSymbol(const std::vector<std::string>& symbols,
                                         const std::string& symbol)
{
    return std::ranges::find(symbols, symbol) != symbols.end();
}

// True when mixin_map lists `mixin` among the mixins of `consumer`.
[[nodiscard]] static bool
    HasMixin(const std::unordered_map<std::string, std::vector<std::string>>& mixin_map,
             const std::string& consumer, const std::string& mixin)
{
    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator entry =
        mixin_map.find(consumer);
    if (entry == mixin_map.end())
    {
        return false;
    }
    return std::ranges::find(entry->second, mixin) != entry->second.end();
}

// BuildMixinMap silently skips a mixin or consumer the model does not carry, so a link
// whose either side failed to parse would vanish without a test noticing. Assert that
// every name actually present in the built map resolves to a parsed class.
static void CheckMixinMapTargets(const ClassParseResult& result)
{
    for (const auto& [consumer, mixins]: result.mixin_map)
    {
        if (FindClass(result.classes, consumer) == nullptr)
        {
            std::cerr << "FAIL mixin_map consumer is not a parsed class: " << consumer << "\n";
            ++failure_count;
        }
        for (const std::string& mixin: mixins)
        {
            if (FindClass(result.classes, mixin) == nullptr)
            {
                std::cerr << "FAIL mixin_map mixin is not a parsed class: " << mixin
                          << " (consumer " << consumer << ")\n";
                ++failure_count;
            }
        }
    }
}

static void TestConstantsParser(const std::filesystem::path& fixture_path)
{
    const ConstantsFileResult result = ParseConstants(fixture_path);

    // Both the plain and the __WINDOWS__-guarded declaration must be present.
    CHECK(HasFreeFunction(result.free_functions, "wxPlainFn"));
    CHECK(HasFreeFunction(result.free_functions, "wxGuardedFn"));
    CHECK(HasConstant(result.constants, "expFIXTURE_CONST", "FIXTURE_CONST"));
}

static void TestClassParser(const std::filesystem::path& fixture_path)
{
    const ClassParseResult result = ParseClasses(fixture_path);

    const ClassInfo* fixture_class = FindClass(result.classes, "wxFixtureClass");
    CHECK(fixture_class != nullptr);
    if (fixture_class != nullptr)
    {
        CHECK_EQ(fixture_class->name, std::string("wxFixtureClass"));
        CHECK(!fixture_class->methods.empty());

        // TClassOwned is reduced to TClass for every backend; the lifetime difference lives
        // in returns_owned.
        const std::vector<FunctionDecl>::const_iterator owned_method =
            std::ranges::find_if(fixture_class->methods,
                                 [](const FunctionDecl& method)
                                 {
                                     return method.method_name == "NewOwned";
                                 });
        CHECK(owned_method != fixture_class->methods.end());
        if (owned_method != fixture_class->methods.end())
        {
            CHECK(owned_method->returns_owned);
            CHECK_EQ(owned_method->return_macro, std::string("TClass"));
            CHECK_EQ(owned_method->return_arg, std::string("wxFixtureClass"));
        }
    }

    // The __APPLE__-guarded class must be present despite the guard.
    const ClassInfo* guarded_class = FindClass(result.classes, "wxGuardedClass");
    CHECK(guarded_class != nullptr);
    if (guarded_class != nullptr)
    {
        CHECK_EQ(guarded_class->name, std::string("wxGuardedClass"));
        CHECK(!guarded_class->methods.empty());
    }
}

// BuildMixinMap (class_parser.cpp) is a hand-maintained table, so the parse of the real
// kwx_classes.h must carry every link it declares. Each link is asserted on its own line
// by name, so dropping one fails exactly that line. The total is deliberately not
// asserted: a new link must not break this test.
static void TestMixinMap(const std::filesystem::path& fixture_dir)
{
    const std::filesystem::path repo_root = fixture_dir / ".." / "..";
    const ClassParseResult result = ParseClasses(repo_root / "include" / "kwx_classes.h");

    // wxTextEntry consumers.
    CHECK((HasMixin(result.mixin_map, "wxTextCtrl", "wxTextEntry")));
    CHECK((HasMixin(result.mixin_map, "wxComboBox", "wxTextEntry")));
    CHECK((HasMixin(result.mixin_map, "wxSearchCtrl", "wxTextEntry")));
    CHECK((HasMixin(result.mixin_map, "wxBitmapComboBox", "wxTextEntry")));
    CHECK((HasMixin(result.mixin_map, "wxComboCtrl", "wxTextEntry")));
    CHECK((HasMixin(result.mixin_map, "wxRichTextCtrl", "wxTextEntry")));
    CHECK((HasMixin(result.mixin_map, "wxStyledTextCtrl", "wxTextEntry")));

    // wxItemContainerImmutable is implemented by the radio box only.
    CHECK((HasMixin(result.mixin_map, "wxRadioBox", "wxItemContainerImmutable")));

    // wxItemContainer consumers.
    CHECK((HasMixin(result.mixin_map, "wxListBox", "wxItemContainer")));
    CHECK((HasMixin(result.mixin_map, "wxChoice", "wxItemContainer")));
    CHECK((HasMixin(result.mixin_map, "wxCheckListBox", "wxItemContainer")));
    CHECK((HasMixin(result.mixin_map, "wxComboBox", "wxItemContainer")));
    CHECK((HasMixin(result.mixin_map, "wxBitmapComboBox", "wxItemContainer")));
    CHECK((HasMixin(result.mixin_map, "wxControlWithItems", "wxItemContainer")));

    // wxComboPopup consumers, including the two kwx popup classes.
    CHECK((HasMixin(result.mixin_map, "wxListView", "wxComboPopup")));
    CHECK((HasMixin(result.mixin_map, "wxTreeCtrl", "wxComboPopup")));
    CHECK((HasMixin(result.mixin_map, "kwxListViewComboPopup", "wxComboPopup")));
    CHECK((HasMixin(result.mixin_map, "kwxTreeCtrlComboPopup", "wxComboPopup")));

    // wxPropertyGridInterface consumers.
    CHECK((HasMixin(result.mixin_map, "wxPropertyGrid", "wxPropertyGridInterface")));
    CHECK((HasMixin(result.mixin_map, "wxPropertyGridManager", "wxPropertyGridInterface")));
    CHECK((HasMixin(result.mixin_map, "wxPropertyGridPage", "wxPropertyGridInterface")));

    // No link may name a class the model does not contain.
    CheckMixinMapTargets(result);
}

// The wx-header index must treat a `struct` body as starting public and a `class` body as
// starting private. A struct's members declared before any access label are the whole surface
// of wxHeaderButtonParams / wxRendererVersion / wxGridSizesInfo, so losing them makes those
// classes unbuildable from a binding while the index still reports the type as present.
static void TestHeaderIndexAccessSections(const std::filesystem::path& wx_headers_root)
{
    const WxHeaderIndex& index = GetWxHeaderIndex(wx_headers_root.generic_string());

    const WxHeaderClass* const fixture_struct = FindWxHeaderClass(index, "wxFixtureStruct");
    CHECK(fixture_struct != nullptr);
    if (fixture_struct != nullptr)
    {
        const bool has_ctor = std::ranges::any_of(fixture_struct->members,
                                                  [](const WxHeaderMember& member)
                                                  {
                                                      return member.kind == "ctor" &&
                                                             member.name == "wxFixtureStruct";
                                                  });
        CHECK(has_ctor);

        const bool has_field =
            std::ranges::any_of(fixture_struct->members,
                                [](const WxHeaderMember& member)
                                {
                                    return member.kind == "field" && member.name == "m_alignment";
                                });
        CHECK(has_field);

        // The explicit `private:` tail must stay non-public even though the body began public.
        const bool has_hidden = std::ranges::any_of(fixture_struct->members,
                                                    [](const WxHeaderMember& member)
                                                    {
                                                        return member.name == "m_hidden";
                                                    });
        CHECK(!has_hidden);
    }

    const WxHeaderClass* const fixture_class = FindWxHeaderClass(index, "wxFixtureClass");
    CHECK(fixture_class != nullptr);
    if (fixture_class != nullptr)
    {
        // A class body starts private: only the members after `public:` are surface.
        const bool has_public_field = std::ranges::any_of(fixture_class->members,
                                                          [](const WxHeaderMember& member)
                                                          {
                                                              return member.name == "m_value";
                                                          });
        CHECK(has_public_field);

        const bool has_private_field = std::ranges::any_of(fixture_class->members,
                                                           [](const WxHeaderMember& member)
                                                           {
                                                               return member.name == "m_private";
                                                           });
        CHECK(!has_private_field);
    }
}

static void TestProfileFilter()
{
    ParsedFFI ffi_data;

    ClassInfo frame_class;
    frame_class.name = "wxFrame";
    frame_class.parent = "wxWindow";
    FunctionDecl get_variant_method;
    get_variant_method.class_name = "wxFrame";
    get_variant_method.method_name = "GetVariant";
    get_variant_method.return_macro = "TClass";
    get_variant_method.return_arg = "wxVariant";
    frame_class.methods.push_back(get_variant_method);
    ffi_data.classes.push_back(frame_class);

    ClassInfo window_class;
    window_class.name = "wxWindow";
    window_class.parent = "wxObject";
    ffi_data.classes.push_back(window_class);

    ClassInfo socket_class;
    socket_class.name = "wxSocketBase";
    ffi_data.classes.push_back(socket_class);

    ClassInfo regex_class;
    regex_class.name = "wxRegEx";
    ffi_data.classes.push_back(regex_class);

    ClassInfo variant_class;
    variant_class.name = "wxVariant";
    ffi_data.classes.push_back(variant_class);

    ffi_data.parent_map["wxFrame"] = "wxWindow";
    ffi_data.parent_map["wxWindow"] = "wxObject";
    ffi_data.parent_map["wxSocketBase"] = "wxObject";

    const ParsedFFI gui_ffi = ApplyProfile(ffi_data, "gui");
    CHECK(FindClass(gui_ffi.classes, "wxSocketBase") == nullptr);
    CHECK(FindClass(gui_ffi.classes, "wxRegEx") == nullptr);
    CHECK(FindClass(gui_ffi.classes, "wxFrame") != nullptr);
    CHECK(FindClass(gui_ffi.classes, "wxWindow") != nullptr);
    CHECK(FindClass(gui_ffi.classes, "wxVariant") != nullptr);

    const ParsedFFI full_ffi = ApplyProfile(ffi_data, "full");
    CHECK_EQ(full_ffi.classes.size(), ffi_data.classes.size());
    CHECK(FindClass(full_ffi.classes, "wxSocketBase") != nullptr);
    CHECK(FindClass(full_ffi.classes, "wxRegEx") != nullptr);

    // `full` is the default for every language (profile.cpp); `gui` is an explicit opt-down.
    CHECK_EQ(DefaultProfileForLanguage("go"), std::string("full"));
    CHECK_EQ(DefaultProfileForLanguage("julia"), std::string("full"));
    CHECK_EQ(DefaultProfileForLanguage("typescript"), std::string("full"));
    CHECK_EQ(DefaultProfileForLanguage("fortran"), std::string("full"));
    CHECK_EQ(DefaultProfileForLanguage("luajit"), std::string("full"));
}

static void TestDuplicateRemoval()
{
    ParsedFFI ffi_data;

    const std::string duplicate_symbol = "wxHtmlTagsModule_SetOnFillHandlersTable";

    ClassInfo tags_module;
    tags_module.name = "wxHtmlTagsModule";

    // The same declaration appears twice, as it does when kwx_classes.h and
    // kwx_hook_exports.h both declare the symbol.
    FunctionDecl repeated_method;
    repeated_method.class_name = "wxHtmlTagsModule";
    repeated_method.method_name = "SetOnFillHandlersTable";
    repeated_method.c_func_name = duplicate_symbol;
    repeated_method.return_type = "void";
    tags_module.methods.push_back(repeated_method);
    tags_module.methods.push_back(repeated_method);

    FunctionDecl unique_method;
    unique_method.class_name = "wxHtmlTagsModule";
    unique_method.method_name = "GetClassInfo";
    unique_method.c_func_name = "wxHtmlTagsModule_GetClassInfo";
    unique_method.return_type = "void";
    tags_module.methods.push_back(unique_method);

    ffi_data.classes.push_back(tags_module);

    // A free function naming a class method's symbol must lose to the method.
    FunctionDecl colliding_free_function;
    colliding_free_function.method_name = duplicate_symbol;
    colliding_free_function.return_type = "void";
    ffi_data.free_functions.push_back(colliding_free_function);

    // Two free functions naming the same symbol collapse to one.
    FunctionDecl free_function;
    free_function.method_name = "kwxSysErrorCode";
    free_function.return_type = "int";
    ffi_data.free_functions.push_back(free_function);
    ffi_data.free_functions.push_back(free_function);

    const std::size_t removed_count = RemoveDuplicateFunctions(ffi_data);
    CHECK_EQ(removed_count, std::size_t { 3 });

    const ClassInfo* class_info = FindClass(ffi_data.classes, "wxHtmlTagsModule");
    CHECK(class_info != nullptr);
    if (class_info != nullptr)
    {
        CHECK_EQ(class_info->methods.size(), std::size_t { 2 });
        CHECK_EQ(class_info->methods[0].method_name, std::string("SetOnFillHandlersTable"));
        CHECK_EQ(class_info->methods[1].method_name, std::string("GetClassInfo"));
    }

    CHECK_EQ(ffi_data.free_functions.size(), std::size_t { 1 });
    CHECK_EQ(ffi_data.free_functions[0].method_name, std::string("kwxSysErrorCode"));
}

static void TestExportSymbols()
{
    ParsedFFI ffi_data;

    ClassInfo class_info;
    class_info.name = "wxFoo";
    FunctionDecl create_method;
    create_method.class_name = "wxFoo";
    create_method.method_name = "Create";
    create_method.c_func_name = "wxFoo_Create";
    class_info.methods.push_back(create_method);
    ffi_data.classes.push_back(class_info);

    ConstantDecl constant;
    constant.export_name = "expFoo";
    constant.constant_name = "Foo";
    ffi_data.constants.push_back(constant);

    EventDecl event;
    event.export_name = "expEVT_X";
    event.event_name = "EVT_X";
    ffi_data.events.push_back(event);

    const std::vector<std::string> symbols = CollectExportSymbols(ffi_data);

    CHECK(std::is_sorted(symbols.begin(), symbols.end()));
    CHECK(std::adjacent_find(symbols.begin(), symbols.end()) == symbols.end());
    CHECK(ContainsSymbol(symbols, "wxFoo_Create"));
    CHECK(ContainsSymbol(symbols, "expFoo"));
    CHECK(ContainsSymbol(symbols, "expEVT_X"));
    CHECK(ContainsSymbol(symbols, "kwxConstants_IntCount"));
    CHECK(ContainsSymbol(symbols, "kwxConstants_IntTable"));
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::cerr << "usage: kwx_parser_tests <fixture-directory>\n";
        return 1;
    }

    const std::filesystem::path fixture_dir = argv[1];

    TestConstantsParser(fixture_dir / "guard_constants.h");
    TestClassParser(fixture_dir / "guard_classes.h");
    TestMixinMap(fixture_dir);
    TestHeaderIndexAccessSections(fixture_dir / "wx_headers");
    TestProfileFilter();
    TestDuplicateRemoval();
    TestExportSymbols();

    if (failure_count != 0)
    {
        std::cerr << failure_count << " parser check(s) failed\n";
        return 1;
    }

    std::cout << "All parser checks passed\n";
    return 0;
}
