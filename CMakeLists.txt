#
# Copyright (c) 2026 Hokku Project
#

cmake_minimum_required(VERSION 3.28)

project(HQCodeGenDemo VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD   23)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/Vendor/CMake")

# Conan packages are Release-only — map Debug to Release for imported targets
set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG Release)
set(CMAKE_MAP_IMPORTED_CONFIG_RELWITHDEBINFO Release)

find_package(CLI11 REQUIRED)
find_package(inja REQUIRED)
find_package(doctest REQUIRED)

set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG Debug)
set(CMAKE_MAP_IMPORTED_CONFIG_RELWITHDEBINFO RelWithDebInfo)

# Build the CodeGen tool and Introspect library from submodule
add_subdirectory(CodeGen)
include(CodeGen/CMake/HokkuCodeGen.cmake)

# MSVC needs conformant preprocessor for __VA_OPT__ in HQRTTI macros
if(MSVC)
    add_compile_options(/Zc:preprocessor /EHsc)
endif()

# ---- Demo application ----

set(DEMO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Demo")

add_executable(Demo "${DEMO_DIR}/DemoMain.cpp")

target_include_directories(Demo PRIVATE "${DEMO_DIR}")

target_link_libraries(Demo PRIVATE HokkuIntrospect)

hq_codegen_target(Demo Demo "${DEMO_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/Generated")

# ---- Tests ----

enable_testing()

function(add_codegen_test TEST_NAME PLUGIN_NAME)
    set(TEST_DIR          "${CMAKE_CURRENT_SOURCE_DIR}/Tests/${TEST_NAME}")
    set(TEST_FIXTURE_DIR  "${TEST_DIR}/Fixtures")
    set(TEST_TEMPLATE_DIR "${TEST_DIR}/Templates")
    set(TEST_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/Generated_${TEST_NAME}")

    add_executable(${TEST_NAME} "${TEST_DIR}/TestMain.cpp")

    target_include_directories(${TEST_NAME} PRIVATE "${TEST_FIXTURE_DIR}")

    target_link_libraries(${TEST_NAME} PRIVATE HokkuIntrospect doctest::doctest)

    hq_codegen_target(${TEST_NAME} ${PLUGIN_NAME} "${TEST_FIXTURE_DIR}" "${TEST_GENERATED_DIR}"
        TEMPLATE_DIR "${TEST_TEMPLATE_DIR}"
    )

    # Tests also compile the HXL output
    target_sources(${TEST_NAME} PRIVATE "${TEST_GENERATED_DIR}/HQ${PLUGIN_NAME}_HL.cpp")

    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
endfunction()

add_codegen_test(TestA Sample)
add_codegen_test(TestB Conflict)
add_codegen_test(TestC Inherit)
