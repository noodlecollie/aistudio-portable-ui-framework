# Generated using Google AI Studio (2026-12-12).

# CuiNt31Audit.cmake - Enforces Windows NT 3.1 PE subsystem 3.10 and
# verifies every imported DLL and symbol against the NT 3.1 RTM/SP3 allowlist.

find_package(Python3 REQUIRED COMPONENTS Interpreter)

function(cui_add_nt31_pe_audit TARGET_NAME)
    set(options ALLOW_WINSOCK)
    cmake_parse_arguments(AUDIT "${options}" "" "" ${ARGN})

    set(_extra_args "")
    if(AUDIT_ALLOW_WINSOCK)
        list(APPEND _extra_args "--allow-winsock")
    endif()

    add_custom_command(
        TARGET ${TARGET_NAME}
        POST_BUILD
        COMMAND ${Python3_EXECUTABLE}
            "${CMAKE_SOURCE_DIR}/tools/audit_nt31_pe.py"
            ${_extra_args}
            "$<TARGET_FILE:${TARGET_NAME}>"
        COMMENT "Auditing PE32 subsystem 3.10 & NT 3.1 import table for ${TARGET_NAME}"
        VERBATIM
    )
endfunction()
