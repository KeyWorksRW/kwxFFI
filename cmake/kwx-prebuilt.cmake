# Import the prebuilt kwxFFI + wxWidgets bundle located at KWXFFI_USE_PREBUILT.
# Creates the targets and variables a source build would produce, so consumers
# link the extracted archives without fetching or compiling anything.

set(kwx_prebuilt_manifest_path "${KWXFFI_USE_PREBUILT}/kwx-prebuilt-targets.cmake")

if(NOT EXISTS "${kwx_prebuilt_manifest_path}")
    message(FATAL_ERROR
        "KWXFFI_USE_PREBUILT is set to \"${KWXFFI_USE_PREBUILT}\" but the "
        "prebuilt manifest \"${kwx_prebuilt_manifest_path}\" does not exist.")
endif()

include("${kwx_prebuilt_manifest_path}")

if(NOT DEFINED KWX_PREBUILT_wxbase)
    message(FATAL_ERROR
        "The prebuilt manifest \"${kwx_prebuilt_manifest_path}\" does not "
        "define KWX_PREBUILT_wxbase; cannot derive WX_LIB_DIR.")
endif()

# The manifest's KWX_PREBUILT_WX_LIB_DIR is written from WX_LIB_DIR, which is
# rootless when wxWidgets_BUILD_DIR is empty during a source build. The wxbase
# archive lives in the real variant lib directory, so derive the path from it;
# this resolves in both a staged and a published bundle.
get_filename_component(kwx_prebuilt_wx_lib_dir "${KWX_PREBUILT_wxbase}" DIRECTORY)

# Cache the wxWidgets location variables the consumers read. A normal variable
# set here is scoped to this directory, whereas FetchContent exposes
# wxWidgets_SOURCE_DIR as a cache entry that every consumer directory sees.
set(wxWidgets_SOURCE_DIR "${KWXFFI_USE_PREBUILT}/wx" CACHE PATH "Prebuilt wxWidgets source tree" FORCE)
set(wxWidgets_BUILD_DIR "${KWXFFI_USE_PREBUILT}/wx" CACHE PATH "Prebuilt wxWidgets build tree" FORCE)
set(wxWidgets_BINARY_DIR "${wxWidgets_BUILD_DIR}" CACHE PATH "Prebuilt wxWidgets binary tree" FORCE)
set(WX_LIB_DIR "${kwx_prebuilt_wx_lib_dir}" CACHE PATH "Prebuilt wxWidgets library directory" FORCE)

set(kwx_prebuilt_metadata_names VERSION COMPILER_ID COMPILER_VERSION WX_LIB_DIR)

get_cmake_property(kwx_prebuilt_all_variables VARIABLES)
set(kwx_prebuilt_target_names "")
foreach(kwx_prebuilt_variable IN LISTS kwx_prebuilt_all_variables)
    if(NOT kwx_prebuilt_variable MATCHES "^KWX_PREBUILT_")
        continue()
    endif()
    string(REGEX REPLACE "^KWX_PREBUILT_" "" kwx_prebuilt_name "${kwx_prebuilt_variable}")
    if(kwx_prebuilt_name IN_LIST kwx_prebuilt_metadata_names)
        continue()
    endif()
    list(APPEND kwx_prebuilt_target_names "${kwx_prebuilt_name}")
endforeach()
list(SORT kwx_prebuilt_target_names)

foreach(kwx_prebuilt_name IN LISTS kwx_prebuilt_target_names)
    set(kwx_prebuilt_location "${KWX_PREBUILT_${kwx_prebuilt_name}}")

    if(NOT EXISTS "${kwx_prebuilt_location}")
        message(FATAL_ERROR
            "kwxFFI prebuilt: \"${kwx_prebuilt_location}\" for target "
            "\"${kwx_prebuilt_name}\" does not exist.")
    endif()

    if(kwx_prebuilt_name STREQUAL "kwxFFI_shared")
        add_library(kwxFFI_shared SHARED IMPORTED)
    elseif(kwx_prebuilt_name STREQUAL "kwxFFI")
        add_library(kwxFFI STATIC IMPORTED)
    elseif(kwx_prebuilt_name STREQUAL "kwxgen")
        add_executable(kwxgen IMPORTED)
    else()
        add_library(${kwx_prebuilt_name} STATIC IMPORTED)
    endif()

    # Imported targets are directory-scoped by default, but consumers link
    # these by name from their own directory (the parent of this tree).
    set_target_properties(${kwx_prebuilt_name} PROPERTIES
        IMPORTED_GLOBAL TRUE
    )

    set_target_properties(${kwx_prebuilt_name} PROPERTIES
        IMPORTED_CONFIGURATIONS Release
        IMPORTED_LOCATION_RELEASE "${kwx_prebuilt_location}"
        MAP_IMPORTED_CONFIG_DEBUG Release
        MAP_IMPORTED_CONFIG_RELWITHDEBINFO Release
        MAP_IMPORTED_CONFIG_MINSIZEREL Release
    )

    message(NOTICE "kwxFFI prebuilt: imported ${kwx_prebuilt_name}")
endforeach()

message(NOTICE
    "kwxFFI prebuilt: a Debug or other non-Release consumer request is served the Release archive")

set(wxWidgets_LIBRARIES "")
foreach(kwx_prebuilt_component IN LISTS wxWidgets_REQUIRED_COMPONENTS)
    list(APPEND wxWidgets_LIBRARIES wx${kwx_prebuilt_component})
endforeach()

set(wxWidgets_BUILTIN_LIBS
    wxzlib wxpng wxjpeg wxexpat wxscintilla wxlexilla webp webpdemux sharpyuv wxregex)
if(NOT APPLE)
    list(APPEND wxWidgets_BUILTIN_LIBS wxtiff)
endif()

set(kwx_prebuilt_link_interface ${wxWidgets_LIBRARIES} ${wxWidgets_BUILTIN_LIBS})
if(WIN32)
    list(APPEND kwx_prebuilt_link_interface oleacc uuid)
endif()

foreach(kwx_prebuilt_ffi_target IN ITEMS kwxFFI kwxFFI_shared)
    if(TARGET ${kwx_prebuilt_ffi_target})
        set_target_properties(${kwx_prebuilt_ffi_target} PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/include;${wxWidgets_SOURCE_DIR}/include;${WX_LIB_DIR}/mswu"
            INTERFACE_LINK_LIBRARIES "${kwx_prebuilt_link_interface}"
        )
    endif()
endforeach()
