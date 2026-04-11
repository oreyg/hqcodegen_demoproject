#
# Copyright (c) 2026 Hokku Project
#

cmake_minimum_required(VERSION 3.28)

project(HQCodeGenDemo VERSION 1.0 LANGUAGES CXX C)

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD   23)

option(HQ_BUILD_DEMO        "Build the demo application" ON)
option(HQ_BUILD_LIB_TESTS   "Build Introspect library tests" ON)
option(HQ_BUILD_EXE_TESTS   "Build CodeGen integration tests" ON)
option(HQ_BUILD_HAXE_TESTS  "Build HashLink binding tests (requires hashlink submodule)" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/Vendor/CMake")

# Detect Conan toolchain
if(CMAKE_TOOLCHAIN_FILE AND CMAKE_TOOLCHAIN_FILE MATCHES "conan_toolchain")
    set(HQ_USING_CONAN ON)
else()
    option(HQ_USING_CONAN "Enable Conan package manager integration" OFF)
endif()

# Conan packages are Release-only — remap Debug/RelWithDebInfo for find_package
if(HQ_USING_CONAN)
    set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG Release)
    set(CMAKE_MAP_IMPORTED_CONFIG_RELWITHDEBINFO Release)
endif()

find_package(CLI11 REQUIRED)
find_package(inja REQUIRED)

if(HQ_BUILD_LIB_TESTS OR HQ_BUILD_EXE_TESTS OR HQ_BUILD_HAXE_TESTS)
    find_package(doctest REQUIRED)
endif()

if(HQ_USING_CONAN)
    set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG Debug)
    set(CMAKE_MAP_IMPORTED_CONFIG_RELWITHDEBINFO RelWithDebInfo)
endif()

# Build the CodeGen tool and Introspect library from submodule
add_subdirectory(CodeGen)
include(CodeGen/CMake/HokkuCodeGen.cmake)

# MSVC needs conformant preprocessor for __VA_OPT__ in HQRTTI macros
if(MSVC)
    add_compile_options(/Zc:preprocessor /EHsc)
endif()

# ---- Demo application ----

if(HQ_BUILD_DEMO)
    set(DEMO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Demo")

    add_executable(Demo "${DEMO_DIR}/DemoMain.cpp")
    target_include_directories(Demo PRIVATE "${DEMO_DIR}")
    target_link_libraries(Demo PRIVATE HokkuIntrospect)

    hq_codegen_target(
        TARGET Demo
        MODULE Demo
        INPUT  "${DEMO_DIR}"
        OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/Generated"
    )
endif()

# ---- Tests ----

if(HQ_BUILD_LIB_TESTS OR HQ_BUILD_EXE_TESTS OR HQ_BUILD_HAXE_TESTS)
    enable_testing()
    add_subdirectory(Tests)
endif()
