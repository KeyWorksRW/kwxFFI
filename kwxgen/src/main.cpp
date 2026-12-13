/////////////////////////////////////////////////////////////////////////////
// Purpose:   Entry point for the kwxgen FFI code generator
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

// Require C++23 or later — all major compilers are covered:
//   MSVC uses _MSVC_LANG (more reliable than __cplusplus without /Zc:__cplusplus)
//   GCC, Clang, and others use __cplusplus
#if defined(_MSVC_LANG)
    #if _MSVC_LANG < 202302L
        #error "C++23 or later is required to build this project. Please upgrade your compiler."
    #endif
#elif (__cplusplus < 202101L)
    #error "C++23 or later is required to build this project. Please upgrade your compiler."
#endif

// Example kwxgen.config.json (all fields are optional; command-line args override):
//
// {
//     "command": "generate",
//     "headers_dir": "../kwxFFI/include",
//     "defs_file": "../kwxFFI/kwx_defs.h",
//     "out_path": "./generated",
//     "verify_dir": "./reference",
//     "manifest_file": "./manifest.json",
//     "lib_name": "kwxFFI",
//     "profile": "gui",
//     "exports": false
// }

#include "audit_samples.h"
#include "class_parser.h"
#include "constants_parser.h"
#include "dedupe.h"
#include "defs_parser.h"
#include "deno_check.h"
#include "emitter.h"
#include "events_parser.h"
#include "exports_gen.h"
#include "file_writer.h"
#include "hook_signatures.h"
#include "json_dump.h"
#include "keys_parser.h"
#include "lang/lang_common.h"
#include "lang/lang_cpphost.h"
#include "lang/lang_fortran.h"
#include "lang/lang_go.h"
#include "lang/lang_julia.h"
#include "lang/lang_lua_capi.h"
#include "lang/lang_luajit.h"
// #include "lang/lang_perl.h"
#include "kwxgen_version.h"
#include "lang/lang_rust.h"
#include "lang/lang_typescript.h"
#include "md_files_gen.h"
#include "member_inventory.h"
#include "mixin_report.h"
#include "model.h"
#include "probe_gen.h"
#include "profile.h"
#include "sample_gate.h"
#include "surface_gen.h"
#include "surface_json.h"
#include "ui_descriptor.h"
#include "verify.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <print>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <vector>

#include <glaze/json.hpp>

namespace fs = std::filesystem;

// Command names
static constexpr std::string_view CMD_PARSE = "parse";
static constexpr std::string_view CMD_GENERATE = "generate";
static constexpr std::string_view CMD_GENERATE_APP = "generate-app";
static constexpr std::string_view CMD_VERIFY = "verify";
static constexpr std::string_view CMD_CHECK = "check";
static constexpr std::string_view CMD_EXPORTS = "exports";
static constexpr std::string_view CMD_DIFF = "diff";
static constexpr std::string_view CMD_LANGS = "langs";
static constexpr std::string_view CMD_PROFILES = "profiles";
static constexpr std::string_view CMD_ALL_MD_FILES = "all_md_files";
static constexpr std::string_view CMD_COVERAGE = "coverage";
static constexpr std::string_view CMD_AUDIT_SAMPLES = "audit-samples";
static constexpr std::string_view CMD_MEMBER_INVENTORY = "member-inventory";
static constexpr std::string_view CMD_SURFACE_GEN = "surface-gen";
static constexpr std::string_view CMD_SAMPLE_GATE = "sample-gate";
static constexpr std::string_view CMD_EMIT_UI = "emit-ui";
static constexpr std::string_view CMD_CHECK_UI = "check-ui";
static constexpr std::string_view CMD_MIXIN_REPORT = "mixin-report";
static constexpr std::string_view CMD_PROBE_GEN = "probe-gen";
static constexpr std::string_view CMD_VERSION = "version";

// Argument flags
static constexpr std::string_view ARG_HEADERS = "--headers";
static constexpr std::string_view ARG_DEFS = "--defs";
static constexpr std::string_view ARG_OUT = "--out";
static constexpr std::string_view ARG_LANG = "--lang";
static constexpr std::string_view ARG_DIR = "--dir";
static constexpr std::string_view ARG_MANIFEST = "--manifest";
static constexpr std::string_view ARG_LIBNAME = "--libname";
static constexpr std::string_view ARG_PROFILE = "--profile";
static constexpr std::string_view ARG_EXPORTS_FLAG = "--exports";
static constexpr std::string_view ARG_ALL_MD_FILES = "--amdfiles";
static constexpr std::string_view ARG_DENO = "--deno";
static constexpr std::string_view ARG_DENO_CONFIG = "--deno-config";
static constexpr std::string_view ARG_DENO_LOG = "--deno-log";
static constexpr std::string_view ARG_DENO_CHECK = "--deno-check";
static constexpr std::string_view ARG_RENAME_REPORT = "--rename-report";
static constexpr std::string_view ARG_CONSTANTS_VALUES = "--constants-values";
static constexpr std::string_view ARG_JSON = "--json";
static constexpr std::string_view ARG_INVENTORY = "--inventory";
static constexpr std::string_view ARG_REQUIRE_PARITY = "--require-parity";
static constexpr std::string_view ARG_IR = "--ir";
static constexpr std::string_view ARG_DESCRIPTOR = "--descriptor";
static constexpr std::string_view ARG_VERIFY_FLAG = "--verify";
static constexpr std::string_view ARG_CLASSES = "--classes";
static constexpr std::string_view ARG_SAMPLES = "--samples";
static constexpr std::string_view ARG_WX_HEADERS = "--wx-headers";
static constexpr std::string_view ARG_REQUIRE_ZERO = "--require-zero";
static constexpr std::string_view ARG_ONLY_SAMPLE = "--only-sample";
static constexpr std::string_view ARG_REQUIRE_COVERED = "--require-covered";
static constexpr std::string_view ARG_ANNOTATIONS = "--annotations";
static constexpr std::string_view ARG_DECL_OUT = "--decl-out";
static constexpr std::string_view ARG_IMPL_OUT = "--impl-out";
static constexpr std::string_view ARG_CHECK_FLAG = "--check";
static constexpr std::string_view ARG_WX_SURFACE = "--wx_surface";
static constexpr std::string_view ARG_COMPILE_FLAG = "--compile";
static constexpr std::string_view ARG_TOOLCHAIN = "--toolchain";
static constexpr std::string_view ARG_COMPILER_LINES = "--compiler-lines";
static constexpr std::string_view ARG_ASSERT = "--assert";
static constexpr std::string_view ARG_VERSION_FLAG = "--version";
static constexpr std::string_view STDOUT_MARKER = "-";

static void PrintUsage(const char* prog_name)
{
    std::println(stderr, "Usage:");
    std::println(stderr, "  {} parse    --headers <dir> --defs <file> [--out <file>]", prog_name);
    std::println(
        stderr,
        "  {} generate --headers <dir> --defs <file> --lang <lang> --out <dir> [--exports] "
        "[--check] [--wx_surface <dir>]",
        prog_name);
    std::println(stderr,
                 "  {} generate --headers <dir> --defs <file> --lang all --wx_surface <dir>",
                 prog_name);
    std::println(
        stderr,
        "  {} generate-app --headers <dir> --defs <file> --lang <lang> [--out <dir>] [--check]",
        prog_name);
    std::println(stderr,
                 "  {} generate-app --headers <dir> --defs <file> --lang cpp --out <dir> [--check]",
                 prog_name);
    std::println(stderr, "  {} verify   --headers <dir> --defs <file> --lang <lang> --dir <dir>",
                 prog_name);
    std::println(
        stderr, "  {} check    --headers <dir> --defs <file> [--deno <exe>] [--deno-config <file>]",
        prog_name);
    std::println(stderr, "  Available langs: fortran go julia lua lua_capi rust typescript");
    std::println(stderr,
                 "  Host backend (generate-app only): cpp \u2014 the kwxApp_* bridge compiled into "
                 "kwxFFI");
    std::println(stderr, "  {} exports  --headers <dir> --defs <file> --out <dir>", prog_name);
    std::println(stderr, "  {} diff     --headers <dir> --manifest <file>", prog_name);
    std::println(stderr, "  {} langs", prog_name);
    std::println(stderr, "  {} profiles", prog_name);
    std::println(stderr,
                 "  {} coverage --headers <dir> --defs <file> [--lang <lang>] [--profile <name>] "
                 "[--json <file>] [--inventory <file>] [--require-parity]",
                 prog_name);
    std::println(stderr,
                 "  {} emit-ui  --headers <dir> --defs <file> --lang <lang> [--profile <name>] "
                 "[--classes auto|<file>|form] [--out <file>|-] [--verify]",
                 prog_name);
    std::println(stderr, "  {} check-ui --lang <lang> --ir <file> --descriptor <file>", prog_name);
    std::println(
        stderr,
        "  {} audit-samples --headers <dir> --defs <file> --samples <dir> [--samples <dir> "
        "...] --out <dir> [--lang <lang>] [--only-sample <name>] [--require-zero] "
        "[--wx-headers <dir>]",
        prog_name);
    std::println(stderr,
                 "  {} member-inventory --headers <dir> --defs <file> --wx-headers <dir> "
                 "[--classes demand|<file>] --out <file> [--require-covered]",
                 prog_name);
    std::println(stderr,
                 "  {} mixin-report --headers <dir> --defs <file> --wx-headers <dir> "
                 "[--out <file>]",
                 prog_name);
    std::println(stderr, "  {} probe-gen --out <file> [--headers <dir>] [--defs <file>]",
                 prog_name);
    std::println(stderr,
                 "  {} surface-gen --headers <dir> --defs <file> --wx-headers <dir> "
                 "--classes <file> --annotations <file> --decl-out <dir> --impl-out <dir> "
                 "[--check]",
                 prog_name);
    std::println(stderr,
                 "  {} sample-gate --headers <dir> --defs <file> --lang <lang> --samples <dir> "
                 "... --out <dir> [--compile] [--toolchain <exe>] [--only-sample <name>] "
                 "[--compiler-lines <n>]",
                 prog_name);
    std::println(stderr, "  {} version [--assert <file>]", prog_name);
    std::println(stderr, "  {} --version  print the kwxgen version and exit", prog_name);
    std::println(stderr, "");
    std::println(stderr, "Global options (for generate/generate-app/verify):");
    std::println(
        stderr,
        "  --libname <name>   Runtime shared-library name in generated bindings (default: kwxFFI)");
    std::println(stderr,
                 "  --profile <name>   Surface profile: full or gui (default: full; run "
                 "`{} profiles`)",
                 prog_name);
    std::println(stderr,
                 "  --exports          Also generate platform export files (.def/.map/.exp)");
    std::println(stderr,
                 "  --check            Compare the generated tree with the target directory and "
                 "exit non-zero on any difference (never writes the target); each command judges "
                 "only its own surface (API tree or app tree), and the two commands may share "
                 "one directory");
    std::println(stderr, "  --out <dir>        For generate-app: defaults to app_out_path in "
                         "kwxgen.config.json");
    std::println(
        stderr,
        "  --deno-check       Run `deno check` on the generated TypeScript output during verify");
    std::println(stderr, "  --deno <exe>       deno executable to use (default: deno)");
    std::println(stderr, "  --deno-config <f>  deno.jsonc import map (default: generated shim)");
    std::println(stderr,
                 "  --deno-log <file>  write the complete deno diagnostic output to <file>");
    std::println(stderr,
                 "  --rename-report <f>  write a JSON report of TypeScript member renames to "
                 "<f>");
    std::println(stderr,
                 "  --constants-values <file>  NAME<TAB>VALUE dump used to emit true `const` "
                 "declarations");
    std::println(stderr,
                 "  --wx_surface <dir>  generate: write <dir>/<lang>_surface.json describing the "
                 "surface this run emitted; with --lang all, one manifest per language");
}

struct Args
{
    std::string command;
    std::string headers_dir;
    std::string defs_file;
    std::string out_path;      // file for parse, dir for generate
    std::string app_out;       // --out for generate-app, resolved from app_out_path
    std::string app_out_path;  // kwxgen.config.json only; resolved into app_out by the loader
    std::string lang;
    // True only when --lang came from the command line.  `coverage` must ignore a config-file
    // `lang`, which describes the repository's own generate-app target, not the report scope.
    bool lang_from_cli = false;
    std::string verify_dir;
    std::string manifest_file;
    std::string lib_name = "kwxFFI";       // --libname
    std::string profile;                   // --profile (empty means the language default)
    bool exports = false;                  // --exports
    std::string deno_exe = "deno";         // --deno
    std::string deno_config;               // --deno-config
    std::string deno_log;                  // --deno-log
    std::string rename_report;             // --rename-report (TypeScript only)
    bool deno_check = false;               // --deno-check
    std::string constants_values;          // --constants-values (NAME<TAB>VALUE dump)
    std::string json_path;                 // --json (coverage report)
    std::string inventory_path;            // --inventory (coverage Markdown table)
    bool require_parity = false;           // --require-parity (coverage gate)
    std::string ir_path;                   // --ir (check-ui project IR)
    std::string descriptor_path;           // --descriptor (check-ui UI descriptor)
    bool verify_ui = false;                // --verify flag for emit-ui
    std::string classes = "auto";          // --classes (emit-ui: auto|<file>|form)
    std::vector<std::string> sample_dirs;  // --samples (repeatable, audit-samples)
    std::string wx_headers;                // --wx-headers (audit-samples/member-inventory)
    bool require_zero = false;             // --require-zero (audit-samples)
    std::string only_sample;               // --only-sample (audit-samples)
    bool require_covered = false;          // --require-covered (member-inventory)
    std::string annotations;               // --annotations (surface-gen)
    std::string decl_out;                  // --decl-out (surface-gen)
    std::string impl_out;                  // --impl-out (surface-gen)
    bool check_tree = false;               // --check (surface-gen)
    std::string wx_surface;                // --wx_surface (generate: manifest directory)
    bool sample_gate_compile = false;      // --compile (sample-gate)
    int compiler_lines = 25;               // --compiler-lines (sample-gate)
    std::string toolchain;                 // --toolchain (sample-gate)
    std::string version_assert_path;       // --assert (version: kwxgen.version pin file)
};

static constexpr std::string_view CONFIG_FILE_NAME = "kwxgen.config.json";

// Load Args from kwxgen.config.json in the current directory (if it exists).
// Returns false only on parse errors; a missing config file is not an error.
static bool LoadConfigFile(Args& args)
{
    const fs::path config_path = fs::current_path() / CONFIG_FILE_NAME;
    if (!fs::exists(config_path))
    {
        return true;
    }

    std::string buffer;
    const glz::error_ctx errc = glz::read_file_json<glz::opts { .error_on_unknown_keys = false }>(
        args, config_path.string(), buffer);
    if (errc)
    {
        std::println(stderr, "Error reading {}: {}", config_path.string(),
                     glz::format_error(errc, buffer));
        return false;
    }

    std::println(stderr, "Loaded config from {}", config_path.string());

    // app_out_path is relative to the config file, so a consumer repo can keep its own
    // layout without kwxgen depending on the current directory.
    if (!args.app_out_path.empty())
    {
        args.app_out = (config_path.parent_path() / args.app_out_path).lexically_normal().string();
    }
    return true;
}

// Read one --classes file: one class name per line.  Blank lines and lines whose first
// non-space character is '#' are skipped; a trailing '\r' and surrounding whitespace are
// stripped so a CRLF file from Windows parses the same as an LF file.
[[nodiscard]] static bool ReadClassNamesFile(const std::string& path,
                                             std::vector<std::string>& class_names)
{
    std::ifstream input(path);
    if (!input.is_open())
    {
        std::println(stderr, "Error: cannot read classes file '{}'", path);
        return false;
    }

    std::string line;
    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        const size_t first_char = line.find_first_not_of(" \t\v\f");
        if (first_char == std::string::npos)
        {
            continue;
        }
        if (line[first_char] == '#')
        {
            continue;
        }
        const size_t last_char = line.find_last_not_of(" \t\v\f");
        class_names.push_back(line.substr(first_char, (last_char - first_char) + 1));
    }
    return true;
}

[[nodiscard]] static bool ParseArgs(int argc, char* argv[], Args& args)
{
    if (argc < 2)
    {
        // If a config file already set the command, no command-line args are needed.
        return !args.command.empty();
    }

    args.command = argv[1];
    if (args.command == ARG_ALL_MD_FILES)
    {
        args.command = CMD_ALL_MD_FILES;
    }
    else if (args.command == ARG_VERSION_FLAG)
    {
        // `kwxgen --version` — the flag is only recognised as the command word, so it can never
        // be mistaken for a flag of `generate`/`generate-app`.
        args.command = CMD_VERSION;
    }

    for (int i = 2; i < argc; ++i)
    {
        const std::string argument = argv[i];
        if (argument == ARG_HEADERS && i + 1 < argc)
        {
            args.headers_dir = argv[++i];
        }
        else if (argument == ARG_DEFS && i + 1 < argc)
        {
            args.defs_file = argv[++i];
        }
        else if (argument == ARG_OUT && i + 1 < argc)
        {
            args.out_path = argv[++i];
            // `generate-app` takes its target from this flag too.  A config file's `out_path`
            // names the API tree, so it is never a fallback for the app output.
            args.app_out = args.out_path;
        }
        else if (argument == ARG_LANG && i + 1 < argc)
        {
            args.lang = argv[++i];
            args.lang_from_cli = true;
        }
        else if (argument == ARG_DIR && i + 1 < argc)
        {
            args.verify_dir = argv[++i];
        }
        else if (argument == ARG_MANIFEST && i + 1 < argc)
        {
            args.manifest_file = argv[++i];
        }
        else if (argument == ARG_LIBNAME && i + 1 < argc)
        {
            args.lib_name = argv[++i];
        }
        else if (argument == ARG_PROFILE && i + 1 < argc)
        {
            args.profile = argv[++i];
        }
        else if (argument == ARG_EXPORTS_FLAG)
        {
            args.exports = true;
        }
        else if (argument == ARG_DENO && i + 1 < argc)
        {
            args.deno_exe = argv[++i];
        }
        else if (argument == ARG_DENO_CONFIG && i + 1 < argc)
        {
            args.deno_config = argv[++i];
        }
        else if (argument == ARG_DENO_LOG && i + 1 < argc)
        {
            args.deno_log = argv[++i];
        }
        else if (argument == ARG_DENO_CHECK)
        {
            args.deno_check = true;
        }
        else if (argument == ARG_RENAME_REPORT && i + 1 < argc)
        {
            args.rename_report = argv[++i];
        }
        else if (argument == ARG_CONSTANTS_VALUES && i + 1 < argc)
        {
            args.constants_values = argv[++i];
        }
        else if (argument == ARG_JSON && i + 1 < argc)
        {
            args.json_path = argv[++i];
        }
        else if (argument == ARG_INVENTORY && i + 1 < argc)
        {
            args.inventory_path = argv[++i];
        }
        else if (argument == ARG_REQUIRE_PARITY)
        {
            args.require_parity = true;
        }
        else if (argument == ARG_IR && i + 1 < argc)
        {
            args.ir_path = argv[++i];
        }
        else if (argument == ARG_DESCRIPTOR && i + 1 < argc)
        {
            args.descriptor_path = argv[++i];
        }
        else if (argument == ARG_CLASSES && i + 1 < argc)
        {
            args.classes = argv[++i];
        }
        else if (argument == ARG_SAMPLES && i + 1 < argc)
        {
            args.sample_dirs.emplace_back(argv[++i]);
        }
        else if (argument == ARG_WX_HEADERS && i + 1 < argc)
        {
            args.wx_headers = argv[++i];
        }
        else if (argument == ARG_ONLY_SAMPLE && i + 1 < argc)
        {
            args.only_sample = argv[++i];
        }
        else if (argument == ARG_REQUIRE_ZERO)
        {
            args.require_zero = true;
        }
        else if (argument == ARG_REQUIRE_COVERED)
        {
            args.require_covered = true;
        }
        else if (argument == ARG_ANNOTATIONS && i + 1 < argc)
        {
            args.annotations = argv[++i];
        }
        else if (argument == ARG_DECL_OUT && i + 1 < argc)
        {
            args.decl_out = argv[++i];
        }
        else if (argument == ARG_IMPL_OUT && i + 1 < argc)
        {
            args.impl_out = argv[++i];
        }
        else if (argument == ARG_CHECK_FLAG)
        {
            args.check_tree = true;
        }
        else if (argument == ARG_WX_SURFACE && i + 1 < argc)
        {
            args.wx_surface = argv[++i];
        }
        else if (argument == ARG_COMPILE_FLAG)
        {
            args.sample_gate_compile = true;
        }
        else if (argument == ARG_TOOLCHAIN && i + 1 < argc)
        {
            args.toolchain = argv[++i];
        }
        else if (argument == ARG_COMPILER_LINES && i + 1 < argc)
        {
            const std::string value_text = argv[++i];
            int value = 0;
            const char* const value_begin = value_text.data();
            const char* const value_end = value_begin + value_text.size();
            const std::from_chars_result parse_result =
                std::from_chars(value_begin, value_end, value);
            if (parse_result.ec != std::errc() || parse_result.ptr != value_end)
            {
                std::println(stderr, "Error: --compiler-lines requires an integer");
                return false;
            }
            args.compiler_lines = value;
        }
        else if (argument == ARG_ASSERT && i + 1 < argc)
        {
            args.version_assert_path = argv[++i];
        }
        else if (argument == ARG_VERIFY_FLAG)
        {
            args.verify_ui = true;
        }
        else if (argument == ARG_ALL_MD_FILES)
        {
            // Override command — generate all markdown docs instead of code
            args.command = CMD_ALL_MD_FILES;
        }
        else
        {
            std::println(stderr, "Unknown argument: {}", argument);
            return false;
        }
    }
    return true;
}

// `kwxgen version` prints one line; with --assert it reads a consumer's `kwxgen.version` pin and
// compares only the MAJOR component, because only a major change can break a consumer that was
// regenerated against an older tool.
static int RunVersionCommand(const Args& args)
{
    if (args.version_assert_path.empty())
    {
        std::println("kwxgen {}", kKwxgenVersion);
        return 0;
    }

    std::ifstream pin_file(args.version_assert_path);
    if (!pin_file.is_open())
    {
        std::println(stderr, "{}: cannot read kwxgen version pin", args.version_assert_path);
        return 1;
    }

    std::string pinned_version;
    std::string line;
    while (std::getline(pin_file, line))
    {
        // A CRLF pin file from Windows must parse the same as an LF one.
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        const size_t first_char = line.find_first_not_of(" \t\v\f");
        if (first_char == std::string::npos)
        {
            continue;
        }
        if (line[first_char] == '#')
        {
            continue;
        }
        const size_t last_char = line.find_last_not_of(" \t\v\f");
        pinned_version = line.substr(first_char, (last_char - first_char) + 1);
        break;
    }

    if (pinned_version.empty())
    {
        std::println(stderr, "{}: kwxgen version pin is empty", args.version_assert_path);
        return 1;
    }

    // Only the MAJOR component is compared; the rest of the pin is informational.
    const char* const pin_begin = pinned_version.data();
    const char* const pin_end = pin_begin + pinned_version.size();
    int pinned_major = 0;
    const std::from_chars_result parse_result = std::from_chars(pin_begin, pin_end, pinned_major);
    if (parse_result.ec == std::errc() && pinned_major == kKwxgenMajor)
    {
        return 0;
    }

    std::println(stderr, "{}: kwxgen major mismatch: pinned {}, running {}",
                 args.version_assert_path, pinned_version, kKwxgenVersion);
    return 1;
}

// LuaJIT's emitter identifies itself as "lua" - that is the id every command compares
// against (`FindEmitter`, `GeneratedSuffixes`, the emit-ui descriptor check) - so fold the
// descriptive "luajit" spelling onto the canonical name before dispatch.
//
// `lua_capi` is deliberately NOT folded onto `lua`: it is a different output tree for a
// different runtime, and folding it would make `generate --lang lua_capi` overwrite the
// LuaJIT baseline in wx/.
static void NormalizeLanguageName(Args& args)
{
    if (args.lang == "luajit")
    {
        args.lang = "lua";
    }
}

// -------------------------------------------------------------------------
// Emitter registry
// -------------------------------------------------------------------------

static std::vector<std::unique_ptr<LanguageEmitter>> CreateEmitters()
{
    std::vector<std::unique_ptr<LanguageEmitter>> emitters;
    emitters.push_back(std::make_unique<FortranEmitter>());
    emitters.push_back(std::make_unique<GoEmitter>());
    emitters.push_back(std::make_unique<JuliaEmitter>());
    emitters.push_back(std::make_unique<LuaJITEmitter>());
    // The portable Lua backend: the same Lua surface, emitted against typed stubs instead of
    // `ffi.cdef`, into its own output tree (wx_capi/).
    emitters.push_back(std::make_unique<LuaCapiEmitter>());
    // emitters.push_back(std::make_unique<PerlEmitter>());
    emitters.push_back(std::make_unique<TypeScriptEmitter>());
    emitters.push_back(std::make_unique<RustEmitter>());
    // The `cpp` host backend emits the kwxApp_* bridge kwxFFI itself compiles.  It is
    // registered so `generate-app --lang cpp` can find it, and IsConsumerBackend() keeps it out
    // of every command that iterates the consumer language list.
    emitters.push_back(std::make_unique<CppHostEmitter>());
    return emitters;
}

static LanguageEmitter* FindEmitter(const std::vector<std::unique_ptr<LanguageEmitter>>& emitters,
                                    const std::string& name)
{
    for (const auto& emitter: emitters)
    {
        if (emitter->Name() == name)
        {
            return emitter.get();
        }
    }
    return nullptr;
}

// Create `directory` and any missing parents.  The throwing overload of create_directories
// aborts the process when the path cannot be created, which hides the failure behind a crash;
// report it instead so the command exits non-zero with a reason.
[[nodiscard]] static bool CreateDirectoryTree(const fs::path& directory)
{
    std::error_code dir_error;
    fs::create_directories(directory, dir_error);
    if (dir_error)
    {
        std::println(stderr, "Error: cannot create directory {}: {}", directory.string(),
                     dir_error.message());
        return false;
    }
    return true;
}

// -------------------------------------------------------------------------
// Parsers
// -------------------------------------------------------------------------

// Filename suffixes produced by each backend; used by `verify` when comparing a
// generated directory against a reference directory.  Matching on the generated-name
// suffix keeps hand-written files in the same directory out of the comparison.
//
// The Go list covers every non-`_gen.go` file `generate` writes, not just the class files.
// event.go owns releaseEventBindings, which the Delete() of every EvtHandler-derived class
// calls, and types.go owns Point/Size/Rect, which other class files use in signatures; a
// `_gen.go`-only comparison passed while both were stale, so a consumer tree could hold
// regenerated class files referencing helpers its runtime files did not define.
[[nodiscard]] static std::vector<std::string_view> GeneratedSuffixes(std::string_view lang)
{
    if (lang == "typescript")
    {
        return { "_gen.ts", "kwx_constants_table_gen.cpp" };
    }
    if (lang == "fortran")
    {
        return { ".f90" };
    }
    if (lang == "julia")
    {
        return { ".jl" };
    }
    // The LuaJIT emitter's Name() is "lua" (main() maps the "luajit" alias onto it), so
    // `verify --lang lua` reaches this function with "lua" and must not fall through to
    // the Go suffix below.  `lua_capi` emits the same tree shape, so it shares the suffix.
    if (lang == "lua" || lang == "lua_capi")
    {
        return { ".lua" };
    }
    if (lang == "rust")
    {
        return { ".rs" };
    }
    return { "_gen.go", "modalhook.go", "event.go", "types.go" };
}

// Write the complete deno output to log_path.  No-op when no log path was requested.
static void WriteDenoLog(const std::string& output, const std::string& log_path)
{
    if (log_path.empty())
    {
        return;
    }
    std::ofstream log_file(log_path, std::ios::binary | std::ios::trunc);
    if (log_file.is_open())
    {
        log_file << output;
        log_file.close();
    }
    else
    {
        std::println(stderr, "  Warning: could not write deno log to {}", log_path);
    }
}

// deno can emit thousands of diagnostic lines; keep terminal output usable.
static void PrintDenoOutput(const std::string& output, const std::string& log_path)
{
    WriteDenoLog(output, log_path);

    static constexpr size_t MAX_DENO_LINES = 200;
    std::istringstream stream(output);
    std::string line;
    size_t line_count = 0;
    while (std::getline(stream, line))
    {
        if (line_count >= MAX_DENO_LINES)
        {
            if (log_path.empty())
            {
                std::println(stderr, "  ... output truncated ...");
            }
            else
            {
                std::println(stderr, "  ... output truncated, full log: {} ...", log_path);
            }
            break;
        }
        std::println(stderr, "  {}", line);
        ++line_count;
    }
}

// Load the model from the headers directory and the defs file.  Returns false when an input
// that must exist is missing or unreadable (the hook-signature corpus), so a command exits
// non-zero instead of generating from a silently incomplete model.
[[nodiscard]] static bool RunParsers(const fs::path& headers_dir, const fs::path& defs_file,
                                     ParsedFFI& parsed_ffi)
{
    // Parse events
    const fs::path events_file = headers_dir / "kwx_events.h";
    if (fs::exists(events_file))
    {
        parsed_ffi.events = ParseEvents(events_file);
        std::println(stderr, "  Events:         {:L}", parsed_ffi.events.size());
    }
    else
    {
        std::println(stderr, "  Warning: {} not found", events_file.string());
    }

    // Parse keys
    const fs::path keys_file = headers_dir / "kwx_keys.h";
    if (fs::exists(keys_file))
    {
        parsed_ffi.keys = ParseKeys(keys_file);
        std::println(stderr, "  Keys:           {:L}", parsed_ffi.keys.size());
    }
    else
    {
        std::println(stderr, "  Warning: {} not found", keys_file.string());
    }

    // Parse defs constants
    if (fs::exists(defs_file))
    {
        parsed_ffi.constants = ParseDefs(defs_file);
        std::println(stderr, "  Defs constants: {:L}", parsed_ffi.constants.size());
    }
    else
    {
        std::println(stderr, "  Warning: {} not found", defs_file.string());
    }

    // Parse constants header (free functions + WXFFI_EXPORT constants)
    const fs::path constants_file = headers_dir / "kwx_constants.h";
    if (fs::exists(constants_file))
    {
        ConstantsFileResult constants_result = ParseConstants(constants_file);
        parsed_ffi.free_functions = std::move(constants_result.free_functions);
        // Merge WXFFI_EXPORT constants into the constants list
        for (auto& constant: constants_result.constants)
        {
            parsed_ffi.constants.push_back(std::move(constant));
        }
        std::println(stderr, "  Free functions: {:L}", parsed_ffi.free_functions.size());
        std::println(stderr, "  Header consts:  {:L} (merged into constants total: {:L})",
                     constants_result.constants.size(), parsed_ffi.constants.size());
    }
    else
    {
        std::println(stderr, "  Warning: {} not found", constants_file.string());
    }

    // Parse classes
    const fs::path classes_file = headers_dir / "kwx_classes.h";
    if (fs::exists(classes_file))
    {
        ClassParseResult classes_result = ParseClasses(classes_file);
        parsed_ffi.classes = std::move(classes_result.classes);
        parsed_ffi.parent_map = std::move(classes_result.parent_map);
        parsed_ffi.mixin_map = std::move(classes_result.mixin_map);
        parsed_ffi.complete_structs = std::move(classes_result.complete_structs);
        // Merge any free functions (e.g., expPROPSHEET_*) found embedded in kwx_classes.h
        for (auto& func: classes_result.free_functions)
        {
            parsed_ffi.free_functions.push_back(std::move(func));
        }
    }
    else
    {
        std::println(stderr, "  Warning: {} not found", classes_file.string());
    }

    // Every emitter keys its output on the C symbol name, so the repeats the headers can
    // produce (see dedupe.h) must be gone before any emitter sees the model.  Constant-name
    // collisions are resolved in ApplyProfile(), because the export manifests describe the C
    // library's symbol set and must keep both spellings.
    const std::size_t duplicate_count = RemoveDuplicateFunctions(parsed_ffi);
    if (duplicate_count != 0)
    {
        std::println(stderr, "  Duplicate C symbols skipped: {:L}", duplicate_count);
    }

    // The hook-signature corpus is a sibling of the defs file, the same companion-discovery
    // idea ParseDefs() uses for `gen/<stem>_gen.cpp`.  A missing corpus is an error: a consumer
    // that regenerates without it would silently lose every hook's real C shape.
    const fs::path corpus_file = defs_file.parent_path() / "kwx_hook_signatures.tsv";
    std::vector<std::string> corpus_diagnostics;
    std::vector<std::string> corpus_warnings;
    parsed_ffi.hook_signatures =
        ParseHookSignatures(corpus_file, corpus_diagnostics, corpus_warnings);
    for (const std::string& message: corpus_diagnostics)
    {
        std::println(stderr, "  Error: {}", message);
    }
    for (const std::string& message: corpus_warnings)
    {
        std::println(stderr, "  Warning: {}", message);
    }
    if (!corpus_diagnostics.empty())
    {
        return false;
    }
    std::println(stderr, "  Hook signatures: {:L} ({:L} unsupported)",
                 parsed_ffi.hook_signatures.size(),
                 std::ranges::count_if(parsed_ffi.hook_signatures,
                                       [](const HookSignature& signature)
                                       {
                                           return !signature.supported;
                                       }));

    return true;
}

// Parse a NAME<TAB>VALUE dump produced by kwx_constants_dump.  Blank lines and lines
// starting with '#' are ignored.  A malformed value is reported with its line number.
[[nodiscard]] static bool LoadConstantsValues(const std::string& path,
                                              std::unordered_map<std::string, long long>& values)
{
    std::ifstream input(path);
    if (!input.is_open())
    {
        std::println(stderr, "Error: cannot open constants values file '{}'", path);
        return false;
    }

    std::string line;
    long line_number = 0;
    while (std::getline(input, line))
    {
        ++line_number;
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (line.empty() || line.starts_with('#'))
        {
            continue;
        }

        const size_t tab_pos = line.find('\t');
        if (tab_pos == std::string::npos || tab_pos == 0 || tab_pos + 1 >= line.size())
        {
            std::println(stderr, "Error: {}:{}: malformed line '{}' (expected NAME<TAB>VALUE)",
                         path, line_number, line);
            return false;
        }

        const std::string value_text = line.substr(tab_pos + 1);
        long long value = 0;
        const char* const value_begin = value_text.data();
        const char* const value_end = value_begin + value_text.size();
        const std::from_chars_result parse_result = std::from_chars(value_begin, value_end, value);
        if (parse_result.ec != std::errc() || parse_result.ptr != value_end)
        {
            std::println(stderr, "Error: {}:{}: malformed value '{}'", path, line_number,
                         value_text);
            return false;
        }

        values[line.substr(0, tab_pos)] = value;
    }

    std::println(stderr, "  Constant values: {:L} entries from {}", values.size(), path);
    return true;
}

// Apply --constants-values to a freshly parsed model.  No-op when the flag is absent.
[[nodiscard]] static bool ApplyConstantsValues(const Args& args, ParsedFFI& parsed_ffi)
{
    if (args.constants_values.empty())
    {
        return true;
    }
    return LoadConstantsValues(args.constants_values, parsed_ffi.constant_values);
}

// Resolve the effective profile: an explicit --profile wins, otherwise the language default.
// Prints an error and returns an empty string when the requested profile is unknown.
[[nodiscard]] static std::string ResolveProfile(const Args& args)
{
    std::string profile = args.profile;
    if (profile.empty())
    {
        profile = DefaultProfileForLanguage(args.lang);
        return profile;
    }

    if (!IsKnownProfile(profile))
    {
        std::println(stderr, "Error: unknown profile '{}'", profile);
        std::print(stderr, "Available:");
        for (const std::string_view profile_name: ProfileNames())
        {
            std::print(stderr, " {}", profile_name);
        }
        std::println(stderr, "");
        return {};
    }

    return profile;
}

// -------------------------------------------------------------------------
// Coverage reports
// -------------------------------------------------------------------------

// True when class_name appears in either coverage list.
[[nodiscard]] static bool CoverageHasClass(const CoverageInfo& report,
                                           const std::string& class_name)
{
    return std::ranges::find(report.wrapped_classes, class_name) != report.wrapped_classes.end() ||
           std::ranges::find(report.consumer_provided_classes, class_name) !=
               report.consumer_provided_classes.end();
}

// Number of valid model methods a wrapped class must expose: its own valid methods plus the
// valid methods of every mixin it consumes.
[[nodiscard]] static size_t ModelMethodCount(const std::string& class_name, const ParsedFFI& ffi)
{
    size_t model_count = 0;
    for (const auto& cls: ffi.classes)
    {
        if (cls.name != class_name)
        {
            continue;
        }
        for (const auto& func: cls.methods)
        {
            if (IsValidFunction(func))
            {
                ++model_count;
            }
        }
        break;
    }

    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
        ffi.mixin_map.find(class_name);
    if (mixin_iter == ffi.mixin_map.end())
    {
        return model_count;
    }
    for (const std::string& mixin_name: mixin_iter->second)
    {
        for (const auto& cls: ffi.classes)
        {
            if (cls.name != mixin_name)
            {
                continue;
            }
            for (const auto& func: cls.methods)
            {
                if (IsValidFunction(func))
                {
                    ++model_count;
                }
            }
            break;
        }
    }
    return model_count;
}

// Sum the per-class method counts in a report.
[[nodiscard]] static size_t CoverageMethodTotal(const CoverageInfo& report)
{
    size_t method_total = 0;
    for (const auto& [class_name, count]: report.method_counts_by_class)
    {
        std::ignore = class_name;
        method_total += count;
    }
    return method_total;
}

// Print one coverage table row per language backend.
static void PrintCoverageTable(const std::vector<std::pair<std::string, CoverageInfo>>& reports)
{
    std::println("{:<11} | {:>7} | {:>8} | {:>7} | {:>7} | {:>4} | {:>6} | {:>4} | {:>9}", "lang",
                 "wrapped", "consumer", "skipped", "methods", "free", "events", "keys",
                 "constants");
    for (const auto& [language, report]: reports)
    {
        std::println("{:<11} | {:>7} | {:>8} | {:>7} | {:>7} | {:>4} | {:>6} | {:>4} | {:>9}",
                     language, report.wrapped_classes.size(),
                     report.consumer_provided_classes.size(), report.skipped_classes.size(),
                     CoverageMethodTotal(report), report.free_function_count, report.event_count,
                     report.key_count, report.constant_count);
    }
}

// Write a deterministic JSON object keyed by language.  Hand-written because the report has a
// small fixed shape and the command must not depend on the model serializer.
[[nodiscard]] static std::string
    CoverageJson(const std::vector<std::pair<std::string, CoverageInfo>>& reports)
{
    std::ostringstream json;
    // The program-local locale adds digit-group separators, which are invalid JSON numbers.
    json.imbue(std::locale::classic());
    json << "{\n";
    bool first_language = true;
    for (const auto& [language, report]: reports)
    {
        json << (first_language ? "" : ",\n");
        first_language = false;
        json << "  \"" << language << "\": {\n";

        const auto write_strings = [&json](const char* key, const std::vector<std::string>& values)
        {
            json << "    \"" << key << "\": [";
            for (size_t i = 0; i < values.size(); ++i)
            {
                if (i != 0)
                {
                    json << ", ";
                }
                json << "\"" << values[i] << "\"";
            }
            json << "],\n";
        };
        write_strings("wrapped_classes", report.wrapped_classes);
        write_strings("consumer_provided_classes", report.consumer_provided_classes);
        write_strings("skipped_classes", report.skipped_classes);

        const auto write_counts =
            [&json](const char* key, const std::map<std::string, size_t>& counts)
        {
            json << "    \"" << key << "\": {";
            bool first_entry = true;
            for (const auto& [name, count]: counts)
            {
                json << (first_entry ? "" : ", ") << "\"" << name << "\": " << count;
                first_entry = false;
            }
            json << "},\n";
        };
        write_counts("method_counts_by_class", report.method_counts_by_class);
        write_counts("deduplicated_method_counts_by_class",
                     report.deduplicated_method_counts_by_class);

        json << "    \"deduplicated_method_count\": " << report.deduplicated_method_count << ",\n";
        json << "    \"free_function_count\": " << report.free_function_count << ",\n";
        json << "    \"event_count\": " << report.event_count << ",\n";
        json << "    \"key_count\": " << report.key_count << ",\n";
        json << "    \"constant_count\": " << report.constant_count << "\n";
        json << "  }";
    }
    json << "\n}\n";
    return json.str();
}

// Write the Markdown inventory: one row per parsed class with a yes/no cell per backend.
[[nodiscard]] static bool
    WriteCoverageInventory(const std::string& path, const ParsedFFI& ffi,
                           const std::vector<std::pair<std::string, CoverageInfo>>& reports)
{
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output.is_open())
    {
        std::println(stderr, "Error: cannot write inventory '{}'", path);
        return false;
    }
    // The program-local locale adds digit-group separators; the table must stay plain.
    output.imbue(std::locale::classic());

    output << "# kwxgen coverage inventory\n\n";
    output << "Generated by `kwxgen coverage --inventory`. `yes` means the backend wraps the "
              "class or the target runtime provides it.\n\n";
    output << "| class | methods | gui | fortran | go | julia | lua | rust | typescript |\n";
    output << "|---|---|---|---|---|---|---|---|---|\n";

    for (const auto& cls: ffi.classes)
    {
        size_t method_count = 0;
        for (const auto& func: cls.methods)
        {
            if (IsValidFunction(func))
            {
                ++method_count;
            }
        }

        output << "| " << cls.name << " | " << method_count << " | "
               << (IsGuiExcludedClass(cls.name) ? "yes" : "no") << " |";
        for (const auto& [language, report]: reports)
        {
            std::ignore = language;
            output << " " << (CoverageHasClass(report, cls.name) ? "yes" : "no") << " |";
        }
        output << "\n";
    }
    return true;
}

// Compare every language against the TypeScript reference.  Returns true when no class,
// method or symbol is missing; prints each shortfall.
[[nodiscard]] static bool
    CheckCoverageParity(const ParsedFFI& ffi,
                        const std::vector<std::pair<std::string, CoverageInfo>>& reports)
{
    const CoverageInfo* reference = nullptr;
    for (const auto& [language, report]: reports)
    {
        if (language == "typescript")
        {
            reference = &report;
        }
    }
    if (reference == nullptr)
    {
        std::println(stderr, "Error: parity check needs the TypeScript reference report");
        return false;
    }

    // A gate that compares nothing always passes: when the only report is the reference
    // itself, every check below is skipped and the run exits 0 having verified nothing.
    // Refuse that run outright rather than trusting the caller to supply a subject.
    bool has_subject = false;
    for (const auto& [language, report]: reports)
    {
        std::ignore = report;
        if (language != "typescript")
        {
            has_subject = true;
            break;
        }
    }
    if (!has_subject)
    {
        std::println(stderr,
                     "Error: parity check has nothing to compare — the report contains only "
                     "the TypeScript reference backend. Drop --lang typescript (or select a "
                     "backend other than the reference) so at least one language is checked.");
        return false;
    }

    bool parity_ok = true;
    for (const auto& [language, report]: reports)
    {
        if (language == "typescript")
        {
            continue;
        }

        for (const std::string& class_name: reference->wrapped_classes)
        {
            if (!CoverageHasClass(report, class_name))
            {
                std::println("  MISSING CLASS  {}: {}", language, class_name);
                parity_ok = false;
                continue;
            }

            const size_t model_count = ModelMethodCount(class_name, ffi);
            size_t wrapped_count = 0;
            const std::map<std::string, size_t>::const_iterator wrapped_iter =
                report.method_counts_by_class.find(class_name);
            if (wrapped_iter != report.method_counts_by_class.end())
            {
                wrapped_count += wrapped_iter->second;
            }
            const std::map<std::string, size_t>::const_iterator collapsed_iter =
                report.deduplicated_method_counts_by_class.find(class_name);
            if (collapsed_iter != report.deduplicated_method_counts_by_class.end())
            {
                wrapped_count += collapsed_iter->second;
            }
            if (wrapped_count < model_count)
            {
                std::println("  METHOD SHORTFALL {}: {} ({} wrapped, {} model)", language,
                             class_name, wrapped_count, model_count);
                parity_ok = false;
            }
        }

        if (report.free_function_count < ffi.free_functions.size())
        {
            std::println("  FREE FUNCTION SHORTFALL {}: {} of {}", language,
                         report.free_function_count, ffi.free_functions.size());
            parity_ok = false;
        }
        if (report.event_count < ffi.events.size())
        {
            std::println("  EVENT SHORTFALL {}: {} of {}", language, report.event_count,
                         ffi.events.size());
            parity_ok = false;
        }
        if (report.key_count < ffi.keys.size())
        {
            std::println("  KEY SHORTFALL {}: {} of {}", language, report.key_count,
                         ffi.keys.size());
            parity_ok = false;
        }
        if (report.constant_count < ffi.constants.size())
        {
            std::println("  CONSTANT SHORTFALL {}: {} of {}", language, report.constant_count,
                         ffi.constants.size());
            parity_ok = false;
        }
    }

    return parity_ok;
}

// -------------------------------------------------------------------------
// Whole-tree generation helpers
// -------------------------------------------------------------------------

// Read the complete contents of `file` byte-for-byte.  Returns false when the file cannot be
// opened, so the caller reports a difference instead of treating a read failure as equal.
[[nodiscard]] static bool ReadFileBytes(const fs::path& file, std::string& contents)
{
    std::ifstream input(file, std::ios::binary);
    if (!input.is_open())
    {
        return false;
    }
    contents.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    return true;
}

// Every regular file below `dir`, as paths relative to `dir`, sorted so a report is stable.
[[nodiscard]] static std::vector<fs::path> CollectTreeFiles(const fs::path& dir)
{
    std::vector<fs::path> files;
    std::error_code directory_error;
    if (!fs::is_directory(dir, directory_error))
    {
        return files;
    }

    for (const fs::directory_entry& entry: fs::recursive_directory_iterator(dir, directory_error))
    {
        if (directory_error)
        {
            break;
        }
        if (!entry.is_regular_file())
        {
            continue;
        }
        const fs::path relative_path = fs::relative(entry.path(), dir, directory_error);
        if (directory_error)
        {
            break;
        }
        files.push_back(relative_path.lexically_normal());
    }
    std::ranges::sort(files);
    return files;
}

// Every regular file below the `roots` directories of `dir`, relative to `dir` and sorted, with
// duplicates removed.  A run whose output directory is a repository root must not have the rest
// of that tree judged; scoping the scan to the directories the run wrote keeps the comparison to
// its own surface.
[[nodiscard]] static std::vector<fs::path> CollectTreeFilesUnder(const fs::path& dir,
                                                                 const std::set<fs::path>& roots)
{
    std::vector<fs::path> files;
    for (const fs::path& root: roots)
    {
        std::error_code directory_error;
        const fs::path absolute_root = dir / root;
        if (!fs::is_directory(absolute_root, directory_error))
        {
            continue;
        }
        for (const fs::directory_entry& entry:
             fs::recursive_directory_iterator(absolute_root, directory_error))
        {
            if (directory_error)
            {
                break;
            }
            if (!entry.is_regular_file())
            {
                continue;
            }
            const fs::path relative_path = fs::relative(entry.path(), dir, directory_error);
            if (directory_error)
            {
                break;
            }
            files.push_back(relative_path.lexically_normal());
        }
    }
    std::ranges::sort(files);
    const auto [first, last] = std::ranges::unique(files);
    files.erase(first, last);
    return files;
}

// A staging directory beside `target`: a `--check` run must never write into the target, and a
// normal app run stages its output so the exact set of files it owns is known before pruning.
[[nodiscard]] static fs::path StagingDirFor(const fs::path& target)
{
    // `lexically_normal()` preserves a trailing separator, which leaves `filename()` empty for a
    // configured `out_path` such as "./wx/"; deriving the name from that empty filename would put
    // the staging directory INSIDE the target ("wx/..kwxgen_staging") instead of beside it.  Peel
    // trailing separators off first so parent and filename always describe the same real element.
    fs::path normalized_target = target.lexically_normal();
    while (normalized_target.filename().empty() &&
           normalized_target != normalized_target.parent_path())
    {
        normalized_target = normalized_target.parent_path();
    }
    return normalized_target.parent_path() /
           ("." + normalized_target.filename().string() + ".kwxgen_staging");
}

// Byte-compare the freshly generated `staging` tree with `target` and print one
// MISSING|EXTRA|DIFF line per difference.  `app_surface` selects the surface this command owns:
// EXTRA is reported only for a bannered file belonging to that surface, because a hand-written
// file is not the generator's to judge and a file the sibling command owns has its own gate.
[[nodiscard]] static bool CompareGeneratedTree(const fs::path& staging, const fs::path& target,
                                               bool app_surface)
{
    bool identical = true;

    const std::vector<fs::path> staged_files = CollectTreeFiles(staging);
    for (const fs::path& relative_path: staged_files)
    {
        const fs::path target_file = target / relative_path;
        if (!fs::is_regular_file(target_file))
        {
            std::println("MISSING {}", relative_path.generic_string());
            identical = false;
            continue;
        }

        std::string staged_content;
        std::string target_content;
        if (!ReadFileBytes(staging / relative_path, staged_content) ||
            !ReadFileBytes(target_file, target_content) || staged_content != target_content)
        {
            std::println("DIFF {}", relative_path.generic_string());
            identical = false;
        }
    }

    const std::set<fs::path> staged_set(staged_files.begin(), staged_files.end());

    // An app-surface run judges only the directories it wrote into, so an app directory that is
    // a repository root does not report (or later prune) unrelated app-bannered files elsewhere
    // in the tree.  The API tree's scan is unchanged: its directory is dedicated output.
    std::set<fs::path> scan_roots;
    if (app_surface)
    {
        for (const fs::path& relative_path: staged_files)
        {
            const fs::path parent = relative_path.parent_path();
            scan_roots.insert(parent.empty() ? fs::path(".") : parent);
        }
    }

    const std::vector<fs::path> target_files =
        app_surface ? CollectTreeFilesUnder(target, scan_roots) : CollectTreeFiles(target);
    for (const fs::path& relative_path: target_files)
    {
        if (staged_set.contains(relative_path))
        {
            continue;
        }
        if (!HasGeneratedBanner(target / relative_path))
        {
            continue;
        }
        // Ownership comes from the banner, not the directory: the API tree and the app tree may
        // share one directory (Go: wx/, Rust: wx/src/), so only EXTRA files of this command's
        // own surface are reported.
        const bool owns_file = app_surface ? HasAppSurfaceBanner(target / relative_path) :
                                             !HasAppSurfaceBanner(target / relative_path);
        if (!owns_file)
        {
            continue;  // generated by the sibling command, which has its own gate
        }
        std::println("EXTRA {}", relative_path.generic_string());
        identical = false;
    }

    return identical;
}

// True when `candidate` is `parent` itself or nested below it.  Both paths are normalized
// without requiring them to exist, because --wx_surface may name a directory that is created
// by this run.
[[nodiscard]] static bool PathIsInside(const fs::path& candidate, const fs::path& parent)
{
    std::error_code path_error;
    const fs::path normalized_candidate = fs::weakly_canonical(fs::absolute(candidate), path_error);
    if (path_error)
    {
        return false;
    }
    const fs::path normalized_parent = fs::weakly_canonical(fs::absolute(parent), path_error);
    if (path_error)
    {
        return false;
    }

    fs::path::const_iterator candidate_iter = normalized_candidate.begin();
    for (fs::path::const_iterator parent_iter = normalized_parent.begin();
         parent_iter != normalized_parent.end(); ++parent_iter)
    {
        if (candidate_iter == normalized_candidate.end() || *candidate_iter != *parent_iter)
        {
            return false;
        }
        ++candidate_iter;
    }
    return true;
}

// `--check` covers the manifest too: a missing or different file is reported on the same
// MISSING/DIFF lines the tree comparison uses, and nothing is written.
[[nodiscard]] static bool CompareSurfaceManifest(const fs::path& surface_dir,
                                                 const std::string& lang,
                                                 const std::string& content)
{
    const std::string file_name = lang + "_surface.json";
    const fs::path path = surface_dir / file_name;
    if (!fs::is_regular_file(path))
    {
        std::println("MISSING wx_surface/{}", file_name);
        return false;
    }

    std::string existing;
    if (!ReadFileBytes(path, existing) || existing != content)
    {
        std::println("DIFF wx_surface/{}", file_name);
        return false;
    }
    return true;
}

// Classes the backend deliberately leaves to the runtime (hand-maintained types) are evidence a
// consumer can use instead of guessing; the schema's allowed reason is `consumer-provided`.
static void RecordSurfaceSkips(SurfaceRecorder& recorder, const CoverageInfo& coverage)
{
    for (const std::string& class_name: coverage.consumer_provided_classes)
    {
        recorder.AddSkip(SurfaceSkip { class_name, {}, "consumer-provided" });
    }
}

// Write one manifest and print the one-line summary shared by `generate` and `--lang all`.
[[nodiscard]] static bool WriteSurfaceManifest(SurfaceRecorder& recorder,
                                               const fs::path& surface_dir, const std::string& lang,
                                               std::size_t errors, std::size_t warnings)
{
    const std::string surface_json = recorder.BuildJson(errors, warnings);
    const fs::path surface_path = surface_dir / (lang + "_surface.json");
    if (!SurfaceRecorder::WriteFile(surface_path, surface_json))
    {
        std::println(stderr, "Error: cannot write {}", surface_path.string());
        return false;
    }
    const SurfaceCounts counts = recorder.GetCounts();
    std::println("wx surface: {} \u2014 {} classes, {} methods, {} constants, {} events, {} keys, "
                 "{} free, {} skipped",
                 surface_path.string(), counts.classes, counts.methods, counts.constants,
                 counts.events, counts.keys, counts.free, counts.skipped);
    return true;
}

// Write every file of `staging` into `target` through ConditionalFileWriter, so an unchanged
// file is not touched, and record each path relative to `target` in `expected`.
static void SyncGeneratedTree(const fs::path& staging, const fs::path& target,
                              std::set<fs::path>& expected)
{
    if (!CreateDirectoryTree(target))
    {
        return;
    }

    for (const fs::path& relative_path: CollectTreeFiles(staging))
    {
        const fs::path target_file = target / relative_path;
        if (!CreateDirectoryTree(target_file.parent_path()))
        {
            continue;
        }

        std::string content;
        if (!ReadFileBytes(staging / relative_path, content))
        {
            std::println(stderr, "Error: cannot read staged file '{}'",
                         (staging / relative_path).string());
            continue;
        }

        ConditionalFileWriter writer(target_file);
        writer << content;
        std::ignore = writer.Flush();
        expected.insert(relative_path);
    }
}

int main(int argc, char* argv[])
{
    Args args;
    std::locale::global(std::locale(""));
    std::ignore = LoadConfigFile(args);
    if (!ParseArgs(argc, argv, args))
    {
        PrintUsage(argc > 0 ? argv[0] : "kwxgen");
        return 1;
    }

    if (args.command == CMD_VERSION)
    {
        return RunVersionCommand(args);
    }

    NormalizeLanguageName(args);

    if (args.command == CMD_PARSE)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'parse' requires --headers and --defs");
            return 1;
        }

        std::println(stderr, "Parsing...");
        ParsedFFI parsed_ffi;
        if (!RunParsers(args.headers_dir, args.defs_file, parsed_ffi))
        {
            return 1;
        }
        parsed_ffi.lib_name = args.lib_name;
        if (!ApplyConstantsValues(args, parsed_ffi))
        {
            return 1;
        }

        // See json_dump.h for a description of why one might want to dump the parsed FFI as JSON.

        if (args.out_path.empty() || args.out_path == STDOUT_MARKER)
        {
            DumpJson(parsed_ffi, std::cout);
        }
        else
        {
            if (!DumpJsonToFile(parsed_ffi, args.out_path))
            {
                return 1;
            }
            std::println(stderr, "JSON written to {}", args.out_path);
        }
        return 0;
    }

    if (args.command == CMD_GENERATE)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'generate' requires --headers and --defs");
            return 1;
        }
        if (args.lang.empty())
        {
            std::println(stderr, "Error: 'generate' requires --lang");
            return 1;
        }

        // `--lang all` is convenience only: it emits one manifest per backend from a real
        // generation into a throwaway staging directory and never writes a binding tree.
        if (args.lang == "all")
        {
            if (args.wx_surface.empty())
            {
                std::println(stderr, "Error: '--lang all' requires --wx_surface");
                return 1;
            }
            if (!args.out_path.empty())
            {
                std::println(stderr,
                             "Error: '--lang all' writes no binding tree; do not pass --out");
                return 1;
            }
            if (args.check_tree)
            {
                std::println(stderr, "Error: '--lang all' cannot be combined with --check");
                return 1;
            }

            std::println(stderr, "Parsing...");
            ParsedFFI parsed_ffi;
            if (!RunParsers(args.headers_dir, args.defs_file, parsed_ffi))
            {
                return 1;
            }
            parsed_ffi.lib_name = args.lib_name;
            if (!ApplyConstantsValues(args, parsed_ffi))
            {
                return 1;
            }
            const std::string profile = ResolveProfile(args);
            if (profile.empty())
            {
                return 1;
            }
            const ParsedFFI profiled_ffi = ApplyProfile(parsed_ffi, profile);
            const std::vector<std::unique_ptr<LanguageEmitter>> all_emitters = CreateEmitters();
            bool any_error = false;
            for (const std::unique_ptr<LanguageEmitter>& all_emitter: all_emitters)
            {
                // A host backend has no binding surface, so it owns no manifest: writing one
                // would put a bridge description into a consumer's manifest directory.
                if (!all_emitter->IsConsumerBackend())
                {
                    continue;
                }
                const std::string lang_name(all_emitter->Name());
                const fs::path staging_dir =
                    fs::temp_directory_path() / ("kwxgen_surface_" + lang_name);
                std::ignore = fs::remove_all(staging_dir);
                if (!CreateDirectoryTree(staging_dir))
                {
                    return 1;
                }

                SurfaceRecorder recorder;
                recorder.SetLanguage(lang_name);
                recorder.SetProfile(profile);
                recorder.SetLibrary(args.lib_name);
                recorder.SetGeneratorVersion(std::string(kKwxgenVersion));
                recorder.SetDigestInputs(args.headers_dir, args.defs_file);
                recorder.SetInheritDispose(lang_name != "fortran");
                all_emitter->SetSurfaceRecorder(&recorder);

                std::println(stderr, "Generating {} bindings (profile: {})...", lang_name, profile);
                all_emitter->Generate(profiled_ffi, staging_dir);
                const std::size_t error_count = all_emitter->ErrorCount();
                std::println(stderr, "Diagnostics: {} error(s), {} warning(s)", error_count,
                             all_emitter->WarningCount());

                RecordSurfaceSkips(recorder, all_emitter->Coverage(parsed_ffi));
                recorder.SetOutRoot(staging_dir);
                const bool written = WriteSurfaceManifest(recorder, args.wx_surface, lang_name,
                                                          error_count, all_emitter->WarningCount());
                std::ignore = fs::remove_all(staging_dir);
                if (!written)
                {
                    return 1;
                }
                if (error_count != 0)
                {
                    any_error = true;
                }
            }
            return any_error ? 1 : 0;
        }

        if (args.out_path.empty())
        {
            std::println(stderr, "Error: 'generate' requires --out");
            return 1;
        }

        // A manifest describing its own output tree is a trap, and stale-file removal would
        // fight the manifest directory.  The two must live in separate trees.
        if (!args.wx_surface.empty() && PathIsInside(args.wx_surface, args.out_path))
        {
            std::println(stderr, "Error: --wx_surface must not be inside --out ({} is inside {})",
                         args.wx_surface, args.out_path);
            return 1;
        }

        const std::vector<std::unique_ptr<LanguageEmitter>> emitters = CreateEmitters();
        LanguageEmitter* const emitter = FindEmitter(emitters, args.lang);
        if (!emitter)
        {
            std::println(stderr, "Error: unknown language '{}'", args.lang);
            std::print(stderr, "Available:");
            for (const auto& entry: emitters)
            {
                std::print(stderr, " {}", entry->Name());
            }
            std::println(stderr, "");
            return 1;
        }
        if (!emitter->IsConsumerBackend())
        {
            std::println(stderr,
                         "Error: 'generate' emits no API tree for the '{}' host backend; use "
                         "'generate-app --lang {}'",
                         args.lang, args.lang);
            return 1;
        }

        std::println(stderr, "Parsing...");
        ParsedFFI parsed_ffi;
        if (!RunParsers(args.headers_dir, args.defs_file, parsed_ffi))
        {
            return 1;
        }
        parsed_ffi.lib_name = args.lib_name;
        if (!ApplyConstantsValues(args, parsed_ffi))
        {
            return 1;
        }

        const std::string profile = ResolveProfile(args);
        if (profile.empty())
        {
            return 1;
        }

        std::println(stderr, "Generating {} bindings (profile: {})...", args.lang, profile);
        if (args.lang == "typescript")
        {
            SetTypeScriptRenameReportPath(args.rename_report);
        }
        else if (!args.rename_report.empty())
        {
            std::println(stderr,
                         "  Warning: --rename-report is only supported for --lang typescript");
        }

        // The recorder is installed before Generate() so each backend records exactly what it
        // writes.  With no --wx_surface the pointer stays null and the emitted bytes are
        // unchanged.
        const bool want_surface = !args.wx_surface.empty();
        SurfaceRecorder surface_recorder;
        if (want_surface)
        {
            surface_recorder.SetLanguage(args.lang);
            surface_recorder.SetProfile(profile);
            surface_recorder.SetLibrary(args.lib_name);
            surface_recorder.SetGeneratorVersion(std::string(kKwxgenVersion));
            surface_recorder.SetDigestInputs(args.headers_dir, args.defs_file);
            surface_recorder.SetInheritDispose(args.lang != "fortran");
            emitter->SetSurfaceRecorder(&surface_recorder);
        }

        // --check regenerates beside the target and compares bytes: the target is never written,
        // so a stale or missing generated file fails CI instead of being silently repaired.
        if (args.check_tree)
        {
            const fs::path staging_dir = StagingDirFor(args.out_path);
            std::ignore = fs::remove_all(staging_dir);
            if (!CreateDirectoryTree(staging_dir))
            {
                return 1;
            }

            emitter->Generate(ApplyProfile(parsed_ffi, profile), staging_dir);
            if (args.exports)
            {
                GenerateExportFiles(parsed_ffi, staging_dir);
            }

            const std::size_t error_count = emitter->ErrorCount();
            const std::size_t warning_count = emitter->WarningCount();
            std::println(stderr, "Diagnostics: {} error(s), {} warning(s)", error_count,
                         warning_count);

            // The manifest is built from the staging emission, while that tree still exists.
            if (want_surface)
            {
                RecordSurfaceSkips(surface_recorder, emitter->Coverage(parsed_ffi));
                surface_recorder.SetOutRoot(staging_dir);
            }
            const std::string surface_json =
                want_surface ? surface_recorder.BuildJson(error_count, emitter->WarningCount()) :
                               std::string();

            bool identical = CompareGeneratedTree(staging_dir, args.out_path, false);
            if (want_surface && !CompareSurfaceManifest(args.wx_surface, args.lang, surface_json))
            {
                identical = false;
            }
            std::ignore = fs::remove_all(staging_dir);
            if (error_count != 0)
            {
                std::println(stderr, "Check: FAILED - {} error-severity diagnostic(s)",
                             error_count);
                return 1;
            }
            // A clean check means the run produced both the right bytes and no diagnostic at
            // all: a warning is an unresolved model fact, so CI has to see it as a failure.
            if (warning_count != 0)
            {
                std::println(stderr, "Check: FAILED - {} warning-severity diagnostic(s)",
                             warning_count);
                return 1;
            }
            if (!identical)
            {
                std::println("Check: DIFFERENCES FOUND");
                return 1;
            }
            std::println(stderr, "Check: OK \u2014 {} matches the generated output.",
                         args.out_path);
            return 0;
        }

        emitter->Generate(ApplyProfile(parsed_ffi, profile), args.out_path);

        if (args.exports)
        {
            // Export files always describe the complete surface, never a filtered profile.
            GenerateExportFiles(parsed_ffi, args.out_path);
        }

        // A backend that knows its output disagrees with the model must not report success:
        // the caller would compile against a binding the generator has already flagged.
        const std::size_t error_count = emitter->ErrorCount();
        std::println(stderr, "Diagnostics: {} error(s), {} warning(s)", error_count,
                     emitter->WarningCount());

        if (want_surface)
        {
            RecordSurfaceSkips(surface_recorder, emitter->Coverage(parsed_ffi));
            surface_recorder.SetOutRoot(args.out_path);
            if (!WriteSurfaceManifest(surface_recorder, args.wx_surface, args.lang, error_count,
                                      emitter->WarningCount()))
            {
                return 1;
            }
        }

        return error_count == 0 ? 0 : 1;
    }

    if (args.command == CMD_GENERATE_APP)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'generate-app' requires --headers and --defs");
            return 1;
        }
        if (args.lang.empty())
        {
            std::println(stderr, "Error: 'generate-app' requires --lang");
            return 1;
        }

        // app_out holds --out when given, otherwise the config file's app_out_path resolved by
        // the loader.  `out_path` names the API tree and is deliberately not a fallback here.
        const std::string app_dir_text = args.app_out;
        if (app_dir_text.empty())
        {
            std::println(stderr, "Error: 'generate-app' requires --out or app_out_path in "
                                 "kwxgen.config.json");
            return 1;
        }

        const std::vector<std::unique_ptr<LanguageEmitter>> emitters = CreateEmitters();
        LanguageEmitter* const emitter = FindEmitter(emitters, args.lang);
        if (!emitter)
        {
            std::println(stderr, "Error: unknown language '{}'", args.lang);
            std::print(stderr, "Available:");
            for (const auto& entry: emitters)
            {
                std::print(stderr, " {}", entry->Name());
            }
            std::println(stderr, "");
            return 1;
        }

        std::println(stderr, "Parsing...");
        ParsedFFI parsed_ffi;
        if (!RunParsers(args.headers_dir, args.defs_file, parsed_ffi))
        {
            return 1;
        }
        parsed_ffi.lib_name = args.lib_name;
        if (!ApplyConstantsValues(args, parsed_ffi))
        {
            return 1;
        }

        const std::string profile = ResolveProfile(args);
        if (profile.empty())
        {
            return 1;
        }

        const fs::path app_dir = app_dir_text;
        std::println(stderr, "Generating {} app output (profile: {})...", args.lang, profile);

        // Stage first: the staged tree is exactly the set of files this run owns, which is what
        // the banner-based prune needs to tell stale output from a hand-written file.
        const fs::path staging_dir = StagingDirFor(app_dir);
        std::ignore = fs::remove_all(staging_dir);
        if (!CreateDirectoryTree(staging_dir))
        {
            return 1;
        }

        emitter->GenerateApp(ApplyProfile(parsed_ffi, profile), staging_dir);

        // App output is a build gate too: a backend that flagged its app surface as wrong must
        // not leave the run reporting success.
        const std::size_t error_count = emitter->ErrorCount();
        const std::size_t warning_count = emitter->WarningCount();
        std::println(stderr, "Diagnostics: {} error(s), {} warning(s)", error_count, warning_count);
        if (error_count != 0)
        {
            std::ignore = fs::remove_all(staging_dir);
            std::println(stderr, "{} app: FAILED - {} error-severity diagnostic(s)", args.lang,
                         error_count);
            return 1;
        }

        if (args.check_tree)
        {
            const bool identical = CompareGeneratedTree(staging_dir, app_dir, true);
            std::ignore = fs::remove_all(staging_dir);
            // Same rule as the API-tree check: a warning is an unresolved fact, so `--check`
            // cannot report OK while one was emitted.
            if (warning_count != 0)
            {
                std::println(stderr, "Check: FAILED - {} warning-severity diagnostic(s)",
                             warning_count);
                return 1;
            }
            if (!identical)
            {
                std::println("Check: DIFFERENCES FOUND");
                return 1;
            }
            std::println(stderr, "Check: OK \u2014 {} matches the generated app output.",
                         app_dir.string());
            return 0;
        }

        std::set<fs::path> expected_app_files;
        SyncGeneratedTree(staging_dir, app_dir, expected_app_files);
        std::ignore = fs::remove_all(staging_dir);

        const std::size_t removed_count = RemoveStaleAppFiles(app_dir, expected_app_files);
        if (removed_count > 0)
        {
            std::println(stderr, "  Removed {} stale generated file(s)", removed_count);
        }

        std::println(stderr, "{} app: {} file(s) in {}", args.lang, expected_app_files.size(),
                     app_dir.string());
        return 0;
    }

    if (args.command == CMD_VERIFY)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'verify' requires --headers and --defs");
            return 1;
        }
        if (args.lang.empty())
        {
            std::println(stderr, "Error: 'verify' requires --lang");
            return 1;
        }
        if (args.verify_dir.empty())
        {
            std::println(stderr, "Error: 'verify' requires --dir");
            return 1;
        }

        const std::vector<std::unique_ptr<LanguageEmitter>> emitters = CreateEmitters();
        LanguageEmitter* const emitter = FindEmitter(emitters, args.lang);
        if (!emitter)
        {
            std::println(stderr, "Error: unknown language '{}'", args.lang);
            return 1;
        }

        // Generate into a temp directory, then compare with the reference dir
        const fs::path temp_dir = fs::temp_directory_path() / "kwxgen_verify";
        std::ignore = fs::remove_all(temp_dir);
        if (!CreateDirectoryTree(temp_dir))
        {
            return 1;
        }

        std::println(stderr, "Parsing...");
        ParsedFFI parsed_ffi;
        if (!RunParsers(args.headers_dir, args.defs_file, parsed_ffi))
        {
            return 1;
        }
        parsed_ffi.lib_name = args.lib_name;
        if (!ApplyConstantsValues(args, parsed_ffi))
        {
            return 1;
        }

        const std::string profile = ResolveProfile(args);
        if (profile.empty())
        {
            return 1;
        }

        std::println(stderr, "Generating to temp dir: {}", temp_dir.string());
        emitter->Generate(ApplyProfile(parsed_ffi, profile), temp_dir);

        // Generation diagnostics gate verification: comparing against a tree the emitter has
        // already flagged would report a difference with no cause worth reading.
        const std::size_t error_count = emitter->ErrorCount();
        std::println(stderr, "Diagnostics: {} error(s), {} warning(s)", error_count,
                     emitter->WarningCount());
        if (error_count != 0)
        {
            std::ignore = fs::remove_all(temp_dir);
            std::println(stderr, "Verify: FAILED - {} error-severity diagnostic(s)", error_count);
            return 1;
        }

        // The Julia emitter adds content checks the file diff cannot make (nothing defines an
        // anonymous method, every generated signature is unique).  The other backends leave
        // Verify() unimplemented, so calling it would fail every run.
        VerifyResult content_result;
        if (args.lang == "julia")
        {
            content_result = emitter->Verify(parsed_ffi, temp_dir);
        }

        std::println(stderr, "Verifying against: {}", args.verify_dir);
        VerifyResult verify_result =
            VerifyGeneratedFiles(temp_dir, args.verify_dir, GeneratedSuffixes(args.lang));
        if (!content_result.success)
        {
            verify_result.success = false;
        }
        verify_result.messages.insert(verify_result.messages.end(), content_result.messages.begin(),
                                      content_result.messages.end());

        if (verify_result.success)
        {
            std::println("Verify: OK \u2014 all generated files match.");
        }
        else
        {
            std::println("Verify: DIFFERENCES FOUND");
            for (const auto& message: verify_result.messages)
            {
                std::println("  {}", message);
            }
            if (!verify_result.missing_files.empty())
            {
                std::println("  Missing files in generated output:");
                for (const auto& file_path: verify_result.missing_files)
                {
                    std::println("    {}", file_path);
                }
            }
            if (!verify_result.extra_files.empty())
            {
                std::println("  Extra files in generated output:");
                for (const auto& file_path: verify_result.extra_files)
                {
                    std::println("    {}", file_path);
                }
            }
            if (!verify_result.mismatched_files.empty())
            {
                std::println("  Mismatched files:");
                for (const auto& file_path: verify_result.mismatched_files)
                {
                    std::println("    {}", file_path);
                }
            }
        }

        if (args.deno_check)
        {
            if (args.lang != "typescript")
            {
                std::println(stderr, "Error: --deno-check is only supported for --lang typescript");
                std::ignore = fs::remove_all(temp_dir);
                return 1;
            }

            fs::path deno_config = args.deno_config;
            if (deno_config.empty())
            {
                WriteDenoCheckShim(temp_dir);
                deno_config = temp_dir / "deno.jsonc";
            }

            std::println(stderr, "Running deno check...");
            const DenoCheckResult deno_result =
                RunDenoCheck(temp_dir / "kwx_gen.ts", deno_config, args.deno_exe);
            if (deno_result.success)
            {
                WriteDenoLog(deno_result.output, args.deno_log);
                std::println("Deno check: OK");
            }
            else
            {
                verify_result.success = false;
                std::println("Deno check: FAILED");
                PrintDenoOutput(deno_result.output, args.deno_log);
            }
        }

        // Clean up temp dir
        std::ignore = fs::remove_all(temp_dir);

        return verify_result.success ? 0 : 1;
    }

    if (args.command == CMD_CHECK)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'check' requires --headers and --defs");
            return 1;
        }
        if (!args.lang.empty() && args.lang != "typescript")
        {
            std::println(stderr, "Error: 'check' only supports --lang typescript");
            return 1;
        }

        std::println(stderr, "Parsing...");
        ParsedFFI parsed_ffi;
        if (!RunParsers(args.headers_dir, args.defs_file, parsed_ffi))
        {
            return 1;
        }
        parsed_ffi.lib_name = args.lib_name;
        if (!ApplyConstantsValues(args, parsed_ffi))
        {
            return 1;
        }

        const std::string profile = ResolveProfile(args);
        if (profile.empty())
        {
            return 1;
        }

        // Generate into a temp directory so the caller's tree is untouched.
        const fs::path temp_dir = fs::temp_directory_path() / "kwxgen_check";
        std::ignore = fs::remove_all(temp_dir);
        if (!CreateDirectoryTree(temp_dir))
        {
            return 1;
        }

        std::println(stderr, "Generating TypeScript bindings to temp dir: {}", temp_dir.string());
        TypeScriptEmitter emitter;
        emitter.Generate(ApplyProfile(parsed_ffi, profile), temp_dir);

        // Same gate as 'generate': a corpus the emitter flagged must not pass the check.
        const std::size_t error_count = emitter.ErrorCount();
        const std::size_t warning_count = emitter.WarningCount();
        std::println(stderr, "Diagnostics: {} error(s), {} warning(s)", error_count, warning_count);
        if (error_count != 0)
        {
            std::ignore = fs::remove_all(temp_dir);
            std::println(stderr, "Check: FAILED - {} error-severity diagnostic(s)", error_count);
            return 1;
        }
        // `check` is the CI gate, so an unresolved model fact (a warning) fails it too.
        if (warning_count != 0)
        {
            std::ignore = fs::remove_all(temp_dir);
            std::println(stderr, "Check: FAILED - {} warning-severity diagnostic(s)",
                         warning_count);
            return 1;
        }

        fs::path deno_config = args.deno_config;
        if (deno_config.empty())
        {
            WriteDenoCheckShim(temp_dir);
            deno_config = temp_dir / "deno.jsonc";
        }

        std::println(stderr, "Running deno check...");
        const DenoCheckResult deno_result =
            RunDenoCheck(temp_dir / "kwx_gen.ts", deno_config, args.deno_exe);
        if (deno_result.success)
        {
            WriteDenoLog(deno_result.output, args.deno_log);
            std::println("Deno check: OK");
        }
        else
        {
            std::println("Deno check: FAILED");
            PrintDenoOutput(deno_result.output, args.deno_log);
        }

        std::ignore = fs::remove_all(temp_dir);
        return deno_result.success ? 0 : 1;
    }

    if (args.command == CMD_COVERAGE)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'coverage' requires --headers and --defs");
            return 1;
        }

        // Only a command-line --lang selects a backend here.  A `lang` inherited from
        // kwxgen.config.json names the repository's own generate-app target (e.g. "cpp" in
        // kwxFFI or "typescript" in a consumer repo) and would either reject the host backend or
        // narrow the report to one language, making --require-parity compare it with itself.
        const std::string requested_lang = args.lang_from_cli ? args.lang : std::string();

        // The default is the language default only when --lang selects a backend; a report
        // over every backend always describes the full surface.
        std::string profile = args.profile;
        if (profile.empty())
        {
            profile = requested_lang.empty() ? std::string("full") :
                                               DefaultProfileForLanguage(requested_lang);
        }
        if (!IsKnownProfile(profile))
        {
            std::println(stderr, "Error: unknown profile '{}'", profile);
            return 1;
        }

        const std::vector<std::unique_ptr<LanguageEmitter>> emitters = CreateEmitters();
        std::vector<const LanguageEmitter*> selected;
        if (requested_lang.empty())
        {
            for (const auto& emitter: emitters)
            {
                // Coverage describes a binding surface; a host backend has none.
                if (emitter->IsConsumerBackend())
                {
                    selected.push_back(emitter.get());
                }
            }
        }
        else
        {
            const LanguageEmitter* const emitter = FindEmitter(emitters, requested_lang);
            if (!emitter || !emitter->IsConsumerBackend())
            {
                std::println(stderr, "Error: unknown language '{}'", requested_lang);
                std::print(stderr, "Available:");
                for (const auto& entry: emitters)
                {
                    if (entry->IsConsumerBackend())
                    {
                        std::print(stderr, " {}", entry->Name());
                    }
                }
                std::println(stderr, "");
                return 1;
            }
            selected.push_back(emitter);
        }

        std::println(stderr, "Parsing...");
        ParsedFFI parsed_ffi;
        if (!RunParsers(args.headers_dir, args.defs_file, parsed_ffi))
        {
            return 1;
        }
        parsed_ffi.lib_name = args.lib_name;
        if (!ApplyConstantsValues(args, parsed_ffi))
        {
            return 1;
        }
        const ParsedFFI profiled_ffi = ApplyProfile(parsed_ffi, profile);

        std::vector<std::pair<std::string, CoverageInfo>> reports;
        for (const LanguageEmitter* const emitter: selected)
        {
            reports.emplace_back(std::string(emitter->Name()), emitter->Coverage(profiled_ffi));
        }

        // The parity gate always needs the TypeScript reference, even when --lang picked
        // exactly one other backend.
        if (args.require_parity && requested_lang != "typescript")
        {
            bool has_reference = false;
            for (const auto& [language, report]: reports)
            {
                std::ignore = report;
                if (language == "typescript")
                {
                    has_reference = true;
                }
            }
            if (!has_reference)
            {
                const std::vector<std::unique_ptr<LanguageEmitter>> all_emitters = CreateEmitters();
                if (const LanguageEmitter* const reference_emitter =
                        FindEmitter(all_emitters, "typescript"))
                {
                    reports.emplace_back("typescript", reference_emitter->Coverage(profiled_ffi));
                }
            }
        }

        std::println(stderr, "");
        PrintCoverageTable(reports);

        if (!args.json_path.empty())
        {
            std::ofstream json_output(args.json_path, std::ios::binary | std::ios::trunc);
            if (!json_output.is_open())
            {
                std::println(stderr, "Error: cannot write JSON report '{}'", args.json_path);
                return 1;
            }
            json_output << CoverageJson(reports);
            std::println(stderr, "Coverage JSON written to {}", args.json_path);
        }

        if (!args.inventory_path.empty())
        {
            if (!WriteCoverageInventory(args.inventory_path, profiled_ffi, reports))
            {
                return 1;
            }
            std::println(stderr, "Coverage inventory written to {}", args.inventory_path);
        }

        if (!args.require_parity)
        {
            return 0;
        }

        std::println("");
        std::println("Parity check against the TypeScript reference (profile: {}):", profile);
        if (CheckCoverageParity(profiled_ffi, reports))
        {
            std::println("Coverage parity: OK");
            return 0;
        }
        std::println("Coverage parity: FAILED");
        return 1;
    }

    if (args.command == CMD_AUDIT_SAMPLES)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'audit-samples' requires --headers and --defs");
            return 1;
        }
        if (args.sample_dirs.empty())
        {
            std::println(stderr,
                         "Error: 'audit-samples' requires at least one --samples directory");
            return 1;
        }
        if (args.out_path.empty())
        {
            std::println(stderr, "Error: 'audit-samples' requires --out");
            return 1;
        }

        if (!args.lang.empty())
        {
            static constexpr std::array<std::string_view, 7> AUDIT_LANGUAGES {
                "fortran", "go", "julia", "lua", "lua_capi", "rust", "typescript"
            };
            if (std::ranges::find(AUDIT_LANGUAGES, std::string_view(args.lang)) ==
                AUDIT_LANGUAGES.end())
            {
                std::println(stderr, "Error: unknown language '{}'", args.lang);
                return 1;
            }
        }

        AuditOptions audit_options;
        audit_options.headers_dir = args.headers_dir;
        audit_options.defs_file = args.defs_file;
        audit_options.sample_dirs = args.sample_dirs;
        audit_options.out_dir = args.out_path;
        audit_options.require_zero = args.require_zero;
        audit_options.only_sample = args.only_sample;
        audit_options.wx_headers = args.wx_headers;
        if (!args.lang.empty())
        {
            audit_options.languages.push_back(args.lang);
        }
        return RunAuditSamples(audit_options);
    }

    if (args.command == CMD_MEMBER_INVENTORY)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'member-inventory' requires --headers and --defs");
            return 1;
        }
        if (args.out_path.empty())
        {
            std::println(stderr, "Error: 'member-inventory' requires --out");
            return 1;
        }

        MemberInventoryOptions inventory_options;
        inventory_options.headers_dir = args.headers_dir;
        inventory_options.defs_file = args.defs_file;
        inventory_options.wx_headers = args.wx_headers;
        inventory_options.out_path = args.out_path;
        inventory_options.classes = args.classes == "auto" ? "demand" : args.classes;
        inventory_options.require_covered = args.require_covered;
        return RunMemberInventory(inventory_options);
    }

    if (args.command == CMD_MIXIN_REPORT)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'mixin-report' requires --headers and --defs");
            return 1;
        }

        MixinReportOptions report_options;
        report_options.headers_dir = args.headers_dir;
        report_options.defs_file = args.defs_file;
        report_options.wx_headers = args.wx_headers;
        report_options.out_path = args.out_path;
        return RunMixinReport(report_options);
    }

    if (args.command == CMD_PROBE_GEN)
    {
        // The documented command line is `kwxgen probe-gen --out <file>` from the repository
        // root, so the two model inputs default to their committed locations.
        ProbeGenOptions probe_options;
        probe_options.headers_dir = args.headers_dir.empty() ? "include" : args.headers_dir;
        probe_options.defs_file = args.defs_file.empty() ? "src/kwx_defs.cpp" : args.defs_file;
        probe_options.out_path = args.out_path;
        return RunProbeGen(probe_options);
    }

    if (args.command == CMD_SURFACE_GEN)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'surface-gen' requires --headers and --defs");
            return 1;
        }
        if (args.classes.empty() || args.annotations.empty() || args.decl_out.empty() ||
            args.impl_out.empty())
        {
            std::println(stderr,
                         "Error: 'surface-gen' requires --classes, --annotations, --decl-out and "
                         "--impl-out");
            return 1;
        }

        SurfaceGenOptions surface_options;
        surface_options.headers_dir = args.headers_dir;
        surface_options.defs_file = args.defs_file;
        surface_options.wx_headers = args.wx_headers;
        surface_options.classes = args.classes;
        surface_options.annotations = args.annotations;
        surface_options.decl_out = args.decl_out;
        surface_options.impl_out = args.impl_out;
        surface_options.check = args.check_tree;
        return RunSurfaceGen(surface_options);
    }

    if (args.command == CMD_SAMPLE_GATE)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'sample-gate' requires --headers and --defs");
            return 1;
        }
        if (args.lang.empty())
        {
            std::println(stderr, "Error: 'sample-gate' requires --lang");
            return 1;
        }
        if (args.sample_dirs.empty())
        {
            std::println(stderr, "Error: 'sample-gate' requires at least one --samples directory");
            return 1;
        }
        if (args.out_path.empty())
        {
            std::println(stderr, "Error: 'sample-gate' requires --out");
            return 1;
        }

        SampleGateOptions sample_gate_options;
        sample_gate_options.headers_dir = args.headers_dir;
        sample_gate_options.defs_file = args.defs_file;
        sample_gate_options.lang = args.lang;
        sample_gate_options.sample_dirs = args.sample_dirs;
        sample_gate_options.out_dir = args.out_path;
        sample_gate_options.compile = args.sample_gate_compile;
        sample_gate_options.toolchain = args.toolchain;
        sample_gate_options.only_sample = args.only_sample;
        sample_gate_options.compiler_lines = args.compiler_lines;
        return RunSampleGate(sample_gate_options);
    }

    if (args.command == CMD_ALL_MD_FILES)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: '{}' requires --headers and --defs", CMD_ALL_MD_FILES);
            return 1;
        }
        if (args.out_path.empty())
        {
            std::println(stderr, "Error: '{}' requires --out", CMD_ALL_MD_FILES);
            return 1;
        }

        std::println(stderr, "Parsing...");
        ParsedFFI parsed_ffi;
        if (!RunParsers(args.headers_dir, args.defs_file, parsed_ffi))
        {
            return 1;
        }
        if (!ApplyConstantsValues(args, parsed_ffi))
        {
            return 1;
        }

        std::println(stderr, "Generating agent markdown documentation...");
        GenerateAllMarkdownFiles(parsed_ffi, args.out_path);

        return 0;
    }

    if (args.command == CMD_EXPORTS)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'exports' requires --headers and --defs");
            return 1;
        }
        if (args.out_path.empty())
        {
            std::println(stderr, "Error: 'exports' requires --out");
            return 1;
        }
        if (!args.profile.empty())
        {
            std::println(stderr,
                         "Error: 'exports' always emits the complete surface; --profile is not "
                         "supported");
            return 1;
        }

        std::println(stderr, "Parsing...");
        ParsedFFI parsed_ffi;
        if (!RunParsers(args.headers_dir, args.defs_file, parsed_ffi))
        {
            return 1;
        }
        parsed_ffi.lib_name = args.lib_name;
        if (!ApplyConstantsValues(args, parsed_ffi))
        {
            return 1;
        }

        GenerateExportFiles(parsed_ffi, args.out_path);
        return 0;
    }

    if (args.command == CMD_DIFF)
    {
        std::println(stderr, "Error: 'diff' is not yet implemented");
        return 1;
    }

    if (args.command == CMD_LANGS)
    {
        const std::vector<std::unique_ptr<LanguageEmitter>> emitters = CreateEmitters();
        std::println("Available language backends:");
        for (const auto& emitter: emitters)
        {
            // `langs` lists the languages a consumer generates into.  The `cpp` host backend
            // is reachable only through `generate-app --lang cpp`, so it is not listed here.
            if (emitter->IsConsumerBackend())
            {
                std::println("  {}", emitter->Name());
            }
        }
        return 0;
    }

    if (args.command == CMD_PROFILES)
    {
        std::println("Available profiles:");
        for (const std::string_view profile_name: ProfileNames())
        {
            std::println("  {}", profile_name);
        }
        std::println("\nDefault profile per language:");
        // These must match LanguageEmitter::Name() exactly - they are the ids `--lang` accepts.
        static constexpr std::array<std::string_view, 7> LANGS { "fortran",   "go",       "julia",
                                                                 "lua",       "lua_capi", "rust",
                                                                 "typescript" };
        for (const std::string_view lang: LANGS)
        {
            std::println("  {:<11} {}", lang, DefaultProfileForLanguage(lang));
        }
        return 0;
    }

    if (args.command == CMD_EMIT_UI)
    {
        if (args.headers_dir.empty() || args.defs_file.empty())
        {
            std::println(stderr, "Error: 'emit-ui' requires --headers and --defs");
            return 1;
        }
        if (args.lang.empty())
        {
            std::println(stderr, "Error: 'emit-ui' requires --lang");
            return 1;
        }

        const std::vector<std::unique_ptr<LanguageEmitter>> emitters = CreateEmitters();
        LanguageEmitter* const emitter = FindEmitter(emitters, args.lang);
        if (!emitter)
        {
            std::println(stderr, "Error: unknown language '{}'", args.lang);
            std::print(stderr, "Available:");
            for (const auto& entry: emitters)
            {
                std::print(stderr, " {}", entry->Name());
            }
            std::println(stderr, "");
            return 1;
        }

        std::println(stderr, "Parsing...");
        ParsedFFI parsed_ffi;
        if (!RunParsers(args.headers_dir, args.defs_file, parsed_ffi))
        {
            return 1;
        }
        parsed_ffi.lib_name = args.lib_name;
        if (!ApplyConstantsValues(args, parsed_ffi))
        {
            return 1;
        }

        // emit-ui defaults to the gui profile: a descriptor exists to describe the classes a
        // UI layer needs.  The other commands keep their own defaults.
        Args emit_args = args;
        if (emit_args.profile.empty())
        {
            emit_args.profile = "gui";
        }
        const std::string profile = ResolveProfile(emit_args);
        if (profile.empty())
        {
            return 1;
        }

        UiClassSelection selection;
        if (args.classes == "auto")
        {
            selection.mode = UiClassMode::Auto;
        }
        else if (args.classes == "form")
        {
            selection.mode = UiClassMode::Form;
        }
        else
        {
            selection.mode = UiClassMode::File;
            if (!ReadClassNamesFile(args.classes, selection.class_names))
            {
                return 1;
            }
        }

        const ParsedFFI profiled_ffi = ApplyProfile(parsed_ffi, profile);

        std::vector<std::string> missing;
        const std::vector<std::string> selected =
            UiResolveClassSelection(profiled_ffi, selection, missing);
        if (!missing.empty())
        {
            std::string missing_list;
            for (const std::string& class_name: missing)
            {
                if (!missing_list.empty())
                {
                    missing_list += ", ";
                }
                missing_list += class_name;
            }
            std::println(stderr, "Error: --classes file names unknown classes: {}", missing_list);
            return 1;
        }

        emitter->SetUiClassSelection(selection);
        UiDescriptor descriptor = emitter->BuildUiDescriptor(profiled_ffi);
        descriptor.schema = UI_SCHEMA_VERSION;
        descriptor.lang = std::string(emitter->Name());
        descriptor.generated_by =
            UiGeneratedBy { .tool = std::string(UI_TOOL_NAME),
                            .version = std::string(UI_TOOL_VERSION),
                            .headers_hash = UiHeadersHash(args.headers_dir, args.defs_file),
                            .profile = profile };

        UiAccountForRequiredClasses(descriptor, selected);

        std::string validate_error;
        if (!UiValidateDescriptor(descriptor, validate_error))
        {
            std::println(stderr, "Error: invalid descriptor: {}", validate_error);
            return 1;
        }

        const std::string json = UiDescriptorToJson(descriptor);
        if (json.empty())
        {
            std::println(stderr, "Error: descriptor JSON serialization failed");
            return 1;
        }
        const std::string document = json + "\n";

        if (args.out_path.empty() || args.out_path == STDOUT_MARKER)
        {
            std::cout << document;
            std::cout.flush();
        }
        else
        {
            std::ofstream output(args.out_path, std::ios::binary | std::ios::trunc);
            if (!output.is_open())
            {
                std::println(stderr, "Error: cannot open output file '{}'", args.out_path);
                return 1;
            }
            output << document;
        }

        std::println(stderr, "Emitted {} classes for {} ({} unsupported)",
                     descriptor.classes.size(), descriptor.lang, descriptor.unsupported.size());

        if (!args.verify_ui)
        {
            return 0;
        }

        const fs::path temp_dir = fs::temp_directory_path() / ("kwxgen_emit_ui_" + args.lang);
        std::ignore = fs::remove_all(temp_dir);
        if (!CreateDirectoryTree(temp_dir))
        {
            return 1;
        }

        // The contract for --verify is that the emitter is run into the temp dir first; the
        // backend's VerifyUiDescriptor only inspects that output.
        emitter->Generate(profiled_ffi, temp_dir);

        const std::vector<std::string> mismatches =
            emitter->VerifyUiDescriptor(descriptor, temp_dir);

        std::ignore = fs::remove_all(temp_dir);

        for (const std::string& mismatch: mismatches)
        {
            std::println(stderr, "{}", mismatch);
        }
        return mismatches.empty() ? 0 : 1;
    }

    if (args.command == CMD_CHECK_UI)
    {
        if (args.lang.empty())
        {
            std::println(stderr, "Error: 'check-ui' requires --lang");
            return 1;
        }
        if (args.ir_path.empty() || args.descriptor_path.empty())
        {
            std::println(stderr, "Error: 'check-ui' requires --ir and --descriptor");
            return 1;
        }

        std::ifstream ir_input(args.ir_path, std::ios::binary);
        if (!ir_input.is_open())
        {
            std::println(stderr, "Error: cannot read IR file '{}'", args.ir_path);
            return 1;
        }
        std::ostringstream ir_buffer;
        ir_buffer << ir_input.rdbuf();

        std::ifstream descriptor_input(args.descriptor_path, std::ios::binary);
        if (!descriptor_input.is_open())
        {
            std::println(stderr, "Error: cannot read descriptor file '{}'", args.descriptor_path);
            return 1;
        }
        std::ostringstream descriptor_buffer;
        descriptor_buffer << descriptor_input.rdbuf();

        const std::string descriptor_json = descriptor_buffer.str();

        // The language selector must agree with the descriptor, otherwise the MISSING lines
        // would be attributed to the wrong backend.
        UiDescriptor descriptor;
        std::string parse_error;
        if (!UiDescriptorFromJson(descriptor_json, descriptor, parse_error))
        {
            std::println(stderr, "Error: {}", parse_error);
            return 1;
        }
        if (descriptor.lang != args.lang)
        {
            std::println(stderr, "Error: descriptor language '{}' does not match --lang '{}'",
                         descriptor.lang, args.lang);
            return 1;
        }

        return UiCheckIr(descriptor_json, ir_buffer.str(), std::cout, std::cerr);
    }

    std::println(stderr, "Unknown command: {}", args.command);
    PrintUsage(argv[0]);
    return 1;
}
