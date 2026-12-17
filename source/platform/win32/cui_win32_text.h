/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Isolated Win32 text & pointer-width abstraction layer.
 *
 * Isolates all text-bearing Win32 API calls so that:
 * - Windows NT 3.1..Windows 11 use native UTF-16 (*W) APIs via Cui's pure-C99
 *   UTF-8 <-> UTF-16 codec (never relying on CP_UTF8).
 * - Future Windows 95/98/ME targets compile with CUI_WIN32_ANSI_MODE=1 and
 *   route through *A APIs via Cui's UTF-8 <-> ANSI codec without changing any
 *   control logic or public APIs.
 */

#ifndef CUI_WIN32_TEXT_H
#define CUI_WIN32_TEXT_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "cui_internal.h"

/* Compile-time switch for future Windows 95/98/ME targets. */
#ifndef CUI_WIN32_ANSI_MODE
#define CUI_WIN32_ANSI_MODE 0
#endif

/* Safe 32-bit / 64-bit window user-data helpers (NT 3.1 lacks *Ptr macros). */
void *cui_win32_get_user_ptr (HWND hwnd);
void cui_win32_set_user_ptr (HWND hwnd, void *ptr);

/* Text-abstracted Win32 wrappers (strictly NT 3.1 RTM/SP3 safe). */
ATOM cui_win32_register_class (HINSTANCE hinst, const char *class_utf8,
                               WNDPROC proc, HBRUSH bg_brush);
void cui_win32_unregister_class (HINSTANCE hinst, const char *class_utf8);

HWND cui_win32_create_window (DWORD ex_style, const char *class_utf8,
                              const char *text_utf8, DWORD style, int x, int y,
                              int w, int h, HWND parent, HMENU menu_or_id,
                              HINSTANCE hinst, void *param);

BOOL cui_win32_set_window_text (HWND hwnd, const char *utf8_text);
cui_result cui_win32_get_window_text_utf8 (HWND hwnd, char **out_utf8);

BOOL cui_win32_append_menu (HMENU hmenu, UINT flags, UINT_PTR id_or_sub,
                            const char *label_utf8);

HFONT cui_win32_create_ui_font (float scale);

LRESULT cui_win32_def_window_proc (HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
BOOL cui_win32_get_message (MSG *msg, HWND hwnd);
BOOL cui_win32_peek_message (MSG *msg, HWND hwnd);
LRESULT cui_win32_dispatch_message (const MSG *msg);
LRESULT cui_win32_send_message (HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

#endif /* CUI_WIN32_TEXT_H */
