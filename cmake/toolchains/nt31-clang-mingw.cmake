# Generated using Google AI Studio (2026-12-12).

# CMake Toolchain: Windows 11 / Ubuntu 24.04 -> Windows NT 3.1 (x86)
# Using Clang + MinGW-w64 headers/import libraries + LLD.
#
# Optional cache variables:
#   CUI_MINGW_SYSROOT - Path to i686-w64-mingw32 sysroot containing include/ and lib/
#                       (e.g. /usr/i686-w64-mingw32 on Ubuntu 24.04, or
#                        C:/msys64/mingw32/i686-w64-mingw32 on Windows 11).

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86)

# Bypass default link test because NT 3.1 targets link with -nostdlib + cui_nt31_runtime.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

if(NOT DEFINED CMAKE_C_COMPILER)
    find_program(CUI_CLANG_EXE NAMES i686-w64-mingw32-clang clang)
    if(NOT CUI_CLANG_EXE)
        message(FATAL_ERROR "Clang not found. Install clang (or llvm-mingw) for NT 3.1 builds.")
    endif()
    set(CMAKE_C_COMPILER "${CUI_CLANG_EXE}")
endif()

set(CMAKE_C_COMPILER_TARGET "i686-w64-mingw32")

# Auto-detect common MinGW-w64 i686 sysroots if not explicitly supplied.
if(NOT DEFINED CUI_MINGW_SYSROOT OR CUI_MINGW_SYSROOT STREQUAL "")
    foreach(_candidate
        "/usr/i686-w64-mingw32"
        "/opt/llvm-mingw/i686-w64-mingw32"
        "C:/llvm-mingw/i686-w64-mingw32"
        "C:/msys64/mingw32/i686-w64-mingw32"
    )
        if(EXISTS "${_candidate}/include/windows.h")
            set(CUI_MINGW_SYSROOT "${_candidate}" CACHE PATH "i686 MinGW-w64 sysroot")
            break()
        endif()
    endforeach()
endif()

# Enforce 486-compatible instruction generation (no CMOV/SSE instructions).
# Use _WIN32_WINNT/WINVER=0x0400 because Ubuntu 24.04 mingw-w64-i686-dev
# declares FindFirstFileEx*/RegQueryMultipleValues* unconditionally while
# guarding their parameter types behind >= 0x0400; strict stock NT 3.1 RTM/SP3
# API compatibility and subsystem 3.10 are enforced by tools/audit_nt31_pe.py.
set(_nt31_flags "--target=i686-w64-mingw32 -march=i486 -mtune=i486 -mno-sse -mno-mmx -D_WIN32_WINNT=0x0400 -DWINVER=0x0400 -D__USE_MINGW_ANSI_STDIO=0")
set(_nt31_link_flags "--target=i686-w64-mingw32 -fuse-ld=lld")

if(CUI_MINGW_SYSROOT AND EXISTS "${CUI_MINGW_SYSROOT}")
    set(_nt31_flags "${_nt31_flags} --sysroot=${CUI_MINGW_SYSROOT} -isystem ${CUI_MINGW_SYSROOT}/include")
    set(_nt31_link_flags "${_nt31_link_flags} --sysroot=${CUI_MINGW_SYSROOT} -L${CUI_MINGW_SYSROOT}/lib")
endif()

set(CMAKE_C_FLAGS_INIT "${_nt31_flags}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_nt31_link_flags}")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
