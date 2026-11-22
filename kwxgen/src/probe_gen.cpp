/////////////////////////////////////////////////////////////////////////////
// Purpose:   `kwxgen probe-gen` — behaviour-probe corpus from the parsed model
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#include "probe_gen.h"

#include "audit_samples.h"  // LoadFfiModel
#include "file_writer.h"
#include "model.h"
#include "parser_utils.h"  // Trim

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <format>
#include <map>
#include <print>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace probe_gen_detail
{

    // A planned call: whether the model can express every argument, whether the first
    // parameter is the receiver, and the expanded argument list.
    struct CallPlan
    {
        bool ok = false;
        bool has_receiver = false;
        std::vector<ProbeParamSpec> params;
    };

    struct NamedMethod
    {
        const FunctionDecl* function = nullptr;
        CallPlan plan;
    };

    constexpr size_t MAX_PARENT_DEPTH = 8;
    constexpr double PROBE_INTEGER_VALUE = 1.0;
    constexpr double PROBE_REAL_VALUE = 1.0;

    // Map a scalar C type to the probe kind the child binds with ctypes. An empty result
    // means the type cannot cross as a probe argument.
    [[nodiscard]] std::string ScalarKind(const std::string& raw_type)
    {
        const std::string type = Trim(raw_type);
        if (type == "int" || type == "TBool" || type == "TBoolInt" || type == "bool" ||
            type == "TChar" || type == "short")
        {
            return "int";
        }
        if (type == "long")
        {
            return "long";
        }
        if (type == "unsigned" || type == "unsigned int" || type == "TUInt32" || type == "wxUint32")
        {
            return "uint";
        }
        if (type == "unsigned long")
        {
            return "ulong";
        }
        if (type == "size_t" || type == "uintptr_t")
        {
            return "size";
        }
        if (type == "TInt64" || type == "long long" || type == "int64_t")
        {
            return "int64";
        }
        if (type == "TUInt8" || type == "unsigned char")
        {
            return "uint8";
        }
        if (type == "double")
        {
            return "double";
        }
        if (type == "float")
        {
            return "float";
        }
        return {};
    }

    [[nodiscard]] bool IsScalarKind(const std::string& kind)
    {
        return kind == "int" || kind == "long" || kind == "uint" || kind == "ulong" ||
               kind == "short" || kind == "size" || kind == "int64" || kind == "uint8" ||
               kind == "double" || kind == "float";
    }

    // Enum-valued scalar parameters: the model knows only that the argument is an `int`,
    // not which enumerator the header documents, so the generic probe value 1 is invalid
    // for constructors whose argument is an orientation/style enum.  Each entry below was
    // measured as a FAIL_ASSERT whose only cause was the placeholder; the value is the
    // enumerator the wx header defines (wxHORIZONTAL == 4, wxVERTICAL == 8 in wx/defs.h).
    // The table is positional and replaces values only; a parameter the model cannot
    // express is still omitted.
    void ApplyParameterOverrides(const std::string& symbol, std::vector<ProbeParamSpec>& params)
    {
        struct Override
        {
            std::string_view symbol;
            std::vector<double> values;
        };
        static const std::vector<Override> overrides = {
            { "wxBoxSizer_Create", { 4.0 } },
            { "wxWrapSizer_Create", { 4.0, 0.0 } },  // wxHORIZONTAL, wxWRAPSIZER_DEFAULT_FLAGS
            { "wxBitmap_CreateEmpty", { 1.0, 1.0, 32.0 } },  // width, height, depth
            // wxLANGUAGE_UNKNOWN == 1 (wx/language.h); the default language is 0.
            { "wxLocale_Create", { 0.0, 0.0 } },
        };
        for (const Override& entry: overrides)
        {
            if (entry.symbol != symbol)
            {
                continue;
            }
            const size_t count = std::min(entry.values.size(), params.size());
            for (size_t index = 0; index < count; ++index)
            {
                params[index].value = entry.values[index];
            }
            return;
        }
    }

    // The application lifecycle helpers are the only families whose case creates the
    // process application object itself; booting one first would install a second
    // singleton and the case would silently exercise the wrong object.  Every other
    // case runs with a booted wxApp because GUI factories, timers, sockets, config and
    // locale helpers require one.
    [[nodiscard]] bool NeedsAppBoot(const std::string& class_name)
    {
        return class_name != "kwxApp" && class_name != "kwxAppConsole";
    }

    // A model array wrapper (`wxArray...` / `...Array`) is a default-empty container.  An
    // element accessor such as `Item(index)` would index nothing and trip
    // dynarray.h:127/133, so no owned-return case is emitted for it: the model cannot
    // express the element's presence.
    [[nodiscard]] bool IsArrayContainer(const ClassInfo& class_info)
    {
        return class_info.name.find("Array") != std::string::npos;
    }

    [[nodiscard]] ProbeParamSpec MakeParam(const std::string& kind)
    {
        ProbeParamSpec parameter;
        parameter.kind = kind;
        if (kind == "double" || kind == "float")
        {
            parameter.value = PROBE_REAL_VALUE;
        }
        else if (kind == "ptr" || kind == "string")
        {
            parameter.value = 0.0;  // null pointer / empty string
        }
        else
        {
            parameter.value = PROBE_INTEGER_VALUE;
        }
        return parameter;
    }

    // Append the parameter's slots to `params`. Returns false when the model cannot express
    // the type: a `TClass`/`TClassOwned` argument needs an object the corpus cannot supply,
    // and anything outside the T vocabulary (out-parameters, arrays, handles) has no
    // unambiguous probe value.
    [[nodiscard]] bool AppendParameter(const Param& parameter, std::vector<ProbeParamSpec>& params)
    {
        const std::string raw_type = Trim(parameter.raw_type);
        const std::string& macro_name = parameter.macro_name;

        if (macro_name == "TString" || raw_type == "TString" || raw_type == "TChar*" ||
            raw_type == "char*")
        {
            params.push_back(MakeParam("string"));
            return true;
        }
        if (macro_name == "TRect" || raw_type.starts_with("TRect"))
        {
            for (int index = 0; index < 4; ++index)
            {
                params.push_back(MakeParam("int"));
            }
            return true;
        }
        if (macro_name == "TPoint" || raw_type.starts_with("TPoint"))
        {
            for (int index = 0; index < 2; ++index)
            {
                params.push_back(MakeParam("int"));
            }
            return true;
        }
        if (macro_name == "TSize" || raw_type.starts_with("TSize"))
        {
            for (int index = 0; index < 2; ++index)
            {
                params.push_back(MakeParam("int"));
            }
            return true;
        }
        if (raw_type == "void*")
        {
            params.push_back(MakeParam("ptr"));
            return true;
        }
        const std::string scalar_kind = ScalarKind(raw_type);
        if (!scalar_kind.empty())
        {
            params.push_back(MakeParam(scalar_kind));
            return true;
        }
        return false;
    }

    [[nodiscard]] CallPlan PlanCall(const FunctionDecl& function)
    {
        CallPlan plan;
        for (size_t index = 0; index < function.params.size(); ++index)
        {
            const Param& parameter = function.params[index];
            const bool spelled_as_self =
                parameter.macro_name == "TSelf" ||
                (parameter.macro_name == "TClass" && parameter.macro_arg == function.class_name);
            if (spelled_as_self)
            {
                // The receiver is always the first parameter. A module-scope wrapper may
                // spell it `TClass(<owning class>)` instead of `TSelf`, which is still the
                // instance the action creates; anywhere else it is not a call the corpus can
                // bind.
                if (index != 0)
                {
                    return plan;
                }
                plan.has_receiver = true;
                continue;
            }
            if (!AppendParameter(parameter, plan.params))
            {
                return plan;
            }
        }
        plan.ok = true;
        return plan;
    }

    // The C return kind of a call. An empty result means the return cannot be described.
    [[nodiscard]] std::string ReturnKind(const std::string& return_type)
    {
        const std::string type = Trim(return_type);
        if (type == "void")
        {
            return "void";
        }
        if (type.starts_with("TClassOwned(") || type.starts_with("TClass("))
        {
            return "object";
        }
        if (type == "TString")
        {
            return "string";
        }
        return ScalarKind(type);
    }

    [[nodiscard]] bool IsObjectReturn(const std::string& return_type)
    {
        const std::string type = Trim(return_type);
        return type.starts_with("TClassOwned(") || type.starts_with("TClass(") || type == "void*";
    }

    [[nodiscard]] bool IsFactory(const FunctionDecl& function)
    {
        return function.is_constructor && IsObjectReturn(function.return_type);
    }

    // Preference order: the member literally named Create, then the fewest parameters, then
    // the name. Keep the choice independent of declaration order so a header reshuffle does
    // not rewrite the corpus.
    [[nodiscard]] bool PreferFactory(const FunctionDecl& candidate, const FunctionDecl& current)
    {
        const bool candidate_named_create = candidate.method_name == "Create";
        const bool current_named_create = current.method_name == "Create";
        if (candidate_named_create != current_named_create)
        {
            return candidate_named_create;
        }
        if (candidate.params.size() != current.params.size())
        {
            return candidate.params.size() < current.params.size();
        }
        return candidate.method_name < current.method_name;
    }

    [[nodiscard]] const FunctionDecl* ChooseFactory(const ClassInfo& class_info, CallPlan& plan)
    {
        const FunctionDecl* chosen = nullptr;
        for (const FunctionDecl& function: class_info.methods)
        {
            if (!IsFactory(function))
            {
                continue;
            }
            const CallPlan candidate_plan = PlanCall(function);
            if (!candidate_plan.ok)
            {
                continue;
            }
            // A genuine factory constructs an object from its arguments, so it cannot
            // take a receiver.  The parser marks every member whose name starts with
            // `Create` as a constructor, which also matches instance factories
            // (`wxGraphicsContext::CreateDefaultMatrix`) and copy constructors
            // (`wxAuiPaneInfo::Create(const wxAuiPaneInfo&)`); emitting one of those as a
            // factory calls the export with no receiver and dereferences address 0.  A
            // factory that needs caller data behind a `void*` is handled by the measured
            // omission table, because null is dereferenced before any assert can fire.
            if (candidate_plan.has_receiver)
            {
                continue;
            }
            if (chosen == nullptr || PreferFactory(function, *chosen))
            {
                chosen = &function;
                plan = candidate_plan;
            }
        }
        return chosen;
    }

    [[nodiscard]] const FunctionDecl* FindDestructor(const ClassInfo& class_info)
    {
        for (const FunctionDecl& function: class_info.methods)
        {
            if (function.is_destructor && PlanCall(function).ok)
            {
                return &function;
            }
        }
        return nullptr;
    }

    [[nodiscard]] std::vector<const FunctionDecl*> SortedByName(const ClassInfo& class_info,
                                                                bool getters_only)
    {
        std::vector<const FunctionDecl*> methods;
        for (const FunctionDecl& function: class_info.methods)
        {
            if (function.is_constructor || function.is_destructor)
            {
                continue;
            }
            if (getters_only && !function.method_name.starts_with("Get") &&
                !function.method_name.starts_with("Is"))
            {
                continue;
            }
            methods.push_back(&function);
        }
        std::ranges::sort(methods,
                          [](const FunctionDecl* left, const FunctionDecl* right)
                          {
                              return left->method_name < right->method_name;
                          });
        return methods;
    }

    // Every non-destructor member, sorted by name. The parser also sets `is_constructor` for
    // any member whose name starts with `Create`, which is exactly how several owned returns
    // are spelled (`wxGraphicsContext::CreateDefaultMatrix`), so the owned-return scan must
    // not reuse the constructor-free list above.
    [[nodiscard]] std::vector<const FunctionDecl*>
        SortedReturningMethods(const ClassInfo& class_info)
    {
        std::vector<const FunctionDecl*> methods;
        for (const FunctionDecl& function: class_info.methods)
        {
            if (function.is_destructor)
            {
                continue;
            }
            methods.push_back(&function);
        }
        std::ranges::sort(methods,
                          [](const FunctionDecl* left, const FunctionDecl* right)
                          {
                              return left->method_name < right->method_name;
                          });
        return methods;
    }

    // A receiver-only call whose scalar result can be read back. Used for the getter and the
    // round-trip's read half.
    [[nodiscard]] const FunctionDecl* FindScalarGetter(const ClassInfo& class_info,
                                                       std::string& kind)
    {
        for (const FunctionDecl* const function: SortedByName(class_info, true))
        {
            const CallPlan plan = PlanCall(*function);
            if (!plan.ok || !plan.has_receiver || !plan.params.empty())
            {
                continue;
            }
            const std::string return_kind = ReturnKind(function->return_type);
            if (IsScalarKind(return_kind))
            {
                kind = return_kind;
                return function;
            }
        }
        return nullptr;
    }

    [[nodiscard]] const FunctionDecl* FindRoundTripPartner(const ClassInfo& class_info,
                                                           const FunctionDecl& getter,
                                                           CallPlan& setter_plan)
    {
        std::string base_name;
        if (getter.method_name.starts_with("Get"))
        {
            base_name = getter.method_name.substr(3);
        }
        else if (getter.method_name.starts_with("Is"))
        {
            base_name = getter.method_name.substr(2);
        }
        else
        {
            return nullptr;
        }
        const std::string setter_name = "Set" + base_name;
        for (const FunctionDecl& function: class_info.methods)
        {
            if (function.method_name != setter_name || function.is_constructor ||
                function.is_destructor)
            {
                continue;
            }
            const CallPlan plan = PlanCall(function);
            if (!plan.ok || !plan.has_receiver || plan.params.size() != 1)
            {
                continue;
            }
            if (!IsScalarKind(plan.params[0].kind))
            {
                continue;
            }
            setter_plan = plan;
            return &function;
        }
        return nullptr;
    }

    // The first `Set<Name>(scalar)` / `Get<Name>()` pair. The representative getter is the
    // alphabetically first scalar getter, but a later getter may own the only partner, so the
    // search continues until a pair is found.
    [[nodiscard]] const FunctionDecl* FindRoundTrip(const ClassInfo& class_info,
                                                    const FunctionDecl*& getter,
                                                    std::string& getter_kind, CallPlan& setter_plan)
    {
        for (const FunctionDecl* const candidate: SortedByName(class_info, true))
        {
            const CallPlan getter_plan = PlanCall(*candidate);
            if (!getter_plan.ok || !getter_plan.has_receiver || !getter_plan.params.empty())
            {
                continue;
            }
            const std::string return_kind = ReturnKind(candidate->return_type);
            if (!IsScalarKind(return_kind))
            {
                continue;
            }
            CallPlan candidate_setter_plan;
            const FunctionDecl* const setter =
                FindRoundTripPartner(class_info, *candidate, candidate_setter_plan);
            if (setter == nullptr)
            {
                continue;
            }
            getter = candidate;
            getter_kind = return_kind;
            setter_plan = candidate_setter_plan;
            return setter;
        }
        return nullptr;
    }

    // The first owned return whose pointee class the model can delete. A member that returns
    // an owned value but has no `Delete` symbol cannot be disposed, so it is omitted.
    [[nodiscard]] const FunctionDecl*
        FindDisposableOwnedReturn(const ClassInfo& class_info,
                                  const std::map<std::string, const ClassInfo*>& by_name,
                                  const FunctionDecl*& destructor)
    {
        for (const FunctionDecl* const function: SortedReturningMethods(class_info))
        {
            if (!function->returns_owned)
            {
                continue;
            }
            const CallPlan plan = PlanCall(*function);
            if (!plan.ok || !plan.has_receiver)
            {
                continue;
            }
            if (!plan.params.empty() && IsArrayContainer(class_info))
            {
                continue;
            }
            if (ReturnKind(function->return_type) != "object")
            {
                continue;
            }
            const std::map<std::string, const ClassInfo*>::const_iterator pointee =
                by_name.find(function->return_arg);
            if (pointee == by_name.end())
            {
                continue;
            }
            const FunctionDecl* const candidate_destructor = FindDestructor(*pointee->second);
            if (candidate_destructor == nullptr)
            {
                continue;
            }
            destructor = candidate_destructor;
            return function;
        }
        return nullptr;
    }

    // Look a method up on `class_name` and then on its single-parent chain. The hook's
    // callable wrapper may be declared on a base that the helper derives from.
    [[nodiscard]] const FunctionDecl*
        FindOnChain(const std::string& class_name, const std::vector<std::string>& candidate_names,
                    const std::map<std::string, const ClassInfo*>& by_name, CallPlan& plan)
    {
        std::string current = class_name;
        for (size_t depth = 0; depth < MAX_PARENT_DEPTH; ++depth)
        {
            const std::map<std::string, const ClassInfo*>::const_iterator entry =
                by_name.find(current);
            if (entry == by_name.end())
            {
                return nullptr;
            }
            for (const FunctionDecl& function: entry->second->methods)
            {
                if (function.is_constructor || function.is_destructor)
                {
                    continue;
                }
                if (std::ranges::find(candidate_names, function.method_name) ==
                    candidate_names.end())
                {
                    continue;
                }
                const CallPlan candidate_plan = PlanCall(function);
                if (!candidate_plan.ok || !candidate_plan.has_receiver)
                {
                    continue;
                }
                const std::string return_kind = ReturnKind(function.return_type);
                if (return_kind.empty() || return_kind == "string")
                {
                    continue;
                }
                plan = candidate_plan;
                return &function;
            }
            current = entry->second->parent;
            if (current.empty())
            {
                return nullptr;
            }
        }
        return nullptr;
    }

    [[nodiscard]] bool IsHookSetter(const FunctionDecl& function)
    {
        if (function.method_name.size() <= 5 || !function.method_name.starts_with("SetOn"))
        {
            return false;
        }
        // The plain install setter is `(self, void* callback)`; the `...WithData` variant
        // carries a second `void*` and is a different contract.
        return function.params.size() == 2 && function.params[0].macro_name == "TSelf" &&
               Trim(function.params[1].raw_type) == "void*";
    }

    // A class whose generic `Create` overload needs caller-supplied memory or a native
    // handle cannot be constructed by the corpus (the null placeholder is dereferenced).
    // Prefer the class's sized constructor so the factory and dispose cases still prove
    // construction.  Every override was measured against the built library.
    [[nodiscard]] std::string_view PreferredFactorySymbol(const std::string& class_name)
    {
        struct Preference
        {
            std::string_view class_name;
            std::string_view symbol;
        };
        static const std::vector<Preference> preferences = {
            // Create(void* data, ...) dereferences the pixel data; a 1x1x32 bitmap is valid.
            { "wxBitmap", "wxBitmap_CreateEmpty" },
            // CreateDefault() has no HIMAGELIST; the sized constructor creates one.
            { "wxImageList", "wxImageList_Create" },
        };
        for (const Preference& preference: preferences)
        {
            if (preference.class_name == class_name)
            {
                return preference.symbol;
            }
        }
        return {};
    }

    constexpr std::string_view HOOK_BASE_CALL_REASON =
        "hook-invoke: the model's only matching wrapper is the qualified base call, which by "
        "design bypasses the helper override, so the callback cannot fire.";
    constexpr std::string_view HOOK_EVENT_LOOP_REASON =
        "hook-invoke: running or re-entering the application event loop / assert path never "
        "returns to the child; the corpus cannot drive it.";

    // Cases the corpus cannot make safe to call.  Every entry was measured against the
    // freshly built library; each is either a call whose receiver needs a native backend, a
    // parent, a document or a populated container the model cannot describe, or a hook whose
    // only matching wrapper is the qualified base call.  The class keeps its other cases
    // (factory, dispose, install, result, base); only the unsafe call is omitted.
    [[nodiscard]] std::string SkipReason(const std::string& case_id)
    {
        struct Omission
        {
            std::string_view case_id;
            std::string_view reason;
        };
        static const std::vector<Omission> omissions = {
            // -- hook-invoke: no export dispatches the virtual (or it runs the event loop).
            { "kwxApp/hook-invoke/OnAssertFailure", HOOK_EVENT_LOOP_REASON },
            { "kwxApp/hook-invoke/OnRun", HOOK_EVENT_LOOP_REASON },
            { "kwxAppConsole/hook-invoke/OnAssertFailure", HOOK_EVENT_LOOP_REASON },
            { "kwxAppConsole/hook-invoke/OnRun", HOOK_EVENT_LOOP_REASON },
            { "kwxApp/hook-invoke/OnExit", HOOK_BASE_CALL_REASON },
            { "kwxApp/hook-invoke/OnInit", HOOK_BASE_CALL_REASON },
            { "kwxAppConsole/hook-invoke/OnExit", HOOK_BASE_CALL_REASON },
            { "kwxAppConsole/hook-invoke/OnInit", HOOK_BASE_CALL_REASON },
            { "kwxDocument/hook-invoke/Modify", HOOK_BASE_CALL_REASON },
            { "kwxView/hook-invoke/OnClose", HOOK_BASE_CALL_REASON },
            { "kwxDropTarget/hook-invoke/OnDrop",
              "hook-invoke: OnDrop needs an active drag session; the wrapper is the qualified base "
              "call." },
            { "kwxFileDropTarget/hook-invoke/OnDrop",
              "hook-invoke: OnDrop needs an active drag session; the wrapper is the qualified base "
              "call." },
            { "kwxTextDropTarget/hook-invoke/OnDrop",
              "hook-invoke: OnDrop needs an active drag session; the wrapper is the qualified base "
              "call." },
            { "kwxConnection/hook-invoke/Disconnect",
              "hook-invoke: Disconnect on an unconnected helper never reaches the hook; no live "
              "IPC connection." },
            { "wxValidator/hook-invoke/TransferFromWindow",
              "hook-invoke: a validator needs a live window/control the corpus cannot create." },
            { "wxValidator/hook-invoke/TransferToWindow",
              "hook-invoke: a validator needs a live window/control the corpus cannot create." },
            // -- factory/constructor dereferences the corpus's null pointer.
            { "wxAcceleratorTable/dispose", "factory wxAcceleratorTable_Create needs an entry "
                                            "array behind void*; null is dereferenced." },
            { "wxAcceleratorTable/factory", "factory wxAcceleratorTable_Create needs an entry "
                                            "array behind void*; null is dereferenced." },
            { "wxAcceleratorTable/getter/IsOk", "factory wxAcceleratorTable_Create needs an entry "
                                                "array behind void*; null is dereferenced." },
            { "wxCondition/dispose",
              "factory wxCondition_Create needs a wxMutex; null is dereferenced." },
            { "wxCondition/factory",
              "factory wxCondition_Create needs a wxMutex; null is dereferenced." },
            { "wxCondition/getter/IsOk",
              "factory wxCondition_Create needs a wxMutex; null is dereferenced." },
            { "wxGraphicsContext/dispose",
              "every expressible factory takes a native context behind void* (CreateFromNative); "
              "null is dereferenced." },
            { "wxGraphicsContext/factory",
              "every expressible factory takes a native context behind void* (CreateFromNative); "
              "null is dereferenced." },
            { "wxGraphicsContext/getter/GetAntialiasMode",
              "every expressible factory takes a native context behind void* (CreateFromNative); "
              "null is dereferenced." },
            { "wxGraphicsContext/owned/CreateDefaultMatrix",
              "every expressible factory takes a native context behind void* (CreateFromNative); "
              "null is dereferenced." },
            { "wxGraphicsContext/roundtrip/SetAntialiasMode",
              "every expressible factory takes a native context behind void* (CreateFromNative); "
              "null is dereferenced." },
            { "wxGraphicsMatrix/getter/IsIdentity",
              "the default matrix has no native backend; IsIdentity dereferences it." },
            { "wxAuiDefaultToolBarArt/factory",
              "the art constructor needs a toolbar/top-level window the model cannot build." },
            { "wxAuiDefaultToolBarArt/getter/GetFlags",
              "the art constructor needs a toolbar/top-level window the model cannot build." },
            { "wxAuiDefaultToolBarArt/owned/GetFont",
              "the art constructor needs a toolbar/top-level window the model cannot build." },
            { "wxAuiDefaultToolBarArt/roundtrip/SetFlags",
              "the art constructor needs a toolbar/top-level window the model cannot build." },
            // -- accessor indexes a container the corpus cannot populate.
            { "wxBitmapVector/owned/Item", "empty vector indexed at 1." },
            { "wxDataViewListStore/owned/GetItem", "empty store indexed at row 1." },
            { "wxGridBagSizer/owned/GetCellSize", "empty grid-bag sizer has no cell at (1,1)." },
            { "wxImageList/owned/GetBitmap",
              "the sized image list is empty; GetBitmap(1) indexes no image." },
            // -- accessor needs external state/fixture the corpus cannot build.
            { "wxAuiTabContainer/roundtrip/SetActivePage",
              "the container has no pages; SetActivePage cannot round-trip." },
            { "wxBitmapBundleBuilder/owned/Build",
              "Build returns null before any bitmap/size is added." },
            { "wxDatePickerCtrlGeneric/owned/GetValue",
              "GetValue dereferences a control the default factory does not create." },
            { "wxDebugReport/owned/GetFileDescription",
              "GetFileDescription returns null when the report has no files." },
            { "wxFileName/owned/GetModificationTime",
              "the default wxFileName has no path; the accessor needs a real file." },
            { "wxImage/owned/Blur",
              "Blur needs image data; the default image is empty (null pointer dereference)." },
            { "wxImageDataObject/owned/GetImage",
              "no PNG image handler is installed for the clipboard path." },
            { "wxJoystick/roundtrip/SetMovementThreshold",
              "build-variant stub: the compiled wxJoystick does not implement the setter." },
            { "wxPropertyGridPage/getter/GetActualVirtualHeight",
              "the page needs an attached property grid." },
            { "wxPropertyGridPage/owned/FitColumns", "the page needs an attached property grid." },
            { "wxPropertyGridPageState/getter/GetActualVirtualHeight",
              "the state needs an attached property grid." },
            { "wxXmlDocument/owned/DetachDocumentNode",
              "DetachDocumentNode returns null when nothing was parsed." },
            { "wxWebRequest/roundtrip/SetStorage",
              "the storage setter normalises the value (SetStorage(1) reads back 2); no round-trip "
              "exists." },
            // -- construction itself blocks in the probe child.
            { "wxLocale/dispose",
              "constructing wxLocale blocks in the child (wxUILocale/wxSetlocale on this host); no "
              "locale can be selected." },
            { "wxLocale/factory",
              "constructing wxLocale blocks in the child (wxUILocale/wxSetlocale on this host); no "
              "locale can be selected." },
            { "wxLocale/getter/GetLanguage",
              "constructing wxLocale blocks in the child (wxUILocale/wxSetlocale on this host); no "
              "locale can be selected." },
        };
        for (const Omission& omission: omissions)
        {
            if (omission.case_id == case_id)
            {
                return std::string(omission.reason);
            }
        }
        return {};
    }

    // Cases that deliberately probe a documented wx validity precondition: the object was
    // constructed successfully and the accessor is called on it in its default state, so
    // the wxASSERT (IsOk/IsValid/Compile-first/m_impl) is the invariant the case documents.
    // Mode 2 stops the condition from being evaluated; the reason is mandatory.
    [[nodiscard]] std::string ExpectedAssertReason(const std::string& case_id)
    {
        struct Expectation
        {
            std::string_view case_id;
            std::string_view reason;
        };
        static const std::vector<Expectation> expectations = {
            { "wxAnimation/getter/GetFrameCount",
              "wxAnimation is deliberately left unloaded; GetFrameCount asserts IsOk()." },
            { "wxBrush/getter/GetStyle",
              "the default-constructed wxBrush is deliberately invalid; GetStyle asserts IsOk()." },
            { "wxDateTime/getter/GetAsDOS", "wxDateTime is deliberately unset; GetAsDOS asserts "
                                            "IsValid() and the DOS year range." },
            { "wxImage/getter/GetHeight",
              "the default-constructed wxImage is deliberately empty; GetHeight asserts IsOk()." },
            { "wxPen/getter/GetCap",
              "the default-constructed wxPen is deliberately invalid; GetCap asserts IsOk()." },
            { "wxRegEx/getter/GetMatchCount", "wxRegEx is deliberately left uncompiled; "
                                              "GetMatchCount asserts IsValid() (Compile first)." },
            { "wxRegion/owned/ConvertToBitmap",
              "the default wxRegion is deliberately empty; ConvertToBitmap asserts a clipping "
              "region exists." },
            { "wxRegionIterator/getter/GetH", "the iterator is deliberately built over an empty "
                                              "region; GetH asserts a current rect." },
            { "wxRegionIterator/owned/GetRect", "the iterator is deliberately built over an empty "
                                                "region; GetRect asserts a current rect." },
            { "wxURLDataObject/owned/GetURL", "wxURLDataObject is deliberately left without data; "
                                              "GetURL asserts the data object is set." },
            { "wxVariant/getter/GetBool",
              "the default wxVariant is NULL; GetBool asserts a bool-convertible value." },
            { "wxWebAuthChallenge/getter/GetSource",
              "the challenge has no backend; GetSource asserts m_impl." },
            { "wxWebRequest/getter/GetBytesExpectedToReceive",
              "the request has no backend; the getter asserts m_impl." },
            { "wxWebRequest/owned/GetAuthChallenge",
              "the request has no backend; GetAuthChallenge asserts m_impl." },
            { "wxWebSession/owned/GetLibraryVersionInfo",
              "the session has no backend; the getter asserts m_impl." },
        };
        for (const Expectation& expectation: expectations)
        {
            if (expectation.case_id == case_id)
            {
                return std::string(expectation.reason);
            }
        }
        return {};
    }

}  // namespace probe_gen_detail

int RunProbeGen(const ProbeGenOptions& options)
{
    using probe_gen_detail::CallPlan;
    using probe_gen_detail::FindDestructor;
    using probe_gen_detail::FindDisposableOwnedReturn;
    using probe_gen_detail::FindOnChain;
    using probe_gen_detail::FindRoundTrip;
    using probe_gen_detail::FindScalarGetter;
    using probe_gen_detail::IsHookSetter;
    using probe_gen_detail::IsScalarKind;
    using probe_gen_detail::PlanCall;
    using probe_gen_detail::ReturnKind;
    using probe_gen_detail::SortedByName;

    if (options.out_path.empty())
    {
        std::println(stderr, "Error: 'probe-gen' requires --out");
        return 1;
    }

    std::println(stderr, "Parsing model...");
    const ParsedFFI model =
        LoadFfiModel(fs::path(options.headers_dir), fs::path(options.defs_file));
    if (model.classes.empty())
    {
        std::println(stderr, "Error: no model classes parsed from {}",
                     (fs::path(options.headers_dir) / "kwx_classes.h").string());
        return 1;
    }

    std::map<std::string, const ClassInfo*> by_name;
    for (const ClassInfo& class_info: model.classes)
    {
        by_name.emplace(class_info.name, &class_info);
    }

    std::vector<ProbeCaseSpec> cases;
    std::map<std::string, size_t> action_counts;
    size_t window_skipped = 0;
    size_t no_factory_skipped = 0;
    size_t class_count = 0;

    for (const ClassInfo& class_info: model.classes)
    {
        // A window needs a parent window and a running wxApp before wx will accept it. The
        // model cannot describe either, so those classes contribute no case rather than a
        // guaranteed assert.
        if (class_info.is_window_derived)
        {
            ++window_skipped;
            continue;
        }

        CallPlan factory_plan;
        const FunctionDecl* factory = nullptr;
        const std::string_view preferred_symbol =
            probe_gen_detail::PreferredFactorySymbol(class_info.name);
        if (!preferred_symbol.empty())
        {
            for (const FunctionDecl& function: class_info.methods)
            {
                if (function.c_func_name != preferred_symbol)
                {
                    continue;
                }
                const CallPlan preferred_plan = PlanCall(function);
                if (preferred_plan.ok)
                {
                    factory_plan = preferred_plan;
                    factory = &function;
                }
                break;
            }
        }
        if (factory == nullptr)
        {
            factory = probe_gen_detail::ChooseFactory(class_info, factory_plan);
        }
        if (factory == nullptr)
        {
            ++no_factory_skipped;
            continue;
        }

        ProbeCallSpec create;
        create.symbol = factory->c_func_name;
        create.params = factory_plan.params;
        probe_gen_detail::ApplyParameterOverrides(create.symbol, create.params);

        ProbeCaseSpec factory_case;
        factory_case.id = class_info.name + "/factory";
        factory_case.class_name = class_info.name;
        factory_case.action = "factory_nonnull";
        factory_case.create = create;
        factory_case.probe = create;
        factory_case.returns = "object";
        factory_case.expect = "non_null";
        cases.push_back(factory_case);

        std::string getter_kind;
        const FunctionDecl* const getter = FindScalarGetter(class_info, getter_kind);
        if (getter != nullptr)
        {
            ProbeCaseSpec getter_case;
            getter_case.id = class_info.name + "/getter/" + getter->method_name;
            getter_case.class_name = class_info.name;
            getter_case.action = "getter_scalar";
            getter_case.create = create;
            getter_case.probe.symbol = getter->c_func_name;
            getter_case.returns = getter_kind;
            cases.push_back(getter_case);
        }

        const FunctionDecl* roundtrip_getter = nullptr;
        std::string roundtrip_kind;
        CallPlan setter_plan;
        const FunctionDecl* const setter =
            FindRoundTrip(class_info, roundtrip_getter, roundtrip_kind, setter_plan);
        if (setter != nullptr && roundtrip_getter != nullptr)
        {
            ProbeCaseSpec roundtrip_case;
            roundtrip_case.id = class_info.name + "/roundtrip/" + setter->method_name;
            roundtrip_case.class_name = class_info.name;
            roundtrip_case.action = "setter_roundtrip";
            roundtrip_case.create = create;
            roundtrip_case.probe.symbol = setter->c_func_name;
            roundtrip_case.probe.params = setter_plan.params;
            roundtrip_case.verify.symbol = roundtrip_getter->c_func_name;
            roundtrip_case.returns = roundtrip_kind;
            roundtrip_case.expect = "value_roundtrip";
            cases.push_back(std::move(roundtrip_case));
        }

        const FunctionDecl* const destructor = FindDestructor(class_info);
        if (destructor != nullptr)
        {
            const CallPlan destructor_plan = PlanCall(*destructor);
            if (destructor_plan.ok)
            {
                ProbeCaseSpec dispose_case;
                dispose_case.id = class_info.name + "/dispose";
                dispose_case.class_name = class_info.name;
                dispose_case.action = "dispose";
                dispose_case.create = create;
                dispose_case.verify.symbol = destructor->c_func_name;
                dispose_case.verify.params = destructor_plan.params;
                dispose_case.expect = "disposed";
                cases.push_back(std::move(dispose_case));
            }
        }

        const FunctionDecl* owned_destructor = nullptr;
        const FunctionDecl* const owned_return =
            FindDisposableOwnedReturn(class_info, by_name, owned_destructor);
        if (owned_return != nullptr && owned_destructor != nullptr)
        {
            const CallPlan owned_plan = PlanCall(*owned_return);
            ProbeCaseSpec owned_case;
            owned_case.id = class_info.name + "/owned/" + owned_return->method_name;
            owned_case.class_name = class_info.name;
            owned_case.action = "owned_return_dispose";
            owned_case.create = create;
            owned_case.probe.symbol = owned_return->c_func_name;
            owned_case.probe.params = owned_plan.params;
            owned_case.verify.symbol = owned_destructor->c_func_name;
            owned_case.returns = "object";
            owned_case.expect = "owned_disposed";
            cases.push_back(std::move(owned_case));
        }

        for (const FunctionDecl* const hook: SortedByName(class_info, false))
        {
            if (!IsHookSetter(*hook))
            {
                continue;
            }
            const std::string hook_name = hook->method_name.substr(5);  // past "SetOn"
            const CallPlan hook_plan = PlanCall(*hook);

            ProbeCaseSpec install_case;
            install_case.id = class_info.name + "/hook-install/" + hook->method_name;
            install_case.class_name = class_info.name;
            install_case.action = "hook_install";
            install_case.create = create;
            install_case.probe.symbol = hook->c_func_name;
            install_case.probe.params = hook_plan.params;
            install_case.expect = "installed";
            cases.push_back(install_case);

            const std::string result_name = hook->method_name + "Result";
            for (const FunctionDecl& function: class_info.methods)
            {
                if (function.method_name != result_name)
                {
                    continue;
                }
                const CallPlan result_plan = PlanCall(function);
                if (!result_plan.ok || !result_plan.has_receiver || result_plan.params.size() != 1)
                {
                    continue;
                }
                const std::string& param_kind = result_plan.params[0].kind;
                if (!IsScalarKind(param_kind) && param_kind != "string")
                {
                    continue;
                }
                ProbeCaseSpec result_case;
                result_case.id = class_info.name + "/hook-result/" + function.method_name;
                result_case.class_name = class_info.name;
                result_case.action = "hook_result";
                result_case.create = create;
                result_case.probe.symbol = function.c_func_name;
                result_case.probe.params = result_plan.params;
                result_case.expect = "installed";
                cases.push_back(std::move(result_case));
                break;
            }

            // The base fallback carries the hooked method's name plus `Base` — either
            // `<Hook>Base` or the helper-prefixed spelling (`kwxDialogOnXBase`).
            std::string base_name;
            for (const FunctionDecl& function: class_info.methods)
            {
                if (!function.method_name.ends_with(hook_name + "Base") ||
                    function.is_constructor || function.is_destructor)
                {
                    continue;
                }
                const CallPlan base_plan = PlanCall(function);
                if (!base_plan.ok || !base_plan.has_receiver)
                {
                    continue;
                }
                base_name = function.method_name;
                ProbeCaseSpec base_case;
                base_case.id = class_info.name + "/hook-base/" + base_name;
                base_case.class_name = class_info.name;
                base_case.action = "hook_base";
                base_case.create = create;
                base_case.probe.symbol = function.c_func_name;
                base_case.probe.params = base_plan.params;
                base_case.returns = ReturnKind(function.return_type);
                cases.push_back(std::move(base_case));
                break;
            }

            std::vector<std::string> invoke_names;
            invoke_names.push_back(hook_name);
            if (hook_name.starts_with("On"))
            {
                invoke_names.push_back(hook_name.substr(2));
            }
            else
            {
                invoke_names.push_back("On" + hook_name);
            }
            CallPlan invoke_plan;
            const FunctionDecl* const invoke_target =
                FindOnChain(class_info.name, invoke_names, by_name, invoke_plan);
            if (invoke_target != nullptr)
            {
                ProbeCaseSpec invoke_case;
                invoke_case.id = class_info.name + "/hook-invoke/" + invoke_target->method_name;
                invoke_case.class_name = class_info.name;
                invoke_case.action = "hook_invoke";
                invoke_case.create = create;
                invoke_case.probe.symbol = hook->c_func_name;
                invoke_case.probe.params = hook_plan.params;
                invoke_case.verify.symbol = invoke_target->c_func_name;
                invoke_case.verify.params = invoke_plan.params;
                invoke_case.returns = ReturnKind(invoke_target->return_type);
                invoke_case.expect = "callback_fired";
                cases.push_back(std::move(invoke_case));
            }
        }

        ++class_count;
    }

    // Stable output: the corpus is a review artifact, so the ordering must not follow
    // declaration order in the headers.
    std::ranges::sort(cases,
                      [](const ProbeCaseSpec& left, const ProbeCaseSpec& right)
                      {
                          return left.id < right.id;
                      });

    std::vector<ProbeCaseSpec> kept;
    size_t omitted_cases = 0;
    for (ProbeCaseSpec& generated: cases)
    {
        generated.boot = probe_gen_detail::NeedsAppBoot(generated.class_name) ? "app" : "none";
        if (!probe_gen_detail::SkipReason(generated.id).empty())
        {
            ++omitted_cases;
            continue;
        }
        const std::string expected_reason = probe_gen_detail::ExpectedAssertReason(generated.id);
        if (!expected_reason.empty())
        {
            generated.assert_mode = 2;
            generated.assert_reason = expected_reason;
        }
        kept.push_back(std::move(generated));
    }
    cases = std::move(kept);

    for (const ProbeCaseSpec& generated: cases)
    {
        ++action_counts[generated.action];
    }

    std::string document = "{\n";
    document += "  \"generated_by\": \"kwxgen probe-gen\",\n";
    document += std::format("  \"case_count\": {},\n", cases.size());
    document += "  \"cases\": [\n";
    for (size_t index = 0; index < cases.size(); ++index)
    {
        std::string line;
        const glz::error_ctx errc = glz::write<glz::opts { .prettify = false }>(cases[index], line);
        if (errc)
        {
            std::println(stderr, "Error: JSON serialization failed for {}", cases[index].id);
            return 1;
        }
        document += "    ";
        document += line;
        if (index + 1 < cases.size())
        {
            document += ',';
        }
        document += '\n';
    }
    document += "  ]\n}\n";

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
    ConditionalFileWriter writer(out_path);
    if (!writer.is_open())
    {
        std::println(stderr, "Error: cannot open output file {}", out_path.string());
        return 1;
    }
    writer << document;
    // Flush returns false both for "unchanged" and for "write failed"; the writer prints the
    // failure itself, so the exit code only depends on whether the corpus reached the disk.
    std::ignore = writer.Flush();

    std::println(stderr, "probe-gen: {} cases across {} classes", cases.size(), class_count);
    for (const std::pair<const std::string, size_t>& entry: action_counts)
    {
        std::println(stderr, "  {:<22} {}", entry.first, entry.second);
    }
    std::println(stderr,
                 "  omitted: {} window-derived classes, {} classes without an expressible "
                 "factory, {} unprobeable cases",
                 window_skipped, no_factory_skipped, omitted_cases);
    std::println(stderr, "{}",
                 writer.WasWritten() ? "Corpus written to " + out_path.string() :
                                       "Corpus unchanged: " + out_path.string());
    return 0;
}
