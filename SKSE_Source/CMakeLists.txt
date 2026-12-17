cmake_minimum_required(VERSION 3.21)

project(OSkinBnPRSV VERSION 1.0.0 LANGUAGES CXX)

set(MOD_FOLDER_NAME "OSkin BnP RSV Dev")
set(SKYRIM_MODS_FOLDER "E:/Skyrim/development/mods")
if(DEFINED ENV{OSKIN_BNP_RSV_OUTPUT_FOLDER} AND NOT "$ENV{OSKIN_BNP_RSV_OUTPUT_FOLDER}" STREQUAL "")
    set(OUTPUT_FOLDER "$ENV{OSKIN_BNP_RSV_OUTPUT_FOLDER}")
else()
    set(OUTPUT_FOLDER "${SKYRIM_MODS_FOLDER}/${MOD_FOLDER_NAME}")
endif()

option(OSKIN_BNP_RSV_BUILD_TESTS "Build native pure-C++ unit tests" ON)

set(VCPKG_TARGET_TRIPLET "x64-windows-static" CACHE STRING "")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "" FORCE)

find_package(nlohmann_json CONFIG REQUIRED)

# --------------------------------------------------------------------------- #
# 1. Pure C++23 Core Library (Zero RE/SKSE/Windows dependencies -> unit tests)
# --------------------------------------------------------------------------- #
add_library(oskin_bnp_rsv_core STATIC
    core/src/Config.cpp
    core/src/VfsScanner.cpp
    core/src/OSkinJsonGenerator.cpp
)
target_compile_features(oskin_bnp_rsv_core PUBLIC cxx_std_23)
target_include_directories(oskin_bnp_rsv_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/core/include
)
target_link_libraries(oskin_bnp_rsv_core PUBLIC
    nlohmann_json::nlohmann_json
)
if(MSVC)
    set_property(TARGET oskin_bnp_rsv_core PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_definitions(oskin_bnp_rsv_core PRIVATE _SILENCE_STDEXT_ARR_ITERS_DEPRECATION_WARNING)
endif()

# --------------------------------------------------------------------------- #
# 2. Pure C++ Native Unit Tests
# --------------------------------------------------------------------------- #
if(OSKIN_BNP_RSV_BUILD_TESTS)
    add_executable(oskin_bnp_rsv_tests
        tests/test_main.cpp
    )
    target_compile_features(oskin_bnp_rsv_tests PRIVATE cxx_std_23)
    target_link_libraries(oskin_bnp_rsv_tests PRIVATE oskin_bnp_rsv_core)
    if(MSVC)
        set_property(TARGET oskin_bnp_rsv_tests PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
endif()

# --------------------------------------------------------------------------- #
# 3. SKSE Plugin DLL (MIT CommonLibVR + SKSE Menu Framework)
# --------------------------------------------------------------------------- #
if(NOT DEFINED ENV{COMMONLIB_SSE_FOLDER})
    message(FATAL_ERROR "Missing COMMONLIB_SSE_FOLDER environment variable (expected MIT CommonLibVR)")
endif()

set(CommonLibPath "$ENV{COMMONLIB_SSE_FOLDER}")
if(EXISTS "${CommonLibPath}/COPYING.txt" OR EXISTS "${CommonLibPath}/COPYING")
    message(FATAL_ERROR "Refusing to link GPL CommonLib at '${CommonLibPath}'. Use MIT FatelessAI/CommonLibVR.")
endif()
set(CommonLibName "CommonLibSSE")

set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${CommonLibPath}" ${CMAKE_CURRENT_BINARY_DIR}/_deps/clib-build EXCLUDE_FROM_ALL)
get_target_property(COMMONLIB_SRC_DIR CommonLibSSE SOURCE_DIR)
include("${COMMONLIB_SRC_DIR}/cmake/CommonLibSSE.cmake")

add_commonlibsse_plugin(${PROJECT_NAME}
    SOURCES
        plugin.cpp
        src/PluginController.cpp
        src/MenuUI.cpp
        version.rc
)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_precompile_headers(${PROJECT_NAME} PRIVATE PCH.h)
target_link_libraries(${PROJECT_NAME}
    PRIVATE
        oskin_bnp_rsv_core
        nlohmann_json::nlohmann_json
        ${CommonLibName}::${CommonLibName}
)
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_compile_definitions(${PROJECT_NAME} PRIVATE
    _SILENCE_STDEXT_ARR_ITERS_DEPRECATION_WARNING
    OSKIN_BNP_RSV_VERSION="${PROJECT_VERSION}"
)

if(MSVC)
    set_property(TARGET ${PROJECT_NAME} PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    if(TARGET ${CommonLibName})
        set_property(TARGET ${CommonLibName} PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
    target_link_options(${PROJECT_NAME} PRIVATE
        /INCREMENTAL:NO
        /OPT:REF
        /OPT:ICF
    )
endif()

if(DEFINED OUTPUT_FOLDER)
    set(DLL_FOLDER "${OUTPUT_FOLDER}/SKSE/Plugins")
    message(STATUS "SKSE plugin output folder: ${DLL_FOLDER}")

    add_custom_command(
        TARGET "${PROJECT_NAME}"
        POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${DLL_FOLDER}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:${PROJECT_NAME}>" "${DLL_FOLDER}/$<TARGET_FILE_NAME:${PROJECT_NAME}>"
        VERBATIM
    )

    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_custom_command(
            TARGET "${PROJECT_NAME}"
            POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_PDB_FILE:${PROJECT_NAME}>" "${DLL_FOLDER}/$<TARGET_PDB_FILE_NAME:${PROJECT_NAME}>"
            VERBATIM
        )
    endif()
endif()
