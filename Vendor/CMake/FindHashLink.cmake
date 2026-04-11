# FindHashLink.cmake
#
# Builds HashLink from the vendored submodule as two targets:
#
#   libhl (SHARED) - Runtime: GC, std library, PCRE2.
#       Produces libhl.dll which HashLink's module loader needs to resolve
#       "std" native functions (trace, string ops, etc.).
#
#   HashLink::VM (STATIC) - VM: bytecode loader, JIT compiler, module system.
#       Statically linked into the engine's Script module.
#
# Usage:
#   find_package(HashLink REQUIRED)
#   target_link_libraries(MyTarget PRIVATE HashLink::VM)

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH _HL_VENDOR_ROOT)
set(_HL_ROOT "${_HL_VENDOR_ROOT}/Git/hashlink")

if(NOT EXISTS "${_HL_ROOT}/src/hl.h")
    message(FATAL_ERROR "HashLink submodule not found at ${_HL_ROOT}. Run: git submodule update --init")
endif()

# ============================================================
# libhl (SHARED) - Runtime library
# ============================================================
# This matches HashLink's own CMakeLists: GC + std + PCRE2 as a shared library.
# HashLink's native resolver does dlopen("libhl.dll") for "std" functions.

set(_HL_STD_SRCS
    ${_HL_ROOT}/src/std/array.c
    ${_HL_ROOT}/src/std/buffer.c
    ${_HL_ROOT}/src/std/bytes.c
    ${_HL_ROOT}/src/std/cast.c
    ${_HL_ROOT}/src/std/date.c
    ${_HL_ROOT}/src/std/debug.c
    ${_HL_ROOT}/src/std/error.c
    ${_HL_ROOT}/src/std/file.c
    ${_HL_ROOT}/src/std/fun.c
    ${_HL_ROOT}/src/std/maps.c
    ${_HL_ROOT}/src/std/math.c
    ${_HL_ROOT}/src/std/obj.c
    ${_HL_ROOT}/src/std/random.c
    ${_HL_ROOT}/src/std/regexp.c
    ${_HL_ROOT}/src/std/socket.c
    ${_HL_ROOT}/src/std/string.c
    ${_HL_ROOT}/src/std/sys.c
    ${_HL_ROOT}/src/std/track.c
    ${_HL_ROOT}/src/std/types.c
    ${_HL_ROOT}/src/std/ucs2.c
    ${_HL_ROOT}/src/std/thread.c
    ${_HL_ROOT}/src/std/process.c
)

# PCRE2 (bundled) - explicit list matching HashLink's own CMakeLists
# pcre2_jit_match.c and pcre2_jit_misc.c are #included by pcre2_jit_compile.c
set(_HL_PCRE_SRCS
    ${_HL_ROOT}/include/pcre/pcre2_auto_possess.c
    ${_HL_ROOT}/include/pcre/pcre2_chartables.c
    ${_HL_ROOT}/include/pcre/pcre2_compile.c
    ${_HL_ROOT}/include/pcre/pcre2_config.c
    ${_HL_ROOT}/include/pcre/pcre2_context.c
    ${_HL_ROOT}/include/pcre/pcre2_convert.c
    ${_HL_ROOT}/include/pcre/pcre2_dfa_match.c
    ${_HL_ROOT}/include/pcre/pcre2_error.c
    ${_HL_ROOT}/include/pcre/pcre2_extuni.c
    ${_HL_ROOT}/include/pcre/pcre2_find_bracket.c
    ${_HL_ROOT}/include/pcre/pcre2_jit_compile.c
    ${_HL_ROOT}/include/pcre/pcre2_maketables.c
    ${_HL_ROOT}/include/pcre/pcre2_match_data.c
    ${_HL_ROOT}/include/pcre/pcre2_match.c
    ${_HL_ROOT}/include/pcre/pcre2_newline.c
    ${_HL_ROOT}/include/pcre/pcre2_ord2utf.c
    ${_HL_ROOT}/include/pcre/pcre2_pattern_info.c
    ${_HL_ROOT}/include/pcre/pcre2_script_run.c
    ${_HL_ROOT}/include/pcre/pcre2_serialize.c
    ${_HL_ROOT}/include/pcre/pcre2_string_utils.c
    ${_HL_ROOT}/include/pcre/pcre2_study.c
    ${_HL_ROOT}/include/pcre/pcre2_substitute.c
    ${_HL_ROOT}/include/pcre/pcre2_substring.c
    ${_HL_ROOT}/include/pcre/pcre2_tables.c
    ${_HL_ROOT}/include/pcre/pcre2_ucd.c
    ${_HL_ROOT}/include/pcre/pcre2_valid_utf.c
    ${_HL_ROOT}/include/pcre/pcre2_xclass.c
)

add_library(libhl SHARED
    ${_HL_ROOT}/src/gc.c
    ${_HL_STD_SRCS}
    ${_HL_PCRE_SRCS}
)

target_include_directories(libhl
    PUBLIC  "${_HL_ROOT}/src"
    PRIVATE "${_HL_ROOT}/include/pcre"
)

target_compile_definitions(libhl
    PRIVATE LIBHL_EXPORTS
    PRIVATE PCRE2_CODE_UNIT_WIDTH=16
    PRIVATE HAVE_CONFIG_H
    PRIVATE PCRE2_STATIC
)

set_target_properties(libhl PROPERTIES
    OUTPUT_NAME "libhl"
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
)

if(WIN32)
    target_link_libraries(libhl PUBLIC ws2_32 user32 winmm)
    target_compile_definitions(libhl PRIVATE UNICODE _UNICODE)
else()
    target_link_libraries(libhl PUBLIC m dl pthread)
endif()

# ============================================================
# HashLinkVM (STATIC) - VM / JIT / Module loader
# ============================================================
# Bytecode reader, JIT compiler, module system, debugger, profiler.
# Linked statically into the engine's Script module.
# allocator.c is #included by gc.c, not compiled separately.

set(_HL_VM_SRCS
    ${_HL_ROOT}/src/code.c
    ${_HL_ROOT}/src/jit.c
    ${_HL_ROOT}/src/module.c
    ${_HL_ROOT}/src/debugger.c
    ${_HL_ROOT}/src/profile.c
)

add_library(HashLinkVM STATIC
    ${_HL_VM_SRCS}
)

target_include_directories(HashLinkVM
    PUBLIC "${_HL_ROOT}/src"
)

# Link against libhl for runtime symbols (GC, std, etc.)
target_link_libraries(HashLinkVM PUBLIC libhl)

set_target_properties(HashLinkVM PROPERTIES
    LINKER_LANGUAGE C
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
)

if(WIN32)
    target_link_libraries(HashLinkVM PUBLIC user32)
    target_compile_definitions(HashLinkVM PRIVATE UNICODE _UNICODE)
endif()

# Alias for clean usage
add_library(HashLink::VM ALIAS HashLinkVM)

# Mark as found
set(HashLink_FOUND TRUE)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(HashLink DEFAULT_MSG HashLink_FOUND)
