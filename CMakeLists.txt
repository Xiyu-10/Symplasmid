cmake_minimum_required(VERSION 3.20..4.0)

project(symplasmid
    VERSION 0.1.0
    DESCRIPTION "a cross-platform, event-driven C++17 WebView wrapper library that provides convenient binding functions and a window management system."
    LANGUAGES CXX)

set(MAIN_PROJECT OFF)
if (CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    set(MAIN_PROJECT ON)
endif()

# ---------------------------------------------------------------------------
# Build type switch
# ---------------------------------------------------------------------------
option(SYMPLASMID_BUILD_SHARED "Build symplasmid as a shared library" OFF)

if(SYMPLASMID_BUILD_SHARED)
    set(SYMPLASMID_LIB_TYPE SHARED)
else()
    set(SYMPLASMID_LIB_TYPE STATIC)
endif()

# ---------------------------------------------------------------------------
# Library target
# ---------------------------------------------------------------------------
if(WIN32)
set(SYMPLASMID_PLATFORM_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src/win)
endif()
add_library(symplasmid ${SYMPLASMID_LIB_TYPE}
    ${SYMPLASMID_PLATFORM_SOURCE_DIR}/application.cpp
    ${SYMPLASMID_PLATFORM_SOURCE_DIR}/window.cpp
    src/ipc/json.cpp
    src/utils.cpp
)

# Namespaced alias for consumption (downstream always links symplasmid::symplasmid)
add_library(symplasmid::symplasmid ALIAS symplasmid)

target_compile_definitions(symplasmid PUBLIC NOMINMAX)

# ---------------------------------------------------------------------------
# Include directories: separate build tree and install tree so that no
# absolute paths leak into the exported package configuration
# ---------------------------------------------------------------------------
target_include_directories(symplasmid
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(symplasmid PUBLIC cxx_std_17)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
if(WIN32)
    message(STATUS "Platform: Windows, Backend: WebView2")
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/backends/webview2.cmake)
    symplasmid_link_webview2(symplasmid 1.0.4402.50)
endif()

include(FetchContent)

FetchContent_Declare(
    yyjson
    GIT_REPOSITORY https://github.com/ibireme/yyjson
    GIT_TAG 0.13.0
)
FetchContent_MakeAvailable(yyjson)
target_link_libraries(symplasmid PUBLIC yyjson)

# ---------------------------------------------------------------------------
# Symbol export/import macros
# ---------------------------------------------------------------------------
if(SYMPLASMID_BUILD_SHARED)
    # Consumers need to know the library is shared (-> dllimport on Windows).
    target_compile_definitions(symplasmid PUBLIC SYMPLASMID_BUILD_SHARED)
    # Only the library itself sees the dllexport side.
    target_compile_definitions(symplasmid PRIVATE SYMPLASMID_EXPORTS)

    set_target_properties(symplasmid PROPERTIES
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
        VERSION  ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
    )
endif()

# Useful when a static symplasmid is later linked into a shared library.
set_target_properties(symplasmid PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ---------------------------------------------------------------------------
# Install and export
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(TARGETS symplasmid
    EXPORT symplasmidTargets
    ARCHIVE  DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY  DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME  DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(EXPORT symplasmidTargets
    FILE      symplasmidTargets.cmake
    NAMESPACE symplasmid::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/symplasmid
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/symplasmidConfigVersion.cmake"
    VERSION       ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/symplasmidConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/symplasmidConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/symplasmid
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/symplasmidConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/symplasmidConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/symplasmid
)

# ---------------------------------------------------------------------------
# Examples
# ---------------------------------------------------------------------------
option(SYMPLASMID_BUILD_EXAMPLES "Build examples" ${MAIN_PROJECT})

if(SYMPLASMID_BUILD_EXAMPLES)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/examples/basic)
endif()

# ---------------------------------------------------------------------------
# Tests
# --------------------------------------------------------------------------- 
option(SYMPLASMID_BUILD_TESTS "Build tests" ${MAIN_PROJECT})

if(SYMPLASMID_BUILD_TESTS)
    enable_testing()
    include(FetchContent)
    FetchContent_Declare(
        gtest
        GIT_REPOSITORY https://github.com/google/googletest
        GIT_TAG v1.18.0
    )
    FetchContent_MakeAvailable(
        gtest
    )

    add_executable(symplasmid_tests ${CMAKE_CURRENT_SOURCE_DIR}/tests/main.cpp)

    target_compile_options(symplasmid_tests PRIVATE
        "$<$<CXX_COMPILER_ID:MSVC>:/utf-8>"
    )

    target_link_libraries(symplasmid_tests PRIVATE GTest::gtest_main)
    target_link_libraries(symplasmid_tests PRIVATE symplasmid::symplasmid)

    include(GoogleTest)

    gtest_discover_tests(symplasmid_tests)
endif()

option(SYMPLASMID_DEBUG_MODE "Debug mode" ${MAIN_PROJECT})
if(SYMPLASMID_DEBUG)
    target_compile_definitions(symplasmid PUBLIC SYMPLASMID_DEBUG_MODE)
endif()