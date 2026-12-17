/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Platform-agnostic API implementation, contracts, and event routing.
 */

#include "cui_internal.h"
#include <stdio.h>
#include <string.h>

cui_global_state g_cui;

cui_version
cui_get_version (void)
{
  cui_version v;
  v.major = CUI_VERSION_MAJOR;
  v.minor = CUI_VERSION_MINOR;
  v.patch = CUI_VERSION_PATCH;
  return v;
}

cui_result
cui_init (void)
{
  cui_result res;

  if (g_cui.initialized)
    {
      return CUI_ERR_ALREADY_INITIALIZED;
    }
  memset (&g_cui, 0, sizeof (g_cui));
  cui_alloc_reset_for_init ();

  g_cui.scale = 1.0f;
  g_cui.next_control_id = 1000u;
  g_cui.next_command_id = 10000u;
  g_cui.backend = cui_get_platform_backend ();
  if (!g_cui.backend || !g_cui.backend->init)
    {
      return CUI_ERR_PLATFORM;
    }

  res = g_cui.backend->init ();
  if (res != CUI_OK)
    {
      g_cui.backend = NULL;
      return res;
    }

  g_cui.initialized = true;
  return CUI_OK;
}

void
cui_layout_free_widget_buffers (cui_widget_header *widget)
{
  if (!widget)
    {
      return;
    }
  switch (widget->_priv.kind)
    {
    case CUI_WIDGET_LABEL:
      {
        cui_label *lbl = (cui_label *)widget;
        cui_free (lbl->_priv.text_copy);
        lbl->_priv.text_copy = NULL;
        break;
      }
    case CUI_WIDGET_BUTTON:
      {
        cui_button *btn = (cui_button *)widget;
        cui_free (btn->_priv.text_copy);
        btn->_priv.text_copy = NULL;
        break;
      }
    case CUI_WIDGET_TEXT_AREA:
      {
        cui_text_area *ta = (cui_text_area *)widget;
        cui_free (ta->_priv.text_copy);
        ta->_priv.text_copy = NULL;
        ta->_priv.text_len = 0;
        break;
      }
    case CUI_WIDGET_IMAGE:
      {
        cui_image *img = (cui_image *)widget;
        cui_free (img->_priv.bgr24_bottom_up);
        img->_priv.bgr24_bottom_up = NULL;
        img->_priv.width = 0;
        img->_priv.height = 0;
        img->_priv.stride_bytes = 0;
        break;
      }
    default:
      break;
    }
}

void
cui_shutdown (void)
{
  size_t i;

  if (!g_cui.initialized)
    {
      return;
    }

  if (g_cui.active_window)
    {
      cui_window_destroy (g_cui.active_window);
    }

  /* Destroy any remaining tracked widgets and buffers */
  for (i = 0; i < g_cui.widget_count; ++i)
    {
      cui_widget_header *w = g_cui.widgets[i];
      if (!w)
        {
          continue;
        }
      if (w->_priv.created && g_cui.backend && g_cui.backend->widget_destroy)
        {
          g_cui.backend->widget_destroy (w);
          w->_priv.created = false;
        }
      cui_layout_free_widget_buffers (w);
    }
  g_cui.widget_count = 0;

  /* Destroy tracked menus and menu item text copies */
  for (i = 0; i < g_cui.menu_count; ++i)
    {
      cui_menu *m = g_cui.menus[i];
      if (!m)
        {
          continue;
        }
      if (m->_priv.created && g_cui.backend && g_cui.backend->menu_destroy)
        {
          g_cui.backend->menu_destroy (m);
          m->_priv.created = false;
        }
      cui_free (m->_priv.title_copy);
      m->_priv.title_copy = NULL;
    }
  g_cui.menu_count = 0;

  for (i = 0; i < g_cui.menu_item_count; ++i)
    {
      cui_menu_item *it = g_cui.menu_items[i];
      if (it)
        {
          cui_free (it->_priv.text_copy);
          it->_priv.text_copy = NULL;
          it->_priv.attached = false;
        }
    }
  g_cui.menu_item_count = 0;

  if (g_cui.backend && g_cui.backend->shutdown)
    {
      g_cui.backend->shutdown ();
    }

  g_cui.backend = NULL;
  g_cui.initialized = false;
}

cui_result
cui_set_scale (float scale)
{
  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (scale < CUI_SCALE_MIN || scale > CUI_SCALE_MAX)
    {
      return CUI_ERR_INVALID_ARG;
    }
  g_cui.scale = scale;

  if (g_cui.active_window && g_cui.active_window->_priv.created)
    {
      cui_result res = CUI_OK;
      if (g_cui.backend->window_apply_scale)
        {
          res = g_cui.backend->window_apply_scale (g_cui.active_window, scale);
          if (res != CUI_OK)
            {
              return res;
            }
        }
      return cui_window_relayout (g_cui.active_window);
    }
  return CUI_OK;
}

float
cui_get_scale (void)
{
  return g_cui.initialized ? g_cui.scale : 1.0f;
}

int32_t
cui_scale_units (cui_unit units)
{
  float v = units * cui_get_scale ();
  if (v <= 0.0f)
    {
      return 0;
    }
  return (int32_t)(v + 0.5f);
}

cui_result
cui_run (cui_window *window)
{
  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!window || !window->_priv.created)
    {
      return CUI_ERR_INVALID_ARG;
    }
  return g_cui.backend->run_loop (window);
}

void
cui_quit (void)
{
  if (g_cui.initialized && g_cui.backend && g_cui.backend->quit_loop)
    {
      g_cui.backend->quit_loop ();
    }
}

cui_result
cui_poll_events (cui_window *window)
{
  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!window || !window->_priv.created)
    {
      return CUI_ERR_INVALID_ARG;
    }
  return g_cui.backend->poll_events (window);
}

/* =========================================================================
 * Internal Resource Registries & Dispatchers
 * ========================================================================= */

void
cui_core_register_widget (cui_widget_header *widget)
{
  size_t i;
  if (!widget)
    {
      return;
    }
  for (i = 0; i < g_cui.widget_count; ++i)
    {
      if (g_cui.widgets[i] == widget)
        {
          return;
        }
    }
  if (g_cui.widget_count < CUI_MAX_TRACKED_RESOURCES)
    {
      g_cui.widgets[g_cui.widget_count++] = widget;
    }
}

void
cui_core_unregister_widget (cui_widget_header *widget)
{
  size_t i;
  for (i = 0; i < g_cui.widget_count; ++i)
    {
      if (g_cui.widgets[i] == widget)
        {
          g_cui.widgets[i] = NULL;
          return;
        }
    }
}

void
cui_core_register_menu (cui_menu *menu)
{
  size_t i;
  if (!menu)
    {
      return;
    }
  for (i = 0; i < g_cui.menu_count; ++i)
    {
      if (g_cui.menus[i] == menu)
        {
          return;
        }
    }
  if (g_cui.menu_count < CUI_MAX_TRACKED_RESOURCES)
    {
      g_cui.menus[g_cui.menu_count++] = menu;
    }
}

void
cui_core_register_menu_item (cui_menu_item *item)
{
  size_t i;
  if (!item)
    {
      return;
    }
  for (i = 0; i < g_cui.menu_item_count; ++i)
    {
      if (g_cui.menu_items[i] == item)
        {
          return;
        }
    }
  if (g_cui.menu_item_count < CUI_MAX_TRACKED_RESOURCES)
    {
      g_cui.menu_items[g_cui.menu_item_count++] = item;
    }
}

cui_widget_header *
cui_core_find_widget_by_id (uint32_t control_id)
{
  size_t i;
  for (i = 0; i < g_cui.widget_count; ++i)
    {
      if (g_cui.widgets[i] && g_cui.widgets[i]->_priv.control_id == control_id)
        {
          return g_cui.widgets[i];
        }
    }
  return NULL;
}

cui_menu_item *
cui_core_find_menu_item_by_id (uint32_t command_id)
{
  size_t i;
  for (i = 0; i < g_cui.menu_item_count; ++i)
    {
      if (g_cui.menu_items[i]
          && g_cui.menu_items[i]->_priv.command_id == command_id)
        {
          return g_cui.menu_items[i];
        }
    }
  return NULL;
}

void
cui_core_dispatch_window_resize (cui_window *win, int32_t width,
                                 int32_t height)
{
  if (!win)
    {
      return;
    }
  win->_priv.client_rect.x = 0;
  win->_priv.client_rect.y = 0;
  win->_priv.client_rect.width = width;
  win->_priv.client_rect.height = height;
  if (win->_priv.root_layout)
    {
      (void)cui_layout_apply_tree (win->_priv.root_layout,
                                   win->_priv.client_rect, g_cui.scale);
    }
}

void
cui_core_dispatch_window_close (cui_window *win)
{
  if (!win)
    {
      return;
    }
  win->_priv.closed = true;
  if (win->on_close)
    {
      win->on_close (win, win->user_data);
    }
}

void
cui_core_dispatch_button_click (cui_button *btn)
{
  if (!btn || !btn->base._priv.enabled)
    {
      return;
    }
  if (btn->on_click)
    {
      btn->on_click (btn, btn->user_data);
    }
}

void
cui_core_dispatch_text_area_changed (cui_text_area *ta, const char *raw_utf8)
{
  char *normalized = NULL;
  size_t norm_len = 0;
  cui_result res;

  if (!ta || ta->_priv.suppress_change)
    {
      return;
    }
  res = cui_utf8_normalize_lf (raw_utf8 ? raw_utf8 : "",
                               CUI_TEXT_AREA_MAX_BYTES, &normalized,
                               &norm_len);
  if (res != CUI_OK)
    {
      /* Enforce contract cap if native control exceeded
       * CUI_TEXT_AREA_MAX_BYTES */
      size_t trunc_len = CUI_TEXT_AREA_MAX_BYTES;
      const char *src = raw_utf8 ? raw_utf8 : "";
      size_t slen = strlen (src);
      if (slen < trunc_len)
        {
          trunc_len = slen;
        }
      /* Avoid splitting a multi-byte UTF-8 sequence */
      while (trunc_len > 0 && (((uint8_t)src[trunc_len] & 0xC0u) == 0x80u))
        {
          trunc_len--;
        }
      char *tmp = cui_strdup_n (src, trunc_len);
      if (tmp)
        {
          (void)cui_utf8_normalize_lf (tmp, CUI_TEXT_AREA_MAX_BYTES,
                                       &normalized, &norm_len);
          cui_free (tmp);
        }
    }
  if (normalized)
    {
      cui_free (ta->_priv.text_copy);
      ta->_priv.text_copy = normalized;
      ta->_priv.text_len = norm_len;
    }
  if (ta->on_change)
    {
      ta->on_change (ta, ta->user_data);
    }
}

void
cui_core_dispatch_menu_command (uint32_t command_id)
{
  cui_menu_item *item = cui_core_find_menu_item_by_id (command_id);
  if (!item || !item->enabled)
    {
      return;
    }
  if (item->kind == CUI_MENU_ITEM_CHECKABLE)
    {
      item->checked = !item->checked;
      if (g_cui.backend && g_cui.backend->menu_sync_item)
        {
          (void)g_cui.backend->menu_sync_item (item);
        }
    }
  if (item->on_select)
    {
      item->on_select (item, item->user_data);
    }
}

/* =========================================================================
 * Menus Public API
 * ========================================================================= */

void
cui_menu_init (cui_menu *menu, const char *title)
{
  if (!menu)
    {
      return;
    }
  memset (menu, 0, sizeof (*menu));
  menu->title = title;
}

void
cui_menu_item_init_action (cui_menu_item *item, const char *label,
                           cui_menu_select_fn on_select, void *user_data)
{
  if (!item)
    {
      return;
    }
  memset (item, 0, sizeof (*item));
  item->label = label;
  item->kind = CUI_MENU_ITEM_ACTION;
  item->enabled = true;
  item->on_select = on_select;
  item->user_data = user_data;
}

void
cui_menu_item_init_checkable (cui_menu_item *item, const char *label,
                              bool initial_checked,
                              cui_menu_select_fn on_select, void *user_data)
{
  if (!item)
    {
      return;
    }
  memset (item, 0, sizeof (*item));
  item->label = label;
  item->kind = CUI_MENU_ITEM_CHECKABLE;
  item->checked = initial_checked;
  item->enabled = true;
  item->on_select = on_select;
  item->user_data = user_data;
}

void
cui_menu_item_init_submenu (cui_menu_item *item, const char *label,
                            cui_menu *submenu)
{
  if (!item)
    {
      return;
    }
  memset (item, 0, sizeof (*item));
  item->label = label;
  item->kind = CUI_MENU_ITEM_SUBMENU;
  item->enabled = true;
  item->submenu = submenu;
}

void
cui_menu_item_init_separator (cui_menu_item *item)
{
  if (!item)
    {
      return;
    }
  memset (item, 0, sizeof (*item));
  item->kind = CUI_MENU_ITEM_SEPARATOR;
  item->enabled = true;
}

cui_result
cui_menu_add_item (cui_menu *menu, cui_menu_item *item)
{
  char *copy = NULL;
  cui_result res;

  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!menu || !item)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (menu->_priv.item_count >= CUI_MAX_MENU_ITEMS)
    {
      return CUI_ERR_LIMIT_EXCEEDED;
    }
  if (item->kind == CUI_MENU_ITEM_SUBMENU && !item->submenu)
    {
      return CUI_ERR_INVALID_ARG;
    }

  if (item->kind != CUI_MENU_ITEM_SEPARATOR)
    {
      res = cui_utf8_copy_bounded (item->label ? item->label : "",
                                   CUI_SHORT_TEXT_MAX_BYTES, &copy, NULL);
      if (res != CUI_OK)
        {
          return res;
        }
    }

  cui_free (item->_priv.text_copy);
  item->_priv.text_copy = copy;
  if (item->_priv.command_id == 0 && item->kind != CUI_MENU_ITEM_SEPARATOR)
    {
      item->_priv.command_id = g_cui.next_command_id++;
    }
  item->_priv.parent_menu = menu;
  item->_priv.attached = true;

  menu->_priv.items[menu->_priv.item_count++] = item;
  cui_core_register_menu (menu);
  cui_core_register_menu_item (item);
  return CUI_OK;
}

cui_result
cui_menu_item_set_checked (cui_menu_item *item, bool checked)
{
  if (!item || item->kind != CUI_MENU_ITEM_CHECKABLE)
    {
      return CUI_ERR_INVALID_ARG;
    }
  item->checked = checked;
  if (item->_priv.parent_menu && item->_priv.parent_menu->_priv.created
      && g_cui.backend && g_cui.backend->menu_sync_item)
    {
      return g_cui.backend->menu_sync_item (item);
    }
  return CUI_OK;
}

bool
cui_menu_item_is_checked (const cui_menu_item *item)
{
  return item ? item->checked : false;
}

cui_result
cui_menu_item_set_enabled (cui_menu_item *item, bool enabled)
{
  if (!item)
    {
      return CUI_ERR_INVALID_ARG;
    }
  item->enabled = enabled;
  if (item->_priv.parent_menu && item->_priv.parent_menu->_priv.created
      && g_cui.backend && g_cui.backend->menu_sync_item)
    {
      return g_cui.backend->menu_sync_item (item);
    }
  return CUI_OK;
}

static cui_result
realize_menu_tree (cui_window *win, cui_menu *menu, bool is_popup)
{
  size_t i;
  cui_result res;

  if (!menu)
    {
      return CUI_OK;
    }
  cui_core_register_menu (menu);

  if (!menu->_priv.title_copy && menu->title)
    {
      res = cui_utf8_copy_bounded (menu->title, CUI_SHORT_TEXT_MAX_BYTES,
                                   &menu->_priv.title_copy, NULL);
      if (res != CUI_OK)
        {
          return res;
        }
    }

  for (i = 0; i < menu->_priv.item_count; ++i)
    {
      cui_menu_item *it = menu->_priv.items[i];
      if (it && it->kind == CUI_MENU_ITEM_SUBMENU && it->submenu)
        {
          res = realize_menu_tree (win, it->submenu, true);
          if (res != CUI_OK)
            {
              return res;
            }
        }
    }

  menu->_priv.owner_window = win;
  menu->_priv.is_popup = is_popup;
  if (!menu->_priv.created)
    {
      res = g_cui.backend->menu_create (menu, is_popup);
      if (res != CUI_OK)
        {
          return res;
        }
      menu->_priv.created = true;
    }
  return CUI_OK;
}

/* =========================================================================
 * Label Public API
 * ========================================================================= */

void
cui_label_init (cui_label *label, const char *text)
{
  if (!label)
    {
      return;
    }
  memset (label, 0, sizeof (*label));
  label->base._priv.kind = CUI_WIDGET_LABEL;
  label->base._priv.visible = true;
  label->base._priv.enabled = true;
  label->text = text;
  label->align = CUI_ALIGN_LEFT;
}

cui_result
cui_label_set_text (cui_label *label, const char *utf8_text)
{
  char *copy = NULL;
  cui_result res;

  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!label)
    {
      return CUI_ERR_INVALID_ARG;
    }
  res = cui_utf8_copy_bounded (utf8_text ? utf8_text : "",
                               CUI_SHORT_TEXT_MAX_BYTES, &copy, NULL);
  if (res != CUI_OK)
    {
      return res;
    }
  cui_core_register_widget (&label->base);
  cui_free (label->_priv.text_copy);
  label->_priv.text_copy = copy;
  label->text = copy;

  if (label->base._priv.created && g_cui.backend->label_set_text)
    {
      return g_cui.backend->label_set_text (label, copy);
    }
  return CUI_OK;
}

const char *
cui_label_get_text (const cui_label *label)
{
  if (!label)
    {
      return "";
    }
  if (label->_priv.text_copy)
    {
      return label->_priv.text_copy;
    }
  return label->text ? label->text : "";
}

/* =========================================================================
 * Button Public API
 * ========================================================================= */

void
cui_button_init (cui_button *button, const char *text,
                 cui_button_click_fn on_click, void *user_data)
{
  if (!button)
    {
      return;
    }
  memset (button, 0, sizeof (*button));
  button->base._priv.kind = CUI_WIDGET_BUTTON;
  button->base._priv.visible = true;
  button->base._priv.enabled = true;
  button->text = text;
  button->on_click = on_click;
  button->user_data = user_data;
}

cui_result
cui_button_set_text (cui_button *button, const char *utf8_text)
{
  char *copy = NULL;
  cui_result res;

  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!button)
    {
      return CUI_ERR_INVALID_ARG;
    }
  res = cui_utf8_copy_bounded (utf8_text ? utf8_text : "",
                               CUI_SHORT_TEXT_MAX_BYTES, &copy, NULL);
  if (res != CUI_OK)
    {
      return res;
    }
  cui_core_register_widget (&button->base);
  cui_free (button->_priv.text_copy);
  button->_priv.text_copy = copy;
  button->text = copy;

  if (button->base._priv.created && g_cui.backend->button_set_text)
    {
      return g_cui.backend->button_set_text (button, copy);
    }
  return CUI_OK;
}

const char *
cui_button_get_text (const cui_button *button)
{
  if (!button)
    {
      return "";
    }
  if (button->_priv.text_copy)
    {
      return button->_priv.text_copy;
    }
  return button->text ? button->text : "";
}

cui_result
cui_button_set_enabled (cui_button *button, bool enabled)
{
  if (!button)
    {
      return CUI_ERR_INVALID_ARG;
    }
  button->base._priv.enabled = enabled;
  if (button->base._priv.created && g_cui.backend
      && g_cui.backend->widget_set_enabled)
    {
      return g_cui.backend->widget_set_enabled (&button->base, enabled);
    }
  return CUI_OK;
}

/* =========================================================================
 * Text Area Public API
 * ========================================================================= */

void
cui_text_area_init (cui_text_area *text_area, const char *initial_text)
{
  if (!text_area)
    {
      return;
    }
  memset (text_area, 0, sizeof (*text_area));
  text_area->base._priv.kind = CUI_WIDGET_TEXT_AREA;
  text_area->base._priv.visible = true;
  text_area->base._priv.enabled = true;
  text_area->initial_text = initial_text;
}

cui_result
cui_text_area_set_text (cui_text_area *text_area, const char *utf8_text)
{
  char *copy = NULL;
  size_t len = 0;
  cui_result res;

  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!text_area)
    {
      return CUI_ERR_INVALID_ARG;
    }
  res = cui_utf8_normalize_lf (utf8_text ? utf8_text : "",
                               CUI_TEXT_AREA_MAX_BYTES, &copy, &len);
  if (res != CUI_OK)
    {
      return res;
    }
  cui_core_register_widget (&text_area->base);
  cui_free (text_area->_priv.text_copy);
  text_area->_priv.text_copy = copy;
  text_area->_priv.text_len = len;
  text_area->initial_text = copy;

  if (text_area->base._priv.created && g_cui.backend->text_area_set_text)
    {
      text_area->_priv.suppress_change = true;
      res = g_cui.backend->text_area_set_text (text_area, copy);
      text_area->_priv.suppress_change = false;
      return res;
    }
  return CUI_OK;
}

const char *
cui_text_area_get_text (const cui_text_area *text_area)
{
  if (!text_area)
    {
      return "";
    }
  if (text_area->_priv.text_copy)
    {
      return text_area->_priv.text_copy;
    }
  return text_area->initial_text ? text_area->initial_text : "";
}

cui_result
cui_text_area_set_read_only (cui_text_area *text_area, bool read_only)
{
  if (!text_area)
    {
      return CUI_ERR_INVALID_ARG;
    }
  text_area->read_only = read_only;
  if (text_area->base._priv.created && g_cui.backend
      && g_cui.backend->text_area_set_read_only)
    {
      return g_cui.backend->text_area_set_read_only (text_area, read_only);
    }
  return CUI_OK;
}

/* =========================================================================
 * Image Public API
 * ========================================================================= */

void
cui_image_init (cui_image *image, cui_color background)
{
  if (!image)
    {
      return;
    }
  memset (image, 0, sizeof (*image));
  image->base._priv.kind = CUI_WIDGET_IMAGE;
  image->base._priv.visible = true;
  image->base._priv.enabled = true;
  image->background = background;
}

cui_result
cui_image_load_memory (cui_image *image, const uint8_t *data, size_t size)
{
  cui_decoded_dib dib;
  cui_result res;

  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!image || !data || size == 0)
    {
      return CUI_ERR_INVALID_ARG;
    }

  res = cui_image_decode_memory (data, size, image->background, &dib);
  if (res != CUI_OK)
    {
      return res;
    }

  cui_core_register_widget (&image->base);
  cui_free (image->_priv.bgr24_bottom_up);
  image->_priv.width = dib.width;
  image->_priv.height = dib.height;
  image->_priv.stride_bytes = dib.stride_bytes;
  image->_priv.bgr24_bottom_up = dib.bgr24_bottom_up;

  if (image->base._priv.created && g_cui.backend->image_refresh)
    {
      return g_cui.backend->image_refresh (image);
    }
  return CUI_OK;
}

cui_result
cui_image_load_file (cui_image *image, const char *utf8_path)
{
  FILE *fp;
  long fsize;
  uint8_t *buf;
  size_t read_n;
  cui_result res;

  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!image || !utf8_path)
    {
      return CUI_ERR_INVALID_ARG;
    }

  fp = fopen (utf8_path, "rb");
  if (!fp)
    {
      return CUI_ERR_IO;
    }
  if (fseek (fp, 0, SEEK_END) != 0)
    {
      fclose (fp);
      return CUI_ERR_IO;
    }
  fsize = ftell (fp);
  if (fsize <= 0 || fsize > (32L * 1024L * 1024L))
    {
      fclose (fp);
      return (fsize <= 0) ? CUI_ERR_CORRUPT_DATA : CUI_ERR_LIMIT_EXCEEDED;
    }
  if (fseek (fp, 0, SEEK_SET) != 0)
    {
      fclose (fp);
      return CUI_ERR_IO;
    }

  buf = (uint8_t *)cui_alloc ((size_t)fsize);
  if (!buf)
    {
      fclose (fp);
      return CUI_ERR_OUT_OF_MEMORY;
    }
  read_n = fread (buf, 1, (size_t)fsize, fp);
  fclose (fp);
  if (read_n != (size_t)fsize)
    {
      cui_free (buf);
      return CUI_ERR_IO;
    }

  res = cui_image_load_memory (image, buf, read_n);
  cui_free (buf);
  return res;
}

uint32_t
cui_image_get_width (const cui_image *image)
{
  return image ? image->_priv.width : 0u;
}

uint32_t
cui_image_get_height (const cui_image *image)
{
  return image ? image->_priv.height : 0u;
}

/* =========================================================================
 * Window Public API (Single Top-Level Window in Iteration 1)
 * ========================================================================= */

void
cui_window_init (cui_window *window, const char *title, cui_unit width,
                 cui_unit height)
{
  if (!window)
    {
      return;
    }
  memset (window, 0, sizeof (*window));
  window->title = title;
  window->width = (width > 0.0f) ? width : 640.0f;
  window->height = (height > 0.0f) ? height : 480.0f;
}

cui_result
cui_window_create (cui_window *window)
{
  cui_result res;
  char *copy = NULL;

  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!window)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (g_cui.active_window && g_cui.active_window != window)
    {
      return CUI_ERR_STATE; /* Iteration 1 supports one top-level window */
    }
  if (window->_priv.created)
    {
      return CUI_OK;
    }

  res = cui_utf8_copy_bounded (window->title ? window->title : "",
                               CUI_SHORT_TEXT_MAX_BYTES, &copy, NULL);
  if (res != CUI_OK)
    {
      return res;
    }
  cui_free (window->_priv.title_copy);
  window->_priv.title_copy = copy;
  window->title = copy;

  res = g_cui.backend->window_create (window);
  if (res != CUI_OK)
    {
      cui_free (window->_priv.title_copy);
      window->_priv.title_copy = NULL;
      return res;
    }

  window->_priv.created = true;
  window->_priv.closed = false;
  g_cui.active_window = window;

  if (window->_priv.menu_bar)
    {
      res = realize_menu_tree (window, window->_priv.menu_bar, false);
      if (res == CUI_OK)
        {
          res = g_cui.backend->window_set_menu_bar (window,
                                                    window->_priv.menu_bar);
        }
      if (res != CUI_OK)
        {
          return res;
        }
    }
  if (window->_priv.context_menu)
    {
      res = realize_menu_tree (window, window->_priv.context_menu, true);
      if (res != CUI_OK)
        {
          return res;
        }
    }
  if (window->_priv.root_layout)
    {
      res = cui_layout_realize_tree (window, window->_priv.root_layout);
      if (res != CUI_OK)
        {
          return res;
        }
      res = cui_window_relayout (window);
      if (res != CUI_OK)
        {
          return res;
        }
    }

  return CUI_OK;
}

void
cui_window_destroy (cui_window *window)
{
  if (!window)
    {
      return;
    }
  if (window->_priv.created && g_cui.backend && g_cui.backend->window_destroy)
    {
      g_cui.backend->window_destroy (window);
    }
  window->_priv.created = false;
  cui_free (window->_priv.title_copy);
  window->_priv.title_copy = NULL;
  if (g_cui.active_window == window)
    {
      g_cui.active_window = NULL;
    }
}

cui_result
cui_window_set_title (cui_window *window, const char *utf8_title)
{
  char *copy = NULL;
  cui_result res;

  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!window)
    {
      return CUI_ERR_INVALID_ARG;
    }
  res = cui_utf8_copy_bounded (utf8_title ? utf8_title : "",
                               CUI_SHORT_TEXT_MAX_BYTES, &copy, NULL);
  if (res != CUI_OK)
    {
      return res;
    }
  cui_free (window->_priv.title_copy);
  window->_priv.title_copy = copy;
  window->title = copy;

  if (window->_priv.created && g_cui.backend->window_set_title)
    {
      return g_cui.backend->window_set_title (window, copy);
    }
  return CUI_OK;
}

const char *
cui_window_get_title (const cui_window *window)
{
  if (!window)
    {
      return "";
    }
  if (window->_priv.title_copy)
    {
      return window->_priv.title_copy;
    }
  return window->title ? window->title : "";
}

cui_result
cui_window_set_root (cui_window *window, cui_widget_header *root_widget)
{
  cui_result res;

  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!window || !root_widget)
    {
      return CUI_ERR_INVALID_ARG;
    }
  window->_priv.root_layout = root_widget;
  if (window->_priv.created)
    {
      res = cui_layout_realize_tree (window, root_widget);
      if (res != CUI_OK)
        {
          return res;
        }
      return cui_window_relayout (window);
    }
  return CUI_OK;
}

cui_result
cui_window_set_menu_bar (cui_window *window, cui_menu *menu_bar)
{
  cui_result res;

  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!window)
    {
      return CUI_ERR_INVALID_ARG;
    }
  window->_priv.menu_bar = menu_bar;
  if (window->_priv.created && menu_bar)
    {
      res = realize_menu_tree (window, menu_bar, false);
      if (res != CUI_OK)
        {
          return res;
        }
      return g_cui.backend->window_set_menu_bar (window, menu_bar);
    }
  return CUI_OK;
}

cui_result
cui_window_set_context_menu (cui_window *window, cui_menu *context_menu)
{
  if (!g_cui.initialized)
    {
      return CUI_ERR_NOT_INITIALIZED;
    }
  if (!window)
    {
      return CUI_ERR_INVALID_ARG;
    }
  window->_priv.context_menu = context_menu;
  if (window->_priv.created && context_menu)
    {
      return realize_menu_tree (window, context_menu, true);
    }
  return CUI_OK;
}

cui_result
cui_window_relayout (cui_window *window)
{
  if (!window || !window->_priv.root_layout)
    {
      return CUI_OK;
    }
  return cui_layout_apply_tree (window->_priv.root_layout,
                                window->_priv.client_rect, g_cui.scale);
}

cui_rect
cui_window_get_client_rect (const cui_window *window)
{
  cui_rect zero = { 0, 0, 0, 0 };
  return window ? window->_priv.client_rect : zero;
}
