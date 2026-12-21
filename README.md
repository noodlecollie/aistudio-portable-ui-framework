## Preamble

I don't use generative AI at all in my personal projects, either because I'm working on something creative, or because I want to learn about how to solve a particular problem myself (or both).

However, as a professional senior software engineer, I do want to have a good knowledge of the tools available. It is part of my job to know what is happening in the industry, and to keep my skill set up-to-date.

This repo is an exercise in using Google AI Studio and Gemini to create a project from scratch. I wanted to choose a problem to solve that was still within my interests but was right on the boundary of my knowledge, and where the time cost of coding it manually would not otherwise be worth the gain.

Transcripts of all conversations from Google AI Studio can be found in the `aitranscripts` folder. All files generated using an LLM contain clear header comments stating this.

<!-- Generated using Google AI Studio (2026-12-12). -->

# Cui — Portable C99 Windows UI Framework (Iteration 1)

**Cui** (`cui_` prefix, `cui/` headers) is a lightweight, static-library C99 UI framework designed so identical application code compiles and behaves the same from **Windows NT 3.1** through **Windows 11** (and is architected for future **Windows 95/98/ME** and cross-platform backends).

## Key Properties (Iteration 1)
- **Strict C99 without VLAs or `<complex.h>`** (enforced across MSVC `/std:c11` and Clang `-std=c99 -Werror=vla`).
- **Fixed-size, stack/static-friendly structs**: Public fields are directly writable; `_priv` sub-structs are strictly private (modifying externally is undefined behavior).
- **UTF-8 everywhere**: Public API accepts UTF-8 `const char*`, copies strings internally, and converts through an isolated platform text bridge (`UTF-8 ↔ UTF-16` on NT, `UTF-8 ↔ ANSI` ready for Win9x) without relying on `CP_UTF8`.
- **Iteration 1 Controls & Contracts**:
  - Top-level window with callback-driven event loop and manual framework-wide UI scale (`cui_set_scale`).
  - Labels, text buttons, multi-line scrollable text areas (32,767-byte UTF-8 contract, `\n` normalized line endings).
  - Built-in zero-dependency C99 **BMP** and **PNG** (8-bit RGB/RGBA/Grayscale/Palette) decoders with 8-bit alpha composited onto control background at load time.
  - Window menu bars, nested submenus, checkable menu items, and right-click context menus.
  - Adaptive **Grid** and **Form** layouts with proportional weights and optional fixed overrides in DPI-independent units.
- **Zero-leak guarantee**: All internal allocations and OS handles are tracked and released by `cui_shutdown()`.
- **Semantic version macros**: `CUI_VERSION_MAJOR`, `CUI_VERSION_MINOR`, `CUI_VERSION_PATCH` (breaking contract changes increment `MINOR`).

## Supported Build Configurations (CMake ≥ 4.0)

1. **Windows 11 → Windows 11 (MSVC x64 / x86)**:
   ```bash
   cmake --preset win11-msvc-x64
   cmake --build --preset win11-msvc-x64
   ctest --test-dir build/win11-msvc-x64 --output-on-failure
   ```
2. **Ubuntu 24.04 → Windows 11 (LLVM-MinGW x64 / x86)** *(install CMake 4.0+ via [Kitware's apt repo](https://apt.kitware.com/))*:
   ```bash
   cmake --preset ubuntu-win11-llvm-mingw-x64
   cmake --build --preset ubuntu-win11-llvm-mingw-x64
   ```
3. **Windows 11 → Windows NT 3.1 (Clang + MinGW-w64 x86)**:
   ```bash
   cmake --preset win11-nt31-clang-x86 -DCUI_MINGW_SYSROOT=C:/llvm-mingw/i686-w64-mingw32
   cmake --build --preset win11-nt31-clang-x86
   ```
4. **Ubuntu 24.04 → Windows NT 3.1 (Clang + MinGW-w64 x86)**:
   ```bash
   cmake --preset ubuntu-nt31-clang-x86
   cmake --build --preset ubuntu-nt31-clang-x86
   ```

Every Windows NT 3.1 executable automatically links the bundled minimal NT 3.1 CRT startup & C99 shim (`runtime/nt31/`) over `crtdll.dll` and is verified at build time by `tools/audit_nt31_pe.py` to guarantee PE subsystem **`3.10`** and stock NT 3.1 RTM/SP3 imports only.

## Automated Windows NT 3.1 Testing (QEMU)
See [`tools/setup_nt31_vm.md`](tools/setup_nt31_vm.md) for instructions on preparing your golden Windows NT 3.1 `qcow2` snapshot and linking it into local CTest runs or GitHub Actions CI.

## Coding Style, Provenance & AI Agent Rules
- **Coding Style**: All C headers and sources conform to the GNU-based style defined in `.clang-format` and enforced in CI via `clang-format --dry-run --Werror`.
- **Provenance & Transcripts**: AI-generated comment-supporting files carry a `Generated using Google AI Studio (YYYY-MM-DD).` preamble, and driving Google AI Studio conversations are archived by UTC day in `aitranscripts/YYYY-MM-DD.md`. See [`AGENTS.md`](AGENTS.md) for the full agent ruleset.
