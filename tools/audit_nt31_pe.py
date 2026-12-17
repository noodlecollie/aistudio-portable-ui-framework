#!/usr/bin/env python3
# Generated using Google AI Studio (2026-12-12).
"""
Cui Windows NT 3.1 PE32 Binary Auditor.

Verifies at build time that a linked PE32 executable:
  1. Targets 32-bit x86 (IMAGE_FILE_MACHINE_I386 = 0x014C).
  2. Uses PE32 Optional Header (Magic = 0x010B).
  3. Stamps MajorSubsystemVersion == 3 and MinorSubsystemVersion == 10 (3.10).
  4. Imports ONLY DLLs present in stock Windows NT 3.1 RTM/SP3.
  5. Imports ONLY symbols verified to exist in stock Windows NT 3.1 RTM/SP3
     (explicitly rejecting post-NT 3.1 exports such as GetEnvironmentStringsA,
     RegisterClassExW, TrackPopupMenuEx, CreateDIBSection, msvcrt.dll, etc.).

Zero external Python dependencies (standard library only).
"""

import argparse
import struct
import sys
from typing import Dict, List, Set, Tuple

IMAGE_FILE_MACHINE_I386 = 0x014C
PE32_OPTIONAL_MAGIC = 0x010B

# Curated allowlist of stock Windows NT 3.1 RTM/SP3 exports used by Cui and
# standard C99 applications over crtdll.dll.
NT31_ALLOWED_EXPORTS: Dict[str, Set[str]] = {
    "kernel32.dll": {
        "CloseHandle", "CreateDirectoryA", "CreateDirectoryW",
        "CreateFileA", "CreateFileW", "CreatePipe", "CreateProcessA",
        "CreateProcessW", "CreateThread", "DeleteCriticalSection",
        "DeleteFileA", "DeleteFileW", "EnterCriticalSection", "ExitProcess",
        "ExitThread", "FileTimeToSystemTime", "FlushFileBuffers",
        "FormatMessageA", "FormatMessageW", "FreeLibrary",
        "GetCommandLineA", "GetCommandLineW", "GetCurrentDirectoryA",
        "GetCurrentDirectoryW", "GetCurrentProcess", "GetCurrentProcessId",
        "GetCurrentThread", "GetCurrentThreadId", "GetEnvironmentStrings",
        "GetEnvironmentVariableA", "GetEnvironmentVariableW",
        "GetExitCodeProcess", "GetFileAttributesA", "GetFileAttributesW",
        "GetFileSize", "GetFileType", "GetFullPathNameA", "GetFullPathNameW",
        "GetLastError", "GetLocalTime", "GetModuleFileNameA",
        "GetModuleFileNameW", "GetModuleHandleA", "GetModuleHandleW",
        "GetProcAddress", "GetProcessHeap", "GetStartupInfoA",
        "GetStartupInfoW", "GetStdHandle", "GetSystemInfo",
        "GetSystemTime", "GetTempPathA", "GetTempPathW", "GetTickCount",
        "GetVersion", "GlobalAlloc", "GlobalFree", "GlobalLock",
        "GlobalUnlock", "HeapAlloc", "HeapCreate", "HeapDestroy", "HeapFree",
        "HeapReAlloc", "HeapSize", "InitializeCriticalSection",
        "InterlockedDecrement", "InterlockedIncrement",
        "LeaveCriticalSection", "LoadLibraryA", "LoadLibraryW",
        "LocalAlloc", "LocalFree", "MoveFileA", "MoveFileW",
        "MultiByteToWideChar", "OutputDebugStringA", "OutputDebugStringW",
        "QueryPerformanceCounter", "QueryPerformanceFrequency", "ReadFile",
        "RemoveDirectoryA", "RemoveDirectoryW", "SetCurrentDirectoryA",
        "SetCurrentDirectoryW", "SetEndOfFile", "SetEnvironmentVariableA",
        "SetEnvironmentVariableW", "SetErrorMode", "SetFilePointer",
        "SetHandleInformation", "SetLastError", "Sleep", "TerminateProcess",
        "TlsAlloc", "TlsFree", "TlsGetValue", "TlsSetValue",
        "UnhandledExceptionFilter", "VirtualAlloc", "VirtualFree",
        "VirtualProtect", "WaitForMultipleObjects", "WaitForSingleObject",
        "WideCharToMultiByte", "WriteConsoleA", "WriteConsoleW", "WriteFile",
    },
    "user32.dll": {
        "AdjustWindowRect", "AppendMenuA", "AppendMenuW", "BeginPaint",
        "CallWindowProcA", "CallWindowProcW", "CheckMenuItem",
        "ClientToScreen", "CreateMenu", "CreatePopupMenu", "CreateWindowExA",
        "CreateWindowExW", "DefWindowProcA", "DefWindowProcW", "DestroyMenu",
        "DestroyWindow", "DispatchMessageA", "DispatchMessageW",
        "DrawMenuBar", "DrawTextA", "DrawTextW", "EnableMenuItem",
        "EnableWindow", "EndPaint", "FillRect", "FindWindowA", "FindWindowW",
        "GetActiveWindow", "GetCapture", "GetClientRect", "GetCursorPos",
        "GetDC", "GetDesktopWindow", "GetDlgCtrlID", "GetDlgItem",
        "GetFocus", "GetKeyState", "GetMenu", "GetMenuItemCount",
        "GetMenuItemID", "GetMenuState", "GetMessageA", "GetMessageW",
        "GetParent", "GetSubMenu", "GetSysColor", "GetSystemMetrics",
        "GetWindowLongA", "GetWindowLongW", "GetWindowRect",
        "GetWindowTextA", "GetWindowTextLengthA", "GetWindowTextLengthW",
        "GetWindowTextW", "InvalidateRect", "IsWindow", "IsWindowEnabled",
        "IsWindowVisible", "KillTimer", "LoadCursorA", "LoadCursorW",
        "LoadIconA", "LoadIconW", "MessageBoxA", "MessageBoxW", "MoveWindow",
        "PeekMessageA", "PeekMessageW", "PostMessageA", "PostMessageW",
        "PostQuitMessage", "RegisterClassA", "RegisterClassW",
        "ReleaseCapture", "ReleaseDC", "ScreenToClient", "SendMessageA",
        "SendMessageW", "SetCapture", "SetCursor", "SetFocus", "SetMenu",
        "SetTimer", "SetWindowLongA", "SetWindowLongW", "SetWindowPos",
        "SetWindowTextA", "SetWindowTextW", "ShowWindow", "TrackPopupMenu",
        "TranslateMessage", "UnregisterClassA", "UnregisterClassW",
        "UpdateWindow",
    },
    "gdi32.dll": {
        "BitBlt", "CreateBitmap", "CreateCompatibleBitmap",
        "CreateCompatibleDC", "CreateDIBitmap", "CreateFontA",
        "CreateFontIndirectA", "CreateFontIndirectW", "CreateFontW",
        "CreatePen", "CreateSolidBrush", "DeleteDC", "DeleteObject",
        "GetDeviceCaps", "GetObjectA", "GetObjectW", "GetStockObject",
        "GetTextExtentPointA", "GetTextExtentPointW", "GetTextMetricsA",
        "GetTextMetricsW", "LineTo", "MoveToEx", "Rectangle",
        "SelectObject", "SetBkColor", "SetBkMode", "SetDIBitsToDevice",
        "SetPixel", "SetTextColor", "StretchBlt", "StretchDIBits",
        "TextOutA", "TextOutW",
    },
    "crtdll.dll": {
        "__GetMainArgs", "_assert", "_beginthread", "_close", "_dup",
        "_dup2", "_endthread", "_errno", "_exit", "_fdopen", "_fileno",
        "_flushall", "_fmode_dll", "_fstat", "_getcwd", "_getpid",
        "_iob", "_isatty", "_itoa", "_lseek", "_open", "_read", "_setmode",
        "_snprintf", "_stat", "_strdup", "_stricmp", "_strnicmp", "_unlink",
        "_vsnprintf", "_write", "abort", "abs", "acos", "asin", "atan",
        "atan2", "atexit", "atof", "atoi", "atol", "bsearch", "calloc",
        "ceil", "clearerr", "clock", "cos", "cosh", "ctime", "difftime",
        "div", "exit", "exp", "fabs", "fclose", "feof", "ferror", "fflush",
        "fgetc", "fgetpos", "fgets", "floor", "fmod", "fopen", "fprintf",
        "fputc", "fputs", "fread", "free", "freopen", "frexp", "fscanf",
        "fseek", "fsetpos", "ftell", "fwrite", "getc", "getchar", "getenv",
        "gets", "gmtime", "isalnum", "isalpha", "iscntrl", "isdigit",
        "isgraph", "islower", "isprint", "ispunct", "isspace", "isupper",
        "isxdigit", "labs", "ldexp", "ldiv", "localeconv", "localtime",
        "log", "log10", "longjmp", "malloc", "memchr", "memcmp", "memcpy",
        "memmove", "memset", "mktime", "modf", "perror", "pow", "printf",
        "putc", "putchar", "puts", "qsort", "raise", "rand", "realloc",
        "remove", "rename", "rewind", "scanf", "setbuf", "setlocale",
        "setvbuf", "signal", "sin", "sinh", "sprintf", "sqrt", "srand",
        "sscanf", "strcat", "strchr", "strcmp", "strcoll", "strcpy",
        "strcspn", "strerror", "strftime", "strlen", "strncat", "strncmp",
        "strncpy", "strpbrk", "strrchr", "strspn", "strstr", "strtod",
        "strtok", "strtol", "strtoul", "strxfrm", "system", "tan", "tanh",
        "time", "tmpfile", "tmpnam", "tolower", "toupper", "ungetc",
        "vfprintf", "vprintf", "vsprintf",
    },
}

NT31_WINSOCK_EXPORTS: Set[str] = {
    "WSAStartup", "WSACleanup", "WSAGetLastError",
    "accept", "bind", "closesocket", "connect", "htonl", "htons",
    "inet_addr", "listen", "ntohl", "ntohs", "recv", "select",
    "send", "setsockopt", "shutdown", "socket",
}


def rva_to_offset(rva: int, sections: List[Tuple[int, int, int, int]]) -> int:
    for vaddr, vsize, raw_ptr, raw_size in sections:
        span = max(vsize, raw_size)
        if vaddr <= rva < vaddr + span:
            return raw_ptr + (rva - vaddr)
    raise ValueError(f"RVA 0x{rva:x} does not fall inside any PE section")


def read_cstring(blob: bytes, offset: int) -> str:
    end = blob.find(b"\x00", offset)
    if end == -1:
        raise ValueError(f"Unterminated string at file offset 0x{offset:x}")
    return blob[offset:end].decode("ascii", errors="replace")


def audit_pe_bytes(blob: bytes, allow_winsock: bool = False) -> Tuple[List[str], Dict[str, List[str]]]:
    errors: List[str] = []
    imports: Dict[str, List[str]] = {}

    if len(blob) < 0x40 or blob[:2] != b"MZ":
        return ["Not a valid MZ/PE executable"], imports

    pe_offset = struct.unpack_from("<I", blob, 0x3C)[0]
    if pe_offset + 24 > len(blob) or blob[pe_offset : pe_offset + 4] != b"PE\x00\x00":
        return ["Missing PE signature"], imports

    machine, num_sections, _, _, _, opt_size, _ = struct.unpack_from(
        "<HHIIIHH", blob, pe_offset + 4
    )
    if machine != IMAGE_FILE_MACHINE_I386:
        errors.append(
            f"Unsupported machine 0x{machine:04X}; Windows NT 3.1 requires 32-bit x86 (0x014C)"
        )

    opt_offset = pe_offset + 24
    if opt_offset + opt_size > len(blob) or opt_size < 96:
        return ["Truncated PE optional header"], imports

    magic = struct.unpack_from("<H", blob, opt_offset)[0]
    if magic != PE32_OPTIONAL_MAGIC:
        errors.append(f"Optional header magic 0x{magic:04X} is not PE32 (0x010B)")
        return errors, imports

    major_sub, minor_sub = struct.unpack_from("<HH", blob, opt_offset + 48)
    if (major_sub, minor_sub) != (3, 10):
        errors.append(
            f"PE subsystem version is {major_sub}.{minor_sub:02d}; Windows NT 3.1 requires 3.10"
        )

    num_rvas = struct.unpack_from("<I", blob, opt_offset + 92)[0]
    import_rva = 0
    import_size = 0
    if num_rvas >= 2 and opt_size >= 112:
        import_rva, import_size = struct.unpack_from("<II", blob, opt_offset + 104)

    sec_offset = opt_offset + opt_size
    sections: List[Tuple[int, int, int, int]] = []
    for i in range(num_sections):
        entry = sec_offset + i * 40
        if entry + 40 > len(blob):
            errors.append("Truncated section header table")
            return errors, imports
        vsize, vaddr, raw_size, raw_ptr = struct.unpack_from("<IIII", blob, entry + 8)
        sections.append((vaddr, vsize, raw_ptr, raw_size))

    allowed_dlls = dict(NT31_ALLOWED_EXPORTS)
    if allow_winsock:
        allowed_dlls["wsock32.dll"] = NT31_WINSOCK_EXPORTS

    if import_rva != 0 and import_size != 0:
        desc_off = rva_to_offset(import_rva, sections)
        while desc_off + 20 <= len(blob):
            orig_first_thunk, _, _, name_rva, first_thunk = struct.unpack_from(
                "<IIIII", blob, desc_off
            )
            if orig_first_thunk == 0 and name_rva == 0 and first_thunk == 0:
                break

            dll_name = read_cstring(blob, rva_to_offset(name_rva, sections)).lower()
            imports.setdefault(dll_name, [])

            if dll_name not in allowed_dlls:
                errors.append(f"Forbidden DLL import for stock NT 3.1: {dll_name}")
            thunk_rva = orig_first_thunk if orig_first_thunk != 0 else first_thunk
            if thunk_rva != 0:
                thunk_off = rva_to_offset(thunk_rva, sections)
                while thunk_off + 4 <= len(blob):
                    thunk = struct.unpack_from("<I", blob, thunk_off)[0]
                    if thunk == 0:
                        break
                    if (thunk & 0x80000000) != 0:
                        ordinal = thunk & 0xFFFF
                        sym_name = f"#{ordinal}"
                        imports[dll_name].append(sym_name)
                        if dll_name != "wsock32.dll":
                            errors.append(
                                f"Import by ordinal {dll_name}!{sym_name} is disallowed on NT 3.1"
                            )
                    else:
                        name_off = rva_to_offset(thunk, sections)
                        sym_name = read_cstring(blob, name_off + 2)
                        imports[dll_name].append(sym_name)
                        if dll_name in allowed_dlls and sym_name not in allowed_dlls[dll_name]:
                            errors.append(
                                f"Unsupported NT 3.1 import symbol: {dll_name}!{sym_name}"
                            )
                    thunk_off += 4

            desc_off += 20

    return errors, imports


def _build_synthetic_pe(
    major_sub: int, minor_sub: int, dll_name: str, sym_name: str
) -> bytes:
    """Constructs a minimal valid PE32 image in memory for auditor self-testing."""
    buf = bytearray(0x400)
    buf[0:2] = b"MZ"
    struct.pack_into("<I", buf, 0x3C, 0x80)
    buf[0x80:0x84] = b"PE\x00\x00"
    # COFF header: i386, 1 section, opt_size = 224
    struct.pack_into("<HHIIIHH", buf, 0x84, IMAGE_FILE_MACHINE_I386, 1, 0, 0, 0, 224, 0x0102)
    opt = 0x80 + 24
    struct.pack_into("<H", buf, opt, PE32_OPTIONAL_MAGIC)
    struct.pack_into("<HH", buf, opt + 48, major_sub, minor_sub)
    struct.pack_into("<I", buf, opt + 92, 16)
    # Import directory at RVA 0x1000
    struct.pack_into("<II", buf, opt + 104, 0x1000, 0x40)
    # Section header at opt + 224
    sec = opt + 224
    buf[sec : sec + 6] = b".idata"
    struct.pack_into("<IIII", buf, sec + 8, 0x200, 0x1000, 0x200, 0x200)

    # .idata raw offset = 0x200 -> RVA 0x1000
    # Import descriptor at 0x200 (RVA 0x1000), null descriptor at 0x214
    thunk_rva = 0x1040
    dll_rva = 0x1060
    hint_rva = 0x1080
    struct.pack_into("<IIIII", buf, 0x200, thunk_rva, 0, 0, dll_rva, thunk_rva)
    struct.pack_into("<I", buf, 0x240, hint_rva)
    dll_b = dll_name.encode("ascii") + b"\x00"
    buf[0x260 : 0x260 + len(dll_b)] = dll_b
    sym_b = sym_name.encode("ascii") + b"\x00"
    buf[0x282 : 0x282 + len(sym_b)] = sym_b
    return bytes(buf)


def run_self_test() -> int:
    # 1. Valid NT 3.1 PE32 (subsystem 3.10 + kernel32!ExitProcess)
    good = _build_synthetic_pe(3, 10, "KERNEL32.DLL", "ExitProcess")
    errs, _ = audit_pe_bytes(good)
    assert not errs, f"Expected valid PE to pass, got: {errs}"

    # 2. Invalid subsystem version (6.00)
    bad_sub = _build_synthetic_pe(6, 0, "KERNEL32.DLL", "ExitProcess")
    errs, _ = audit_pe_bytes(bad_sub)
    assert any("subsystem" in e.lower() for e in errs), f"Expected subsystem error, got: {errs}"

    # 3. Forbidden NT 3.5+ export (GetEnvironmentStringsA)
    bad_sym = _build_synthetic_pe(3, 10, "KERNEL32.DLL", "GetEnvironmentStringsA")
    errs, _ = audit_pe_bytes(bad_sym)
    assert any("GetEnvironmentStringsA" in e for e in errs), f"Expected symbol error, got: {errs}"

    # 4. Forbidden modern CRT DLL (msvcrt.dll)
    bad_dll = _build_synthetic_pe(3, 10, "msvcrt.dll", "malloc")
    errs, _ = audit_pe_bytes(bad_dll)
    assert any("msvcrt.dll" in e for e in errs), f"Expected DLL error, got: {errs}"

    print("[PASS] NT 3.1 PE32 auditor self-tests passed.")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Audit PE32 binary for stock Windows NT 3.1 compatibility.")
    parser.add_argument("binary", nargs="?", help="Path to PE32 executable")
    parser.add_argument("--allow-winsock", action="store_true", help="Allow wsock32.dll imports (for NT 3.1 test agent)")
    parser.add_argument("--self-test", action="store_true", help="Run built-in auditor self-tests")
    args = parser.parse_args()

    if args.self_test:
        return run_self_test()

    if not args.binary:
        parser.error("Provide a binary path or --self-test")

    with open(args.binary, "rb") as f:
        blob = f.read()

    errors, imports = audit_pe_bytes(blob, allow_winsock=args.allow_winsock)
    if errors:
        print(f"[FAIL] NT 3.1 PE audit failed for {args.binary}:", file=sys.stderr)
        for err in errors:
            print(f"  - {err}", file=sys.stderr)
        return 1

    total_syms = sum(len(v) for v in imports.values())
    print(f"[PASS] NT 3.1 PE audit OK: {args.binary} (subsystem 3.10, {len(imports)} DLLs, {total_syms} imports)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
