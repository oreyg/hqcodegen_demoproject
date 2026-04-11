#
# Copyright (c) 2026 Hokku Project
#

cmake_minimum_required(VERSION 3.28)

project(HQCodeGenDemo VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD   23)

option(HQ_BUILD_DEMO  "Build the demo application" ON)
option(HQ_BUILD_TESTS "Build the test suite" ON)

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

if(HQ_BUILD_TESTS)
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

if(HQ_BUILD_TESTS)
    enable_testing()

    function(add_codegen_test TEST_NAME PLUGIN_NAME)
        set(TEST_DIR          "${CMAKE_CURRENT_SOURCE_DIR}/Tests/${TEST_NAME}")
        set(TEST_FIXTURE_DIR  "${TEST_DIR}/Fixtures")
        set(TEST_TEMPLATE_DIR "${TEST_DIR}/Templates")
        set(TEST_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/Generated_${TEST_NAME}")

        add_executable(${TEST_NAME} "${TEST_DIR}/TestMain.cpp")
        target_include_directories(${TEST_NAME} PRIVATE "${TEST_FIXTURE_DIR}")
        target_link_libraries(${TEST_NAME} PRIVATE HokkuIntrospect doctest::doctest)

        hq_codegen_target(
            TARGET       ${TEST_NAME}
            MODULE       ${PLUGIN_NAME}
            INPUT        "${TEST_FIXTURE_DIR}"
            OUTPUT       "${TEST_GENERATED_DIR}"
            TEMPLATE_DIR "${TEST_TEMPLATE_DIR}"
        )

        # Tests also compile the HXL output
        target_sources(${TEST_NAME} PRIVATE "${TEST_GENERATED_DIR}/HQ${PLUGIN_NAME}_HL.cpp")

        add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
    endfunction()

    add_codegen_test(TestA Sample)
    add_codegen_test(TestB Conflict)
    add_codegen_test(TestC Inherit)
endif()
