# Find libclang.
#
# This module defines the following variables:
# LIBCLANG_FOUND - true if libclang has been found and can be used
# LIBCLANG_KNOWN_LLVM_VERSIONS - known LLVM release numbers
# LIBCLANG_INCLUDE_DIRS - the libclang include directories
# LIBCLANG_LIBRARY_DIRS - the libclang include directories
# LIBCLANG_LIBRARY_DIR - the path to the directory containing libclang
# LIBCLANG_LIBRARIES - the libraries needed to use libclang
#
# This module defines the following IMPORTED target:
# - libclang
#
# Users can set LIBCLANG_ROOT to point to a custom LLVM/Clang installation.

# most recent versions come first
# http://llvm.org/apt/
set(LIBCLANG_KNOWN_LLVM_VERSIONS
  # 18 - is in RC
  17 16 15
  # ... Not supported
)

if (WIN32)
    if (DEFINED LIBCLANG_ROOT)
        set(libclang_llvm_root "${LIBCLANG_ROOT}")
    elseif (DEFINED ENV{LIBCLANG_ROOT})
        set(libclang_llvm_root "$ENV{LIBCLANG_ROOT}")
    else()
        cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH libclang_llvm_root)
        set(libclang_llvm_root "${libclang_llvm_root}/Win64/Clang")
    endif()
    set(libclang_llvm_inc_paths "${libclang_llvm_root}/include")
    list(APPEND libclang_llvm_lib_paths "${libclang_llvm_root}/lib")
    list(APPEND libclang_llvm_lib_paths "${libclang_llvm_root}/dll")
else()
    set(libclang_llvm_inc_paths)
    set(libclang_llvm_lib_paths)

    # Check LIBCLANG_ROOT first (CMake variable, then environment variable)
    if (NOT DEFINED LIBCLANG_ROOT AND DEFINED ENV{LIBCLANG_ROOT})
        set(LIBCLANG_ROOT "$ENV{LIBCLANG_ROOT}")
    endif()
    if (DEFINED LIBCLANG_ROOT)
        set(libclang_llvm_inc "${LIBCLANG_ROOT}/include")
        set(libclang_llvm_lib "${LIBCLANG_ROOT}/lib")
        if (EXISTS "${libclang_llvm_inc}" AND EXISTS "${libclang_llvm_lib}")
            list(APPEND libclang_llvm_inc_paths "${libclang_llvm_inc}")
            list(APPEND libclang_llvm_lib_paths "${libclang_llvm_lib}")
        endif()
    endif()

    # Fallback: search known system LLVM versions
    if (NOT libclang_llvm_inc_paths)
        foreach (version ${LIBCLANG_KNOWN_LLVM_VERSIONS})
            set(libclang_llvm_root "/usr/lib/llvm-${version}")
            set(libclang_llvm_inc "${libclang_llvm_root}/include")
            set(libclang_llvm_lib "${libclang_llvm_root}/lib")
            if (EXISTS "${libclang_llvm_inc}" AND EXISTS "${libclang_llvm_lib}" AND EXISTS "${libclang_llvm_inc}/clang-c")
                list(APPEND libclang_llvm_inc_paths "${libclang_llvm_inc}")
                list(APPEND libclang_llvm_lib_paths "${libclang_llvm_lib}")
                message("found clang at ${libclang_llvm_inc_paths}")
                break()
            endif()
        endforeach()
    endif()
endif()

find_path(LIBCLANG_INCLUDE_DIR clang-c/Index.h
    PATHS ${libclang_llvm_inc_paths}
    PATH_SUFFIXES LLVM/include #Windows package from http://llvm.org/releases/
    DOC "The path to the directory that contains clang-c/Index.h"
)

find_library(LIBCLANG_LIBRARY
    NAMES
    # On Windows with MSVC, the import library uses the ".imp" file extension
    # instead of the comon ".lib"
    libclang.imp
    libclang
    libclang-{$version}
    clang
    PATHS ${libclang_llvm_lib_paths}
    PATH_SUFFIXES LLVM/lib #Windows package from http://llvm.org/releases/
    DOC "The file that corresponds to the libclang library."
)

get_filename_component(LIBCLANG_LIBRARY_DIR ${LIBCLANG_LIBRARY} PATH)

set(LIBCLANG_LIBRARIES ${LIBCLANG_LIBRARY})
set(LIBCLANG_INCLUDE_DIRS ${LIBCLANG_INCLUDE_DIR})
set(LIBCLANG_LIBRARY_DIRS ${LIBCLANG_LIBRARY_DIR})

include(FindPackageHandleStandardArgs)
# handle the QUIETLY and REQUIRED arguments and set LIBCLANG_FOUND to TRUE if
# all listed variables are TRUE
find_package_handle_standard_args(
    LibClang DEFAULT_MSG
    LIBCLANG_LIBRARY
    LIBCLANG_INCLUDE_DIR
)

mark_as_advanced(LIBCLANG_INCLUDE_DIR LIBCLANG_LIBRARY_DIR LIBCLANG_LIBRARY)
if (LIBCLANG_FOUND AND NOT TARGET libclang)
    if (WIN32)
        set(LIBCLANG_LIBRARY_LIB ${LIBCLANG_LIBRARIES})
        string(REPLACE "/lib/libclang.lib" "/bin/libclang.dll" LIBCLANG_LIBRARY_DLL ${LIBCLANG_LIBRARY_LIB})
        add_library(libclang SHARED IMPORTED)
        set_target_properties(libclang PROPERTIES
            IMPORTED_LINK_INTERFACE_LANGUAGES "CXX"
            IMPORTED_LOCATION "${LIBCLANG_LIBRARY_DLL}"
            IMPORTED_IMPLIB   "${LIBCLANG_LIBRARY_LIB}"
            IMPORTED_LOCATION_DEBUG "${LIBCLANG_LIBRARY_DLL}"
            IMPORTED_IMPLIB_DEBUG   "${LIBCLANG_LIBRARY_LIB}"
            IMPORTED_LOCATION_RELWITHDEBINFO "${LIBCLANG_LIBRARY_DLL}"
            IMPORTED_IMPLIB_RELWITHDEBINFO   "${LIBCLANG_LIBRARY_LIB}"
            INTERFACE_INCLUDE_DIRECTORIES "${LIBCLANG_INCLUDE_DIR}"
        )
    else()
        add_library(libclang UNKNOWN IMPORTED)
        set_target_properties(libclang PROPERTIES
            IMPORTED_LINK_INTERFACE_LANGUAGES "CXX"
            IMPORTED_LOCATION "${LIBCLANG_LIBRARY}"
            IMPORTED_LOCATION_DEBUG "${LIBCLANG_LIBRARY}"
            IMPORTED_LOCATION_RELWITHDEBINFO "${LIBCLANG_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${LIBCLANG_INCLUDE_DIR}"
        )
    endif()
endif()
