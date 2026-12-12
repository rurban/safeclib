# CMakeLists.txt - Safe C Library
#
# 2026  Reini Urban <reini.urban@gmail.com>
#
# Copyright (c) 2026 Reini Urban
# All rights reserved.
#
# Permission is hereby granted, free of charge, to any person
# obtaining a copy of this software and associated documentation
# files (the "Software"), to deal in the Software without
# restriction, including without limitation the rights to use,
# copy, modify, merge, publish, distribute, sublicense, and/or
# sell copies of the Software, and to permit persons to whom the
# Software is furnished to do so, subject to the following
# conditions:
#
# The above copyright notice and this permission notice shall be
# included in all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
# EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
# OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
# NONINFRINGEMENT.  IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
# HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
# WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
# FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
# OTHER DEALINGS IN THE SOFTWARE.

cmake_minimum_required(VERSION 3.10)
project(safeclib
    VERSION 3.16
    DESCRIPTION "Safe C Library"
    HOMEPAGE_URL "http://github.com/rurban/safeclib/"
    LANGUAGES C
)

# Library version info (current:revision:age)
# https://www.gnu.org/software/libtool/manual/html_node/Updating-version-info.html
set(SAFEC_SO_CURRENT 3)
set(SAFEC_SO_REVISION 16)
set(SAFEC_SO_AGE 0)
math(EXPR SAFEC_SO_MAJOR "${SAFEC_SO_CURRENT} - ${SAFEC_SO_AGE}")
set(SAFEC_SO_VERSION "${SAFEC_SO_MAJOR}.${SAFEC_SO_AGE}.${SAFEC_SO_REVISION}")

# Include GNUInstallDirs for standard install paths
include(GNUInstallDirs)

# Options
option(ENABLE_GCOV "Enable test coverage (gcov)" OFF)
option(ENABLE_DEBUG "Compile with debugging symbols" OFF)
option(ENABLE_EXTENSIONS "Enable additional functions not in C11 spec" ON)
option(ENABLE_FLOAT "Enable float support in printf functions" ON)
option(ENABLE_FLOAT_EXP "Enable exponential float notation (%e/%g)" ON)
option(ENABLE_LONG_LONG "Enable long long types (%llu/%p)" ON)
option(ENABLE_LONG_DOUBLE "Enable long double types (%Lf/%Le/%Lg/%La)" ON)
option(ENABLE_PRINTF_PTRDIFF "Enable ptrdiff_t type (%t) in printf" ON)
option(ENABLE_NULLSLACK "Null out remaining part of string buffer" ON)
option(ENABLE_CONSTRAINT_HANDLER "Enable C11 invoke_safe_{str,mem}_constraint_handler" ON)
option(ENABLE_UNSAFE "Include unsafe std C11 functions (tmpnam_s)" OFF)
option(ENABLE_NORM_COMPAT "Enable NFKC and NFKD modes for wcsnorm" OFF)
option(ENABLE_WARN_DMAX "Enable dmax checks against __builtin_object_size" OFF)
option(ENABLE_ERROR_DMAX "Make WARN_DMAX fatal" OFF)
option(ENABLE_CACHE_FLUSH "Write memset_s/memzero_s results back to DRAM (cold boot attacks), slow" OFF)
option(ENABLE_ANNEX_K_HEADERS "Install the <NAME_s.h> headers for libc header hooks (newlib --enable-newlib-annex-k)" OFF)
option(ENABLE_DOC "Enable documentation" ON)
option(ENABLE_DEBUG_BUILD "Enable build debugging output" OFF)
option(ENABLE_HARDENING "Enable hardening flags" ON)
option(BUILD_SHARED_LIBS "Build shared libraries" ON)
option(BUILD_STATIC_LIBS "Build static libraries" ON)
option(ENABLE_VALGRIND "Add tests with valgrind" OFF)
option(ENABLE_MINIMAL "Build only a minimal freestanding core (mem*, str*cpy/cat/nlen)" OFF)
# TODO enable-memmax=262144 enable-strmax=2056

# Set default handler (ignore, abort, or empty for runtime selection)
set(DEFAULT_HANDLER "" CACHE STRING "Compile-time default handler (ignore/abort)")

# Size limits
set(RSIZE_MAX_MEM "(256UL << 20)" CACHE STRING "Maximum object size for mem* functions (default 256MB)")
set(RSIZE_MAX_STR "(4UL << 10)" CACHE STRING "Maximum object size for str* functions (default 4KB)")

# Check for version file
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/.tarball-version")
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/.tarball-version" PACKAGE_VERSION_RAW)
    string(STRIP "${PACKAGE_VERSION_RAW}" PACKAGE_VERSION)
else()
    find_package(Git QUIET)
    if(GIT_FOUND)
        execute_process(
            COMMAND ${GIT_EXECUTABLE} describe --tags --always
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            OUTPUT_VARIABLE PACKAGE_VERSION
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )
    else()
        set(PACKAGE_VERSION "${PROJECT_VERSION}")
    endif()
endif()

# Compiler detection. MSVC is cl.exe, or clang-cl with its MSVC-like command
# line: both do not know the GNU flags, attributes and builtins.
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
    set(COMPILER_GNU TRUE)
else()
    set(COMPILER_GNU FALSE)
endif()

if(CMAKE_CXX_COMPILER_ID)
    set(HAVE_CXX TRUE)
else()
    set(HAVE_CXX FALSE)
endif()

# C99/C11 support
include(CheckCCompilerFlag)
include(CheckCXXCompilerFlag)
include(CheckIncludeFile)
include(CheckIncludeFileCXX)
include(CheckTypeSize)
include(CheckFunctionExists)
include(CheckSymbolExists)
include(CheckStructHasMember)
include(CheckCSourceCompiles)
include(CheckCXXSourceCompiles)
include(TestBigEndian)

# check_function_exists links against a symbol, which fails for the functions
# the MSVC UCRT only defines inline in its headers (snprintf, vswprintf, ...).
# There we look for the declaration.
set(SAFEC_FUNC_HEADERS stdio.h stdlib.h string.h wchar.h wctype.h time.h
    math.h ctype.h malloc.h)
function(safec_check_function func var)
    if(MSVC)
        check_symbol_exists(${func} "${SAFEC_FUNC_HEADERS}" ${var})
    else()
        check_function_exists(${func} ${var})
    endif()
endfunction()

# flags for the probes below: warnings as errors, optimized
if(MSVC)
    set(SAFEC_PROBE_WERROR /WX)
    set(SAFEC_PROBE_OPT /O2)
else()
    set(SAFEC_PROBE_WERROR -Werror)
    set(SAFEC_PROBE_OPT -O2)
endif()

# Check C99 support
if(MSVC)
    # cl.exe has no -std=c99, but /std:c11 (VS 2019 16.8+), with the C99 library
    # and the C11 keywords (_Thread_local). The UCRT is C99 conforming. In
    # CMAKE_C_FLAGS, so that the probes below see it also.
    check_c_compiler_flag("/std:c11" HAVE_STD_C11_MSVC)
    if(HAVE_STD_C11_MSVC)
        string(APPEND CMAKE_C_FLAGS " /std:c11")
    endif()
    # The traditional preprocessor does not handle our variadic macros.
    check_c_compiler_flag("/Zc:preprocessor" HAVE_ZC_PREPROCESSOR)
    if(HAVE_ZC_PREPROCESSOR)
        add_compile_options(/Zc:preprocessor)
    endif()
    # source and execution charset are UTF-8, as in the tests
    add_compile_options(/utf-8)
    # no deprecation noise for the unsafe libc functions we wrap
    # /std:c11 defines __STDC__, which hides the POSIX names of the UCRT
    # (fileno, unlink, ...). The probes need them also.
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS
                            _CRT_DECLARE_NONSTDC_NAMES=1)
    set(CMAKE_REQUIRED_DEFINITIONS -D_CRT_DECLARE_NONSTDC_NAMES=1)
    set(SAFECLIB_HAVE_C99 1)
    set(HAVE_C11 1)
else()
    check_c_compiler_flag("-std=c99" HAVE_C99_FLAG)
    if(HAVE_C99_FLAG)
        set(CMAKE_C_STANDARD 99)
        set(CMAKE_C_STANDARD_REQUIRED ON)
        set(SAFECLIB_HAVE_C99 1)
    else()
        set(SAFECLIB_HAVE_C99 0)
        message(WARNING "Compiler may not support C99")
    endif()

    # Check C11 support
    check_c_compiler_flag("-std=c11" HAVE_C11_FLAG)
    if(HAVE_C11_FLAG)
        set(HAVE_C11 1)
    else()
        set(HAVE_C11 0)
    endif()
endif()

# thread-local constraint handlers. Not on every newlib, which lacks
# e.g. __aeabi_read_tp.
check_c_source_compiles("
_Thread_local int safec_tls;
int main(void) { safec_tls = 1; return safec_tls; }
" HAVE_THREAD_LOCAL)
check_c_source_compiles("
__thread int safec_tls;
int main(void) { safec_tls = 1; return safec_tls; }
" HAVE___THREAD)


# Check warnings. The MSVC-like frontends have a different set, and /Wall
# is -Weverything with clang-cl.
if(MSVC)
    add_compile_options(/W3)
else()
# Check warnings
set(COMMON_WARNINGS
    -Wall
    -Wextra
    -fno-strict-aliasing
    #-Wpedantic
    -Wshadow
    -Wcast-align
    -Wunused
    -Wpointer-arith
    #-Wcast-qual
    -Wmissing-declarations
    -Wmissing-prototypes
    -Wstrict-prototypes
    -Wno-unused-parameter
    -Wno-missing-field-initializers
    -Wformat=2
    -Wmissing-format-attribute
    -Wnull-dereference
    -Wwrite-strings
    -Wstrict-overflow=2
    -Wredundant-decls
    -Wnested-externs
    -Winline
    -Wundef
    -Wstrict-aliasing=2
    -Werror=return-type
    -Werror=implicit-function-declaration
    -Werror=implicit-int
    -Werror=pointer-arith
    -Werror=strict-prototypes
)

# Check each flag and add supported ones
set(WARN_CFLAGS)
foreach(flag ${COMMON_WARNINGS})
    # Create a valid CMake variable name from the flag
    string(REPLACE "-" "_" flag_var ${flag})
    string(REPLACE "=" "_" flag_var ${flag_var})
    string(REPLACE "+" "_" flag_var ${flag_var})
    string(TOUPPER "HAS${flag_var}" flag_check)

    check_c_compiler_flag(${flag} ${flag_check})
    if(${flag_check})
        list(APPEND WARN_CFLAGS ${flag})
    endif()
endforeach()

# Check -pedantic with -Werror=unknown-warning-option if supported (rcc silently ignores unknown flags)
check_c_compiler_flag("-Werror=unknown-warning-option" HAS_WERROR_UNKNOWN_OPTION)
if(HAS_WERROR_UNKNOWN_OPTION)
    set(CMAKE_REQUIRED_FLAGS "-Werror=unknown-warning-option")
endif()
check_c_compiler_flag("-pedantic" HAS_PEDANTIC)
unset(CMAKE_REQUIRED_FLAGS)
if(HAS_PEDANTIC)
    list(APPEND WARN_CFLAGS -pedantic)
endif()

# Apply all supported warnings
add_compile_options(${WARN_CFLAGS})
message(STATUS "WARN_CFLAGS: ${WARN_CFLAGS}")
endif() # NOT MSVC warnings

# Check headers
check_include_file("time.h" HAVE_TIME_H)
check_include_file("sys/time.h" HAVE_SYS_TIME_H)
check_include_file("stdlib.h" HAVE_STDLIB_H)
check_include_file("memory.h" HAVE_MEMORY_H)
check_include_file("ctype.h" HAVE_CTYPE_H)
check_include_file("malloc.h" HAVE_MALLOC_H)
check_include_file("string.h" HAVE_STRING_H)
check_include_file("limits.h" HAVE_LIMITS_H)
check_include_file("stddef.h" HAVE_STDDEF_H)
check_include_file("unistd.h" HAVE_UNISTD_H)
check_include_file("float.h" HAVE_FLOAT_H)
check_include_file("math.h" HAVE_MATH_H)
check_include_file("sys/types.h" HAVE_SYS_TYPES_H)
check_include_file("inttypes.h" HAVE_INTTYPES_H)
check_include_file("stdint.h" HAVE_STDINT_H)
check_include_file("errno.h" HAVE_ERRNO_H)
check_include_file("wchar.h" HAVE_WCHAR_H)
check_include_file("wctype.h" HAVE_WCTYPE_H)
check_include_file("langinfo.h" HAVE_LANGINFO_H)
check_include_file("valgrind/valgrind.h" HAVE_VALGRIND_VALGRIND_H)
check_include_file("fenv.h" HAVE_FENV_H)
check_include_file("intrin.h" HAVE_INTRIN_H)
check_include_file("xmmintrin.h" HAVE_XMMINTRIN_H)
check_include_file("emmintrin.h" HAVE_EMMINTRIN_H)
check_include_file("x86intrin.h" HAVE_X86INTRIN_H)
check_include_file("arm_neon.h" HAVE_ARM_NEON_H)
check_include_file("arm_acle.h" HAVE_ARM_ACLE_H)
check_include_file("mmintrin.h" HAVE_MMINTRIN_H)
check_include_file("altivec.h" HAVE_ALTIVEC_H)
check_include_file("spe.h" HAVE_SPE_H)
check_include_file("mbarrier.h" HAVE_MBARRIER_H)
check_include_file("stdbool.h" HAVE_STDBOOL_H)
check_include_file("valgrind/valgrind.h" HAVE_VALGRIND_VALGRIND_H)

# Check types
set(CMAKE_EXTRA_INCLUDE_FILES "stddef.h")
check_type_size("size_t" SIZEOF_SIZE_T)
if (HAVE_TIME_H)
  set(CMAKE_EXTRA_INCLUDE_FILES "time.h")
  check_type_size("time_t" SIZEOF_TIME_T)
endif()
if (HAVE_WCHAR_H)
  set(CMAKE_EXTRA_INCLUDE_FILES "wchar.h")
  check_type_size("wchar_t" SIZEOF_WCHAR_T)
endif()
unset(CMAKE_EXTRA_INCLUDE_FILES)
# check_type_size cannot parse the sdcc objects. Fallback to compile-only
# checks via negative array sizes.
foreach(T "size_t;stddef.h;SIZEOF_SIZE_T" "wchar_t;wchar.h;SIZEOF_WCHAR_T")
  list(GET T 0 _type)
  list(GET T 1 _hdr)
  list(GET T 2 _var)
  if(HAVE_${_var} AND "${${_var}}" STREQUAL "")
    foreach(_n 1 2 4 8)
      check_c_source_compiles("
#include <${_hdr}>
typedef char safec_chk[sizeof(${_type}) == ${_n} ? 1 : -1];
int main(void) { return 0; }
" ${_var}_IS_${_n})
      if(${_var}_IS_${_n})
        set(${_var} ${_n})
        break()
      endif()
    endforeach()
  endif()
endforeach()
check_type_size("long long" LONG_LONG)
check_type_size("long double" LONG_DOUBLE)

if(HAVE_STDINT_H)
    check_type_size("int32_t" INT32_T)
    check_type_size("uint8_t" UINT8_T)
    check_type_size("uint16_t" UINT16_T)
    check_type_size("uint32_t" UINT32_T)
    check_type_size("uint64_t" UINT64_T)
    check_type_size("uintptr_t" UINTPTR_T)
endif()

# probe flags only, keep the user (toolchain) CMAKE_C_FLAGS
set(CMAKE_REQUIRED_FLAGS ${SAFEC_PROBE_WERROR})
# Check for errno_t
check_c_source_compiles("
#include <errno.h>
int main() { errno_t e = 0; return 0; }
" HAVE_ERRNO_T)
if(NOT HAVE_ERRNO_T)
    set(FALLBACK_ERRNO_T "typedef int errno_t;")
else()
   set(FALLBACK_ERRNO_T "")
endif()
if(NOT HAVE_UINTPTR_T)
    set(FALLBACK_UINTPTR_T "typedef unsigned long uintptr_t;")
else()
    set(FALLBACK_UINTPTR_T "")
endif()

# Check for char8_t
check_c_source_compiles("
int main() { char8_t c = 0; return c; }
" HAVE_CHAR8_T)
if(NOT HAVE_CHAR8_T)
    set(FALLBACK_CHAR8_T "typedef unsigned char char8_t;")
else()
    set(FALLBACK_CHAR8_T "")
endif()

# Check for mbstate_t
check_type_size("mbstate_t" MBSTATE_T LANGUAGE C)
if(NOT HAVE_MBSTATE_T)
    # Define fallback if needed
endif()

# Check struct tm.tm_gmtoff
check_struct_has_member("struct tm" "tm_gmtoff" "time.h" HAVE_TM_GMTOFF)

# Check for __float128
check_c_source_compiles("__float128 x = 1.0Q; int main() { return 0; }" HAVE_FLOAT128)

# Check compiler builtins
include(CheckCSourceCompiles)

set(CMAKE_REQUIRED_FLAGS ${SAFEC_PROBE_OPT})
# __builtin_object_size
check_c_source_compiles("
#include <stddef.h>
int main() {
    char buf[10];
    return __builtin_object_size(buf, 0) != (size_t)-1 ? 0 : 1;
}
" HAVE___BUILTIN_OBJECT_SIZE)

# __builtin_ctz
check_c_source_compiles("
int main() {
    return __builtin_ctz(1U);
}
" HAVE___BUILTIN_CTZ)

# __builtin_expect
check_c_source_compiles("
int main(int argc, char **argv) {
    (void)argv;
    return __builtin_expect(argc, 1) ? 0 : 1;
}
" HAVE___BUILTIN_EXPECT)

# __builtin_constant_p
check_c_source_compiles("
int main() {
    return __builtin_constant_p(1) ? 0 : 1;
}
" HAVE___BUILTIN_CONSTANT_P)

# builtins inlined in the public headers for compile-time checked args
set(SAFEC_BUILTINS MEMCHR MEMCMP MEMCPY MEMMOVE MEMSET STRCHR STRLEN STRNLEN)
set(SAFEC_BUILTIN_MEMCHR "__builtin_memchr(a, 0, sizeof(a)) != 0")
set(SAFEC_BUILTIN_MEMCMP "__builtin_memcmp(a, b, sizeof(a))")
set(SAFEC_BUILTIN_MEMCPY "__builtin_memcpy(a, b, sizeof(a)) != 0")
set(SAFEC_BUILTIN_MEMMOVE "__builtin_memmove(a, b, sizeof(a)) != 0")
set(SAFEC_BUILTIN_MEMSET "__builtin_memset(a, 0, sizeof(a)) != 0")
set(SAFEC_BUILTIN_STRCHR "__builtin_strchr(a, 0) != 0")
set(SAFEC_BUILTIN_STRLEN "(int)__builtin_strlen(a)")
set(SAFEC_BUILTIN_STRNLEN "(int)__builtin_strnlen(a, sizeof(a))")
foreach(B ${SAFEC_BUILTINS})
  check_c_source_compiles("
char a[4], b[4];
int main() {
    return ${SAFEC_BUILTIN_${B}};
}
" HAVE___BUILTIN_${B})
endforeach()

# __builtin_isinf
check_c_source_compiles("
#include <math.h>
int main() {
    return __builtin_isinf(1.0) ? 1 : 0;
}
" HAVE___BUILTIN_ISINF)

# __builtin_isinfl
check_c_source_compiles("
#include <math.h>
int main() {
    return __builtin_isinfl(1.0L) ? 1 : 0;
}
" HAVE___BUILTIN_ISINFL)

set(CMAKE_REQUIRED_FLAGS ${SAFEC_PROBE_WERROR})
# Check function attributes
check_c_source_compiles("
void __attribute__((format(printf, 1, 2))) myprintf(const char *fmt, ...);
int main() { return 0; }
" HAVE_ATTRIBUTE_FORMAT)

check_c_source_compiles("
void __attribute__((format(__wprintf__, 1, 2))) myprintf(const char *fmt, ...);
int main() { return 0; }
" HAVE_ATTRIBUTE_FORMAT_WPRINTF)
if(NOT HAVE_ATTRIBUTE_FORMAT_WPRINTF)
  set(HAVE_ATTRIBUTE_FORMAT_WPRINTF 0)
endif()

check_c_source_compiles("
void __attribute__((format(__wscanf__, 1, 2))) myscanf(const char *fmt, ...);
int main() { return 0; }
" HAVE_ATTRIBUTE_FORMAT_WSCANF)
if(NOT HAVE_ATTRIBUTE_FORMAT_WSCANF)
  set(HAVE_ATTRIBUTE_FORMAT_WSCANF 0)
endif()

check_c_source_compiles("
void __attribute__((malloc)) *myalloc(void);
int main() { return 0; }
" HAVE_ATTRIBUTE_MALLOC)

check_c_source_compiles("
void __attribute__((returns_nonnull)) *myalloc(void);
int main() { return 0; }
" HAVE_ATTRIBUTE_RETURNS_NONNULL)

# diagnose_if attribute (Clang 5+)
check_c_source_compiles("
int myfunc(char *ptr) __attribute__((diagnose_if(!ptr, \"empty ptr\", \"error\")));
int myfunc(char *ptr) { return ptr ? 1 : 0; }
int main() {
    char dest[12];
    return myfunc(dest);
}
" HAVE_ATTRIBUTE_DIAGNOSE_IF)

# Check for inline assembly
check_c_source_compiles("
int main() {
    __asm__ __volatile__ (\"\" ::: \"memory\");
    return 0;
}
" HAVE_ASM_INLINE)
unset(CMAKE_REQUIRED_FLAGS)

# Check functions
safec_check_function(vswprintf HAVE_VSWPRINTF)
safec_check_function(vswscanf HAVE_VSWSCANF)
safec_check_function(mbsrtowcs HAVE_MBSRTOWCS)

# Determine wchar support
if(HAVE_WCHAR_H AND HAVE_VSWPRINTF AND HAVE_MBSRTOWCS AND HAVE_VSWSCANF)
    set(ENABLE_WCHAR_DEFAULT ON)
else()
    set(ENABLE_WCHAR_DEFAULT OFF)
endif()
option(ENABLE_WCHAR "Enable multibyte and wchar support" ${ENABLE_WCHAR_DEFAULT})

# Determine u8 support
if(HAVE_WCTYPE_H AND HAVE_CTYPE_H)
    set(ENABLE_U8_DEFAULT ON)
else()
    set(ENABLE_U8_DEFAULT OFF)
endif()
option(ENABLE_U8 "Enable u8 UTF-8 support" ${ENABLE_U8_DEFAULT})

# Standard functions
safec_check_function(memcmp HAVE_MEMCMP)
safec_check_function(memset HAVE_MEMSET)
safec_check_function(strcmp HAVE_STRCMP)
safec_check_function(strcasecmp HAVE_STRCASECMP)
safec_check_function(strcasestr HAVE_STRCASESTR)
safec_check_function(strcspn HAVE_STRCSPN)
safec_check_function(strpbrk HAVE_STRPBRK)
safec_check_function(strspn HAVE_STRSPN)
safec_check_function(strnstr HAVE_STRNSTR)
safec_check_function(strnlen HAVE_STRNLEN)
safec_check_function(strrchr HAVE_STRRCHR)
safec_check_function(memrchr HAVE_MEMRCHR)
safec_check_function(strstr HAVE_STRSTR)
safec_check_function(bcmp HAVE_BCMP)
safec_check_function(secure_getenv HAVE_SECURE_GETENV)
safec_check_function(timingsafe_memcmp HAVE_TIMINGSAFE_MEMCMP)
safec_check_function(timingsafe_bcmp HAVE_TIMINGSAFE_BCMP)
safec_check_function(explicit_bzero HAVE_EXPLICIT_BZERO)
safec_check_function(explicit_memset HAVE_EXPLICIT_MEMSET)
safec_check_function(asctime_r HAVE_ASCTIME_R)
safec_check_function(ctime_r HAVE_CTIME_R)
safec_check_function(gmtime_r HAVE_GMTIME_R)
safec_check_function(localtime_r HAVE_LOCALTIME_R)
safec_check_function(memccpy HAVE_MEMCCPY)
safec_check_function(stpcpy HAVE_STPCPY)
safec_check_function(stpncpy HAVE_STPNCPY)
safec_check_function(strerror HAVE_STRERROR)
safec_check_function(tmpfile_s HAVE_TMPFILE_S)
safec_check_function(fopen_s HAVE_FOPEN_S)
safec_check_function(freopen_s HAVE_FREOPEN_S)
safec_check_function(fileno HAVE_FILENO)
safec_check_function(ftruncate HAVE_FTRUNCATE)
safec_check_function(popen HAVE_POPEN)
safec_check_function(strtold HAVE_STRTOLD)
safec_check_function(strtod HAVE_STRTOD)
safec_check_function(snprintf HAVE_SNPRINTF)
safec_check_function(strlcpy HAVE_STRLCPY)
safec_check_function(strlcat HAVE_STRLCAT)
if(HAVE_STRLCPY)
    set(INSERT_STRLCPY "#define HAVE_STRLCPY 1")
else()
    set(INSERT_STRLCPY "#undef HAVE_STRLCPY")
endif()
if(HAVE_STRLCAT)
    set(INSERT_STRLCAT "#define HAVE_STRLCAT 1")
else()
    set(INSERT_STRLCAT "#undef HAVE_STRLCAT")
endif()
if(ENABLE_MINIMAL OR NOT HAVE_SNPRINTF)
    # no float handling in the freestanding ENABLE_MINIMAL build (sdcc
    # doesn't support long double at all either). Also the float
    # conversions in vsnprintf_s use the libc snprintf.
    set(ENABLE_FLOAT OFF)
    set(ENABLE_LONG_DOUBLE OFF)
endif()
safec_check_function(isinfl HAVE_ISINFL)
safec_check_function(isinf HAVE_ISINF)

if(ENABLE_WCHAR)
    safec_check_function(wmemchr HAVE_WMEMCHR)
    safec_check_function(wmemcmp HAVE_WMEMCMP)
    safec_check_function(wcscmp HAVE_WCSCMP)
    safec_check_function(wcsstr HAVE_WCSSTR)
    safec_check_function(vsnwprintf HAVE_VSNWPRINTF)
    safec_check_function(mbstowcs HAVE_MBSTOWCS)
    safec_check_function(iswdigit HAVE_ISWDIGIT)
    safec_check_function(iswspace HAVE_ISWSPACE)
    safec_check_function(towlower HAVE_TOWLOWER)
    safec_check_function(towupper HAVE_TOWUPPER)
    safec_check_function(towctrans HAVE_TOWCTRANS)
endif()

# Check for various __*_chk functions
set(CHK_FUNCS
    __memcpy_chk __memmove_chk __memset_chk
    __strcpy_chk __strncpy_chk __strcat_chk __strncat_chk
    __printf_chk __sprintf_chk __snprintf_chk
    __vfprintf_chk __vfwprintf_chk __vsprintf_chk __vsnprintf_chk
    __vsscanf_chk
)
foreach(func ${CHK_FUNCS})
    string(TOUPPER "${func}" FUNC_UPPER)
    string(REPLACE "__" "" FUNC_NAME "${FUNC_UPPER}")
    safec_check_function(${func} HAVE_${FUNC_NAME})
endforeach()

if(ENABLE_WCHAR)
    safec_check_function(__swprintf_chk HAVE_SWPRINTF_CHK)
    safec_check_function(__vfwprintf_chk HAVE_VFWPRINTF_CHK)
    safec_check_function(__vswscanf_chk HAVE_VSWSCANF_CHK)
endif()

# Check for MPX builtins
safec_check_function(__bnd_chk_ptr_bounds HAVE___BND_CHK_PTR_BOUNDS)
safec_check_function(__bnd_set_ptr_bounds HAVE___BND_SET_PTR_BOUNDS)
safec_check_function(__bnd_null_ptr_bounds HAVE___BND_NULL_PTR_BOUNDS)

# Check for ARM barriers
check_c_source_compiles("#include <arm_acle.h>
int main() { __dsb(15); return 0; }" HAVE___DSB)
check_c_source_compiles("#include <arm_acle.h>
int main() { __isb(15); return 0; }" HAVE___ISB)

# More configs
if (ENABLE_NULLSLACK)
  set(INSERT_NULLSLACK "#define SAFECLIB_STR_NULL_SLACK 1")
else()
  set(INSERT_NULLSLACK "#undef SAFECLIB_STR_NULL_SLACK")
endif()
if (ENABLE_CONSTRAINT_HANDLER)
  set(INSERT_CONSTRAINT_HANDLER "#undef SAFECLIB_DISABLE_CONSTRAINT_HANDLER")
else()
  set(INSERT_CONSTRAINT_HANDLER "#define SAFECLIB_DISABLE_CONSTRAINT_HANDLER 1")
endif()
if (ENABLE_EXTENSIONS)
  set(INSERT_EXTS "#undef SAFECLIB_DISABLE_EXTENSIONS")
else()
  set(INSERT_EXTS "#define SAFECLIB_DISABLE_EXTENSIONS 1")
endif()
if (ENABLE_UNSAFE)
  set(INSERT_UNSAFE "#define SAFECLIB_ENABLE_UNSAFE 1")
else()
  set(INSERT_UNSAFE "#undef SAFECLIB_ENABLE_UNSAFE")
endif()
if (DEFAULT_HANDLER)
  set(INSERT_DEFAULT_HANDLER "#define SAFECLIB_DEFAULT_HANDLER ${DEFAULT_HANDLER}_handler_s")
else()
  set(INSERT_DEFAULT_HANDLER "#undef SAFECLIB_DEFAULT_HANDLER")
endif()
if (NOT ENABLE_WCHAR)
  set(INSERT_DISABLE_WCHAR "#define SAFECLIB_DISABLE_WCHAR 1")
else()
  set(INSERT_DISABLE_WCHAR "#undef SAFECLIB_DISABLE_WCHAR")
endif()
if (ENABLE_MINIMAL)
  set(INSERT_DISABLE_IO "#define SAFECLIB_DISABLE_IO 1")
else()
  set(INSERT_DISABLE_IO "#undef SAFECLIB_DISABLE_IO")
endif()
if (ENABLE_U8)
  set(INSERT_U8 "#define SAFECLIB_ENABLE_U8 1")
else()
  set(INSERT_U8 "#undef SAFECLIB_ENABLE_U8")
endif()
# DLL import/export handling, only relevant to windows. The header is shared by
# the DLL and the static lib: the static lib passes DISABLE_DLLIMPORT to its
# users (target_compile_definitions PUBLIC) if both are built.
if (NOT BUILD_SHARED_LIBS)
  set(INSERT_DISABLE_DLLIMPORT "#define DISABLE_DLLIMPORT 1")
else()
  set(INSERT_DISABLE_DLLIMPORT "/* DISABLE_DLLIMPORT is defined with a static libsafec */")
endif()
if (SAFECLIB_HAVE_C99)
  set(INSERT_SAFECLIB_HAVE_C99 "#define SAFECLIB_HAVE_C99 1")
else()
  set(INSERT_SAFECLIB_HAVE_C99 "#undef SAFECLIB_HAVE_C99")
endif()
if (HAVE___BUILTIN_OBJECT_SIZE)
  set(INSERT_OBJECT_SIZE "#define HAVE___BUILTIN_OBJECT_SIZE 1")
  if(ENABLE_WARN_DMAX)
    set(INSERT_WARN_DMAX "#define HAVE_WARN_DMAX 1")
  else()
    set(INSERT_WARN_DMAX "#undef HAVE_WARN_DMAX")
  endif()
  if(ENABLE_ERROR_DMAX)
    set(INSERT_WARN_DMAX "#define HAVE_WARN_DMAX 1")
    set(INSERT_ERROR_DMAX "#define HAVE_ERROR_DMAX 1")
  else()
    set(INSERT_ERROR_DMAX "#undef HAVE_ERROR_DMAX")
  endif()
else()
  set(INSERT_OBJECT_SIZE "#undef HAVE___BUILTIN_OBJECT_SIZE")
  set(INSERT_WARN_DMAX "#undef HAVE_WARN_DMAX")
  set(INSERT_ERROR_DMAX "#undef HAVE_ERROR_DMAX")
endif()
if (HAVE___BUILTIN_CONSTANT_P)
  set(INSERT_CONSTANT_P "#define HAVE___BUILTIN_CONSTANT_P 1")
else()
  set(INSERT_CONSTANT_P "#undef HAVE___BUILTIN_CONSTANT_P")
endif()
foreach(B ${SAFEC_BUILTINS})
  if (HAVE___BUILTIN_${B})
    set(INSERT_BUILTIN_${B} "#define HAVE___BUILTIN_${B} 1")
  else()
    set(INSERT_BUILTIN_${B} "#undef HAVE___BUILTIN_${B}")
  endif()
endforeach()
if(HAVE_SYS_TYPES_H)
  set(INSERT_SYS_TYPES_H "#include <sys/types.h>")
endif()
if(HAVE_INTTYPES_H)
  set(INSERT_INTTYPES_H "#include <inttypes.h>")
endif()
if(HAVE_STDINT_H)
  set(INSERT_STDINT_H "#include <stdint.h>")
endif()
if(HAVE_ERRNO_H)
  set(INSERT_ERRNO_H "#include <errno.h>")
endif()
if(HAVE_STDBOOL_H)
  set(INSERT_BOOL_SUPPORT "#include <stdbool.h>")
else()
  set(INSERT_BOOL_SUPPORT "# define bool _Bool
# define false 0
# define true 1
# define __bool_true_false_are_defined 1
")
endif()

# Platform detection
if(WIN32 OR MINGW OR MSYS)
    set(HAVE_MINGW TRUE)
    if(NOT CMAKE_HOST_WIN32)
        set(HAVE_MINGW_CROSS TRUE)
    endif()
else()
    set(HAVE_MINGW FALSE)
    set(HAVE_MINGW_CROSS FALSE)
endif()

if(APPLE)
    set(HAVE_DARWIN TRUE)
else()
    set(HAVE_DARWIN FALSE)
endif()

# Find optional tools
find_package(Doxygen)
find_program(POD2MAN_EXECUTABLE pod2man)
find_program(PANDOC_EXECUTABLE pandoc)
if(MINGW_CROSS)
    find_program(WINE_EXECUTABLE wine)
endif()

# Valgrind
find_program(VALGRIND_EXECUTABLE valgrind)
if(VALGRIND_EXECUTABLE AND NOT APPLE)
    set(HAVE_VALGRIND TRUE)
else()
    set(HAVE_VALGRIND FALSE)
endif()

# Compiler flags
if(COMPILER_GNU)
    add_compile_options(-Wall -Wextra)

    if(ENABLE_HARDENING)
        check_c_compiler_flag(-fstack-protector-strong HAVE_STACK_PROTECTOR_STRONG)
        # with a real stack frame: Thumb-1 accepts -fstack-clash-protection
        # for trivial functions, but not for functions with locals.
        set(CMAKE_REQUIRED_FLAGS "-fstack-clash-protection")
        check_c_source_compiles("
int f(int n);
int f(int n) { volatile char b[64]; b[n] = 1; return b[63]; }
int main(void) { return f(1); }
" HAVE_STACK_CLASH_PROTECTION)
        unset(CMAKE_REQUIRED_FLAGS)
        check_c_compiler_flag(-fcf-protection HAVE_CF_PROTECTION)

        if(HAVE_STACK_PROTECTOR_STRONG)
            add_compile_options(-fstack-protector-strong)
            add_link_options(-fstack-protector-strong)
        endif()
        if(HAVE_STACK_CLASH_PROTECTION)
            add_compile_options(-fstack-clash-protection)
            add_link_options(-fstack-clash-protection)
        endif()
        if(HAVE_CF_PROTECTION)
            add_compile_options(-fcf-protection)
            add_link_options(-fcf-protection)
        endif()

        add_compile_options(-fno-strict-aliasing -fno-strict-overflow)
        add_compile_options(-fno-delete-null-pointer-checks)
        add_compile_options(-fno-lifetime-dse)
    endif()

    if(MINGW)
        add_compile_options(-Wno-attributes -Wno-discarded-qualifiers)
        check_c_compiler_flag(-msse2 HAVE_SSE2)
        if(HAVE_SSE2)
            add_compile_options(-msse2)
            add_link_options(-msse2)
        endif()
    endif()

    check_c_compiler_flag(-Wrestrict HAVE_WRESTRICT)
endif()

# Debug/Release flags
if(MSVC)
    # multi-config generators: the configuration is chosen at build time
    # (--config), keep the CMake defaults for /O2, /Zi and the runtime.
    if(ENABLE_DEBUG)
        add_compile_definitions(DEBUG)
    endif()
elseif(ENABLE_DEBUG)
    if(ENABLE_GCOV)
        set(CMAKE_C_FLAGS_DEBUG "-g")
    else()
        set(CMAKE_C_FLAGS_DEBUG "-g -O2")
    endif()
    set(CMAKE_BUILD_TYPE Debug)
    add_compile_definitions(DEBUG)

    if(APPLE AND NOT CMAKE_CROSSCOMPILING)
        set(BUILD_SHARED_LIBS OFF)
    endif()
else()
    if(ENABLE_GCOV)
        set(CMAKE_C_FLAGS_RELEASE "-g")
    else()
        set(CMAKE_C_FLAGS_RELEASE "-O2")
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
          if (HAVE___BUILTIN_OBJECT_SIZE)
            set(CMAKE_C_FLAGS_RELEASE "-O2 -D_FORTIFY_SOURCE=3")
          endif()
        endif()
    endif()
    set(CMAKE_BUILD_TYPE Release)
endif()

# Coverage
if(ENABLE_GCOV)
    add_compile_options(-fprofile-arcs -ftest-coverage)
    add_link_options(-lgcov --coverage)
endif()

# Feature definitions
if(NOT ENABLE_EXTENSIONS)
    set(SAFECLIB_DISABLE_EXTENSIONS 1)
endif()

if(NOT ENABLE_FLOAT)
    add_compile_definitions(PRINTF_DISABLE_SUPPORT_FLOAT)
endif()

if(NOT ENABLE_FLOAT_EXP)
    add_compile_definitions(PRINTF_DISABLE_SUPPORT_EXPONENTIAL)
endif()

if(NOT ENABLE_LONG_LONG)
    add_compile_definitions(PRINTF_DISABLE_SUPPORT_LONG_LONG)
endif()

if(NOT ENABLE_LONG_DOUBLE)
    add_compile_definitions(PRINTF_DISABLE_SUPPORT_LONG_DOUBLE)
endif()

if(NOT ENABLE_PRINTF_PTRDIFF)
    add_compile_definitions(PRINTF_DISABLE_SUPPORT_PTRDIFF_T)
endif()

if(ENABLE_NULLSLACK)
    set(SAFECLIB_STR_NULL_SLACK 1)
else()
    set(SAFECLIB_STR_NULL_SLACK 0)
endif()

if(NOT ENABLE_CONSTRAINT_HANDLER)
    set(SAFECLIB_DISABLE_CONSTRAINT_HANDLER 1)
endif()

if(ENABLE_UNSAFE)
    set(SAFECLIB_ENABLE_UNSAFE 1)
endif()

if(ENABLE_NORM_COMPAT)
    add_compile_definitions(HAVE_NORM_COMPAT)
endif()

if(NOT ENABLE_WCHAR)
    set(SAFECLIB_DISABLE_WCHAR 1)
endif()

if(ENABLE_MINIMAL)
    set(SAFECLIB_DISABLE_IO 1)
endif()

# Default handler
if(DEFAULT_HANDLER STREQUAL "ignore")
    set(SAFECLIB_DEFAULT_HANDLER "ignore_handler_s")
elseif(DEFAULT_HANDLER STREQUAL "abort")
    set(SAFECLIB_DEFAULT_HANDLER "abort_handler_s")
else()
    # Runtime selection
    set(SAFECLIB_DEFAULT_HANDLER "")
endif()

# Configure files
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/include/safe_config.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/include/safe_config.h"
)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/include/safe_lib_errno.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/include/safe_lib_errno.h"
)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/include/safe_types.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/include/safe_types.h"
)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmakeconfig.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/config.h"
)
add_compile_definitions(HAVE_CONFIG_H)

# pkg-config variables for libsafec.pc.in (autoconf-style names).
# Keep libdir/includedir relative to prefix so the installed .pc stays
# relocatable (e.g. `pkg-config --define-variable=prefix=...`); only fall
# back to an absolute path when CMAKE_INSTALL_LIBDIR/INCLUDEDIR is itself
# absolute (not relative to CMAKE_INSTALL_PREFIX).
set(prefix "${CMAKE_INSTALL_PREFIX}")
set(exec_prefix "\${prefix}")
if(IS_ABSOLUTE "${CMAKE_INSTALL_LIBDIR}")
    set(libdir "${CMAKE_INSTALL_LIBDIR}")
else()
    set(libdir "\${exec_prefix}/${CMAKE_INSTALL_LIBDIR}")
endif()
if(IS_ABSOLUTE "${CMAKE_INSTALL_INCLUDEDIR}")
    set(includedir "${CMAKE_INSTALL_INCLUDEDIR}")
else()
    set(includedir "\${prefix}/${CMAKE_INSTALL_INCLUDEDIR}")
endif()
set(PACKAGE "safeclib")
set(VERSION "${PACKAGE_VERSION}")
set(PACKAGE_URL "${PROJECT_HOMEPAGE_URL}")

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/libsafec.pc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/libsafec.pc"
    @ONLY
)

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}
)

# Source files
set(SAFEC_SOURCES
    src/safeclib_private.h
    src/abort_handler_s.c
    src/ignore_handler_s.c
    src/mem/safe_mem_constraint.c
    src/mem/memcpy_s.c
    src/mem/memmove_s.c
    src/mem/memset_s.c
    src/mem/mem_primitives_lib.c
    src/str/safe_str_constraint.h
    src/str/safe_str_constraint.c
    src/str/strcat_s.c
    src/str/strcpy_s.c
    src/str/strncat_s.c
    src/str/strncpy_s.c
    src/str/strnlen_s.c
    src/str/strtok_s.c
    src/str/sprintf_s.c
    src/str/vsprintf_s.c
    src/str/snprintf_s.c
    src/str/vsnprintf_s.c
    src/str/strerror_s.c
    src/io/safec_scan.h
    src/io/safec_shgetc.c
    src/io/safec_intscan.c
    src/io/safec_floatscan.c
    src/io/safec_vfscanf_s.c
    src/io/safec_vfwscanf_s.c
    src/io/sscanf_s.c
    src/io/fscanf_s.c
    src/io/scanf_s.c
    src/io/vfscanf_s.c
    src/io/vsscanf_s.c
    src/io/vscanf_s.c
    src/io/printf_s.c
    src/io/fprintf_s.c
    src/io/tmpfile_s.c
    src/io/vfprintf_s.c
    src/io/vprintf_s.c
    src/io/fopen_s.c
    src/io/freopen_s.c
    src/io/gets_s.c
    src/misc/bsearch_s.c
    src/misc/qsort_s.c
    src/os/gmtime_s.c
    src/os/localtime_s.c
    src/os/asctime_s.c
    src/os/ctime_s.c
    src/os/getenv_s.c
)

if(NOT HAVE_STRLCPY)
    list(APPEND SAFEC_SOURCES src/extstr/strlcpy.c)
endif()
if(NOT HAVE_STRLCAT)
    list(APPEND SAFEC_SOURCES src/extstr/strlcat.c)
endif()

if(ENABLE_EXTENSIONS)
    list(APPEND SAFEC_SOURCES
        src/extmem/memzero_s.c
        src/extmem/memchr_s.c
        src/extmem/memrchr_s.c
        src/extmem/memccpy_s.c
        src/extmem/memcmp_s.c
        src/extmem/memcpy16_s.c
        src/extmem/memcpy32_s.c
        src/extmem/memmove16_s.c
        src/extmem/memmove32_s.c
        src/extmem/memset16_s.c
        src/extmem/memset32_s.c
        src/extmem/memzero16_s.c
        src/extmem/memzero32_s.c
        src/extmem/memcmp16_s.c
        src/extmem/memcmp32_s.c
        src/extmem/memset16_s.c
        src/extmem/memset32_s.c
        src/extmem/memzero16_s.c
        src/extmem/memzero32_s.c
        src/extmem/memzero_s.c
        src/extmem/timingsafe_bcmp.c
        src/extmem/timingsafe_memcmp.c
        src/extstr/stpcpy_s.c
        src/extstr/stpncpy_s.c
        src/extstr/strcasecmp_s.c
        src/extstr/strcasestr_s.c
        src/extstr/strchr_s.c
        src/extstr/strcspn_s.c
        src/extstr/strcmp_s.c
        src/extstr/strcmpfld_s.c
        src/extstr/strcoll_s.c
        src/extstr/strcpyfld_s.c
        src/extstr/strcpyfldin_s.c
        src/extstr/strcpyfldout_s.c
        src/extstr/strfirstchar_s.c
        src/extstr/strfirstdiff_s.c
        src/extstr/strfirstsame_s.c
        src/extstr/strisalphanumeric_s.c
        src/extstr/strisascii_s.c
        src/extstr/strisdigit_s.c
        src/extstr/strishex_s.c
        src/extstr/strislowercase_s.c
        src/extstr/strismixedcase_s.c
        src/extstr/strispassword_s.c
        src/extstr/strisuppercase_s.c
        src/extstr/strlastchar_s.c
        src/extstr/strlastdiff_s.c
        src/extstr/strlastsame_s.c
        src/extstr/strljustify_s.c
        src/extstr/strnterminate_s.c
        src/extstr/strnatcmp_s.c
        src/extstr/strnset_s.c
        src/extstr/strpbrk_s.c
        src/extstr/strprefix_s.c
        src/extstr/strrchr_s.c
        src/extstr/strremovews_s.c
        src/extstr/strset_s.c
        src/extstr/strspn_s.c
        src/extstr/strstr_s.c
        src/extstr/strtolowercase_s.c
        src/extstr/strtouppercase_s.c
        src/extstr/strzero_s.c
        src/extwchar/towctrans.c
    )
endif()

if(ENABLE_WCHAR)
    list(APPEND SAFEC_SOURCES
        src/wchar/mbsrtowcs_s.c
        src/wchar/mbstowcs_s.c
        src/wchar/wcsrtombs_s.c
        src/wchar/wcstombs_s.c
        src/wchar/wcrtomb_s.c
        src/wchar/wctomb_s.c
        src/wchar/wcsnlen_s.c
        src/wchar/wcscpy_s.c
        src/wchar/wcsncpy_s.c
        src/wchar/wcscat_s.c
        src/wchar/wcsncat_s.c
        src/wchar/wmemcpy_s.c
        src/wchar/wmemmove_s.c
        src/wchar/wcstok_s.c
        src/wchar/vswprintf_s.c
        src/wchar/swprintf_s.c
        src/wchar/vfwprintf_s.c
        src/wchar/vwprintf_s.c
        src/wchar/wprintf_s.c
        src/wchar/snwprintf_s.c
        src/wchar/fwprintf_s.c
        src/wchar/swscanf_s.c
        src/wchar/vswscanf_s.c
        src/wchar/wscanf_s.c
        src/wchar/vfwscanf_s.c
        src/wchar/fwscanf_s.c
        src/wchar/vwscanf_s.c
        src/wchar/vsnwprintf_s.c
        src/extwchar/wcsstr_s.c
    )
    if(ENABLE_EXTENSIONS)
      list(APPEND SAFEC_SOURCES
	src/extwchar/wmemcmp_s.c
	src/extwchar/wcscmp_s.c
	src/extwchar/wcsncmp_s.c
	src/extwchar/wcsicmp_s.c
	src/extwchar/wcsnatcmp_s.c
	src/extwchar/wcsset_s.c
	src/extwchar/wcsnset_s.c
	src/extwchar/wcscoll_s.c
	src/extwchar/wcslwr_s.c
	src/extwchar/wcsupr_s.c
	src/extwchar/towfc_s.c
	src/extwchar/wcsfc_s.c
	src/extwchar/hangul.h
	src/extwchar/unw16ifcan.h
	src/extwchar/unw16ifcpt.h
	src/extwchar/unw16ifcmb.h
	src/extwchar/unw16ifcmp.h
	src/extwchar/unw16ifexc.h
	src/extwchar/unwifcan.h
	src/extwchar/unwifcmb.h
	src/extwchar/unwifcmp.h
	src/extwchar/unwifcpt.h
	src/extwchar/unwifexc.h
	src/extwchar/wcsnorm_s.c
        )
    endif()
endif()

if(ENABLE_U8)
    list(APPEND SAFEC_SOURCES
	src/extu8/un8ifcan.h
	src/extu8/un8ifcmb.h
	src/extu8/un8ifcmp.h
	src/extu8/un8ifcpt.h
	src/extu8/un8ifexc.h
        src/extu8/u8cat_s.c
        src/extu8/u8icat_s.c
        src/extu8/u8norm_s.c
        src/extu8/u8script.c
        src/extu8/u8cpy_s.c
        src/extu8/u8icpy_s.c
        src/extu8/u8ncpy_s.c
        src/extu8/u8ncat_s.c
        src/extu8/u8nlen_s.c
        src/extu8/u8len_s.c
        src/extu8/u8zero_s.c
        src/extu8/u8set_s.c
        src/extu8/u8nset_s.c
        src/extu8/u8tok_s.c
        src/extu8/u8error_s.c
        src/extu8/u8chr_s.c
        src/extu8/u8rchr_s.c
        src/extu8/u8cspn_s.c
        src/extu8/u8spn_s.c
        src/extu8/u8pbrk_s.c
        src/extu8/u8str_s.c
        src/extu8/u8u8_s.c
        src/extu8/u8cmp_s.c
        src/extu8/u8icmp_s.c
        src/extu8/u8coll_s.c
        src/extu8/u8natcmp_s.c
        src/extu8/u8lwr_s.c
        src/extu8/u8upr_s.c
        src/extu8/u8width_s.c
        src/extu8/u8iu8i_s.c
        src/extu8/u8fc_tbl.c
        src/extu8/u8fc_s.c
        src/extu8/u8fccmp_s.c
        src/extu8/u8fcu8_s.c
        src/extu8/u8ifcu8_s.c
        src/extu8/u8sprintf_s.c
        src/extu8/vu8sprintf_s.c
        src/extu8/u8snprintf_s.c
        src/extu8/vu8snprintf_s.c
        src/extu8/u8sscanf_s.c
        src/extu8/fu8scanf_s.c
        src/extu8/u8scanf_s.c
        src/extu8/vu8scanf_s.c
        src/extu8/vfu8scanf_s.c
        src/extu8/vu8sscanf_s.c
        src/extu8/u8printf_s.c
        src/extu8/fu8printf_s.c
        src/extu8/vu8printf_s.c
        src/extu8/vfu8printf_s.c
    )
    if(ENABLE_WCHAR)
        list(APPEND SAFEC_SOURCES
            src/extu8/u8towcs_s.c
            src/extu8/u8rtowcs_s.c
            src/extu8/wcstou8_s.c
            src/extu8/wcsrtou8_s.c
            src/extu8/wcrtou8_s.c
            src/extu8/wctou8_s.c
        )
    endif()
endif()



if(ENABLE_UNSAFE)
    list(APPEND SAFEC_SOURCES
        src/io/tmpnam_s.c
    )
endif()
# A minimal freestanding variant, e.g. for sdcc stm8: no stdio, time, env,
# errno strings. Keeps the mem, str, the string sprintf/sscanf variants and,
# with ENABLE_U8, the u8 functions.
if(ENABLE_MINIMAL)
    list(FILTER SAFEC_SOURCES EXCLUDE REGEX
        "^src/os/|/(f|v|vf)?(u8)?(printf|scanf)_s\\.c$|/(tmpfile|fopen|freopen|gets)_s\\.c$|floatscan|wscanf|wprintf|strerror|error_s|tmpnam|towctrans|towfc|wcsfc|wcsnorm|u8norm|u8fc|u8script|u8lwr|u8upr|u8width|timingsafe|misc/")
endif()

# prepend ${CMAKE_CURRENT_SOURCE_DIR}/ path
list(JOIN SAFEC_SOURCES ";${CMAKE_CURRENT_SOURCE_DIR}/" SAFEC_SOURCES_WITH_PATH)
# message(STATUS "SAFEC_SOURCES: ${SAFEC_SOURCES}")
set(SAFEC_SOURCES_WITH_PATH "${CMAKE_CURRENT_SOURCE_DIR}/${SAFEC_SOURCES_WITH_PATH}")
# message(STATUS "SAFEC_SOURCES_WITH_PATH: ${SAFEC_SOURCES_WITH_PATH}")

# Create library
if(BUILD_SHARED_LIBS)
    add_library(safec_shared SHARED ${SAFEC_SOURCES_WITH_PATH})
    set_target_properties(safec_shared PROPERTIES
        OUTPUT_NAME safec
        VERSION ${SAFEC_SO_VERSION}
        SOVERSION ${SAFEC_SO_MAJOR}
        C_VISIBILITY_PRESET hidden
    )
    if(WIN32)
        target_compile_definitions(safec_shared PRIVATE BUILDING_DLL)
    endif()
endif()

if(BUILD_STATIC_LIBS)
    add_library(safec_static STATIC ${SAFEC_SOURCES_WITH_PATH})
    if(MSVC)
        # safec.lib is already the import library of the DLL
        set_target_properties(safec_static PROPERTIES
            OUTPUT_NAME safec-static
        )
    else()
        set_target_properties(safec_static PROPERTIES
            OUTPUT_NAME safec
        )
    endif()
    if(WIN32)
        # the header imports the DLL symbols, not wanted with the static lib
        target_compile_definitions(safec_static PUBLIC DISABLE_DLLIMPORT)
    endif()
endif()

# Alias target
if(BUILD_SHARED_LIBS)
    add_library(safec ALIAS safec_shared)
elseif(BUILD_STATIC_LIBS)
    add_library(safec ALIAS safec_static)
endif()

# Installation
include(GNUInstallDirs)

if(BUILD_SHARED_LIBS)
    install(TARGETS safec_shared
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

if(BUILD_STATIC_LIBS)
    install(TARGETS safec_static
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )
endif()

# Headers go to includedir/safeclib (matches pkginclude_HEADERS in
# Makefile.am and the pc file's `Cflags: -I${includedir}/@PACKAGE@`).
install(FILES
    include/safec.h
    include/safe_compile.h
    include/safe_lib.h
    include/safe_mem_lib.h
    include/safe_str_lib.h
    ${CMAKE_CURRENT_BINARY_DIR}/include/safe_config.h
    ${CMAKE_CURRENT_BINARY_DIR}/include/safe_types.h
    ${CMAKE_CURRENT_BINARY_DIR}/include/safe_lib_errno.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/safeclib
)

if(ENABLE_U8)
    install(FILES include/safe_u8_lib.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/safeclib
    )
endif()

# C11 Annex K headers for libc header hooks, e.g. newlib
# --enable-newlib-annex-k: <string.h> includes <string_s.h>
if(ENABLE_ANNEX_K_HEADERS)
    install(FILES include/ext1/safe_ext1.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/safeclib
    )
    install(FILES
        include/ext1/errno_s.h
        include/ext1/stdint_s.h
        include/ext1/stdio_s.h
        include/ext1/stdlib_s.h
        include/ext1/string_s.h
        include/ext1/time_s.h
        include/ext1/wchar_s.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )
endif()

# check_for_unsafe_apis helper script (matches bin_SCRIPTS in Makefile.am)
install(PROGRAMS scripts/check_for_unsafe_apis
    DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Generate and install its man1 page, as autotools does via HAVE_POD2MAN
if(POD2MAN_EXECUTABLE)
    install(CODE "
        file(MAKE_DIRECTORY \"${CMAKE_CURRENT_BINARY_DIR}/doc/man/man1\")
        execute_process(
            COMMAND ${POD2MAN_EXECUTABLE} \"${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_for_unsafe_apis\"
            OUTPUT_FILE \"${CMAKE_CURRENT_BINARY_DIR}/doc/man/man1/check_for_unsafe_apis.1\"
            COMMAND_ERROR_IS_FATAL ANY
        )
    ")
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/doc/man/man1/check_for_unsafe_apis.1"
        DESTINATION ${CMAKE_INSTALL_MANDIR}/man1
    )
endif()

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/libsafec.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
)

# Documentation
if(ENABLE_DOC AND DOXYGEN_FOUND)
    # Doxyfile.in/footer.in need these (autoconf substitutes them via
    # AC_SUBST/AC_INIT; CMake must provide the same @VAR@ names).
    set(top_srcdir "${CMAKE_CURRENT_SOURCE_DIR}")
    set(SAFEC_API_VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
    set(PACKAGE_STRING "${PROJECT_DESCRIPTION} ${PACKAGE_VERSION}")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile.in"
        "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
        @ONLY
    )
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/doc/footer.in"
        "${CMAKE_CURRENT_BINARY_DIR}/doc/footer"
        @ONLY
    )
    add_custom_target(doc
        COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        COMMENT "Generating API documentation with Doxygen"
        VERBATIM
    )
    # Generated man3 pages (requires `cmake --build . --target doc` first,
    # matching dist_man_MANS under HAVE_DOXYGEN in Makefile.am).
    install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/doc/man/man3
        DESTINATION ${CMAKE_INSTALL_MANDIR}
        OPTIONAL
    )
endif()

# Linting: runs the same pre-commit hooks as `make lint` (see Makefile.am).
# prek is preferred over pre-commit when both are installed (same
# precedence as the Makefile.am target); checkmake is additionally run
# directly since .pre-commit-config.yaml's checkmake-system hook only
# fires on changed files, not on an explicit `cmake --build . --target
# lint`.
find_program(PREK_EXECUTABLE prek)
find_program(PRE_COMMIT_EXECUTABLE pre-commit)
find_program(CHECKMAKE_EXECUTABLE checkmake)
if(PREK_EXECUTABLE)
    add_custom_target(lint
        COMMAND ${PREK_EXECUTABLE} run -a
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Running prek hooks"
        VERBATIM
    )
elseif(PRE_COMMIT_EXECUTABLE)
    add_custom_target(lint
        COMMAND ${PRE_COMMIT_EXECUTABLE} run --all-files
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        COMMENT "Running pre-commit hooks"
        VERBATIM
    )
endif()
if(CHECKMAKE_EXECUTABLE)
    if(TARGET lint)
        add_custom_command(TARGET lint POST_BUILD
            COMMAND ${CHECKMAKE_EXECUTABLE} Makefile.am
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            COMMENT "Running checkmake"
            VERBATIM
        )
    else()
        add_custom_target(lint
            COMMAND ${CHECKMAKE_EXECUTABLE} Makefile.am
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            COMMENT "Running checkmake"
            VERBATIM
        )
    endif()
endif()
if(NOT TARGET lint)
    add_custom_target(lint
        COMMAND ${CMAKE_COMMAND} -E echo
                "lint: neither prek, pre-commit nor checkmake found, nothing to run"
        VERBATIM
    )
endif()

# Testing. The test suite needs stdio, so not with ENABLE_MINIMAL,
# which only links tests/test_minimal.c instead.
enable_testing()
if(ENABLE_MINIMAL)
    add_executable(t_minimal tests/test_minimal.c)
    target_link_libraries(t_minimal safec_static)
else()
    add_subdirectory(tests)
endif()

# Print configuration summary
message(STATUS "")
message(STATUS "Safe C Library ${PACKAGE_VERSION} configuration:")
message(STATUS "  Version: ${SAFEC_SO_VERSION}")
message(STATUS "  Install prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  Shared libs: ${BUILD_SHARED_LIBS}")
message(STATUS "  Static libs: ${BUILD_STATIC_LIBS}")
message(STATUS "  Extensions: ${ENABLE_EXTENSIONS}")
message(STATUS "  Wchar support: ${ENABLE_WCHAR}")
message(STATUS "  u8 support: ${ENABLE_U8}")
message(STATUS "  Constraint handler: ${ENABLE_CONSTRAINT_HANDLER}")
message(STATUS "  Debug: ${ENABLE_DEBUG}")
message(STATUS "  Gcov: ${ENABLE_GCOV}")
message(STATUS "  Hardening: ${ENABLE_HARDENING}")
message(STATUS "")
