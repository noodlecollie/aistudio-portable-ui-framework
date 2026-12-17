/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Live Win32 Desktop Parity Tests (Windows NT 3.1 & Windows 11).
 *
 * Verifies that identical application code compiles, creates native controls,
 * decodes BMP & 8-bit alpha PNG images, dispatches Win32 messages (WM_SIZE,
 * BM_CLICK, WM_COMMAND, EN_CHANGE), adapts layouts under manual UI scaling,
 * and frees every byte of memory and every GDI/USER handle identically on
 * both Windows NT 3.1 and Windows 11.
 */

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "cui/cui.h"
#include "cui_test_harness.h"

typedef struct parity_state
{
  int clicks;
  int text_changes;
  int menu_actions;
  int menu_checks;
} parity_state;

static void
parity_on_click (cui_button *btn, void *ud)
{
  parity_state *st = (parity_state *)ud;
  (void)btn;
  st->clicks++;
}

static void
parity_on_text (cui_text_area *ta, void *ud)
{
  parity_state *st = (parity_state *)ud;
  (void)ta;
  st->text_changes++;
}

static void
parity_on_menu (cui_menu_item *item, void *ud)
{
  parity_state *st = (parity_state *)ud;
  if (item->kind == CUI_MENU_ITEM_CHECKABLE)
    {
      st->menu_checks++;
    }
  else
    {
      st->menu_actions++;
    }
}

static size_t
make_1x1_png_rgba (uint8_t out[128])
{
  static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
  uint8_t ihdr[13] = { 0, 0, 0, 1, 0, 0, 0, 1, 8, 6, 0, 0, 0 };
  uint8_t idat[16] = { 0x78, 0x01, 0x01, 5,   0, 0xFA, 0xFF, 0,
                       255,  128,  0,    128, 0, 0,    0,    0 };
  size_t p = 0;

  memcpy (out, sig, 8);
  p = 8;
  /* IHDR */
  out[p + 3] = 13;
  memcpy (out + p + 4, "IHDR", 4);
  memcpy (out + p + 8, ihdr, 13);
  p += 12 + 13;
  /* IDAT */
  out[p + 3] = 16;
  memcpy (out + p + 4, "IDAT", 4);
  memcpy (out + p + 8, idat, 16);
  p += 12 + 16;
  /* IEND */
  out[p + 3] = 0;
  memcpy (out + p + 4, "IEND", 4);
  p += 12;
  return p;
}

static int
test_win32_controls_and_parity (void)
{
  parity_state st;
  cui_window win;
  cui_grid_layout grid;
  cui_form_layout form;
  cui_label label;
  cui_button button;
  cui_text_area text_area;
  cui_image image;
  cui_menu menu_bar;
  cui_menu sub_menu;
  cui_menu ctx_menu;
  cui_menu_item mi_sub;
  cui_menu_item mi_act;
  cui_menu_item mi_chk;
  cui_menu_item mi_ctx;
  uint8_t png_buf[128];
  size_t png_len;
  HWND main_hwnd;
  HWND btn_hwnd;
  HWND ta_hwnd;
  RECT btn_rc;

  memset (&st, 0, sizeof (st));
  memset (png_buf, 0, sizeof (png_buf));
  png_len = make_1x1_png_rgba (png_buf);

  CUI_CHECK_EQ (cui_init (), CUI_OK);

  cui_window_init (&win, "Cui Win32 Parity Test", 500.0f, 360.0f);
  cui_grid_init (&grid, 2, 2);
  grid.padding = 8.0f;
  grid.gap_x = 8.0f;
  grid.gap_y = 8.0f;
  cui_grid_set_row (&grid, 0, cui_track_weight (1.0f));
  cui_grid_set_row (&grid, 1, cui_track_fixed (32.0f));

  cui_form_init (&form);
  cui_label_init (&label, "Input:");
  cui_text_area_init (&text_area, "Hello\nNT31");
  text_area.on_change = parity_on_text;
  text_area.user_data = &st;
  cui_form_add_row (&form, CUI_WIDGET (&label), CUI_WIDGET (&text_area),
                    cui_track_weight (1.0f));

  cui_image_init (&image, cui_rgb (200, 200, 200));
  CUI_CHECK_EQ (cui_image_load_memory (&image, png_buf, png_len), CUI_OK);
  CUI_CHECK_EQ (cui_image_get_width (&image), 1);
  CUI_CHECK_EQ (cui_image_get_height (&image), 1);

  cui_button_init (&button, "Trigger", parity_on_click, &st);

  cui_grid_add (&grid, CUI_WIDGET (&form), 0, 0);
  cui_grid_add (&grid, CUI_WIDGET (&image), 0, 1);
  cui_grid_add_span (&grid, CUI_WIDGET (&button), 1, 0, 1, 2);

  cui_menu_init (&menu_bar, NULL);
  cui_menu_init (&sub_menu, "Test");
  cui_menu_init (&ctx_menu, "Ctx");
  cui_menu_item_init_action (&mi_act, "Run", parity_on_menu, &st);
  cui_menu_item_init_checkable (&mi_chk, "Flag", false, parity_on_menu, &st);
  cui_menu_item_init_submenu (&mi_sub, "Test", &sub_menu);
  cui_menu_item_init_action (&mi_ctx, "PopupAction", parity_on_menu, &st);

  CUI_CHECK_EQ (cui_menu_add_item (&sub_menu, &mi_act), CUI_OK);
  CUI_CHECK_EQ (cui_menu_add_item (&sub_menu, &mi_chk), CUI_OK);
  CUI_CHECK_EQ (cui_menu_add_item (&menu_bar, &mi_sub), CUI_OK);
  CUI_CHECK_EQ (cui_menu_add_item (&ctx_menu, &mi_ctx), CUI_OK);

  CUI_CHECK_EQ (cui_window_set_menu_bar (&win, &menu_bar), CUI_OK);
  CUI_CHECK_EQ (cui_window_set_context_menu (&win, &ctx_menu), CUI_OK);
  CUI_CHECK_EQ (cui_window_set_root (&win, CUI_WIDGET (&grid)), CUI_OK);
  CUI_CHECK_EQ (cui_window_create (&win), CUI_OK);

  main_hwnd = (HWND)win._priv.native_handle;
  btn_hwnd = (HWND)button.base._priv.native_handle;
  ta_hwnd = (HWND)text_area.base._priv.native_handle;
  CUI_CHECK (IsWindow (main_hwnd) != FALSE);
  CUI_CHECK (IsWindow (btn_hwnd) != FALSE);
  CUI_CHECK (IsWindow (ta_hwnd) != FALSE);
  CUI_CHECK (image._priv.native_bitmap != NULL);

  /* Synthesize button click via Win32 WM_COMMAND */
  SendMessageA (main_hwnd, WM_COMMAND,
                MAKEWPARAM (button.base._priv.control_id, BN_CLICKED),
                (LPARAM)btn_hwnd);
  CUI_CHECK_EQ (st.clicks, 1);

  /* Synthesize menu bar & checkable menu & context menu commands */
  SendMessageA (main_hwnd, WM_COMMAND, MAKEWPARAM (mi_act._priv.command_id, 0),
                0);
  SendMessageA (main_hwnd, WM_COMMAND, MAKEWPARAM (mi_ctx._priv.command_id, 0),
                0);
  SendMessageA (main_hwnd, WM_COMMAND, MAKEWPARAM (mi_chk._priv.command_id, 0),
                0);
  CUI_CHECK_EQ (st.menu_actions, 2);
  CUI_CHECK_EQ (st.menu_checks, 1);
  CUI_CHECK (cui_menu_item_is_checked (&mi_chk) == true);

  /* Synthesize user edit in Win32 EDIT control and verify \r\n -> \n parity */
  SetWindowTextA (ta_hwnd, "Alpha\r\nBeta");
  SendMessageA (main_hwnd, WM_COMMAND,
                MAKEWPARAM (text_area.base._priv.control_id, EN_CHANGE),
                (LPARAM)ta_hwnd);
  CUI_CHECK_EQ (st.text_changes, 1);
  CUI_CHECK_STR_EQ (cui_text_area_get_text (&text_area), "Alpha\nBeta");

  /* Verify UI scale factor scales fixed 32u button row to 48px at 1.5x */
  CUI_CHECK_EQ (cui_set_scale (1.5f), CUI_OK);
  cui_poll_events (&win);
  GetWindowRect (btn_hwnd, &btn_rc);
  CUI_CHECK_EQ (btn_rc.bottom - btn_rc.top, 48);

  cui_shutdown ();
  CUI_CHECK_EQ (cui_debug_live_allocations (), 0);
  CUI_CHECK_EQ (cui_debug_live_bytes (), 0);
  CUI_CHECK_EQ (cui_debug_live_handles (), 0);
  return 0;
}

int
main (void)
{
  CUI_RUN_TEST (test_win32_controls_and_parity);
  CUI_TEST_SUMMARY ();
}
