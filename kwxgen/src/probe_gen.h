/////////////////////////////////////////////////////////////////////////////
// Purpose:   `kwxgen probe-gen` — behaviour-probe corpus from the parsed model
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

// Emits `tests/surface/probe_cases.json`, the corpus `tests/checks/surface_fidelity.py`
// executes — one case per (class, behaviour) pair. Everything in the file is derived from
// the parsed model; a case whose call the model cannot express is omitted rather than
// guessed, so the corpus never invents an argument value the headers do not support.
//
// Case families (the shared vocabulary lives in `tests/checks/_probe_actions.py`):
//
//   factory_nonnull      `<Class>_Create(...)` returns a non-null instance
//   getter_scalar        a receiver-only `Get*`/`Is*` call returns without asserting
//   setter_roundtrip     `Set<Name>(value)` then `Get<Name>()` returns the value
//   dispose              `<Class>_Delete(instance)` releases the instance it created
//   owned_return_dispose an owned (`TClassOwned`) return is non-null and deleted once
//   hook_install         `<Class>_SetOn<Hook>(instance, callback)` installs a callback
//   hook_result          `<Class>_SetOn<Hook>Result(instance, value)` publishes a result
//   hook_base            the `<Hook>Base` fallback runs on the hooked receiver
//   hook_invoke          the hooked virtual, reached through its own wrapper, calls back
//
// A case carries `id`, `class`, `action`, `boot` (`app` by default; `none` for the
// application-lifecycle families that create the process wxApp themselves), `assert_mode`
// (1 by default), `assert_reason` (empty unless `assert_mode` is 2), the factory call the
// action needs (`create`), the call
// under test (`probe`), an optional second call (`verify`), the probe's return kind
// (`returns`) and the expectation the action enforces (`expect`). The record is uniform —
// every case has every key — so a reader never has to distinguish "absent" from "empty".
//
// Selection rules (all model-derived; no hand-maintained class list):
//   * a window-derived class needs a parent window and a running wxApp, neither of which
//     the model can describe, so it contributes no case;
//   * a factory must return the instance (`TClass(...)`, `TClassOwned(...)` or `void*`) and
//     every parameter must be expressible as a probe argument: a plain scalar, `void*`,
//     `TString`, or the `TRect`/`TPoint`/`TSize` group that crosses as plain integers. A
//     `TClass(...)`/`TClassOwned(...)` parameter needs an object the model cannot supply,
//     so the constructor is skipped;
//   * a hook case is emitted only when the model carries the matching install setter, and
//     the invoke/base cases only when the model carries a wrapper that can drive them.
//
// `--headers` and `--defs` default to `include` and `src/kwx_defs.cpp`, which is what the
// documented command line assumes (`kwxgen probe-gen --out tests/surface/probe_cases.json`).

#include <string>
#include <vector>

#include <glaze/json.hpp>

// One argument slot in the C calling convention. `TRect`/`TPoint`/`TSize` parameters are
// expanded by the generator, so a case never has to describe a struct crossing the boundary.
struct ProbeParamSpec
{
    std::string kind;    // int|uint|long|ulong|short|int64|uint8|size|double|float|ptr|string
    double value = 0.0;  // numeric default; ignored for `ptr` (null) and `string` (empty)

    struct glaze
    {
        using T = ProbeParamSpec;
        static constexpr auto value = glz::object("kind", &T::kind, "value", &T::value);
    };
};

struct ProbeCallSpec
{
    std::string symbol;                  // the exported C symbol
    std::vector<ProbeParamSpec> params;  // arguments after the receiver (if any)

    struct glaze
    {
        using T = ProbeCallSpec;
        static constexpr auto value = glz::object("symbol", &T::symbol, "params", &T::params);
    };
};

struct ProbeCaseSpec
{
    std::string id;            // stable `<class>/<family>[/<member>]` key
    std::string class_name;    // JSON key `class`
    std::string action;        // a key in tests/checks/_probe_actions.py ACTIONS
    std::string boot = "app";  // `app` boots wxApp first; `none` for app-lifecycle cases
    int assert_mode = 1;       // 1 = record, 2 = disabled (only with a reason)
    std::string assert_reason;
    ProbeCallSpec create;  // the factory the action calls first
    ProbeCallSpec probe;   // the call under test
    ProbeCallSpec verify;  // optional second call (round-trip getter / delete / invoke)
    std::string returns;   // void|int|...|object|string — `probe`'s C return kind
    std::string expect;    // non_null|value_roundtrip|disposed|owned_disposed|
                           // installed|callback_fired|"" (no expectation)

    struct glaze
    {
        using T = ProbeCaseSpec;
        static constexpr auto value =
            glz::object("id", &T::id, "class", &T::class_name, "action", &T::action, "boot",
                        &T::boot, "assert_mode", &T::assert_mode, "assert_reason",
                        &T::assert_reason, "create", &T::create, "probe", &T::probe, "verify",
                        &T::verify, "returns", &T::returns, "expect", &T::expect);
    };
};

struct ProbeGenOptions
{
    std::string headers_dir;  // --headers (the kwxFFI include tree)
    std::string defs_file;    // --defs
    std::string out_path;     // --out (the generated corpus)
};

// Returns 0 when the corpus was generated (or was already byte-identical), 1 on a setup
// failure: an unreadable model, no expressible class, or an unwritable `--out`.
int RunProbeGen(const ProbeGenOptions& options);
