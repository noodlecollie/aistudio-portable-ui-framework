/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Win32 Platform Backend (Windows NT 3.1 through Windows 11).
 *
 * Strictly uses APIs present in stock Windows NT 3.1 RTM/SP3:
 * - RegisterClass / CreateWindowEx (no RegisterClassEx, no WS_EX_CLIENTEDGE)
 * - CreateMenu / CreatePopupMenu / AppendMenu / CheckMenuItem / TrackPopupMenu
 * - CreateDIBitmap / SetDIBitsToDevice / BitBlt (no CreateDIBSection /
 * AlphaBlend)
 */

#include "cui_win32_text.h"
#include <string.h>

#define CUI_WND_CLASS_MAIN "CuiMainWindowClass"
#define CUI_WND_CLASS_IMAGE "CuiImageControlClass"

static HINSTANCE s_hinst = NULL;
static bool s_classes_registered = false;
static bool s_quit_requested = false;

static void
apply_font_to_children (cui_window *win)
{
  size_t i;
  HFONT font;
  if (!win || !win->_priv.native_font)
    {
      return;
    }
  font = (HFONT)win->_priv.native_font;
  for (i = 0; i < g_cui.widget_count; ++i)
    {
      cui_widget_header *w = g_cui.widgets[i];
      if (w && w->_priv.created && w->_priv.native_handle
          && w->_priv.owner_window == win && w->_priv.kind != CUI_WIDGET_IMAGE)
        {
          cui_win32_send_message ((HWND)w->_priv.native_handle, WM_SETFONT,
                                  (WPARAM)font, (LPARAM)TRUE);
        }
    }
}

static void
show_context_menu_at_client (cui_window *win, HWND source_hwnd, int x, int y)
{
  POINT pt;
  HMENU hpopup;
  HWND main_hwnd;

  if (!win || !win->_priv.context_menu
      || !win->_priv.context_menu->_priv.native_handle)
    {
      return;
    }
  main_hwnd = (HWND)win->_priv.native_handle;
  hpopup = (HMENU)win->_priv.context_menu->_priv.native_handle;

  pt.x = x;
  pt.y = y;
  ClientToScreen (source_hwnd, &pt);
  TrackPopupMenu (hpopup, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON, pt.x,
                  pt.y, 0, main_hwnd, NULL);
}

/* =========================================================================
 * Custom Image Child Window Procedure (Identical DIB Rendering NT3.1..Win11)
 * ========================================================================= */

static void
destroy_image_bitmap (cui_image *img)
{
  if (img && img->_priv.native_bitmap)
    {
      DeleteObject ((HBITMAP)img->_priv.native_bitmap);
      img->_priv.native_bitmap = NULL;
      cui_handle_track_dec ();
    }
}

static cui_result
rebuild_image_bitmap (cui_image *img)
{
  HDC hdc;
  BITMAPINFO bmi;
  HBITMAP hbm;

  destroy_image_bitmap (img);
  if (!img || !img->_priv.bgr24_bottom_up || img->_priv.width == 0
      || img->_priv.height == 0)
    {
      return CUI_OK;
    }

  memset (&bmi, 0, sizeof (bmi));
  bmi.bmiHeader.biSize = sizeof (BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = (LONG)img->_priv.width;
  bmi.bmiHeader.biHeight = (LONG)img->_priv.height; /* Positive = bottom-up */
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 24;
  bmi.bmiHeader.biCompression = BI_RGB;

  hdc = GetDC ((HWND)img->base._priv.native_handle);
  if (!hdc)
    {
      return CUI_ERR_PLATFORM;
    }
  hbm = CreateDIBitmap (hdc, &bmi.bmiHeader, CBM_INIT,
                        img->_priv.bgr24_bottom_up, &bmi, DIB_RGB_COLORS);
  ReleaseDC ((HWND)img->base._priv.native_handle, hdc);

  if (!hbm)
    {
      return CUI_ERR_PLATFORM;
    }
  img->_priv.native_bitmap = (void *)hbm;
  cui_handle_track_inc ();
  return CUI_OK;
}

static LRESULT CALLBACK
cui_image_wnd_proc (HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
  cui_image *img = (cui_image *)cui_win32_get_user_ptr (hwnd);

  switch (msg)
    {
    case WM_PAINT:
      {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint (hwnd, &ps);
        RECT rc;
        GetClientRect (hwnd, &rc);

        if (img)
          {
            HBRUSH bg_brush = CreateSolidBrush (
                RGB (img->background.r, img->background.g, img->background.b));
            if (bg_brush)
              {
                FillRect (hdc, &rc, bg_brush);
                DeleteObject (bg_brush);
              }

            if (img->_priv.native_bitmap && img->_priv.width > 0
                && img->_priv.height > 0)
              {
                HDC mem_dc = CreateCompatibleDC (hdc);
                if (mem_dc)
                  {
                    HGDIOBJ old_obj = SelectObject (
                        mem_dc, (HBITMAP)img->_priv.native_bitmap);
                    BitBlt (hdc, 0, 0, (int)img->_priv.width,
                            (int)img->_priv.height, mem_dc, 0, 0, SRCCOPY);
                    SelectObject (mem_dc, old_obj);
                    DeleteDC (mem_dc);
                  }
              }
            else if (img->_priv.bgr24_bottom_up && img->_priv.width > 0
                     && img->_priv.height > 0)
              {
                BITMAPINFO bmi;
                memset (&bmi, 0, sizeof (bmi));
                bmi.bmiHeader.biSize = sizeof (BITMAPINFOHEADER);
                bmi.bmiHeader.biWidth = (LONG)img->_priv.width;
                bmi.bmiHeader.biHeight = (LONG)img->_priv.height;
                bmi.bmiHeader.biPlanes = 1;
                bmi.bmiHeader.biBitCount = 24;
                bmi.bmiHeader.biCompression = BI_RGB;
                SetDIBitsToDevice (
                    hdc, 0, 0, img->_priv.width, img->_priv.height, 0, 0, 0,
                    img->_priv.height, img->_priv.bgr24_bottom_up, &bmi,
                    DIB_RGB_COLORS);
              }
          }
        EndPaint (hwnd, &ps);
        return 0;
      }
    case WM_RBUTTONUP:
      {
        if (img && img->base._priv.owner_window)
          {
            int x = (int)(short)LOWORD (lp);
            int y = (int)(short)HIWORD (lp);
            show_context_menu_at_client (
                (cui_window *)img->base._priv.owner_window, hwnd, x, y);
            return 0;
          }
        break;
      }
    default:
      break;
    }
  return cui_win32_def_window_proc (hwnd, msg, wp, lp);
}

/* =========================================================================
 * Main Window Procedure
 * ========================================================================= */

static LRESULT CALLBACK
cui_main_wnd_proc (HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
  cui_window *win = (cui_window *)cui_win32_get_user_ptr (hwnd);

  switch (msg)
    {
    case WM_CREATE:
      {
        CREATESTRUCT *cs = (CREATESTRUCT *)lp;
        if (cs && cs->lpCreateParams)
          {
            cui_win32_set_user_ptr (hwnd, cs->lpCreateParams);
          }
        return 0;
      }
    case WM_SIZE:
      {
        if (win)
          {
            int32_t w = (int32_t)LOWORD (lp);
            int32_t h = (int32_t)HIWORD (lp);
            cui_core_dispatch_window_resize (win, w, h);
          }
        return 0;
      }
    case WM_COMMAND:
      {
        uint32_t id = (uint32_t)LOWORD (wp);
        uint32_t code = (uint32_t)HIWORD (wp);
        HWND ctrl_hwnd = (HWND)lp;

        if (ctrl_hwnd == NULL)
          {
            /* Menu item or context menu command */
            cui_core_dispatch_menu_command (id);
            return 0;
          }
        else
          {
            cui_widget_header *w = cui_core_find_widget_by_id (id);
            if (w)
              {
                if (w->_priv.kind == CUI_WIDGET_BUTTON && code == BN_CLICKED)
                  {
                    cui_core_dispatch_button_click ((cui_button *)w);
                    return 0;
                  }
                if (w->_priv.kind == CUI_WIDGET_TEXT_AREA && code == EN_CHANGE)
                  {
                    char *raw_utf8 = NULL;
                    if (cui_win32_get_window_text_utf8 (ctrl_hwnd, &raw_utf8)
                        == CUI_OK)
                      {
                        cui_core_dispatch_text_area_changed (
                            (cui_text_area *)w, raw_utf8);
                        cui_free (raw_utf8);
                      }
                    return 0;
                  }
              }
          }
        break;
      }
    case WM_RBUTTONUP:
      {
        if (win)
          {
            int x = (int)(short)LOWORD (lp);
            int y = (int)(short)HIWORD (lp);
            show_context_menu_at_client (win, hwnd, x, y);
            return 0;
          }
        break;
      }
    case WM_CLOSE:
      {
        if (win)
          {
            cui_core_dispatch_window_close (win);
          }
        s_quit_requested = true;
        PostQuitMessage (0);
        return 0;
      }
    default:
      break;
    }
  return cui_win32_def_window_proc (hwnd, msg, wp, lp);
}

/* =========================================================================
 * Backend Implementation Functions
 * ========================================================================= */

static cui_result
win32_init (void)
{
  s_hinst = GetModuleHandleA (NULL);
  s_quit_requested = false;

  if (!s_classes_registered)
    {
      if (!cui_win32_register_class (s_hinst, CUI_WND_CLASS_MAIN,
                                     cui_main_wnd_proc,
                                     (HBRUSH)(COLOR_BTNFACE + 1)))
        {
          return CUI_ERR_PLATFORM;
        }
      if (!cui_win32_register_class (s_hinst, CUI_WND_CLASS_IMAGE,
                                     cui_image_wnd_proc, NULL))
        {
          cui_win32_unregister_class (s_hinst, CUI_WND_CLASS_MAIN);
          return CUI_ERR_PLATFORM;
        }
      s_classes_registered = true;
    }
  return CUI_OK;
}

static void
win32_shutdown (void)
{
  if (s_classes_registered)
    {
      cui_win32_unregister_class (s_hinst, CUI_WND_CLASS_IMAGE);
      cui_win32_unregister_class (s_hinst, CUI_WND_CLASS_MAIN);
      s_classes_registered = false;
    }
  s_hinst = NULL;
  s_quit_requested = false;
}

static cui_result
win32_window_create (cui_window *win)
{
  RECT rc;
  int32_t client_w = cui_scale_units (win->width);
  int32_t client_h = cui_scale_units (win->height);
  DWORD style = WS_OVERLAPPEDWINDOW;
  HWND hwnd;
  HFONT font;

  rc.left = 0;
  rc.top = 0;
  rc.right = client_w > 0 ? client_w : 320;
  rc.bottom = client_h > 0 ? client_h : 240;
  AdjustWindowRect (&rc, style, win->_priv.menu_bar != NULL ? TRUE : FALSE);

  hwnd = cui_win32_create_window (
      0, CUI_WND_CLASS_MAIN,
      win->_priv.title_copy ? win->_priv.title_copy : "", style, CW_USEDEFAULT,
      CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, NULL, NULL,
      s_hinst, win);
  if (!hwnd)
    {
      return CUI_ERR_PLATFORM;
    }
  cui_handle_track_inc ();

  win->_priv.native_handle = (void *)hwnd;
  GetClientRect (hwnd, &rc);
  win->_priv.client_rect.x = 0;
  win->_priv.client_rect.y = 0;
  win->_priv.client_rect.width = rc.right - rc.left;
  win->_priv.client_rect.height = rc.bottom - rc.top;

  font = cui_win32_create_ui_font (g_cui.scale);
  if (font)
    {
      win->_priv.native_font = (void *)font;
      cui_handle_track_inc ();
    }

  ShowWindow (hwnd, SW_SHOW);
  UpdateWindow (hwnd);
  return CUI_OK;
}

static void
win32_window_destroy (cui_window *win)
{
  size_t i;
  if (!win)
    {
      return;
    }

  /* Cleanly destroy tracked child controls owned by this window first */
  for (i = 0; i < g_cui.widget_count; ++i)
    {
      cui_widget_header *w = g_cui.widgets[i];
      if (w && w->_priv.owner_window == win && w->_priv.created)
        {
          if (w->_priv.kind == CUI_WIDGET_IMAGE)
            {
              destroy_image_bitmap ((cui_image *)w);
            }
          if (w->_priv.native_handle)
            {
              DestroyWindow ((HWND)w->_priv.native_handle);
              w->_priv.native_handle = NULL;
              cui_handle_track_dec ();
            }
          w->_priv.created = false;
        }
    }

  /* Detach menu bar before destroying window so menu cleanup is deterministic
   */
  if (win->_priv.native_handle)
    {
      if (win->_priv.menu_bar && win->_priv.menu_bar->_priv.native_handle)
        {
          SetMenu ((HWND)win->_priv.native_handle, NULL);
        }
      DestroyWindow ((HWND)win->_priv.native_handle);
      win->_priv.native_handle = NULL;
      cui_handle_track_dec ();
    }

  if (win->_priv.native_font)
    {
      DeleteObject ((HFONT)win->_priv.native_font);
      win->_priv.native_font = NULL;
      cui_handle_track_dec ();
    }
}

static cui_result
win32_window_set_title (cui_window *win, const char *utf8_title)
{
  if (!win || !win->_priv.native_handle)
    {
      return CUI_ERR_INVALID_ARG;
    }
  return cui_win32_set_window_text ((HWND)win->_priv.native_handle, utf8_title)
             ? CUI_OK
             : CUI_ERR_PLATFORM;
}

static cui_result
win32_window_apply_scale (cui_window *win, float scale)
{
  HFONT new_font;
  if (!win || !win->_priv.native_handle)
    {
      return CUI_OK;
    }
  new_font = cui_win32_create_ui_font (scale);
  if (!new_font)
    {
      return CUI_ERR_PLATFORM;
    }
  if (win->_priv.native_font)
    {
      DeleteObject ((HFONT)win->_priv.native_font);
      cui_handle_track_dec ();
    }
  win->_priv.native_font = (void *)new_font;
  cui_handle_track_inc ();
  apply_font_to_children (win);
  return CUI_OK;
}

static cui_result
win32_window_set_menu_bar (cui_window *win, cui_menu *menu_bar)
{
  if (!win || !win->_priv.native_handle || !menu_bar
      || !menu_bar->_priv.native_handle)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (!SetMenu ((HWND)win->_priv.native_handle,
                (HMENU)menu_bar->_priv.native_handle))
    {
      return CUI_ERR_PLATFORM;
    }
  DrawMenuBar ((HWND)win->_priv.native_handle);
  {
    RECT rc;
    GetClientRect ((HWND)win->_priv.native_handle, &rc);
    cui_core_dispatch_window_resize (win, rc.right - rc.left,
                                     rc.bottom - rc.top);
  }
  return CUI_OK;
}

static cui_result
win32_run_loop (cui_window *win)
{
  MSG msg;
  (void)win;
  s_quit_requested = false;
  while (!s_quit_requested && cui_win32_get_message (&msg, NULL) > 0)
    {
      TranslateMessage (&msg);
      cui_win32_dispatch_message (&msg);
    }
  return CUI_OK;
}

static void
win32_quit_loop (void)
{
  s_quit_requested = true;
  PostQuitMessage (0);
}

static cui_result
win32_poll_events (cui_window *win)
{
  MSG msg;
  (void)win;
  while (cui_win32_peek_message (&msg, NULL))
    {
      if (msg.message == WM_QUIT)
        {
          s_quit_requested = true;
          break;
        }
      TranslateMessage (&msg);
      cui_win32_dispatch_message (&msg);
    }
  return CUI_OK;
}

static cui_result
win32_widget_create (cui_window *win, cui_widget_header *widget)
{
  HWND parent = (HWND)win->_priv.native_handle;
  HWND hwnd = NULL;
  HMENU id_menu = (HMENU)(uintptr_t)widget->_priv.control_id;

  switch (widget->_priv.kind)
    {
    case CUI_WIDGET_LABEL:
      {
        cui_label *lbl = (cui_label *)widget;
        DWORD style = WS_CHILD | WS_VISIBLE;
        const char *txt = cui_label_get_text (lbl);
        if (!lbl->_priv.text_copy)
          {
            cui_result r = cui_utf8_copy_bounded (
                txt, CUI_SHORT_TEXT_MAX_BYTES, &lbl->_priv.text_copy, NULL);
            if (r != CUI_OK)
              {
                return r;
              }
            lbl->text = lbl->_priv.text_copy;
          }
        if (lbl->align == CUI_ALIGN_CENTER)
          {
            style |= SS_CENTER;
          }
        else if (lbl->align == CUI_ALIGN_RIGHT)
          {
            style |= SS_RIGHT;
          }
        else
          {
            style |= SS_LEFT;
          }
        hwnd = cui_win32_create_window (0, "STATIC", lbl->_priv.text_copy,
                                        style, 0, 0, 10, 10, parent, id_menu,
                                        s_hinst, NULL);
        break;
      }
    case CUI_WIDGET_BUTTON:
      {
        cui_button *btn = (cui_button *)widget;
        DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON;
        const char *txt = cui_button_get_text (btn);
        if (!btn->_priv.text_copy)
          {
            cui_result r = cui_utf8_copy_bounded (
                txt, CUI_SHORT_TEXT_MAX_BYTES, &btn->_priv.text_copy, NULL);
            if (r != CUI_OK)
              {
                return r;
              }
            btn->text = btn->_priv.text_copy;
          }
        hwnd = cui_win32_create_window (0, "BUTTON", btn->_priv.text_copy,
                                        style, 0, 0, 10, 10, parent, id_menu,
                                        s_hinst, NULL);
        break;
      }
    case CUI_WIDGET_TEXT_AREA:
      {
        cui_text_area *ta = (cui_text_area *)widget;
        DWORD style = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL
                      | WS_TABSTOP | ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL
                      | ES_WANTRETURN;
        char *crlf = NULL;
        const char *txt = cui_text_area_get_text (ta);
        if (!ta->_priv.text_copy)
          {
            cui_result r = cui_utf8_normalize_lf (txt, CUI_TEXT_AREA_MAX_BYTES,
                                                  &ta->_priv.text_copy,
                                                  &ta->_priv.text_len);
            if (r != CUI_OK)
              {
                return r;
              }
            ta->initial_text = ta->_priv.text_copy;
          }
        if (ta->read_only)
          {
            style |= ES_READONLY;
          }
        if (cui_utf8_to_crlf (ta->_priv.text_copy, &crlf, NULL) != CUI_OK)
          {
            return CUI_ERR_OUT_OF_MEMORY;
          }
        hwnd = cui_win32_create_window (0, "EDIT", crlf, style, 0, 0, 10, 10,
                                        parent, id_menu, s_hinst, NULL);
        cui_free (crlf);
        if (hwnd)
          {
            /* Enforce the 32,767 contract consistently across NT 3.1..Win11 */
            cui_win32_send_message (hwnd, EM_LIMITTEXT,
                                    (WPARAM)CUI_TEXT_AREA_MAX_BYTES, 0);
          }
        break;
      }
    case CUI_WIDGET_IMAGE:
      {
        cui_image *img = (cui_image *)widget;
        hwnd = cui_win32_create_window (0, CUI_WND_CLASS_IMAGE, "",
                                        WS_CHILD | WS_VISIBLE, 0, 0, 10, 10,
                                        parent, id_menu, s_hinst, NULL);
        if (hwnd)
          {
            cui_win32_set_user_ptr (hwnd, img);
            widget->_priv.native_handle = (void *)hwnd;
            cui_handle_track_inc ();
            (void)rebuild_image_bitmap (img);
            return CUI_OK;
          }
        break;
      }
    default:
      return CUI_ERR_INVALID_ARG;
    }

  if (!hwnd)
    {
      return CUI_ERR_PLATFORM;
    }
  widget->_priv.native_handle = (void *)hwnd;
  cui_handle_track_inc ();

  if (win->_priv.native_font)
    {
      cui_win32_send_message (hwnd, WM_SETFONT, (WPARAM)win->_priv.native_font,
                              (LPARAM)FALSE);
    }
  if (!widget->_priv.enabled)
    {
      EnableWindow (hwnd, FALSE);
    }
  return CUI_OK;
}

static void
win32_widget_destroy (cui_widget_header *widget)
{
  if (!widget)
    {
      return;
    }
  if (widget->_priv.kind == CUI_WIDGET_IMAGE)
    {
      destroy_image_bitmap ((cui_image *)widget);
    }
  if (widget->_priv.native_handle)
    {
      DestroyWindow ((HWND)widget->_priv.native_handle);
      widget->_priv.native_handle = NULL;
      cui_handle_track_dec ();
    }
}

static cui_result
win32_widget_set_rect (cui_widget_header *widget, cui_rect rect)
{
  if (!widget || !widget->_priv.native_handle)
    {
      return CUI_OK;
    }
  MoveWindow ((HWND)widget->_priv.native_handle, rect.x, rect.y,
              rect.width > 0 ? rect.width : 0,
              rect.height > 0 ? rect.height : 0, TRUE);
  return CUI_OK;
}

static cui_result
win32_widget_set_enabled (cui_widget_header *widget, bool enabled)
{
  if (!widget || !widget->_priv.native_handle)
    {
      return CUI_OK;
    }
  EnableWindow ((HWND)widget->_priv.native_handle, enabled ? TRUE : FALSE);
  return CUI_OK;
}

static cui_result
win32_label_set_text (cui_label *label, const char *utf8_text)
{
  if (!label || !label->base._priv.native_handle)
    {
      return CUI_OK;
    }
  return cui_win32_set_window_text ((HWND)label->base._priv.native_handle,
                                    utf8_text)
             ? CUI_OK
             : CUI_ERR_PLATFORM;
}

static cui_result
win32_button_set_text (cui_button *button, const char *utf8_text)
{
  if (!button || !button->base._priv.native_handle)
    {
      return CUI_OK;
    }
  return cui_win32_set_window_text ((HWND)button->base._priv.native_handle,
                                    utf8_text)
             ? CUI_OK
             : CUI_ERR_PLATFORM;
}

static cui_result
win32_text_area_set_text (cui_text_area *ta, const char *utf8_text)
{
  char *crlf = NULL;
  BOOL ok;
  if (!ta || !ta->base._priv.native_handle)
    {
      return CUI_OK;
    }
  if (cui_utf8_to_crlf (utf8_text, &crlf, NULL) != CUI_OK)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }
  ok = cui_win32_set_window_text ((HWND)ta->base._priv.native_handle, crlf);
  cui_free (crlf);
  return ok ? CUI_OK : CUI_ERR_PLATFORM;
}

static cui_result
win32_text_area_set_read_only (cui_text_area *ta, bool read_only)
{
  if (!ta || !ta->base._priv.native_handle)
    {
      return CUI_OK;
    }
  cui_win32_send_message ((HWND)ta->base._priv.native_handle, EM_SETREADONLY,
                          (WPARAM)(read_only ? TRUE : FALSE), 0);
  return CUI_OK;
}

static cui_result
win32_image_refresh (cui_image *image)
{
  cui_result res;
  if (!image || !image->base._priv.native_handle)
    {
      return CUI_OK;
    }
  res = rebuild_image_bitmap (image);
  if (res == CUI_OK)
    {
      InvalidateRect ((HWND)image->base._priv.native_handle, NULL, TRUE);
    }
  return res;
}

static cui_result
win32_menu_create (cui_menu *menu, bool is_popup)
{
  HMENU hmenu;
  size_t i;

  if (!menu)
    {
      return CUI_ERR_INVALID_ARG;
    }
  hmenu = is_popup ? CreatePopupMenu () : CreateMenu ();
  if (!hmenu)
    {
      return CUI_ERR_PLATFORM;
    }
  cui_handle_track_inc ();

  for (i = 0; i < menu->_priv.item_count; ++i)
    {
      cui_menu_item *it = menu->_priv.items[i];
      UINT flags = MF_STRING;
      UINT_PTR id_or_sub = (UINT_PTR)it->_priv.command_id;

      if (it->kind == CUI_MENU_ITEM_SEPARATOR)
        {
          cui_win32_append_menu (hmenu, MF_SEPARATOR, 0, NULL);
          continue;
        }
      if (!it->enabled)
        {
          flags |= MF_GRAYED;
        }
      if (it->kind == CUI_MENU_ITEM_CHECKABLE && it->checked)
        {
          flags |= MF_CHECKED;
        }
      if (it->kind == CUI_MENU_ITEM_SUBMENU)
        {
          flags |= MF_POPUP;
          id_or_sub = (UINT_PTR)(HMENU)it->submenu->_priv.native_handle;
        }
      if (!cui_win32_append_menu (hmenu, flags, id_or_sub,
                                  it->_priv.text_copy ? it->_priv.text_copy
                                                      : ""))
        {
          DestroyMenu (hmenu);
          cui_handle_track_dec ();
          return CUI_ERR_PLATFORM;
        }
    }

  menu->_priv.native_handle = (void *)hmenu;
  return CUI_OK;
}

static void
win32_menu_destroy (cui_menu *menu)
{
  if (!menu || !menu->_priv.native_handle)
    {
      return;
    }
  /*
   * Note: Win32 DestroyMenu recursively frees attached submenus. To keep
   * handle tracking exact, submenus that are owned by a parent menu have
   * their native_handle cleared when their parent is destroyed, or only
   * top-level menus call DestroyMenu.
   */
  {
    size_t i;
    for (i = 0; i < menu->_priv.item_count; ++i)
      {
        cui_menu_item *it = menu->_priv.items[i];
        if (it && it->kind == CUI_MENU_ITEM_SUBMENU && it->submenu
            && it->submenu->_priv.native_handle)
          {
            it->submenu->_priv.native_handle = NULL;
            it->submenu->_priv.created = false;
            cui_handle_track_dec ();
          }
      }
  }
  DestroyMenu ((HMENU)menu->_priv.native_handle);
  menu->_priv.native_handle = NULL;
  cui_handle_track_dec ();
}

static cui_result
win32_menu_sync_item (cui_menu_item *item)
{
  HMENU hmenu;
  if (!item || !item->_priv.parent_menu
      || !item->_priv.parent_menu->_priv.native_handle)
    {
      return CUI_OK;
    }
  hmenu = (HMENU)item->_priv.parent_menu->_priv.native_handle;
  if (item->kind == CUI_MENU_ITEM_CHECKABLE)
    {
      CheckMenuItem (hmenu, item->_priv.command_id,
                     MF_BYCOMMAND
                         | (item->checked ? MF_CHECKED : MF_UNCHECKED));
    }
  EnableMenuItem (hmenu, item->_priv.command_id,
                  MF_BYCOMMAND | (item->enabled ? MF_ENABLED : MF_GRAYED));
  return CUI_OK;
}

static const cui_platform_backend s_win32_backend
    = { "win32",
#if CUI_WIN32_ANSI_MODE
        CUI_CAP_ANSI_ONLY | CUI_CAP_CONTEXT_MENU,
#else
        CUI_CAP_UNICODE_NATIVE | CUI_CAP_CONTEXT_MENU | CUI_CAP_32BIT_COORDS,
#endif
        win32_init,
        win32_shutdown,
        win32_window_create,
        win32_window_destroy,
        win32_window_set_title,
        win32_window_apply_scale,
        win32_window_set_menu_bar,
        win32_run_loop,
        win32_quit_loop,
        win32_poll_events,
        win32_widget_create,
        win32_widget_destroy,
        win32_widget_set_rect,
        win32_widget_set_enabled,
        win32_label_set_text,
        win32_button_set_text,
        win32_text_area_set_text,
        win32_text_area_set_read_only,
        win32_image_refresh,
        win32_menu_create,
        win32_menu_destroy,
        win32_menu_sync_item };

const cui_platform_backend *
cui_get_platform_backend (void)
{
  return &s_win32_backend;
}
