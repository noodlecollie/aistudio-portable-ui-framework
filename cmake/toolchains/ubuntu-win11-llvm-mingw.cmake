# Generated using Google AI Studio (2026-12-12).

# CMake Toolchain: Ubuntu 24.04 -> Windows 11 (LLVM-MinGW, UCRT)
#
# Expects LLVM-MinGW bin directory on PATH (e.g. /opt/llvm-mingw/bin) providing
# x86_64-w64-mingw32-clang and i686-w64-mingw32-clang.

set(CMAKE_SYSTEM_NAME Windows)

if(NOT DEFINED CUI_TARGET_ARCH)
    set(CUI_TARGET_ARCH "x86_64" CACHE STRING "Target arch: x86_64 or i686")
endif()

if(CUI_TARGET_ARCH STREQUAL "i686")
    set(CMAKE_SYSTEM_PROCESSOR x86)
    set(CUI_TRIPLE "i686-w64-mingw32")
else()
    set(CMAKE_SYSTEM_PROCESSOR AMD64)
    set(CUI_TRIPLE "x86_64-w64-mingw32")
endif()

set(CMAKE_C_COMPILER "${CUI_TRIPLE}-clang")
set(CMAKE_AR "${CUI_TRIPLE}-ar")
set(CMAKE_RANLIB "${CUI_TRIPLE}-ranlib")
set(CMAKE_RC_COMPILER "${CUI_TRIPLE}-windres")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
