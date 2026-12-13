set(KWXGEN_SRC_FILES
    src/main.cpp               # Entry point, orchestrates parsing and generation
    src/audit_samples.cpp      # `audit-samples`: sample-driven demand ledger
    src/sample_scan.cpp        # Shared lexical layer for both sample instruments
    src/member_inventory.cpp   # `member-inventory`: exact per-class member completeness
    src/mixin_report.cpp       # `mixin-report`: mixin-table drift, report-only
    src/probe_gen.cpp          # `probe-gen`: behaviour-probe corpus from the model
    src/surface_gen.cpp        # `surface-gen`: declaration + EXPORT scaffold generator
    src/surface_json.cpp       # `generate --wx_surface`: binding-surface manifest recorder
    src/sample_gate.cpp        # `sample-gate`: per-language sample compile gate
    src/wx_header_index.cpp    # Shared cached index over a wxWidgets headers tree
    src/class_parser.cpp       # Parses class methods from header files
    src/events_parser.cpp      # Extracts wxWidgets event declarations
    src/keys_parser.cpp        # Parses keyboard key code declarations
    src/defs_parser.cpp        # Parses constant/define declarations
    src/constants_parser.cpp   # Parses free function declarations
    src/hook_signatures.cpp    # Loads the generated SetOn* hook-signature corpus
    src/dedupe.cpp             # Drops repeated C symbols before the emitters run
    src/deno_check.cpp         # Type-checks generated TypeScript with deno check
    src/exports_gen.cpp        # Generates platform-specific export files
    src/file_writer.cpp        # ConditionalFileWriter — writes only if content changed
    src/parser_utils.cpp       # Common parsing utilities: trim, split, macros
    src/json_dump.cpp          # Serializes parsed data to JSON
    src/md_files_gen.cpp        # Generates agent-oriented markdown docs for all languages
    src/profile.cpp            # Filters the parsed model for the selected generation profile
    src/ui_descriptor.cpp      # UI descriptor serialization, validation and IR checking
    src/verify.cpp             # Validates generated files against references
    src/lang/lang_fortran.cpp  # Generates Fortran FFI bindings
    src/lang/lang_go.cpp       # Generates Go FFI bindings
    src/lang/lang_julia.cpp    # Generates Julia FFI wrappers
    src/lang/lang_luajit.cpp   # Generates LuaJIT FFI declarations
    src/lang/lang_lua_capi.cpp # Generates the portable Lua bindings (typed stubs, no ffi.cdef)
    # src/lang/lang_perl.cpp     # Generates Perl FFI bindings
    src/lang/lang_cpphost.cpp  # Generates the kwxApp_* application bridge (generate-app --lang cpp)
    src/lang/lang_rust.cpp     # Generates Rust FFI bindings
    src/lang/lang_typescript.cpp # Generates TypeScript FFI bindings

    src/dedupe.h               # Declarations for duplicate-symbol removal
    src/audit_samples.h        # Declarations for the demand-ledger command
    src/sample_scan.h          # Declarations for the shared sample lexical layer
    src/member_inventory.h     # Declarations for the member-inventory command
    src/mixin_report.h         # Declarations for the mixin-report command
    src/probe_gen.h            # Declarations for the probe-gen command
    src/surface_gen.h          # Declarations for the surface-gen command
    src/surface_json.h         # Binding-surface manifest recorder (JSON schema 1)
    src/sample_gate.h          # Declarations for the sample-gate command
    src/wx_header_index.h      # Declarations for the wx-headers index
    src/deno_check.h           # Declarations for the deno check integration
    src/emitter.h              # Base class for language-specific code emitters
    src/model.h                # Data structures representing parsed classes, events, keys, etc.
    src/hook_signatures.h      # Declarations for the hook-signature corpus loader
    src/lang/lang_common.h     # Common definitions and utilities for language bindings
    src/lang/lang_cpphost.h    # Declarations for the C++ host bridge generator (generate-app --lang cpp)
    src/lang/lang_lua_capi.h   # Declarations for the portable Lua binding generator
    src/lang/lang_rust.h       # Declarations for the Rust FFI generator
    src/lang/rust_type_map.h   # Rust type mapping for the FFI declarations
    src/lang/scalar_types.h    # Canonical scalar-type table shared by every backend
    src/md_files_gen.h          # Header for agent-oriented markdown doc generation
    src/profile.h               # Declarations for the generation profile filter
    src/ui_descriptor.h        # Language-neutral UI descriptor, vocabularies and IR checker

)
