# Generated using Google AI Studio (2026-12-12).

cmake_minimum_required(VERSION 4.0)

project(cui
    VERSION 0.1.0
    DESCRIPTION "Cui - Portable C99 Windows UI Framework (NT 3.1 through Windows 11)"
    LANGUAGES C
)

# =========================================================================
# Options & Target Configuration
# =========================================================================

set(CUI_TARGET_PLATFORM "WIN11" CACHE STRING
    "Target platform backend: WIN11, NT31, or MOCK (host-side unit testing)")
set_property(CACHE CUI_TARGET_PLATFORM PROPERTY STRINGS WIN11 NT31 MOCK)

option(CUI_BUILD_TESTS "Build Cui automated unit and parity tests" ON)
option(CUI_BUILD_EXAMPLES "Build Cui example applications" ON)
option(CUI_BUILD_NT31_AGENT "Build the Windows NT 3.1 QEMU guest test agent" OFF)
option(CUI_WIN32_ANSI_MODE "Use ANSI (*A) Win32 calls (for future Windows 9x/ME targets)" OFF)

set(CUI_NT31_VM_IMAGE "" CACHE FILEPATH
    "Path to user-supplied golden Windows NT 3.1 qcow2 VM image for QEMU CTest runs")
set(CUI_NT31_VM_SNAPSHOT "ready" CACHE STRING
    "QEMU live snapshot name inside the golden NT 3.1 qcow2 image")

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Only static library builds are supported by design.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Cui is static-only" FORCE)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(CuiNt31Audit)

# =========================================================================
# Compiler Strictness (Enforce C99 without VLAs or <complex.h>)
# =========================================================================

add_library(cui_strict_c99 INTERFACE)
if(MSVC)
    # MSVC has no standalone /std:c99; /std:c11 enforces MSVC's C99 subset
    # (which natively rejects VLAs and C99 _Complex).
    target_compile_options(cui_strict_c99 INTERFACE
        /std:c11
        /W4
        /WX
        /D_CRT_SECURE_NO_WARNINGS
    )
else()
    target_compile_options(cui_strict_c99 INTERFACE
        -std=c99
        -Wall
        -Wextra
        -Wpedantic
        -Werror=vla
        -Wno-unused-parameter
    )
endif()

# =========================================================================
# Optional Windows NT 3.1 Minimal CRT Startup & C99 Shim
# =========================================================================

if(CUI_TARGET_PLATFORM STREQUAL "NT31")
    add_library(cui_nt31_runtime STATIC
        runtime/nt31/nt31_c99_shim.c
    )
    add_library(cui_nt31_crt0_console STATIC
        runtime/nt31/nt31_crt0.c
    )
    add_library(cui_nt31_crt0_gui STATIC
        runtime/nt31/nt31_crt0.c
    )
    target_compile_definitions(cui_nt31_crt0_gui PRIVATE
        CUI_NT31_GUI_ENTRY=1
    )
    # Use 0x0400 for MinGW-w64 header completeness (Ubuntu 24.04 fileapi.h /
    # winreg.h); stock NT 3.1 RTM/SP3 APIs are enforced by audit_nt31_pe.py.
    foreach(_nt31_lib IN ITEMS
            cui_nt31_runtime cui_nt31_crt0_console cui_nt31_crt0_gui)
        target_compile_definitions(${_nt31_lib} PRIVATE
            _WIN32_WINNT=0x0400
            WINVER=0x0400
        )
        target_compile_options(${_nt31_lib} PRIVATE
            -std=c99
            -Wall
            -Wextra
            -Werror=vla
            -fno-builtin
            -fno-stack-protector
        )
    endforeach()
endif()

# Helper to link any executable cleanly for the active target platform
function(cui_configure_executable TARGET_NAME SUBSYSTEM)
    target_link_libraries(${TARGET_NAME} PRIVATE cui cui_strict_c99)

    if(CUI_TARGET_PLATFORM STREQUAL "NT31")
        if(SUBSYSTEM STREQUAL "WINDOWS")
            target_link_libraries(${TARGET_NAME} PRIVATE
                cui_nt31_crt0_gui
                cui_nt31_runtime
            )
            target_link_options(${TARGET_NAME} PRIVATE
                -nostdlib
                -Wl,--subsystem,windows:3.10
                -Wl,-e,_WinMainCRTStartup
            )
        else()
            target_link_libraries(${TARGET_NAME} PRIVATE
                cui_nt31_crt0_console
                cui_nt31_runtime
            )
            target_link_options(${TARGET_NAME} PRIVATE
                -nostdlib
                -Wl,--subsystem,console:3.10
                -Wl,-e,_mainCRTStartup
            )
        endif()
        target_link_libraries(${TARGET_NAME} PRIVATE
            crtdll
            kernel32
            user32
            gdi32
        )
        cui_add_nt31_pe_audit(${TARGET_NAME})
    elseif(CUI_TARGET_PLATFORM STREQUAL "WIN11")
        if(SUBSYSTEM STREQUAL "WINDOWS")
            if(MSVC)
                target_link_options(${TARGET_NAME} PRIVATE /SUBSYSTEM:WINDOWS)
            else()
                target_link_options(${TARGET_NAME} PRIVATE -Wl,--subsystem,windows)
            endif()
        endif()
        target_link_libraries(${TARGET_NAME} PRIVATE kernel32 user32 gdi32)
    endif()
endfunction()

# =========================================================================
# Cui Static Library
# =========================================================================

set(CUI_CORE_SOURCES
    source/core/cui_alloc.c
    source/core/cui_utf8.c
    source/core/cui_image_codec.c
    source/core/cui_layout.c
    source/core/cui_core.c
)

if(CUI_TARGET_PLATFORM STREQUAL "MOCK")
    set(CUI_PLATFORM_SOURCES
        source/platform/mock/cui_mock_backend.c
    )
else()
    set(CUI_PLATFORM_SOURCES
        source/platform/win32/cui_win32_text.c
        source/platform/win32/cui_win32.c
    )
endif()

add_library(cui STATIC
    ${CUI_CORE_SOURCES}
    ${CUI_PLATFORM_SOURCES}
)

target_include_directories(cui
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/source/internal
)

target_link_libraries(cui PRIVATE cui_strict_c99)

if(CUI_TARGET_PLATFORM STREQUAL "NT31")
    target_compile_definitions(cui PRIVATE
        _WIN32_WINNT=0x0400
        WINVER=0x0400
        CUI_TARGET_NT31=1
    )
elseif(CUI_TARGET_PLATFORM STREQUAL "WIN11")
    target_compile_definitions(cui PRIVATE
        _WIN32_WINNT=0x0A00
        WINVER=0x0A00
        CUI_TARGET_WIN11=1
    )
endif()

if(CUI_WIN32_ANSI_MODE)
    target_compile_definitions(cui PRIVATE CUI_WIN32_ANSI_MODE=1)
endif()

# =========================================================================
# Example Application (Unmodified Across All Target Platforms)
# =========================================================================

if(CUI_BUILD_EXAMPLES AND NOT CUI_TARGET_PLATFORM STREQUAL "MOCK")
    add_executable(cui_demo examples/demo_app.c)
    cui_configure_executable(cui_demo WINDOWS)
endif()

# =========================================================================
# Optional Windows NT 3.1 QEMU Guest Test Agent
# =========================================================================

if(CUI_BUILD_NT31_AGENT AND CUI_TARGET_PLATFORM STREQUAL "NT31")
    add_executable(nt31_agent tools/nt31_guest_agent/nt31_agent.c)
    target_link_libraries(nt31_agent PRIVATE
        cui_nt31_crt0_console
        cui_nt31_runtime
        cui_strict_c99
    )
    target_compile_definitions(nt31_agent PRIVATE _WIN32_WINNT=0x0400 WINVER=0x0400)
    target_link_options(nt31_agent PRIVATE
        -nostdlib
        -Wl,--subsystem,console:3.10
        -Wl,-e,_mainCRTStartup
    )
    target_link_libraries(nt31_agent PRIVATE crtdll kernel32 user32 wsock32)
    cui_add_nt31_pe_audit(nt31_agent ALLOW_WINSOCK)
endif()

# =========================================================================
# Automated Tests (Core Unit Tests + Live Win32 Parity Tests)
# =========================================================================

if(CUI_BUILD_TESTS)
    enable_testing()

    add_executable(cui_test_core tests/test_core.c)
    target_include_directories(cui_test_core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/source/internal)
    cui_configure_executable(cui_test_core CONSOLE)

    add_executable(cui_test_api tests/test_api_lifecycle.c)
    target_include_directories(cui_test_api PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/source/internal)
    cui_configure_executable(cui_test_api CONSOLE)

    if(NOT CUI_TARGET_PLATFORM STREQUAL "MOCK")
        add_executable(cui_test_win32_parity tests/test_win32_parity.c)
        target_include_directories(cui_test_win32_parity PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/source/internal)
        cui_configure_executable(cui_test_win32_parity CONSOLE)
    endif()

    find_package(Python3 COMPONENTS Interpreter)

    if(CUI_TARGET_PLATFORM STREQUAL "NT31")
        if(CUI_NT31_VM_IMAGE AND Python3_FOUND)
            add_test(NAME nt31_core_tests
                COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tools/qemu_nt31_runner.py
                    --image ${CUI_NT31_VM_IMAGE}
                    --snapshot ${CUI_NT31_VM_SNAPSHOT}
                    --binary $<TARGET_FILE:cui_test_core>
            )
            add_test(NAME nt31_api_lifecycle_tests
                COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tools/qemu_nt31_runner.py
                    --image ${CUI_NT31_VM_IMAGE}
                    --snapshot ${CUI_NT31_VM_SNAPSHOT}
                    --binary $<TARGET_FILE:cui_test_api>
            )
            add_test(NAME nt31_win32_parity_tests
                COMMAND ${Python3_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/tools/qemu_nt31_runner.py
                    --image ${CUI_NT31_VM_IMAGE}
                    --snapshot ${CUI_NT31_VM_SNAPSHOT}
                    --binary $<TARGET_FILE:cui_test_win32_parity>
            )
        else()
            message(STATUS "CUI_NT31_VM_IMAGE not set; NT 3.1 QEMU runtime CTests disabled (PE build-time audits remain active).")
        endif()
    elseif(CUI_TARGET_PLATFORM STREQUAL "WIN11")
        if(CMAKE_HOST_WIN32)
            add_test(NAME win11_core_tests COMMAND cui_test_core)
            add_test(NAME win11_api_lifecycle_tests COMMAND cui_test_api)
            add_test(NAME win11_win32_parity_tests COMMAND cui_test_win32_parity)
        endif()
    else()
        add_test(NAME mock_core_tests COMMAND cui_test_core)
        add_test(NAME mock_api_lifecycle_tests COMMAND cui_test_api)
    endif()

    if(Python3_FOUND)
        add_test(NAME pe_auditor_self_test
            COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tools/audit_nt31_pe.py --self-test
        )
    endif()
endif()
