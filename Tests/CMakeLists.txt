#
# Copyright (c) 2026 Hokku Project
#

# Helper: create a CodeGen test from a test directory
function(hq_codegen_test)
    cmake_parse_arguments(HQ "" "NAME;MODULE;DIR;COMPILE_COMMANDS" "LINKS;SOURCES" ${ARGN})

    set(_fixture_dir   "${HQ_DIR}/Fixtures")
    set(_generated_dir "${CMAKE_CURRENT_BINARY_DIR}/Generated_${HQ_NAME}")

    add_executable(${HQ_NAME} "${HQ_DIR}/TestMain.cpp" ${HQ_SOURCES})
    target_include_directories(${HQ_NAME} PRIVATE "${_fixture_dir}")
    target_link_libraries(${HQ_NAME} PRIVATE HokkuIntrospect ${HQ_LINKS})

    set(_codegen_args
        TARGET ${HQ_NAME}
        MODULE ${HQ_MODULE}
        INPUT  "${_fixture_dir}"
        OUTPUT "${_generated_dir}"
    )
    if(IS_DIRECTORY "${HQ_DIR}/Templates")
        list(APPEND _codegen_args TEMPLATE_DIR "${HQ_DIR}/Templates")
    endif()
    if(HQ_COMPILE_COMMANDS)
        list(APPEND _codegen_args COMPILE_COMMANDS "${HQ_COMPILE_COMMANDS}")
    endif()
    hq_codegen_target(${_codegen_args})

    if(IS_DIRECTORY "${HQ_DIR}/Templates")
        target_sources(${HQ_NAME} PRIVATE "${_generated_dir}/HQ${HQ_MODULE}_HL.cpp")
    endif()

    hq_copy_introspect_dll(${HQ_NAME})
    add_test(NAME ${HQ_NAME} COMMAND ${HQ_NAME})
endfunction()

# Copy HokkuIntrospect DLL next to a test target (no-op for static builds)
function(hq_copy_introspect_dll TARGET_NAME)
    if(HQ_INTROSPECT_SHARED)
        add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:HokkuIntrospect>
                $<TARGET_FILE_DIR:${TARGET_NAME}>
        )
    endif()
endfunction()

# ---- Introspect library tests (no CodeGen needed) ----

if(HQ_BUILD_LIB_TESTS)
    add_executable(TestLib "${CMAKE_CURRENT_SOURCE_DIR}/TestLib/TestMain.cpp")
    target_link_libraries(TestLib PRIVATE HokkuIntrospect doctest::doctest)
    hq_copy_introspect_dll(TestLib)
    add_test(NAME TestLib COMMAND TestLib)
endif()

# ---- CodeGen integration tests ----

if(HQ_BUILD_EXE_TESTS)
    hq_codegen_test(NAME TestA         MODULE Sample   DIR "${CMAKE_CURRENT_SOURCE_DIR}/TestA"         LINKS doctest::doctest)
    hq_codegen_test(NAME TestB         MODULE Conflict DIR "${CMAKE_CURRENT_SOURCE_DIR}/TestB"         LINKS doctest::doctest)
    hq_codegen_test(NAME TestC         MODULE Inherit  DIR "${CMAKE_CURRENT_SOURCE_DIR}/TestC"         LINKS doctest::doctest)
    hq_codegen_test(NAME TestTemplates MODULE Sample   DIR "${CMAKE_CURRENT_SOURCE_DIR}/TestTemplates" LINKS doctest::doctest)

    # compile_commands.json test — verifies full parsing with include expansion
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
    set(_cc_fixture "${CMAKE_CURRENT_SOURCE_DIR}/TestCompileCommands/Fixtures")
    hq_codegen_test(
        NAME             TestCompileCommands
        MODULE           Sample
        DIR              "${CMAKE_CURRENT_SOURCE_DIR}/TestCompileCommands"
        LINKS            doctest::doctest
        SOURCES          "${_cc_fixture}/CompileDB.cpp" "${_cc_fixture}/CompileDB2.cpp"
        COMPILE_COMMANDS "${CMAKE_BINARY_DIR}"
    )
endif()

# ---- HashLink binding tests ----

if(HQ_BUILD_HAXE_TESTS)
    find_package(HashLink REQUIRED)

    set(TEST_HXL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/TestHaxe")
    set(TEST_HXL_GEN "${CMAKE_CURRENT_BINARY_DIR}/Generated_TestHaxe")

    # Shared library with globals — linked by both test exe and sample.hdll
    add_library(TestHaxeGlobals SHARED "${TEST_HXL_DIR}/Globals.cpp")
    target_include_directories(TestHaxeGlobals PUBLIC "${TEST_HXL_DIR}/Fixtures")
    target_link_libraries(TestHaxeGlobals PUBLIC HokkuIntrospect)
    target_compile_definitions(TestHaxeGlobals PUBLIC HQ_TEST_GLOBALS_DLL)
    target_compile_definitions(TestHaxeGlobals PRIVATE HQ_TEST_GLOBALS_EXPORT)

    hq_codegen_target(
        TARGET TestHaxeGlobals
        MODULE Sample
        INPUT  "${TEST_HXL_DIR}/Fixtures"
        OUTPUT "${TEST_HXL_GEN}"
        HDLL
    )

    # Test runner
    add_executable(TestHaxeBindings "${TEST_HXL_DIR}/TestMain.cpp")
    target_compile_definitions(TestHaxeBindings PRIVATE HQ_SAMPLE_PRIVATE_API)
    target_link_libraries(TestHaxeBindings PRIVATE TestHaxeGlobals HashLink::VM doctest::doctest)

    add_test(NAME TestHaxeBindings COMMAND TestHaxeBindings)

    # Copy DLLs next to test binary
    add_custom_command(TARGET TestHaxeBindings POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:libhl>
            $<TARGET_FILE_DIR:TestHaxeBindings>
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:Sample_hdll>
            $<TARGET_FILE_DIR:TestHaxeBindings>
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:TestHaxeGlobals>
            $<TARGET_FILE_DIR:TestHaxeBindings>
    )

    # Copy precompiled Haxe bytecode
    add_custom_command(TARGET TestHaxeBindings POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${TEST_HXL_DIR}/Fixtures/Script.hl"
            $<TARGET_FILE_DIR:TestHaxeBindings>
    )
endif()
