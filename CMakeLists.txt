cmake_minimum_required(VERSION 3.30)

# Control which kwxFFI libraries are built (static, shared, or both)
# Must be defined before project() for runtime library configuration
option(KWXFFI_BUILD_SHARED "Build kwxFFI as shared library (DLL/SO)" OFF)
option(KWXFFI_BUILD_BOTH "Build both static and shared kwxFFI from one wxWidgets build" OFF)
option(KWXFFI_BUILD_TESTS "Build and register kwxFFI tests" OFF)
option(KWXFFI_BUILD_TOOLS "Build kwxFFI developer tools" OFF)

set(KWXFFI_USE_PREBUILT "" CACHE PATH "Extracted prebuilt kwxFFI + wxWidgets tree; skips the wxWidgets fetch and wrapper compilation")

string(TIMESTAMP YEAR "%y") # e.g., "25"
string(TIMESTAMP DOY "%j") # e.g., "192"
string(TIMESTAMP PROJECT_YEAR "%Y")
math(EXPR BUILD_NUM "${YEAR}%100 * 1000 + ${DOY}")

set(PROJECT_VERSION_MAJOR 0)
set(PROJECT_VERSION_MINOR 2)
set(PROJECT_VERSION_PATCH 0)
set(PROJECT_VERSION_BUILD ${BUILD_NUM})
set(PROJECT_VERSION_YEAR ${PROJECT_YEAR})

project(kwxFFI
    LANGUAGES
    CXX C
    VERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}.${PROJECT_VERSION_BUILD}
    DESCRIPTION "wxWidgets Foreign Function Interface"
    HOMEPAGE_URL "https://github.com/KeyWorksRW/kwxFFI"
)

# True when this configure produces any shared kwxFFI library, either from a
# dedicated shared build or from the shared half of a KWXFFI_BUILD_BOTH build.
if(KWXFFI_BUILD_SHARED OR KWXFFI_BUILD_BOTH)
    set(KWXFFI_ANY_SHARED ON)
else()
    set(KWXFFI_ANY_SHARED OFF)
endif()

# Force release runtime in Debug builds when building shared DLL
# Must be AFTER project() so compiler is detected, but BEFORE any targets are created
if(MSVC AND KWXFFI_ANY_SHARED)
    # Explicitly set runtime flags for Debug configuration
    set(CMAKE_CXX_FLAGS_DEBUG "/MD /Zi /Ob0 /Od /RTC1" CACHE STRING "C++ Debug with release runtime" FORCE)
    set(CMAKE_C_FLAGS_DEBUG "/MD /Zi /Ob0 /Od /RTC1" CACHE STRING "C Debug with release runtime" FORCE)
    # Also set for Release to ensure consistency
    string(REPLACE "/MT" "/MD" CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}")
    string(REPLACE "/MT" "/MD" CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE}" CACHE STRING "C++ Release flags" FORCE)
    set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE}" CACHE STRING "C Release flags" FORCE)
endif()

# ###################### Check for Multi-Config Generator #######################
get_property(isMultiConfig GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)

if(NOT isMultiConfig)
    message("\nBecause you are using a single target generator, you MUST specify")
    message("    a \"--config [Debug|Release]\" option with the cmake --build command\n")

    set(allowedBuildTypes Debug Release)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "${allowedBuildTypes}")

    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
    elseif(NOT CMAKE_BUILD_TYPE IN_LIST allowedBuildTypes)
        message(FATAL_ERROR "Unknown build type: ${CMAKE_BUILD_TYPE}")
    endif()
endif()

# ###################### General Settings #######################
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ###################### sccache #######################
find_program(SCCACHE_PROGRAM sccache)
if(SCCACHE_PROGRAM)
    message(STATUS "sccache found: ${SCCACHE_PROGRAM}")
    set(CMAKE_C_COMPILER_LAUNCHER "${SCCACHE_PROGRAM}")
    set(CMAKE_CXX_COMPILER_LAUNCHER "${SCCACHE_PROGRAM}")
else()
    message(STATUS "sccache not found; building without a compiler cache")
endif()

# ###################### Options #######################
# Only generate compile_commands.json for local development
if(NOT DEFINED ENV{CI})
    # creates a compile_commands.json file in the build directory, suitable for clangd
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

# Keep BUILD_SHARED_LIBS OFF so wxWidgets dependencies (libwebp) build as static.
# kwxFFI library types are controlled by the KWXFFI_BUILD_SHARED and
# KWXFFI_BUILD_BOTH options.
set(BUILD_SHARED_LIBS OFF)

if(KWXFFI_BUILD_BOTH)
    message(NOTICE "Building kwxFFI as static and shared libraries with static wxWidgets libraries")
    if(KWXFFI_BUILD_SHARED)
        message(NOTICE "  KWXFFI_BUILD_BOTH takes precedence; KWXFFI_BUILD_SHARED is ignored")
    endif()
    if(MSVC)
        message(NOTICE "  Using release runtime library (/MD) for DLL compatibility")
    endif()
elseif(KWXFFI_BUILD_SHARED)
    message(NOTICE "Building kwxFFI as shared DLL with static wxWidgets libraries")
    if(MSVC)
        message(NOTICE "  Using release runtime library (/MD) for DLL compatibility")
    endif()
else()
    message(NOTICE "Building kwxFFI as static library with static wxWidgets libraries")
endif()

# ###################### Version #######################
# Generate C++ header file with version constants for use in source code
configure_file(
    ${CMAKE_CURRENT_LIST_DIR}/src/version.h.in
    ${CMAKE_CURRENT_LIST_DIR}/src/version.h
    @ONLY
)

# Generate Windows resource file with version info for executable properties
configure_file(
    ${CMAKE_CURRENT_LIST_DIR}/src/version.rc.in
    ${CMAKE_CURRENT_LIST_DIR}/src/version.rc
    @ONLY
)

if(MSVC)
    # /O1 often results in faster code than /O2 due to CPU caching
    string(REPLACE "/O2" "/O1" cl_optimize ${CMAKE_CXX_FLAGS_RELEASE})
    set(CMAKE_CXX_FLAGS_RELEASE ${cl_optimize} CACHE STRING "C++ Release flags" FORCE)

    string(REPLACE "/O2" "/O1" cl_optimize ${CMAKE_C_FLAGS_RELEASE})
    set(CMAKE_C_FLAGS_RELEASE ${cl_optimize} CACHE STRING "C Release flags" FORCE)

    # Using /Z7 instead of /Zi to avoid blocking while parallel compilers write to the pdb file.
    # This can considerably speed up build times at the cost of larger object files.
    string(REPLACE "/Zi" "/Z7" z_seven ${CMAKE_CXX_FLAGS_DEBUG})
    set(CMAKE_CXX_FLAGS_DEBUG ${z_seven} CACHE STRING "C++ Debug flags" FORCE)

    string(REPLACE "/Zi" "/Z7" z_seven ${CMAKE_C_FLAGS_DEBUG})
    set(CMAKE_C_FLAGS_DEBUG ${z_seven} CACHE STRING "C Debug flags" FORCE)

    # Enable AddressSanitizer in Debug builds
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(/fsanitize=address)
        add_link_options(/fsanitize=address)
        add_link_options(/INCREMENTAL:YES /OPT:NOREF /OPT:ICF)
    endif()

    # Increase stack size for large projects with many object files
    string(APPEND CMAKE_EXE_LINKER_FLAGS " /STACK:8388608") # 8MB stack
else()
    # For GCC/Clang/Xcode, optimize for size in Release builds
    string(REPLACE "-O3" "-Os" cl_optimize ${CMAKE_CXX_FLAGS_RELEASE})
    set(CMAKE_CXX_FLAGS_RELEASE ${cl_optimize} CACHE STRING "C++ Release flags" FORCE)

    string(REPLACE "-O3" "-Os" cl_optimize ${CMAKE_C_FLAGS_RELEASE})
    set(CMAKE_C_FLAGS_RELEASE ${cl_optimize} CACHE STRING "C Release flags" FORCE)

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_BUILD_TYPE STREQUAL "Debug")
        # Reduce size of debug info -- wxWidgets has tons of macros, so without these startup time
        # in the lldb debugger is very slow due to the large amount of debug info generated by the
        # macros and other debug information.
        add_compile_options(-g)
        add_compile_options(-flimit-debug-info)
    endif()

endif()

if(UNIX AND NOT APPLE)
    # Use the package PkgConfig to detect GTK+ headers/library files
    find_package(PkgConfig REQUIRED)

    pkg_check_modules(GTK3 REQUIRED gtk+-3.0)
    include_directories(${GTK3_INCLUDE_DIRS})
    link_directories(${GTK3_LIBRARY_DIRS})
    add_definitions(${GTK3_CFLAGS_OTHER})

    pkg_check_modules(X11 REQUIRED x11)
    include_directories(${X11_INCLUDE_DIRS})
    link_directories(${X11_LIBRARY_DIRS})
    add_definitions(${X11_CFLAGS_OTHER})
elseif(APPLE)
    # Ensure the stdlib extension macro is defined for all compilation units (including fetched
    # projects)
    add_definitions(-D__STDC_WANT_LIB_EXT1__=1)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -D__STDC_WANT_LIB_EXT1__=1")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -D__STDC_WANT_LIB_EXT1__=1")
endif()

# ###################### Set wxWidgets location macros #######################
if(WIN32)
    set(wxWidgets_REQUIRED_COMPONENTS base core lunasvg aui html ribbon richtext propgrid webview stc xml xrc gl media
        net qa)
else()
    set(wxWidgets_REQUIRED_COMPONENTS base core lunasvg aui html ribbon richtext propgrid stc xml xrc gl media net qa)
endif()

if(NOT KWXFFI_USE_PREBUILT)
include(FetchContent)

# Suppress verbose FetchContent git output
set(FETCHCONTENT_QUIET ON)

# Set wxWidgets build options BEFORE FetchContent_MakeAvailable
# wxWidgets is always built as static libraries even though kwxFFI is a shared DLL
set(wxBUILD_SHARED OFF CACHE BOOL "Build wxWidgets as static libraries" FORCE)
set(wxBUILD_USE_STATIC_RUNTIME OFF CACHE BOOL "Use dynamic runtime library")

set(wxUSE_UNICODE_UTF8 1 CACHE BOOL "Use UTF-8 internally in wxWidgets")
set(wxUSE_UTF8_LOCALE_ONLY 1 CACHE BOOL "Use UTF-8 locale only in wxWidgets")
set(wxUSE_GUI ON CACHE BOOL "This is a GUI application" FORCE)
set(wxUSE_NANOSVG OFF CACHE BOOL "Use NanoSVG for rendering SVG images" FORCE)
set(wxBUILD_INSTALL OFF CACHE BOOL "Don't build wxWidgets install")

set(wxUSE_IFF OFF CACHE BOOL "Don't build iff image support")

# Force all third-party libraries to use builtin versions.
# Downstream language bindings ship prebuilt binaries and cannot rely on
# OS-provided system libraries being available at runtime.
set(wxUSE_SYS_LIBS OFF CACHE BOOL "Force using all built-in libraries" FORCE)
set(wxUSE_LUNASVG builtin CACHE BOOL "Use LunaSVG for rendering SVG images" FORCE)
set(wxUSE_ZLIB builtin CACHE STRING "Use builtin zlib" FORCE)
set(wxUSE_LIBPNG builtin CACHE STRING "Use builtin libpng" FORCE)
set(wxUSE_LIBJPEG builtin CACHE STRING "Use builtin libjpeg" FORCE)
set(wxUSE_EXPAT builtin CACHE STRING "Use builtin expat" FORCE)
set(wxUSE_LIBWEBP builtin CACHE STRING "Use builtin libwebp" FORCE)
# On Windows, the only browser backend that ships with Windows 10 and 11 is IE.
# To use the Edge backend, we would need to install the WebView2 runtime.
set(wxUSE_WEBVIEW_EDGE OFF CACHE BOOL "Use wxWebView Edge backend for web viewing")

if(WIN32)
    set(wxUSE_WEBVIEW_IE ON CACHE BOOL "Use wxWebView IE backend for web viewing")
    set(wxUSE_WEBVIEW ON CACHE BOOL "Use wxWidgets' web viewing classes")
    set(wxUSE_WEBVIEW_WEBKIT OFF CACHE BOOL "Use wxWebView WebKit for web viewing")
elseif(APPLE)
    # Apple ships with WebKit, so this should get enabled once it is verified
    # that it works
    # set( wxUSE_WEBVIEW ON CACHE BOOL "Don't use wxWidgets' web viewing classes" )
    # set( wxUSE_WEBVIEW_WEBKIT ON CACHE BOOL "Use wxWebView WebKit for web viewing" )
    set(wxUSE_WEBVIEW OFF CACHE BOOL "Don't use wxWidgets' web viewing classes")
else()
    # Unix doesn't ship WebKit on all platforms, so we can't use it unless we
    # install it.
    set(wxUSE_WEBVIEW OFF CACHE BOOL "Don't use wxWidgets' web viewing classes")
endif()

if(APPLE)
    set(wxUSE_LIBTIFF OFF CACHE STRING "Don't use libtiff (problems compiling on Mac)" FORCE)
else()
    set(wxUSE_LIBTIFF builtin CACHE STRING "Use builtin libtiff" FORCE)
endif()

# Regex (PCRE2) is builtin on every platform so wxRegEx can be wrapped
# unconditionally by the FFI.
set(wxUSE_REGEX builtin CACHE STRING "Use builtin regex (PCRE2)" FORCE)

# Force wxWidgets to build in Release mode even if parent is Debug
# This ensures wx libraries use release runtime (/MD) instead of debug (/MDd)
if(MSVC AND KWXFFI_ANY_SHARED)
    set(CMAKE_TRY_COMPILE_CONFIGURATION Release)
    # Tell wxWidgets CMakeLists to build Release
    set(CMAKE_BUILD_TYPE_INIT Release)
endif()

# wxWidgets is downloaded once per build tree. When configuring an additional
# build directory, pass
#   -DFETCHCONTENT_SOURCE_DIR_WXWIDGETS=<absolute path to downloaded sources>
# and FetchContent reuses that tree instead of downloading it again.
message(STATUS "Fetching wxWidgets")

FetchContent_Declare(
    wxWidgets
    URL https://github.com/KeyWorksRW/kwxFetch/releases/download/wx-3.4-latest/kwxFetch-source.tar.xz
    DOWNLOAD_NO_PROGRESS TRUE
    UPDATE_DISCONNECTED FALSE  # Explicitly enable updates
)

message(NOTICE "Configuring wxWidgets...")

FetchContent_MakeAvailable(wxWidgets)

message(NOTICE "wxWidgets has been fetched and configured.")
message(STATUS "wxWidgets sources: " ${wxWidgets_SOURCE_DIR})

# The generic colour/font/file/dir dialog implementations are only part of the
# wxWidgets wxcore target on macOS (OSX_COMMON_SRC) and wxUniversal (UNIV_SRC).
# The MSW and GTK builds compile their native counterparts instead, so add the
# portable implementations here to give the FFI one platform-independent
# wxGeneric*Dialog surface. macOS already builds them and must not get them twice.
if(NOT APPLE)
    target_sources(wxcore PRIVATE
        ${wxWidgets_SOURCE_DIR}/src/generic/colrdlgg.cpp
        ${wxWidgets_SOURCE_DIR}/src/generic/fontdlgg.cpp
        ${wxWidgets_SOURCE_DIR}/src/generic/filedlgg.cpp
        ${wxWidgets_SOURCE_DIR}/src/generic/dirdlgg.cpp)
endif()

# The bundled expat moved its XML_Char string helpers (xcslen/xcscmp/xcsncmp)
# out of xmlparse.c into a new xcs.c. FetchContent refreshes the wxWidgets
# snapshot in place, but CMake does not track the included
# build/cmake/lib/expat.cmake as a configure dependency, so an existing build
# tree can keep linking wxexpat without xcs.c and fail with undefined
# xcslen/xcsncmp. Compile the source whenever the refreshed snapshot has it and
# the target does not include it yet.
if(TARGET wxexpat)
    set(_kwxfi_expat_xcs "${wxWidgets_SOURCE_DIR}/src/expat/expat/lib/xcs.c")
    if(EXISTS "${_kwxfi_expat_xcs}")
        get_target_property(_kwxfi_expat_sources wxexpat SOURCES)
        if(NOT _kwxfi_expat_sources MATCHES "xcs\\.c")
            target_sources(wxexpat PRIVATE "${_kwxfi_expat_xcs}")
        endif()
    endif()
endif()

# Set the library directory based on platform
if(WIN32)
    set(WX_LIB_DIR ${wxWidgets_BUILD_DIR}/lib/vc_x64_lib)
elseif(APPLE)
    set(WX_LIB_DIR ${wxWidgets_BUILD_DIR}/lib)
elseif(UNIX)
    set(WX_LIB_DIR ${wxWidgets_BUILD_DIR}/lib)
endif()
else()
    include(${CMAKE_CURRENT_LIST_DIR}/cmake/kwx-prebuilt.cmake)
endif()

# ###################### Libraries and Executables #######################

include(files_list.cmake)

# Library types produced by this configure. KWXFFI_BUILD_BOTH takes precedence
# over KWXFFI_BUILD_SHARED so a single configure yields both artifacts.
if(KWXFFI_BUILD_BOTH)
    set(kwxfi_library_types static shared)
elseif(KWXFFI_BUILD_SHARED)
    set(kwxfi_library_types shared)
else()
    set(kwxfi_library_types static)
endif()

# Apply the settings shared by every kwxFFI library type. Variables such as
# WX_LIB_DIR and wxWidgets_LIBRARIES are read when a target is configured.
#   target       - CMake target to configure
#   library_type - "static" or "shared"
function(kwxfi_configure_target target library_type)
    target_precompile_headers(${target} PRIVATE "include/kwx_wrapper.h")

    # Force release runtime in Debug builds for shared DLL via target options
    if(MSVC AND library_type STREQUAL "shared")
        target_compile_options(${target} PRIVATE
            $<$<CONFIG:Debug>:/MD>  # Use release runtime in Debug builds
        )
    endif()

    # wxWidgets is static, so we don't define WXUSINGDLL
    # target_compile_definitions( ${target} PRIVATE WXUSINGDLL )

    if(MSVC)
        target_link_directories(${target} PRIVATE ${WX_LIB_DIR})
    elseif(UNIX)
        # APPLE also satisfies UNIX, and defining __WXGTK__ there makes wxWidgets pull in
        # both its GTK and its OSX headers, producing conflicting WXWidget typedefs.
        # Only the define is guarded; WX_LIB_DIR is still needed on Apple.
        if(NOT APPLE)
            target_compile_definitions(${target} PRIVATE __WXGTK__)
        endif()
        target_link_directories(${target} PRIVATE ${WX_LIB_DIR})
    endif()

    # Define SHARED_LIBRARY when building as shared DLL
    if(WIN32 AND library_type STREQUAL "shared")
        target_compile_definitions(${target} PRIVATE SHARED_LIBRARY)
    endif()

    target_include_directories(${target} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${wxWidgets_SOURCE_DIR}/include
    )

    if(WIN32)
        target_include_directories(${target} PRIVATE
            ${wxWidgets_BUILD_DIR}/lib/vc_x64_lib/mswu
        )
    elseif(APPLE)
        target_include_directories(${target} PRIVATE
            ${wxWidgets_BUILD_DIR}/lib/osx_cocoa-unicode-static
        )
    elseif(UNIX)
        target_include_directories(${target} PRIVATE
            ${wxWidgets_BUILD_DIR}/lib/gtk3_unixu-3.3/include
        )
    else()
        message(FATAL_ERROR "Unsupported platform: Only WIN32, APPLE, or UNIX are supported.")
    endif()

    # PUBLIC so callers only need to link kwxFFI to get all wxWidgets dependencies
    target_link_libraries(${target} PUBLIC ${wxWidgets_LIBRARIES} ${wxWidgets_BUILTIN_LIBS})

    # MSAA query surface (src/wx_msaa.cpp). oleacc provides
    # AccessibleObjectFromWindow / AccessibleChildren / GetRoleText; uuid
    # provides IID_IAccessible for static consumers of this target.
    if(WIN32)
        target_link_libraries(${target} PUBLIC oleacc uuid)
    endif()

    # On MSVC the static library and the shared library's import library are both
    # named kwxFFI.lib, so a BOTH build gives each library type its own directory.
    # Multi-config generators append /<CONFIG> to these paths.
    if(KWXFFI_BUILD_BOTH)
        set(output_dir "${CMAKE_BINARY_DIR}/../lib/${library_type}")
    else()
        set(output_dir "${CMAKE_BINARY_DIR}/../lib")
    endif()

    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME kwxFFI
        ARCHIVE_OUTPUT_DIRECTORY "${output_dir}"
        LIBRARY_OUTPUT_DIRECTORY "${output_dir}"
        RUNTIME_OUTPUT_DIRECTORY "${output_dir}"
    )

    # Force consistent DLL name on Windows regardless of compiler (MSVC vs Clang)
    if(WIN32 AND library_type STREQUAL "shared")
        set_target_properties(${target} PROPERTIES PREFIX "")
    endif()
endfunction()

if(NOT KWXFFI_USE_PREBUILT)
foreach(component ${wxWidgets_REQUIRED_COMPONENTS})
    list(APPEND wxWidgets_LIBRARIES wx${component})
endforeach()

# Third-party builtin libraries built by wxWidgets but linked PRIVATELY by wx
# component libraries. Static consumers don't get these transitively, so we
# must link them explicitly for downstream FFI consumers.
set(wxWidgets_BUILTIN_LIBS wxzlib wxpng wxjpeg wxexpat wxscintilla wxlexilla)

# webp uses its upstream CMake target names (wx_set_builtin_target_output_name
# only renames the output file, not the CMake target)
list(APPEND wxWidgets_BUILTIN_LIBS webp webpdemux sharpyuv)

list(APPEND wxWidgets_BUILTIN_LIBS wxregex)

if(NOT APPLE)
    list(APPEND wxWidgets_BUILTIN_LIBS wxtiff)
endif()

# Create one library target per requested type from the same wxWidgets build.
foreach(library_type IN LISTS kwxfi_library_types)
    if(library_type STREQUAL "static")
        set(target_name kwxFFI)
        add_library(${target_name} STATIC ${FFI_SRC_FILES} ${FFI_HDR_FILES})
    else()
        # A shared-only build keeps the historical target name; a BOTH build
        # needs a distinct name because both artifacts are emitted.
        if(KWXFFI_BUILD_BOTH)
            set(target_name kwxFFI_shared)
        else()
            set(target_name kwxFFI)
        endif()
        add_library(${target_name} SHARED ${FFI_SRC_FILES} ${FFI_HDR_FILES})
    endif()

    kwxfi_configure_target(${target_name} ${library_type})
endforeach()
endif()

# ###################### Developer tools #######################
if(KWXFFI_BUILD_TOOLS AND TARGET kwxFFI AND NOT KWXFFI_USE_PREBUILT)
    add_executable(kwx_constants_dump tools/kwx_constants_dump.cpp)
    target_link_libraries(kwx_constants_dump PRIVATE kwxFFI)
    set_target_properties(kwx_constants_dump PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
endif()

# ###################### kwxgen code generator subdirectory #######################
# In prebuilt mode kwxgen is the imported executable from the bundle.
if(NOT KWXFFI_USE_PREBUILT)
    add_subdirectory(kwxgen)
endif()

# ###################### Prebuilt manifest #######################
if(NOT KWXFFI_USE_PREBUILT)
    include(${CMAKE_CURRENT_LIST_DIR}/cmake/kwx-prebuilt-manifest.cmake)
    add_custom_target(kwx_prebuilt_manifest)
endif()

# ###################### Tests #######################
if(KWXFFI_BUILD_TESTS AND NOT KWXFFI_USE_PREBUILT)
    enable_testing()
    add_subdirectory(tests)
endif()
