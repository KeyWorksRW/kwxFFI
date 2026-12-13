cmake_minimum_required(VERSION 3.31)

project(kwxFFI_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ###################### Paths and tools #######################

get_filename_component(KWXFFI_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

# The root project's build keeps the support files for these same targets in
# <root>/build/tests/CMakeFiles. A standalone configure into that directory
# overwrites the root tree's Ninja dyndep files, which then makes
# `ninja -f build-Release.ninja` fail with "no build statement exists for ...".
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    string(TOLOWER "${KWXFFI_ROOT}/build/tests" reserved_build_dir)
    string(TOLOWER "${CMAKE_BINARY_DIR}" standalone_build_dir)
    if(standalone_build_dir STREQUAL reserved_build_dir)
        message(FATAL_ERROR
            "Refusing to configure the standalone tests project in ${CMAKE_BINARY_DIR}:\n"
            "the root project's build owns that directory. Configure in\n"
            "${KWXFFI_ROOT}/build/standalone-tests instead (run `cmake --preset default`\n"
            "from the tests directory).")
    endif()
endif()

find_package(Python3 COMPONENTS Interpreter REQUIRED)

# ###################### kwxgen code generator #######################

# Reuse the parent project's target when the tests are added from the root
# CMakeLists; otherwise pull kwxgen in as a subdirectory of this project.
if(NOT TARGET kwxgen)
    add_subdirectory("${KWXFFI_ROOT}/kwxgen" "${CMAKE_BINARY_DIR}/kwxgen")

    # kwxgen/CMakeLists.txt points the runtime output at ${CMAKE_SOURCE_DIR}/bin
    # which, for this standalone project, would be tests/bin. Keep the test
    # binaries inside the test build tree instead.
    set_target_properties(kwxgen PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
endif()

# ###################### kwxgen_core library #######################

include("${KWXFFI_ROOT}/kwxgen/files_list.cmake")

# KWXGEN_SRC_FILES entries are repo-relative to kwxgen/; make them absolute and
# drop the executable entry point and the headers so the library holds only the
# parser and generator implementation.
set(KWXGEN_LIB_SRC "")
foreach(source_file IN LISTS KWXGEN_SRC_FILES)
    if(source_file MATCHES "src/main\\.cpp$")
        continue()
    endif()
    if(source_file MATCHES "\\.h$")
        continue()
    endif()
    list(APPEND KWXGEN_LIB_SRC "${KWXFFI_ROOT}/kwxgen/${source_file}")
endforeach()

add_library(kwxgen_core STATIC ${KWXGEN_LIB_SRC})

target_include_directories(kwxgen_core PUBLIC
    ${KWXFFI_ROOT}/kwxgen/src
    ${KWXFFI_ROOT}/kwxgen/src/lang
)

target_link_libraries(kwxgen_core PUBLIC glaze::glaze)

# ###################### Test executables #######################

add_executable(kwx_parser_tests unit/parsers_test.cpp)

target_link_libraries(kwx_parser_tests PRIVATE kwxgen_core)

# The parser tests and the checker scripts assume kwxgen exists alongside them.
add_dependencies(kwx_parser_tests kwxgen)

add_executable(kwx_sample_scan_tests unit/sample_scan_test.cpp)

target_link_libraries(kwx_sample_scan_tests PRIVATE kwxgen_core)

add_dependencies(kwx_sample_scan_tests kwxgen)

# ###################### Test registration #######################

enable_testing()

add_test(NAME parser_tests
    COMMAND kwx_parser_tests "${CMAKE_CURRENT_LIST_DIR}/fixtures"
)
set_tests_properties(parser_tests PROPERTIES LABELS cheap)

add_test(NAME sample_scan_tests
    COMMAND kwx_sample_scan_tests
)
set_tests_properties(sample_scan_tests PROPERTIES LABELS cheap)

add_test(NAME guard_lint
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_LIST_DIR}/checks/guard_lint.py"
        --root "${KWXFFI_ROOT}"
)
set_tests_properties(guard_lint PROPERTIES LABELS cheap)

add_test(NAME guard_parity
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_LIST_DIR}/checks/guard_parity.py"
        --root "${KWXFFI_ROOT}"
)
set_tests_properties(guard_parity PROPERTIES LABELS cheap)

# The generator emits the declared parameter list; extern "C" dispatches by
# position into the definition. A disagreement is not a link error -- it faults
# inside wxWidgets -- so nothing else catches it.
add_test(NAME signature_parity
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_LIST_DIR}/checks/signature_parity.py"
        --root "${KWXFFI_ROOT}"
)
set_tests_properties(signature_parity PROPERTIES LABELS cheap)

# Every sibling repository's kwxgen.config.json must declare app_out_path, which is
# where bare `kwxgen generate-app` writes its app module. The checker exits 77
# (CTest SKIP) when no sibling checkout is present.
add_test(NAME app_config
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_LIST_DIR}/checks/app_config.py"
        --root "${KWXFFI_ROOT}"
)
set_tests_properties(app_config PROPERTIES
    LABELS cheap
    SKIP_RETURN_CODE 77
)

add_test(NAME checker_self_test
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_LIST_DIR}/checks/checker_self_test.py"
)
set_tests_properties(checker_self_test PROPERTIES LABELS cheap)

# cgo compiles the Go preamble as C99; the public headers must stay includable
# from a C translation unit. The checker exits 77 (CTest SKIP) when no C
# compiler is available.
find_program(KWXFFI_C_COMPILER NAMES clang gcc cc)
add_test(NAME c_includability
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_LIST_DIR}/checks/c_includability.py"
        --root "${KWXFFI_ROOT}"
)
set_tests_properties(c_includability PROPERTIES
    LABELS cheap
    SKIP_RETURN_CODE 77
)
if(KWXFFI_C_COMPILER)
    set_tests_properties(c_includability PROPERTIES
        ENVIRONMENT "CC=${KWXFFI_C_COMPILER}"
    )
endif()

# Every backend must cover the TypeScript reference surface at --profile full.
# The checker exits 77 (CTest SKIP) when no kwxgen binary is available.
add_test(NAME binding_coverage
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_LIST_DIR}/checks/binding_coverage.py"
        --root "${KWXFFI_ROOT}"
        --kwxgen "$<TARGET_FILE:kwxgen>"
)
set_tests_properties(binding_coverage PROPERTIES
    LABELS cheap
    SKIP_RETURN_CODE 77
)

# The --wx_surface manifests are the artifact under test: the checker exits 77
# (CTest SKIP) when no kwxgen binary is available.
add_test(NAME surface_manifest
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_LIST_DIR}/checks/surface_manifest.py"
        --root "${KWXFFI_ROOT}"
        --kwxgen "$<TARGET_FILE:kwxgen>"
)
set_tests_properties(surface_manifest PROPERTIES LABELS cheap SKIP_RETURN_CODE 77)

add_test(NAME export_snapshot
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_LIST_DIR}/checks/export_snapshot.py"
        --root "${KWXFFI_ROOT}"
        --kwxgen "$<TARGET_FILE:kwxgen>"
)
set_tests_properties(export_snapshot PROPERTIES LABELS cheap)

add_test(NAME deno_check
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_LIST_DIR}/checks/deno_check.py"
        --root "${KWXFFI_ROOT}"
        --kwxgen "$<TARGET_FILE:kwxgen>"
)
set_tests_properties(deno_check PROPERTIES LABELS cheap SKIP_RETURN_CODE 77)

# Runtime symbol resolution needs a shared library. A KWXFFI_BUILD_BOTH build
# names the shared target kwxFFI_shared; a plain shared build names it kwxFFI.
if(TARGET kwxFFI_shared)
    set(kwxfi_shared_target kwxFFI_shared)
elseif(TARGET kwxFFI AND KWXFFI_BUILD_SHARED)
    set(kwxfi_shared_target kwxFFI)
else()
    set(kwxfi_shared_target "")
endif()

if(kwxfi_shared_target)
    add_test(NAME symbol_resolve
        COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_LIST_DIR}/checks/symbol_resolve.py"
            --root "${KWXFFI_ROOT}"
            --library "$<TARGET_FILE:${kwxfi_shared_target}>"
            --kwxgen "$<TARGET_FILE:kwxgen>"
    )
    set_tests_properties(symbol_resolve PROPERTIES LABELS library)
endif()

# A header default of `T{}`/`T()` makes a class parameter omittable, so the generated body
# must null-test it. Regression guard for the kwxLua `wxBackstage:AddButton` report: the
# generated source is read directly (no library needed), and when a shared library exists
# the runtime leg proves NULL selects the default instead of dereferencing address 0.
set(backstage_default_args_library_args "")
if(kwxfi_shared_target)
    set(backstage_default_args_library_args
        "--library" "$<TARGET_FILE:${kwxfi_shared_target}>")
endif()
add_test(NAME backstage_default_args
    COMMAND ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_LIST_DIR}/issue_tests/verify_backstage_defaults/repro.py"
        --root "${KWXFFI_ROOT}"
        ${backstage_default_args_library_args}
)
set_tests_properties(backstage_default_args PROPERTIES
    LABELS cheap
    SKIP_RETURN_CODE 77
)
