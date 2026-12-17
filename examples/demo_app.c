/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui Iteration 1 Demo Application
 *
 * Compiles identically for Windows NT 3.1 (x86) and Windows 11 (x86/x86_64)
 * without a single platform #ifdef in application UI code.
 */

#include "cui/cui.h"
#include <stdio.h>
#include <string.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

typedef struct demo_app
{
  cui_label status_label;
  cui_text_area notes;
  cui_menu_item item_large_scale;
  int click_count;
} demo_app;

static void
on_apply_clicked (cui_button *btn, void *ud)
{
  demo_app *app = (demo_app *)ud;
  char msg[128];
  (void)btn;
  app->click_count++;
  snprintf (msg, sizeof (msg), "Cui %s | Clicks: %d | Text bytes: %u",
            CUI_VERSION_STRING, app->click_count,
            (unsigned)strlen (cui_text_area_get_text (&app->notes)));
  (void)cui_label_set_text (&app->status_label, msg);
}

static void
on_clear_clicked (cui_button *btn, void *ud)
{
  demo_app *app = (demo_app *)ud;
  (void)btn;
  (void)cui_text_area_set_text (&app->notes, "");
  (void)cui_label_set_text (&app->status_label, "Cleared text area.");
}

static void
on_toggle_scale (cui_menu_item *item, void *ud)
{
  demo_app *app = (demo_app *)ud;
  bool large = cui_menu_item_is_checked (item);
  (void)cui_set_scale (large ? 1.5f : 1.0f);
  (void)cui_label_set_text (&app->status_label,
                            large ? "UI Scale: 1.5x" : "UI Scale: 1.0x");
}

static void
on_menu_reset (cui_menu_item *item, void *ud)
{
  demo_app *app = (demo_app *)ud;
  (void)item;
  (void)cui_text_area_set_text (&app->notes,
                                "Welcome to Cui!\n"
                                "Right-click anywhere for the context menu.");
}

static void
on_menu_exit (cui_menu_item *item, void *ud)
{
  (void)item;
  (void)ud;
  cui_quit ();
}

/* Generates a small 16x16 8-bit RGBA PNG badge in memory (zero external
 * files). */
static size_t
build_demo_png_16x16 (uint8_t *out)
{
  static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
  uint8_t ihdr[13] = { 0, 0, 0, 16, 0, 0, 0, 16, 8, 6, 0, 0, 0 };
  uint8_t raw[16 * (1 + 16 * 4)];
  uint8_t idat[2 + 5 + sizeof (raw) + 4];
  size_t pos = 0;
  uint32_t y;

  for (y = 0; y < 16; ++y)
    {
      uint8_t *row = raw + y * (1u + 16u * 4u);
      uint32_t x;
      row[0] = 0; /* Filter: None */
      for (x = 0; x < 16; ++x)
        {
          uint8_t *px = row + 1u + x * 4u;
          int dx = (int)x - 8;
          int dy = (int)y - 8;
          int dist2 = dx * dx + dy * dy;
          px[0] = 30;
          px[1] = 110;
          px[2] = 210;
          px[3] = (dist2 <= 36) ? 255u : (dist2 <= 52 ? 128u : 0u);
        }
    }

  memcpy (out, sig, 8);
  pos = 8;

  /* IHDR */
  memset (out + pos, 0, 12 + 13);
  out[pos + 3] = 13;
  memcpy (out + pos + 4, "IHDR", 4);
  memcpy (out + pos + 8, ihdr, 13);
  pos += 12 + 13;

  /* IDAT (stored zlib block) */
  idat[0] = 0x78;
  idat[1] = 0x01;
  idat[2] = 0x01;
  idat[3] = (uint8_t)(sizeof (raw) & 0xFFu);
  idat[4] = (uint8_t)((sizeof (raw) >> 8) & 0xFFu);
  idat[5] = (uint8_t)((~sizeof (raw)) & 0xFFu);
  idat[6] = (uint8_t)(((~sizeof (raw)) >> 8) & 0xFFu);
  memcpy (idat + 7, raw, sizeof (raw));
  memset (idat + 7 + sizeof (raw), 0, 4);

  memset (out + pos, 0, 12 + sizeof (idat));
  out[pos + 2] = (uint8_t)((sizeof (idat) >> 8) & 0xFFu);
  out[pos + 3] = (uint8_t)(sizeof (idat) & 0xFFu);
  memcpy (out + pos + 4, "IDAT", 4);
  memcpy (out + pos + 8, idat, sizeof (idat));
  pos += 12 + sizeof (idat);

  /* IEND */
  memset (out + pos, 0, 12);
  memcpy (out + pos + 4, "IEND", 4);
  pos += 12;
  return pos;
}

int WINAPI
WinMain (HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine,
         int nCmdShow)
{
  demo_app app;
  cui_window win;
  cui_grid_layout root_grid;
  cui_form_layout form;
  cui_label lbl_notes;
  cui_label lbl_badge;
  cui_image badge;
  cui_button btn_apply;
  cui_button btn_clear;
  cui_menu menu_bar;
  cui_menu file_menu;
  cui_menu view_menu;
  cui_menu ctx_menu;
  cui_menu_item mi_file;
  cui_menu_item mi_view;
  cui_menu_item mi_reset;
  cui_menu_item mi_sep;
  cui_menu_item mi_exit;
  cui_menu_item mi_ctx_reset;
  uint8_t png_buf[1536];
  size_t png_len;

  (void)hInstance;
  (void)hPrevInstance;
  (void)lpCmdLine;
  (void)nCmdShow;

  memset (&app, 0, sizeof (app));
  if (cui_init () != CUI_OK)
    {
      return 1;
    }

  cui_window_init (&win, "Cui Demo (NT 3.1 -> Windows 11)", 520.0f, 360.0f);

  /* Root grid: 3 rows (status bar, main form, action buttons), 2 columns */
  cui_grid_init (&root_grid, 3, 2);
  root_grid.padding = 10.0f;
  root_grid.gap_x = 8.0f;
  root_grid.gap_y = 8.0f;
  cui_grid_set_row (&root_grid, 0, cui_track_fixed (24.0f));
  cui_grid_set_row (&root_grid, 1, cui_track_weight (1.0f));
  cui_grid_set_row (&root_grid, 2, cui_track_fixed (32.0f));

  cui_label_init (&app.status_label, "Ready — Cui " CUI_VERSION_STRING);

  /* Form layout inside middle row */
  cui_form_init (&form);
  form.padding = 0.0f;
  form.label_col = cui_track_fixed (90.0f);
  form.field_col = cui_track_weight (1.0f);

  cui_label_init (&lbl_notes, "Notes:");
  cui_text_area_init (
      &app.notes, "Welcome to Cui!\n"
                  "This same C99 code runs on Windows NT 3.1 and Windows 11.\n"
                  "Right-click to open the context menu.");

  cui_label_init (&lbl_badge, "PNG Badge:");
  cui_image_init (&badge, cui_rgb (192, 192, 192));
  png_len = build_demo_png_16x16 (png_buf);
  (void)cui_image_load_memory (&badge, png_buf, png_len);

  cui_form_add_row (&form, CUI_WIDGET (&lbl_notes), CUI_WIDGET (&app.notes),
                    cui_track_weight (1.0f));
  cui_form_add_row (&form, CUI_WIDGET (&lbl_badge), CUI_WIDGET (&badge),
                    cui_track_fixed (24.0f));

  cui_button_init (&btn_apply, "Inspect Status", on_apply_clicked, &app);
  cui_button_init (&btn_clear, "Clear Notes", on_clear_clicked, &app);

  cui_grid_add_span (&root_grid, CUI_WIDGET (&app.status_label), 0, 0, 1, 2);
  cui_grid_add_span (&root_grid, CUI_WIDGET (&form), 1, 0, 1, 2);
  cui_grid_add (&root_grid, CUI_WIDGET (&btn_apply), 2, 0);
  cui_grid_add (&root_grid, CUI_WIDGET (&btn_clear), 2, 1);

  /* Menu bar + submenus + checkable item + right-click context menu */
  cui_menu_init (&menu_bar, NULL);
  cui_menu_init (&file_menu, "File");
  cui_menu_init (&view_menu, "View");
  cui_menu_init (&ctx_menu, "Context");

  cui_menu_item_init_action (&mi_reset, "Reset Notes", on_menu_reset, &app);
  cui_menu_item_init_separator (&mi_sep);
  cui_menu_item_init_action (&mi_exit, "Exit", on_menu_exit, &app);
  cui_menu_item_init_checkable (&app.item_large_scale, "1.5x UI Scale", false,
                                on_toggle_scale, &app);

  cui_menu_item_init_submenu (&mi_file, "File", &file_menu);
  cui_menu_item_init_submenu (&mi_view, "View", &view_menu);
  cui_menu_item_init_action (&mi_ctx_reset, "Reset Notes", on_menu_reset,
                             &app);

  cui_menu_add_item (&file_menu, &mi_reset);
  cui_menu_add_item (&file_menu, &mi_sep);
  cui_menu_add_item (&file_menu, &mi_exit);
  cui_menu_add_item (&view_menu, &app.item_large_scale);
  cui_menu_add_item (&menu_bar, &mi_file);
  cui_menu_add_item (&menu_bar, &mi_view);
  cui_menu_add_item (&ctx_menu, &mi_ctx_reset);

  cui_window_set_menu_bar (&win, &menu_bar);
  cui_window_set_context_menu (&win, &ctx_menu);
  cui_window_set_root (&win, CUI_WIDGET (&root_grid));

  if (cui_window_create (&win) == CUI_OK)
    {
      cui_run (&win);
    }

  cui_shutdown ();
  return 0;
}
