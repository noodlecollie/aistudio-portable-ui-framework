/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Isolated Win32 text & pointer-width bridge implementation.
 */

#include "cui_win32_text.h"
#include <string.h>

void *
cui_win32_get_user_ptr (HWND hwnd)
{
#if defined(_WIN64)
  return (void *)GetWindowLongPtrW (hwnd, GWLP_USERDATA);
#elif CUI_WIN32_ANSI_MODE
  return (void *)(uintptr_t)GetWindowLongA (hwnd, GWL_USERDATA);
#else
  return (void *)(uintptr_t)GetWindowLongW (hwnd, GWL_USERDATA);
#endif
}

void
cui_win32_set_user_ptr (HWND hwnd, void *ptr)
{
#if defined(_WIN64)
  SetWindowLongPtrW (hwnd, GWLP_USERDATA, (LONG_PTR)ptr);
#elif CUI_WIN32_ANSI_MODE
  SetWindowLongA (hwnd, GWL_USERDATA, (LONG)(uintptr_t)ptr);
#else
  SetWindowLongW (hwnd, GWL_USERDATA, (LONG)(uintptr_t)ptr);
#endif
}

ATOM
cui_win32_register_class (HINSTANCE hinst, const char *class_utf8,
                          WNDPROC proc, HBRUSH bg_brush)
{
  ATOM atom = 0;
#if CUI_WIN32_ANSI_MODE
  char *cls_a = NULL;
  WNDCLASSA wc;
  if (cui_utf8_to_ansi (class_utf8, &cls_a, NULL) != CUI_OK)
    {
      return 0;
    }
  memset (&wc, 0, sizeof (wc));
  wc.style = CS_HREDRAW | CS_VREDRAW;
  wc.lpfnWndProc = proc;
  wc.hInstance = hinst;
  wc.hCursor = LoadCursorA (NULL, IDC_ARROW);
  wc.hbrBackground = bg_brush;
  wc.lpszClassName = cls_a;
  atom = RegisterClassA (&wc);
  cui_free (cls_a);
#else
  uint16_t *cls_w = NULL;
  WNDCLASSW wc;
  if (cui_utf8_to_utf16 (class_utf8, &cls_w, NULL) != CUI_OK)
    {
      return 0;
    }
  memset (&wc, 0, sizeof (wc));
  wc.style = CS_HREDRAW | CS_VREDRAW;
  wc.lpfnWndProc = proc;
  wc.hInstance = hinst;
  wc.hCursor = LoadCursorA (NULL, IDC_ARROW);
  wc.hbrBackground = bg_brush;
  wc.lpszClassName = (LPCWSTR)cls_w;
  atom = RegisterClassW (&wc);
  cui_free (cls_w);
#endif
  return atom;
}

void
cui_win32_unregister_class (HINSTANCE hinst, const char *class_utf8)
{
#if CUI_WIN32_ANSI_MODE
  char *cls_a = NULL;
  if (cui_utf8_to_ansi (class_utf8, &cls_a, NULL) == CUI_OK)
    {
      UnregisterClassA (cls_a, hinst);
      cui_free (cls_a);
    }
#else
  uint16_t *cls_w = NULL;
  if (cui_utf8_to_utf16 (class_utf8, &cls_w, NULL) == CUI_OK)
    {
      UnregisterClassW ((LPCWSTR)cls_w, hinst);
      cui_free (cls_w);
    }
#endif
}

HWND
cui_win32_create_window (DWORD ex_style, const char *class_utf8,
                         const char *text_utf8, DWORD style, int x, int y,
                         int w, int h, HWND parent, HMENU menu_or_id,
                         HINSTANCE hinst, void *param)
{
  HWND hwnd = NULL;
#if CUI_WIN32_ANSI_MODE
  char *cls_a = NULL;
  char *txt_a = NULL;
  if (cui_utf8_to_ansi (class_utf8, &cls_a, NULL) != CUI_OK)
    {
      return NULL;
    }
  if (cui_utf8_to_ansi (text_utf8 ? text_utf8 : "", &txt_a, NULL) != CUI_OK)
    {
      cui_free (cls_a);
      return NULL;
    }
  hwnd = CreateWindowExA (ex_style, cls_a, txt_a, style, x, y, w, h, parent,
                          menu_or_id, hinst, param);
  cui_free (txt_a);
  cui_free (cls_a);
#else
  uint16_t *cls_w = NULL;
  uint16_t *txt_w = NULL;
  if (cui_utf8_to_utf16 (class_utf8, &cls_w, NULL) != CUI_OK)
    {
      return NULL;
    }
  if (cui_utf8_to_utf16 (text_utf8 ? text_utf8 : "", &txt_w, NULL) != CUI_OK)
    {
      cui_free (cls_w);
      return NULL;
    }
  hwnd = CreateWindowExW (ex_style, (LPCWSTR)cls_w, (LPCWSTR)txt_w, style, x,
                          y, w, h, parent, menu_or_id, hinst, param);
  cui_free (txt_w);
  cui_free (cls_w);
#endif
  return hwnd;
}

BOOL
cui_win32_set_window_text (HWND hwnd, const char *utf8_text)
{
  BOOL ok = FALSE;
#if CUI_WIN32_ANSI_MODE
  char *txt_a = NULL;
  if (cui_utf8_to_ansi (utf8_text ? utf8_text : "", &txt_a, NULL) == CUI_OK)
    {
      ok = SetWindowTextA (hwnd, txt_a);
      cui_free (txt_a);
    }
#else
  uint16_t *txt_w = NULL;
  if (cui_utf8_to_utf16 (utf8_text ? utf8_text : "", &txt_w, NULL) == CUI_OK)
    {
      ok = SetWindowTextW (hwnd, (LPCWSTR)txt_w);
      cui_free (txt_w);
    }
#endif
  return ok;
}

cui_result
cui_win32_get_window_text_utf8 (HWND hwnd, char **out_utf8)
{
#if CUI_WIN32_ANSI_MODE
  int len = GetWindowTextLengthA (hwnd);
  char *buf;
  int got;
  cui_result res;
  if (len < 0)
    {
      len = 0;
    }
  buf = (char *)cui_alloc ((size_t)len + 1u);
  if (!buf)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }
  got = GetWindowTextA (hwnd, buf, len + 1);
  buf[got > 0 ? got : 0] = '\0';
  res = cui_ansi_to_utf8 (buf, (size_t)(got > 0 ? got : 0), out_utf8, NULL);
  cui_free (buf);
  return res;
#else
  int len = GetWindowTextLengthW (hwnd);
  uint16_t *buf;
  int got;
  cui_result res;
  if (len < 0)
    {
      len = 0;
    }
  buf = (uint16_t *)cui_alloc (((size_t)len + 1u) * sizeof (uint16_t));
  if (!buf)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }
  got = GetWindowTextW (hwnd, (LPWSTR)buf, len + 1);
  buf[got > 0 ? got : 0] = 0;
  res = cui_utf16_to_utf8 (buf, (size_t)(got > 0 ? got : 0), out_utf8, NULL);
  cui_free (buf);
  return res;
#endif
}

BOOL
cui_win32_append_menu (HMENU hmenu, UINT flags, UINT_PTR id_or_sub,
                       const char *label_utf8)
{
  BOOL ok = FALSE;
  if ((flags & MF_SEPARATOR) != 0u)
    {
#if CUI_WIN32_ANSI_MODE
      return AppendMenuA (hmenu, MF_SEPARATOR, 0, NULL);
#else
      return AppendMenuW (hmenu, MF_SEPARATOR, 0, NULL);
#endif
    }
#if CUI_WIN32_ANSI_MODE
  {
    char *txt_a = NULL;
    if (cui_utf8_to_ansi (label_utf8 ? label_utf8 : "", &txt_a, NULL)
        == CUI_OK)
      {
        ok = AppendMenuA (hmenu, flags, id_or_sub, txt_a);
        cui_free (txt_a);
      }
  }
#else
  {
    uint16_t *txt_w = NULL;
    if (cui_utf8_to_utf16 (label_utf8 ? label_utf8 : "", &txt_w, NULL)
        == CUI_OK)
      {
        ok = AppendMenuW (hmenu, flags, id_or_sub, (LPCWSTR)txt_w);
        cui_free (txt_w);
      }
  }
#endif
  return ok;
}

HFONT
cui_win32_create_ui_font (float scale)
{
  int px_height = (int)(13.0f * scale + 0.5f);
  if (px_height < 8)
    {
      px_height = 8;
    }
  /* MS Sans Serif is available on Windows NT 3.1 through Windows 11. */
  return CreateFontA (-px_height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                      DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS,
                      "MS Sans Serif");
}

LRESULT
cui_win32_def_window_proc (HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
#if CUI_WIN32_ANSI_MODE
  return DefWindowProcA (hwnd, msg, wp, lp);
#else
  return DefWindowProcW (hwnd, msg, wp, lp);
#endif
}

BOOL
cui_win32_get_message (MSG *msg, HWND hwnd)
{
#if CUI_WIN32_ANSI_MODE
  return GetMessageA (msg, hwnd, 0, 0);
#else
  return GetMessageW (msg, hwnd, 0, 0);
#endif
}

BOOL
cui_win32_peek_message (MSG *msg, HWND hwnd)
{
#if CUI_WIN32_ANSI_MODE
  return PeekMessageA (msg, hwnd, 0, 0, PM_REMOVE);
#else
  return PeekMessageW (msg, hwnd, 0, 0, PM_REMOVE);
#endif
}

LRESULT
cui_win32_dispatch_message (const MSG *msg)
{
#if CUI_WIN32_ANSI_MODE
  return DispatchMessageA (msg);
#else
  return DispatchMessageW (msg);
#endif
}

LRESULT
cui_win32_send_message (HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
#if CUI_WIN32_ANSI_MODE
  return SendMessageA (hwnd, msg, wp, lp);
#else
  return SendMessageW (hwnd, msg, wp, lp);
#endif
}
