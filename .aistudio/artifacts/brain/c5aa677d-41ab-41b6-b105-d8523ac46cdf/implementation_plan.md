# Cui — Portable C99 Windows UI Framework (Iteration 1)

**Cui** is a lightweight, C99-conformant static UI library designed to build identical, portable desktop applications targeting every 32-bit and 64-bit Windows platform from **Windows NT 3.1** through **Windows 11**, without requiring application code changes per target. Iteration 1 establishes the core developer-facing API, the Win32 platform implementation, four verified host/target build configurations under CMake 4.0, and automated behavioral parity testing across Windows 11 and Windows NT 3.1.

---

## User Review & Critical Decisions

> [!IMPORTANT]
> The decisions below reflect all choices confirmed during preliminary discovery and will govern the Iteration 1 implementation. Please review and confirm before code generation begins.

- **Name, Namespace & Versioning**: Framework named **Cui**, using the `cui_` C symbol prefix and `cui/` public header namespace. Exposes semantic version macros (`CUI_VERSION_MAJOR`, `CUI_VERSION_MINOR`, `CUI_VERSION_PATCH`); breaking API contract changes increment the minor version without legacy behavior switches.
- **Compiler & Build Matrix (CMake ≥ 4.0)**:
  - **Windows 11 → Windows 11**: Latest pinned **MSVC** (`cl.exe` in `/std:c11` mode).
  - **Ubuntu 24.04 → Windows 11**: **LLVM-MinGW** (Clang + LLD + UCRT); CMake 4.0+ installed via Kitware's `apt` repository.
  - **Windows 11 & Ubuntu 24.04 → Windows NT 3.1**: **Clang + MinGW-w64** (`i686`, `-march=i486`, PE subsystem `3.10`) paired with a **bundled minimal NT 3.1 CRT startup and C99 compatibility shim** over `crtdll.dll`, plus a build-time PE import audit check.
- **C99 Conformance Boundary**: Strict C99 excluding VLAs and `<complex.h>`, enforced continuously in CI (via MSVC and Clang `-Werror=vla` checks).
- **Memory & Struct Ownership**: Caller-owned fixed-size structs (supporting stack/static allocation) with directly mutable public fields and clearly segregated private fields (`_priv`, modifying externally is UB). Internal framework heap allocations are permitted, tracked centrally, and guaranteed to be freed by `cui_shutdown()` with leak-detection tests.
- **UTF-8 & Windows 9x Forward-Compatibility**: All public strings are UTF-8 `const char*`, always copied internally (never borrowed), and converted through an isolated platform text-encoding boundary (`UTF-8 ↔ UTF-16` on NT, extensible to `UTF-8 ↔ CP_ACP` for Windows 95/98/ME).
- **Images & 8-Bit PNG Alpha**: Built-in, zero-dependency C99 decoders for BMP and PNG (including 8-bit alpha). In Iteration 1, 8-bit alpha is composited against the control's background color at load time into an opaque DIB (deferring real-time alpha blending and image scaling).
- **Automated NT 3.1 Testing**: QEMU (`qemu-system-i386`) using disposable `qcow2` overlays + live `savevm`/`loadvm` snapshots and a lightweight Win32 TCP guest test agent over QEMU user-mode networking. The user supplies the golden NT 3.1 VM image (e.g., via a private GitHub Release asset linked into CI).

---

## 1. Overview & Core Concept

- **What It Does**: Provides a single, concise C99 API for creating a top-level desktop window populated with labels, text buttons, scrollable multi-line text areas, BMP/PNG images, menu bars (with submenus and checkable items), right-click context menus, and adaptive grid/form layouts—compiling statically into native executables that behave identically on Windows NT 3.1 and Windows 11.
- **Target Audience**: C developers building lightweight, dependency-free native Windows utilities and desktop applications who want minimal boilerplate, predictable stack/static struct lifetimes, and long-horizon OS compatibility without maintaining platform `#ifdef`s.
- **Key Value**:
  - **Write once, build per target**: Application source stays untouched whether compiling for 64-bit Windows 11 or 32-bit Windows NT 3.1.
  - **Contract-driven parity**: Every control's behavior (character limits, line endings, menu state transitions, proportional layout math, DPI-independent unit scaling) is defined in the API layer and verified identically on both the oldest and newest supported platforms.
  - **Zero external runtime dependencies**: Static linkage against stock OS DLLs only—no external redistributables or DLLs required even on stock Windows NT 3.1 RTM/SP3.

---

## 2. Developer Experience & Control Contracts

### Application Lifecycle & Entry-Point Freedom
Cui does not impose `int main(int argc, char **argv)` or `WinMain`. Developers retain full control of their application entry point and integrate Cui in four steps:

1. **Initialize**: Call `cui_init()` and optionally configure the global UI scale factor (`cui_set_scale(float scale)`).
2. **Declare & Configure**: Declare fixed-size window, layout, menu, and control structs on the stack or in static storage, set public fields directly (e.g., text, callbacks, `user_data`, layout weights, fixed unit overrides), and bind controls into layouts and the window.
3. **Run**: Enter the callback-driven event loop (`cui_run(&window)`), handling clicks, text changes, menu selections, and right-click context menus via typed callbacks receiving the control pointer and caller `user_data`.
4. **Clean Up**: Call `cui_shutdown()` before exit, releasing all internal buffers, GDI objects, and OS handles cleanly.

### Control & Layout Contracts (Iteration 1)

| Element | Native / Custom Strategy | Iteration 1 Behavioral Contract |
| :--- | :--- | :--- |
| **Window** | Native Win32 top-level window (`RegisterClass` + `CreateWindowEx`) | Single top-level window; explicit dimensions in DPI-independent units (`cui_unit`, 1.0 = 1 px at scale `1.0`); triggers automatic layout recalculation on resize and scale change; close callback support. |
| **Label** | Native `STATIC` control | Displays UTF-8 text (copied internally); supports left/center/right alignment and automatic text updates via `cui_label_set_text()`. |
| **Button** | Native `BUTTON` (`BS_PUSHBUTTON`) | Displays UTF-8 caption; invokes `on_click(cui_button*, void*)` on mouse click or keyboard activation; supports enable/disable state. |
| **Text Area** | Native `EDIT` (`ES_MULTILINE \| ES_AUTOVSCROLL \| WS_VSCROLL`) + API normalization wrapper | Multi-line scrollable UTF-8 input capped consistently at **32,767 UTF-8 bytes** (matching NT 3.1 / Win9x native limits); normalizes line endings to `\n` at the public API boundary (translating `\r\n` ↔ `\n` internally); fires `on_change` callback; supports read-only mode. |
| **Image** | Built-in C99 BMP/PNG decoders + custom-drawn child window (`SetDIBitsToDevice` / `CreateDIBitmap`) | Loads uncompressed 24/32-bit BMP and 8-bit RGB/RGBA PNG from memory or file; composites 8-bit PNG alpha against the control's background color at load time; renders at 1:1 native pixel dimensions identically on 16-color/256-color NT 3.1 and true-color Windows 11. |
| **Menus & Context Menus** | Native Win32 `HMENU` (`CreateMenu`, `CreatePopupMenu`, `AppendMenu`, `CheckMenuItem`, `TrackPopupMenu`) | Window menu bar with nested submenus, checkable items (queryable & toggleable), separators, and right-click context menus attached to the window or controls; avoids NT 4.0+/Win95-only menu APIs so behavior matches exactly on NT 3.1. |
| **Grid Layout** | Platform-independent pure-C99 layout solver | Defines rows and columns using proportional weights, each with an optional fixed override in DPI-independent units; fixed tracks claim space first, and remaining area is distributed across weighted tracks on every resize/scale update. |
| **Form Layout** | Platform-independent pure-C99 layout helper built on the grid solver | Two-column ergonomic layout pairing labels with controls (inputs, buttons, images), using proportional column weights with optional fixed label-column override and uniform spacing in DPI-independent units. |

### Public vs. Private Struct Field Discipline
- Every control struct exposes directly readable/writable **public fields** (such as callbacks, `user_data`, layout hints, and initial properties) alongside a single clearly named **`_priv`** nested struct holding platform handles and internal state.
- Public fields whose mutation requires OS synchronization (e.g., changing text or check state after creation) provide concise setter functions (`cui_label_set_text`, `cui_menu_item_set_checked`), while pre-creation or callback/context fields can be modified directly without boilerplate setters.
- Documentation and headers explicitly declare modifying `_priv` fields as programmer error / undefined behavior.

---

## 3. Key Product Decisions & Trade-Offs

- **Zero-Dependency C99 PNG + Inflate Decoder**
  - *Chosen Approach*: Implement a compact, self-contained C99 RFC 1950/1951 inflate engine and PNG decoder (supporting 8-bit RGB, RGBA, grayscale, and palette-indexed PNGs) plus a minimal BMP decoder directly inside Cui, routing all allocations through Cui's tracked allocator.
  - *Why*: Eliminates third-party build complexity across four toolchains, works identically on NT 3.1 (which has no WIC or GDI+) and Windows 11, enforces strict C99/no-VLA compliance, and integrates directly into leak detection.
  - *Alternatives Considered*: Vendoring `lodepng` or `libpng`+`zlib` (rejected to keep the static library lightweight, zero-dependency, and strictly audited for NT 3.1 CRT imports).

- **Pure-C99 UTF-8 Codec & Capability-Based Win32 Backend (Windows 9x Readiness)**
  - *Chosen Approach*: Implement internal pure-C99 UTF-8 ↔ UTF-16 conversion (never relying on `CP_UTF8`, which did not exist in NT 3.1 or Win95) and isolate all text-bearing Win32 calls behind an internal platform dispatch layer driven by compile-time/runtime capability flags rather than a linear OS version number.
  - *Why*: NT 3.1 supports Unicode (`*W`) APIs but lacks Win95 shell/menu/extended-style APIs, whereas Windows 95/98/ME have newer UI APIs but require ANSI (`*A`) calls. Capability flags + an isolated text boundary allow future Win9x and non-Windows backends to plug in cleanly without changing the public API.
  - *Alternatives Considered*: Calling Win32 `*W` APIs directly across controls or using `MultiByteToWideChar(CP_UTF8, ...)` (rejected because `CP_UTF8` fails on NT 3.1 and `*W` fails on Win9x).

- **NT 3.1-Safe Win32 API Subset & PE Export Gate**
  - *Chosen Approach*: Restrict the NT 3.1 Win32 backend strictly to verified NT 3.1 exports (`RegisterClass`, `CreateWindowEx`, `TrackPopupMenu`, `AppendMenu`, `SetDIBitsToDevice`/`CreateDIBitmap`, `GetWindowLong`/`SetWindowLong` abstracted for 32/64-bit pointer width) and enforce this automatically with a CMake post-build PE import verifier against an NT 3.1 symbol allowlist.
  - *Why*: Modern SDK headers and compilers easily introduce silent dependencies on NT 3.5+/Win95+ symbols (`RegisterClassEx`, `TrackPopupMenuEx`, `GetEnvironmentStringsA`). Catching forbidden imports at build time prevents broken NT 3.1 binaries before they even reach QEMU.
  - *Alternatives Considered*: Relying solely on `#define _WIN32_WINNT 0x0301` (insufficient because modern headers and CRT startup objects still emit post-NT 3.1 imports).

- **Bundled Minimal NT 3.1 CRT Startup & C99 Shim**
  - *Chosen Approach*: For NT 3.1 targets built with Clang + MinGW-w64, link with `-nostdlib` + `-lcrtdll` + a lightweight bundled startup object (`crt0` supporting flexible entry points), 32-bit compiler helper stubs (such as stack probe `___chkstk_ms` and 64-bit division helpers), and thin C99 wrappers for functions absent from 1993 `crtdll.dll` (e.g., C99-compliant `snprintf`/`vsnprintf`, `strtoll`/`strtoull`).
  - *Why*: Allows developers to build NT 3.1 binaries using stock Clang and MinGW-w64 headers/import libraries on both Windows 11 and Ubuntu 24.04 without maintaining a custom-compiled MinGW toolchain distribution.
  - *Alternatives Considered*: Building a custom `crtdll` MinGW-w64 sysroot in CI (higher maintenance burden and fragile across host OS updates).

---

## 4. Technical Architecture & Data Strategy *(Technical Reference)*

### System & Layer Architecture

```
┌─────────────────────────────────────────────────────────────────────────┐
│                        Application Code (C99)                           │
│  Owns entry point, declares stack/static Cui structs, binds callbacks   │
└───────────────────────────────────┬─────────────────────────────────────┘
                                    │  Public API (cui/ headers, UTF-8)
┌───────────────────────────────────▼─────────────────────────────────────┐
│                   Cui Core & API Layer (Platform-Agnostic)              │
│ ┌───────────────┐ ┌──────────────────┐ ┌──────────────┐ ┌─────────────┐ │
│ │ API Contracts │ │ Grid/Form Layout │ │ BMP & PNG    │ │ Tracked     │ │
│ │ & Semantic    │ │ Solver (Weights, │ │ C99 Decoders │ │ Allocator & │ │
│ │ Version Defs  │ │ Fixed, UI Scale) │ │ + Alpha Comp │ │ UTF-8 Codec │ │
│ └───────────────┘ └──────────────────┘ └──────────────┘ └─────────────┘ │
└───────────────────────────────────┬─────────────────────────────────────┘
                                    │  Internal Platform Backend Interface
┌───────────────────────────────────▼─────────────────────────────────────┐
│               Win32 Platform Backend (Capability-Driven)                │
│ ┌──────────────────────┐ ┌─────────────────────┐ ┌────────────────────┐ │
│ │ Text Bridge          │ │ Native Control &    │ │ Custom-Drawn Image │ │
│ │ (UTF-8→UTF-16 [NT] / │ │ Menu Wrappers       │ │ Child Control      │ │
│ │  UTF-8→ANSI [9x])    │ │ (Window, Static,    │ │ (24-bit DIB via    │ │
│ │                      │ │  Button, Edit,Menu) │ │  NT 3.1-safe GDI)  │ │
│ └──────────────────────┘ └─────────────────────┘ └────────────────────┘ │
├─────────────────────────────────────────────────────────────────────────┤
│   Target Runtime Layer:  Win11 (MSVC/UCRT)  │  NT 3.1 (crt0 + crtdll)   │
└─────────────────────────────────────────────────────────────────────────┘
```

### Build, Audit & Automated Parity Testing Pipeline

```
┌────────────────────────────── CMake 4.0 + Ninja ──────────────────────────────┐
│  1. Win11 → Win11 (MSVC, x86_64/x86)      3. Win11 → NT 3.1 (Clang+MinGW x86) │
│  2. Ubuntu → Win11 (LLVM-MinGW x86_64/x86) 4. Ubuntu → NT 3.1 (Clang+MinGW x86)│
└───────────────────┬───────────────────────────────────────────┬───────────────┘
                    │                                           │
                    ▼                                           ▼
     ┌──────────────────────────────┐        ┌───────────────────────────────────┐
     │ Windows 11 Native Test Suite │        │ PE Import & Subsystem 3.10 Audit  │
     │  • Core API & Layout Tests   │        │ (Fails on non-NT 3.1 DLLs/APIs)   │
     │  • Win32 UI Parity Tests     │        └─────────────────┬─────────────────┘
     │  • Zero-Leak & Handle Checks │                          │
     └──────────────────────────────┘                          ▼
                                             ┌───────────────────────────────────┐
                                             │ QEMU NT 3.1 Automated Runner      │
                                             │  • Overlay qcow2 + -loadvm ready  │
                                             │  • TCP Host ↔ Guest Test Daemon   │
                                             │  • Runs identical Core + UI +     │
                                             │    Leak Tests on live NT 3.1 desk │
                                             └───────────────────────────────────┘
```

### Internal Data Model, Handle Tracking & State Flow

- **Memory & OS Resource Registry**: All internal allocations pass through `cui_alloc` / `cui_realloc` / `cui_free`, which maintain live allocation counters (and optional allocation records in test builds). Similarly, all created Win32 `HWND`, `HMENU`, `HBITMAP`, and `HFONT` handles are tracked inside the active framework context so `cui_shutdown()` deterministically destroys remaining handles and releases every byte of memory.
- **Control State & Event Flow**:
  - **Window Resize / Scale Change**: `WM_SIZE` (or `cui_set_scale()`) triggers the platform-agnostic Grid/Form layout solver using scaled DPI-independent units → computes integer pixel rectangles → repositions native child controls in a single pass via `DeferWindowPos`/`MoveWindow` (with safe fallback) and refreshes layout fonts/metrics.
  - **Button & Menu Interactions**: `WM_COMMAND` routes control IDs back to the owning `cui_button` or `cui_menu_item` struct; for checkable menu items, Cui flips the tracked checked boolean, updates the native `HMENU` via `CheckMenuItem`, and invokes `on_select(item, user_data)`.
  - **Right-Click Context Menus**: `WM_RBUTTONUP` (and `WM_CONTEXTMENU` where available) converts client coordinates to screen coordinates via `ClientToScreen` and invokes NT 3.1-safe `TrackPopupMenu`, dispatching the chosen command through the same menu callback pipeline.
  - **Text Area Synchronization**: `EN_CHANGE` reads updated text, enforces the 32,767-byte contract, converts UTF-16/ANSI → UTF-8 and `\r\n` → `\n` into the control's internal buffer, and fires `on_change(text_area, user_data)`.
  - **Image Load & Paint**: BMP/PNG bytes are decoded into an RGBA pixel buffer, composited over the control's background RGB color into a bottom-up 24-bit DIB buffer, converted to an NT 3.1-safe GDI bitmap, and painted in `WM_PAINT` via `BitBlt` / `SetDIBitsToDevice` (freeing temporary decode buffers immediately).

### Testing & CI Verification Strategy

1. **Core & Contract Unit Tests (Run on both Win11 & NT 3.1)**:
   - Semantic version macro checks and API contract boundary tests (e.g., 32,767-byte text cap, `\r\n` ↔ `\n` normalization, invalid UTF-8 handling).
   - Grid & Form layout solver tests (proportional weights, fixed overrides, mixed tracks, zero-remainder rounding, UI scale multiplication).
   - Built-in BMP and PNG decoder tests (uncompressed BMP, 8-bit RGB/RGBA PNG, alpha-to-background compositing, malformed file rejection).
   - Memory-leak stress tests verifying `cui_debug_live_allocations() == 0` and `cui_debug_live_handles() == 0` after `cui_shutdown()`.
2. **Win32 Desktop Integration & Parity Tests (Run on both Win11 & NT 3.1)**:
   - Programmatically create a full window containing every Iteration 1 control and layout, synthesize `WM_SIZE`, `BM_CLICK`, `WM_SETTEXT`/`EN_CHANGE`, menu selections, checkable item toggles, and context-menu commands, and assert identical resulting geometry, state, and callback invocation counts on Windows 11 and Windows NT 3.1.
3. **CI & Golden VM Integration**:
   - GitHub Actions workflows for all four build matrices (with pinned MSVC on `windows-latest`, Kitware `apt` CMake 4.0 + LLVM-MinGW + Clang/MinGW-w64 on `ubuntu-24.04`), C99/no-VLA/no-`<complex.h>` enforcement, automated PE import auditing on NT 3.1 artifacts, and an NT 3.1 QEMU test job that downloads the user-supplied golden `qcow2` snapshot from a configured private GitHub Release asset (via secret token/repo variables) and executes the full CTest suite over QEMU user-mode TCP.

> [!NOTE]
> Because this environment runs inside an AI Studio web workspace, the C99 framework repository (CMake 4.0 configuration, toolchains, C headers/sources, NT 3.1 CRT shim, PE audit tool, QEMU test runner, guest daemon, CI workflows, and documentation) will be created cleanly in the repository while keeping the workspace preview functional as an interactive project explorer/documentation view if needed—or purely as the C framework repository files as preferred.
