/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Portable C99 Windows UI Framework
 * Fixed-size control, window, image, and menu structs and APIs.
 *
 * Public vs. Private Field Convention:
 * - Fields outside `_priv` are public and may be configured directly by the
 *   developer prior to creation (and callbacks / user_data may be updated at
 *   any time without calling a setter).
 * - Fields inside `_priv` are strictly private to Cui. Modifying any `_priv`
 *   field from application code is a programmer error and undefined behavior.
 * - All string parameters are UTF-8 (`const char *`) and are copied internally
 *   by Cui; callers never need to keep string buffers alive after API calls.
 */

#ifndef CUI_CONTROLS_H
#define CUI_CONTROLS_H

#include "cui/cui_types.h"
#include "cui/cui_version.h"

#ifdef __cplusplus
extern "C"
{
#endif

  /* Forward declarations */
  struct cui_window;
  struct cui_label;
  struct cui_button;
  struct cui_text_area;
  struct cui_image;
  struct cui_menu;
  struct cui_menu_item;

  /* Callback signatures */
  typedef void (*cui_window_close_fn) (struct cui_window *window,
                                       void *user_data);
  typedef void (*cui_button_click_fn) (struct cui_button *button,
                                       void *user_data);
  typedef void (*cui_text_change_fn) (struct cui_text_area *text_area,
                                      void *user_data);
  typedef void (*cui_menu_select_fn) (struct cui_menu_item *item,
                                      void *user_data);

  /* =========================================================================
   * Menus (Menu Bar, Submenus, Checkable Items, Right-Click Context Menus)
   * =========================================================================
   */

  typedef enum cui_menu_item_kind
  {
    CUI_MENU_ITEM_ACTION = 0,
    CUI_MENU_ITEM_CHECKABLE = 1,
    CUI_MENU_ITEM_SUBMENU = 2,
    CUI_MENU_ITEM_SEPARATOR = 3
  } cui_menu_item_kind;

  typedef struct cui_menu_item
  {
    /* Public fields (safe to configure directly before attaching to a menu) */
    const char *label; /* Initial UTF-8 label (copied on attach) */
    cui_menu_item_kind kind;
    bool checked; /* Initial checked state for CHECKABLE */
    bool enabled; /* Initial enabled state (default true via init) */
    struct cui_menu
        *submenu; /* Child menu when kind == CUI_MENU_ITEM_SUBMENU */
    cui_menu_select_fn on_select; /* Invoked when clicked/toggled */
    void *user_data;

    /* Private framework state - DO NOT MODIFY EXTERNALLY */
    struct
    {
      uint32_t command_id;
      char *text_copy;
      struct cui_menu *parent_menu;
      bool attached;
    } _priv;
  } cui_menu_item;

  typedef struct cui_menu
  {
    /* Public fields */
    const char *title; /* Optional UTF-8 title when attached to a menu bar */

    /* Private framework state - DO NOT MODIFY EXTERNALLY */
    struct
    {
      void *native_handle;
      bool is_popup;
      bool created;
      char *title_copy;
      cui_menu_item *items[CUI_MAX_MENU_ITEMS];
      size_t item_count;
      struct cui_window *owner_window;
    } _priv;
  } cui_menu;

  void cui_menu_init (cui_menu *menu, const char *title);
  void cui_menu_item_init_action (cui_menu_item *item, const char *label,
                                  cui_menu_select_fn on_select,
                                  void *user_data);
  void cui_menu_item_init_checkable (cui_menu_item *item, const char *label,
                                     bool initial_checked,
                                     cui_menu_select_fn on_select,
                                     void *user_data);
  void cui_menu_item_init_submenu (cui_menu_item *item, const char *label,
                                   cui_menu *submenu);
  void cui_menu_item_init_separator (cui_menu_item *item);

  cui_result cui_menu_add_item (cui_menu *menu, cui_menu_item *item);
  cui_result cui_menu_item_set_checked (cui_menu_item *item, bool checked);
  bool cui_menu_item_is_checked (const cui_menu_item *item);
  cui_result cui_menu_item_set_enabled (cui_menu_item *item, bool enabled);

  /* =========================================================================
   * Label Control
   * =========================================================================
   */

  typedef struct cui_label
  {
    cui_widget_header base;

    /* Public fields */
    const char *text; /* Initial UTF-8 text (copied on create) */
    cui_align align;  /* Text alignment */

    /* Private framework state - DO NOT MODIFY EXTERNALLY */
    struct
    {
      char *text_copy;
    } _priv;
  } cui_label;

  void cui_label_init (cui_label *label, const char *text);
  cui_result cui_label_set_text (cui_label *label, const char *utf8_text);
  const char *cui_label_get_text (const cui_label *label);

  /* =========================================================================
   * Button Control
   * =========================================================================
   */

  typedef struct cui_button
  {
    cui_widget_header base;

    /* Public fields */
    const char *text; /* Initial UTF-8 caption (copied on create) */
    cui_button_click_fn on_click; /* Invoked on activation */
    void *user_data;

    /* Private framework state - DO NOT MODIFY EXTERNALLY */
    struct
    {
      char *text_copy;
    } _priv;
  } cui_button;

  void cui_button_init (cui_button *button, const char *text,
                        cui_button_click_fn on_click, void *user_data);
  cui_result cui_button_set_text (cui_button *button, const char *utf8_text);
  const char *cui_button_get_text (const cui_button *button);
  cui_result cui_button_set_enabled (cui_button *button, bool enabled);

  /* =========================================================================
   * Multi-line Scrollable Text Area Control
   * =========================================================================
   */

  typedef struct cui_text_area
  {
    cui_widget_header base;

    /* Public fields */
    const char *initial_text; /* Initial UTF-8 text (copied on create) */
    bool
        read_only; /* Read-only flag (configure before create or via setter) */
    cui_text_change_fn on_change; /* Invoked when user edits text */
    void *user_data;

    /* Private framework state - DO NOT MODIFY EXTERNALLY */
    struct
    {
      char *text_copy;
      size_t text_len;
      bool suppress_change;
    } _priv;
  } cui_text_area;

  void cui_text_area_init (cui_text_area *text_area, const char *initial_text);
  /*
   * Sets the text area content (UTF-8). Line endings are normalized to '\n',
   * and text exceeding CUI_TEXT_AREA_MAX_BYTES returns CUI_ERR_LIMIT_EXCEEDED.
   */
  cui_result cui_text_area_set_text (cui_text_area *text_area,
                                     const char *utf8_text);
  /* Returns internally-owned normalized UTF-8 text (always '\n' line endings).
   */
  const char *cui_text_area_get_text (const cui_text_area *text_area);
  cui_result cui_text_area_set_read_only (cui_text_area *text_area,
                                          bool read_only);

  /* =========================================================================
   * Image Control (BMP & 8-bit Alpha PNG)
   * =========================================================================
   */

  typedef struct cui_image
  {
    cui_widget_header base;

    /* Public fields */
    cui_color background; /* Background color for compositing 8-bit PNG alpha
                             on load */

    /* Private framework state - DO NOT MODIFY EXTERNALLY */
    struct
    {
      uint32_t width;
      uint32_t height;
      uint8_t *bgr24_bottom_up; /* Composited 24-bit DIB pixel data
                                   (DWORD-aligned rows) */
      size_t stride_bytes;
      void *native_bitmap;
    } _priv;
  } cui_image;

  void cui_image_init (cui_image *image, cui_color background);
  /*
   * Loads a BMP (uncompressed 24/32-bit) or PNG (8-bit RGB, RGBA, Grayscale,
   * Grayscale+Alpha, or Palette) from memory. 8-bit alpha is composited
   * against `image->background` at load time.
   */
  cui_result cui_image_load_memory (cui_image *image, const uint8_t *data,
                                    size_t size);
  cui_result cui_image_load_file (cui_image *image, const char *utf8_path);
  uint32_t cui_image_get_width (const cui_image *image);
  uint32_t cui_image_get_height (const cui_image *image);

  /* =========================================================================
   * Top-Level Window (Single Window in Iteration 1)
   * =========================================================================
   */

  typedef struct cui_window
  {
    /* Public fields (configure directly before cui_window_create) */
    const char *title; /* Initial UTF-8 title (copied on create) */
    cui_unit width;    /* Initial client width in DPI-independent units */
    cui_unit height;   /* Initial client height in DPI-independent units */
    cui_window_close_fn on_close; /* Optional close notification callback */
    void *user_data;

    /* Private framework state - DO NOT MODIFY EXTERNALLY */
    struct
    {
      void *native_handle;
      void *native_font;
      char *title_copy;
      cui_widget_header *root_layout;
      cui_menu *menu_bar;
      cui_menu *context_menu;
      cui_rect client_rect;
      bool created;
      bool closed;
    } _priv;
  } cui_window;

  void cui_window_init (cui_window *window, const char *title, cui_unit width,
                        cui_unit height);
  cui_result cui_window_create (cui_window *window);
  void cui_window_destroy (cui_window *window);
  cui_result cui_window_set_title (cui_window *window, const char *utf8_title);
  const char *cui_window_get_title (const cui_window *window);
  cui_result cui_window_set_root (cui_window *window,
                                  cui_widget_header *root_widget);
  cui_result cui_window_set_menu_bar (cui_window *window, cui_menu *menu_bar);
  cui_result cui_window_set_context_menu (cui_window *window,
                                          cui_menu *context_menu);
  cui_result cui_window_relayout (cui_window *window);
  cui_rect cui_window_get_client_rect (const cui_window *window);

/* Helper macro to cast any control or layout pointer to cui_widget_header*. */
#define CUI_WIDGET(ptr) (&((ptr)->base))

#ifdef __cplusplus
}
#endif

#endif /* CUI_CONTROLS_H */
