/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Internal framework state, tracked allocator, codecs, and platform ABI.
 */

#ifndef CUI_INTERNAL_H
#define CUI_INTERNAL_H

#include "cui/cui.h"

/* =========================================================================
 * Platform Capability Flags (Non-linear OS support: NT 3.1, Win9x, Win11)
 * ========================================================================= */

typedef enum cui_platform_caps
{
  CUI_CAP_NONE = 0u,
  CUI_CAP_UNICODE_NATIVE = 1u << 0, /* Native UTF-16 W APIs (NT 3.1..Win11) */
  CUI_CAP_ANSI_ONLY = 1u << 1,      /* ANSI A APIs required (Win95/98/ME) */
  CUI_CAP_CONTEXT_MENU = 1u << 2,   /* TrackPopupMenu available */
  CUI_CAP_32BIT_COORDS = 1u << 3    /* Full 32-bit GDI coords (NT lineage) */
} cui_platform_caps;

/* =========================================================================
 * Internal Tracked Allocator & Handle Counter
 * ========================================================================= */

void *cui_alloc (size_t size);
void *cui_calloc (size_t count, size_t size);
void *cui_realloc (void *ptr, size_t new_size);
void cui_free (void *ptr);
char *cui_strdup_n (const char *s, size_t len);
char *cui_strdup (const char *s);

void cui_handle_track_inc (void);
void cui_handle_track_dec (void);
void cui_alloc_reset_for_init (void);

/* =========================================================================
 * Pure-C99 UTF-8 / UTF-16 / ANSI & Line-Ending Codecs
 * ========================================================================= */

/* Validates and copies UTF-8 up to max_bytes, replacing invalid sequences. */
cui_result cui_utf8_copy_bounded (const char *src, size_t max_bytes,
                                  char **out_copy, size_t *out_len);

/* Normalizes \r\n and \r to \n in UTF-8, enforcing max_bytes contract. */
cui_result cui_utf8_normalize_lf (const char *src, size_t max_bytes,
                                  char **out_copy, size_t *out_len);

/* Converts normalized \n UTF-8 text to \r\n for Win32 EDIT controls. */
cui_result cui_utf8_to_crlf (const char *src, char **out_copy,
                             size_t *out_len);

/* Pure-C99 UTF-8 <-> UTF-16LE (never depends on CP_UTF8). */
cui_result cui_utf8_to_utf16 (const char *utf8, uint16_t **out_utf16,
                              size_t *out_units);
cui_result cui_utf16_to_utf8 (const uint16_t *utf16, size_t units,
                              char **out_utf8, size_t *out_bytes);

/* Pure-C99 UTF-8 <-> Windows-1252/ANSI fallback (for future Win9x targets). */
cui_result cui_utf8_to_ansi (const char *utf8, char **out_ansi,
                             size_t *out_bytes);
cui_result cui_ansi_to_utf8 (const char *ansi, size_t bytes, char **out_utf8,
                             size_t *out_bytes);

/* =========================================================================
 * Built-In C99 BMP & PNG Image Decoders (with 8-bit Alpha Compositing)
 * ========================================================================= */

typedef struct cui_decoded_dib
{
  uint32_t width;
  uint32_t height;
  size_t stride_bytes;      /* DWORD-aligned row stride for 24-bit BGR DIB */
  uint8_t *bgr24_bottom_up; /* Owned via cui_alloc */
} cui_decoded_dib;

cui_result cui_image_decode_memory (const uint8_t *data, size_t size,
                                    cui_color background,
                                    cui_decoded_dib *out_dib);

/* =========================================================================
 * Platform Backend Vtable Interface
 * ========================================================================= */

typedef struct cui_platform_backend
{
  const char *name;
  uint32_t capabilities;

  cui_result (*init) (void);
  void (*shutdown) (void);

  cui_result (*window_create) (cui_window *win);
  void (*window_destroy) (cui_window *win);
  cui_result (*window_set_title) (cui_window *win, const char *utf8_title);
  cui_result (*window_apply_scale) (cui_window *win, float scale);
  cui_result (*window_set_menu_bar) (cui_window *win, cui_menu *menu_bar);

  cui_result (*run_loop) (cui_window *win);
  void (*quit_loop) (void);
  cui_result (*poll_events) (cui_window *win);

  cui_result (*widget_create) (cui_window *win, cui_widget_header *widget);
  void (*widget_destroy) (cui_widget_header *widget);
  cui_result (*widget_set_rect) (cui_widget_header *widget, cui_rect rect);
  cui_result (*widget_set_enabled) (cui_widget_header *widget, bool enabled);

  cui_result (*label_set_text) (cui_label *label, const char *utf8_text);
  cui_result (*button_set_text) (cui_button *button, const char *utf8_text);
  cui_result (*text_area_set_text) (cui_text_area *ta, const char *utf8_text);
  cui_result (*text_area_set_read_only) (cui_text_area *ta, bool read_only);
  cui_result (*image_refresh) (cui_image *image);

  cui_result (*menu_create) (cui_menu *menu, bool is_popup);
  void (*menu_destroy) (cui_menu *menu);
  cui_result (*menu_sync_item) (cui_menu_item *item);
} cui_platform_backend;

/* Supplied by the linked platform backend (win32 or mock). */
const cui_platform_backend *cui_get_platform_backend (void);

/* =========================================================================
 * Core Internal Hooks (Called by Platform Backend & Layout Engine)
 * ========================================================================= */

#define CUI_MAX_TRACKED_RESOURCES 512u

typedef struct cui_global_state
{
  bool initialized;
  float scale;
  const cui_platform_backend *backend;
  cui_window *active_window;
  uint32_t next_control_id;
  uint32_t next_command_id;

  /* Registries for deterministic cleanup on cui_shutdown() and ID dispatch */
  cui_widget_header *widgets[CUI_MAX_TRACKED_RESOURCES];
  size_t widget_count;

  cui_menu *menus[CUI_MAX_TRACKED_RESOURCES];
  size_t menu_count;

  cui_menu_item *menu_items[CUI_MAX_TRACKED_RESOURCES];
  size_t menu_item_count;
} cui_global_state;

extern cui_global_state g_cui;

void cui_core_register_widget (cui_widget_header *widget);
void cui_core_unregister_widget (cui_widget_header *widget);
void cui_core_register_menu (cui_menu *menu);
void cui_core_register_menu_item (cui_menu_item *item);

cui_widget_header *cui_core_find_widget_by_id (uint32_t control_id);
cui_menu_item *cui_core_find_menu_item_by_id (uint32_t command_id);

/* Platform-to-core event dispatchers */
void cui_core_dispatch_window_resize (cui_window *win, int32_t width,
                                      int32_t height);
void cui_core_dispatch_window_close (cui_window *win);
void cui_core_dispatch_button_click (cui_button *btn);
void cui_core_dispatch_text_area_changed (cui_text_area *ta,
                                          const char *raw_utf8);
void cui_core_dispatch_menu_command (uint32_t command_id);

/* Internal layout tree helpers */
cui_result cui_layout_realize_tree (cui_window *win, cui_widget_header *node);
cui_result cui_layout_apply_tree (cui_widget_header *node, cui_rect bounds,
                                  float scale);
void cui_layout_free_widget_buffers (cui_widget_header *widget);

#endif /* CUI_INTERNAL_H */
