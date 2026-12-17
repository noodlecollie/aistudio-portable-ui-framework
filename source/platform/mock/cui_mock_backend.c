/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - In-memory mock platform backend for host-side API/contract/leak tests.
 *
 * Allows testing the entire developer-facing API layer, layout engine, UTF-8
 * codecs, image decoders, callbacks, and zero-leak guarantees on Linux hosts
 * without requiring Win32.
 */

#include "cui_internal.h"
#include <string.h>

static uintptr_t s_next_handle = 1;

static void *
mock_alloc_handle (void)
{
  cui_handle_track_inc ();
  return (void *)(s_next_handle++);
}

static void
mock_free_handle (void **h)
{
  if (h && *h)
    {
      *h = NULL;
      cui_handle_track_dec ();
    }
}

static cui_result
mock_init (void)
{
  s_next_handle = 1;
  return CUI_OK;
}

static void
mock_shutdown (void)
{
}

static cui_result
mock_window_create (cui_window *win)
{
  win->_priv.native_handle = mock_alloc_handle ();
  win->_priv.native_font = mock_alloc_handle ();
  win->_priv.client_rect.x = 0;
  win->_priv.client_rect.y = 0;
  win->_priv.client_rect.width = cui_scale_units (win->width);
  win->_priv.client_rect.height = cui_scale_units (win->height);
  return CUI_OK;
}

static void
mock_window_destroy (cui_window *win)
{
  size_t i;
  for (i = 0; i < g_cui.widget_count; ++i)
    {
      cui_widget_header *w = g_cui.widgets[i];
      if (w && w->_priv.owner_window == win && w->_priv.created)
        {
          if (w->_priv.kind == CUI_WIDGET_IMAGE)
            {
              mock_free_handle (&((cui_image *)w)->_priv.native_bitmap);
            }
          mock_free_handle (&w->_priv.native_handle);
          w->_priv.created = false;
        }
    }
  mock_free_handle (&win->_priv.native_handle);
  mock_free_handle (&win->_priv.native_font);
}

static cui_result
mock_window_set_title (cui_window *win, const char *utf8_title)
{
  (void)win;
  (void)utf8_title;
  return CUI_OK;
}

static cui_result
mock_window_apply_scale (cui_window *win, float scale)
{
  (void)scale;
  mock_free_handle (&win->_priv.native_font);
  win->_priv.native_font = mock_alloc_handle ();
  return CUI_OK;
}

static cui_result
mock_window_set_menu_bar (cui_window *win, cui_menu *menu_bar)
{
  (void)win;
  (void)menu_bar;
  return CUI_OK;
}

static cui_result
mock_run_loop (cui_window *win)
{
  (void)win;
  return CUI_OK;
}

static void
mock_quit_loop (void)
{
}

static cui_result
mock_poll_events (cui_window *win)
{
  (void)win;
  return CUI_OK;
}

static cui_result
mock_widget_create (cui_window *win, cui_widget_header *widget)
{
  (void)win;
  widget->_priv.native_handle = mock_alloc_handle ();
  if (widget->_priv.kind == CUI_WIDGET_LABEL)
    {
      cui_label *lbl = (cui_label *)widget;
      if (!lbl->_priv.text_copy)
        {
          cui_result r = cui_utf8_copy_bounded (cui_label_get_text (lbl),
                                                CUI_SHORT_TEXT_MAX_BYTES,
                                                &lbl->_priv.text_copy, NULL);
          if (r != CUI_OK)
            return r;
          lbl->text = lbl->_priv.text_copy;
        }
    }
  else if (widget->_priv.kind == CUI_WIDGET_BUTTON)
    {
      cui_button *btn = (cui_button *)widget;
      if (!btn->_priv.text_copy)
        {
          cui_result r = cui_utf8_copy_bounded (cui_button_get_text (btn),
                                                CUI_SHORT_TEXT_MAX_BYTES,
                                                &btn->_priv.text_copy, NULL);
          if (r != CUI_OK)
            return r;
          btn->text = btn->_priv.text_copy;
        }
    }
  else if (widget->_priv.kind == CUI_WIDGET_TEXT_AREA)
    {
      cui_text_area *ta = (cui_text_area *)widget;
      if (!ta->_priv.text_copy)
        {
          cui_result r = cui_utf8_normalize_lf (
              cui_text_area_get_text (ta), CUI_TEXT_AREA_MAX_BYTES,
              &ta->_priv.text_copy, &ta->_priv.text_len);
          if (r != CUI_OK)
            return r;
          ta->initial_text = ta->_priv.text_copy;
        }
    }
  else if (widget->_priv.kind == CUI_WIDGET_IMAGE)
    {
      cui_image *img = (cui_image *)widget;
      if (img->_priv.bgr24_bottom_up)
        {
          img->_priv.native_bitmap = mock_alloc_handle ();
        }
    }
  return CUI_OK;
}

static void
mock_widget_destroy (cui_widget_header *widget)
{
  if (widget->_priv.kind == CUI_WIDGET_IMAGE)
    {
      mock_free_handle (&((cui_image *)widget)->_priv.native_bitmap);
    }
  mock_free_handle (&widget->_priv.native_handle);
}

static cui_result
mock_widget_set_rect (cui_widget_header *widget, cui_rect rect)
{
  widget->_priv.last_rect = rect;
  return CUI_OK;
}

static cui_result
mock_widget_set_enabled (cui_widget_header *widget, bool enabled)
{
  widget->_priv.enabled = enabled;
  return CUI_OK;
}

static cui_result
mock_label_set_text (cui_label *label, const char *utf8_text)
{
  (void)label;
  (void)utf8_text;
  return CUI_OK;
}

static cui_result
mock_button_set_text (cui_button *button, const char *utf8_text)
{
  (void)button;
  (void)utf8_text;
  return CUI_OK;
}

static cui_result
mock_text_area_set_text (cui_text_area *ta, const char *utf8_text)
{
  (void)ta;
  (void)utf8_text;
  return CUI_OK;
}

static cui_result
mock_text_area_set_read_only (cui_text_area *ta, bool read_only)
{
  (void)ta;
  (void)read_only;
  return CUI_OK;
}

static cui_result
mock_image_refresh (cui_image *image)
{
  mock_free_handle (&image->_priv.native_bitmap);
  if (image->_priv.bgr24_bottom_up)
    {
      image->_priv.native_bitmap = mock_alloc_handle ();
    }
  return CUI_OK;
}

static cui_result
mock_menu_create (cui_menu *menu, bool is_popup)
{
  (void)is_popup;
  menu->_priv.native_handle = mock_alloc_handle ();
  return CUI_OK;
}

static void
mock_menu_destroy (cui_menu *menu)
{
  mock_free_handle (&menu->_priv.native_handle);
}

static cui_result
mock_menu_sync_item (cui_menu_item *item)
{
  (void)item;
  return CUI_OK;
}

static const cui_platform_backend s_mock_backend
    = { "mock",
        CUI_CAP_UNICODE_NATIVE | CUI_CAP_CONTEXT_MENU | CUI_CAP_32BIT_COORDS,
        mock_init,
        mock_shutdown,
        mock_window_create,
        mock_window_destroy,
        mock_window_set_title,
        mock_window_apply_scale,
        mock_window_set_menu_bar,
        mock_run_loop,
        mock_quit_loop,
        mock_poll_events,
        mock_widget_create,
        mock_widget_destroy,
        mock_widget_set_rect,
        mock_widget_set_enabled,
        mock_label_set_text,
        mock_button_set_text,
        mock_text_area_set_text,
        mock_text_area_set_read_only,
        mock_image_refresh,
        mock_menu_create,
        mock_menu_destroy,
        mock_menu_sync_item };

const cui_platform_backend *
cui_get_platform_backend (void)
{
  return &s_mock_backend;
}
