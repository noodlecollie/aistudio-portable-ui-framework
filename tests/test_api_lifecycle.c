/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - API lifecycle, callback dispatch, layout adaptation, and zero-leak
 * tests. Runs identically against the Mock backend (Linux), Windows 11, and
 * Windows NT 3.1.
 */

#include "cui/cui.h"
#include "cui_internal.h"
#include "cui_test_harness.h"

typedef struct test_ctx
{
  int button_clicks;
  int text_changes;
  int menu_clicks;
  int check_toggles;
  bool last_checked;
  int closes;
} test_ctx;

static void
on_btn_click (cui_button *btn, void *ud)
{
  test_ctx *ctx = (test_ctx *)ud;
  (void)btn;
  ctx->button_clicks++;
}

static void
on_text_change (cui_text_area *ta, void *ud)
{
  test_ctx *ctx = (test_ctx *)ud;
  (void)ta;
  ctx->text_changes++;
}

static void
on_menu_action (cui_menu_item *item, void *ud)
{
  test_ctx *ctx = (test_ctx *)ud;
  (void)item;
  ctx->menu_clicks++;
}

static void
on_menu_check (cui_menu_item *item, void *ud)
{
  test_ctx *ctx = (test_ctx *)ud;
  ctx->check_toggles++;
  ctx->last_checked = cui_menu_item_is_checked (item);
}

static void
on_win_close (cui_window *win, void *ud)
{
  test_ctx *ctx = (test_ctx *)ud;
  (void)win;
  ctx->closes++;
}

static int
test_full_widget_menu_layout_and_zero_leaks (void)
{
  test_ctx ctx;
  cui_window win;
  cui_grid_layout root_grid;
  cui_form_layout form;
  cui_label lbl_name;
  cui_text_area notes;
  cui_button btn_save;
  cui_image img;
  cui_menu menu_bar;
  cui_menu file_menu;
  cui_menu ctx_menu;
  cui_menu_item mi_file_sub;
  cui_menu_item mi_open;
  cui_menu_item mi_sep;
  cui_menu_item mi_wrap;
  cui_menu_item mi_ctx_copy;
  char temp_str[64];

  memset (&ctx, 0, sizeof (ctx));

  CUI_CHECK_EQ (cui_init (), CUI_OK);

  /* Verify strings are copied internally, never borrowed from caller buffers
   */
  strcpy (temp_str, "Cui Lifecycle Window");
  cui_window_init (&win, temp_str, 600.0f, 400.0f);
  win.on_close = on_win_close;
  win.user_data = &ctx;

  cui_grid_init (&root_grid, 2, 1);
  root_grid.padding = 10.0f;
  root_grid.gap_y = 10.0f;
  cui_grid_set_row (&root_grid, 0, cui_track_weight (1.0f));
  cui_grid_set_row (&root_grid, 1, cui_track_fixed (40.0f));

  cui_form_init (&form);
  form.padding = 0.0f;
  form.col_gap = 10.0f;
  form.row_gap = 10.0f;
  form.label_col = cui_track_fixed (100.0f);
  form.field_col = cui_track_weight (1.0f);

  cui_label_init (&lbl_name, "Notes:");
  cui_text_area_init (&notes, "Line 1\r\nLine 2");
  notes.on_change = on_text_change;
  notes.user_data = &ctx;

  cui_image_init (&img, cui_rgb (240, 240, 240));
  cui_button_init (&btn_save, "Save", on_btn_click, &ctx);

  CUI_CHECK_EQ (cui_form_add_row (&form, CUI_WIDGET (&lbl_name),
                                  CUI_WIDGET (&notes),
                                  cui_track_weight (1.0f)),
                CUI_OK);
  CUI_CHECK_EQ (cui_grid_add (&root_grid, CUI_WIDGET (&form), 0, 0), CUI_OK);
  CUI_CHECK_EQ (cui_grid_add (&root_grid, CUI_WIDGET (&btn_save), 1, 0),
                CUI_OK);

  /* Menus: menu bar + submenu + checkable item + separator + context menu */
  cui_menu_init (&menu_bar, NULL);
  cui_menu_init (&file_menu, "File");
  cui_menu_init (&ctx_menu, "Context");

  cui_menu_item_init_action (&mi_open, "Open", on_menu_action, &ctx);
  cui_menu_item_init_separator (&mi_sep);
  cui_menu_item_init_checkable (&mi_wrap, "Word Wrap", true, on_menu_check,
                                &ctx);
  cui_menu_item_init_submenu (&mi_file_sub, "File", &file_menu);
  cui_menu_item_init_action (&mi_ctx_copy, "Copy", on_menu_action, &ctx);

  CUI_CHECK_EQ (cui_menu_add_item (&file_menu, &mi_open), CUI_OK);
  CUI_CHECK_EQ (cui_menu_add_item (&file_menu, &mi_sep), CUI_OK);
  CUI_CHECK_EQ (cui_menu_add_item (&file_menu, &mi_wrap), CUI_OK);
  CUI_CHECK_EQ (cui_menu_add_item (&menu_bar, &mi_file_sub), CUI_OK);
  CUI_CHECK_EQ (cui_menu_add_item (&ctx_menu, &mi_ctx_copy), CUI_OK);

  CUI_CHECK_EQ (cui_window_set_menu_bar (&win, &menu_bar), CUI_OK);
  CUI_CHECK_EQ (cui_window_set_context_menu (&win, &ctx_menu), CUI_OK);
  CUI_CHECK_EQ (cui_window_set_root (&win, CUI_WIDGET (&root_grid)), CUI_OK);
  CUI_CHECK_EQ (cui_window_create (&win), CUI_OK);

  /* Overwrite caller stack buffer to prove title was copied internally */
  strcpy (temp_str, "CORRUPTED");
  CUI_CHECK_STR_EQ (cui_window_get_title (&win), "Cui Lifecycle Window");

  /* Verify text area normalized \r\n -> \n */
  CUI_CHECK_STR_EQ (cui_text_area_get_text (&notes), "Line 1\nLine 2");

  /* Dispatch core callbacks and verify contract behavior */
  cui_core_dispatch_button_click (&btn_save);
  CUI_CHECK_EQ (ctx.button_clicks, 1);

  cui_core_dispatch_text_area_changed (&notes, "Updated\r\nText");
  CUI_CHECK_EQ (ctx.text_changes, 1);
  CUI_CHECK_STR_EQ (cui_text_area_get_text (&notes), "Updated\nText");

  cui_core_dispatch_menu_command (mi_open._priv.command_id);
  cui_core_dispatch_menu_command (mi_ctx_copy._priv.command_id);
  CUI_CHECK_EQ (ctx.menu_clicks, 2);

  /* Checkable item toggles from true -> false -> true */
  CUI_CHECK (cui_menu_item_is_checked (&mi_wrap) == true);
  cui_core_dispatch_menu_command (mi_wrap._priv.command_id);
  CUI_CHECK (cui_menu_item_is_checked (&mi_wrap) == false);
  CUI_CHECK (ctx.last_checked == false);
  cui_core_dispatch_menu_command (mi_wrap._priv.command_id);
  CUI_CHECK (cui_menu_item_is_checked (&mi_wrap) == true);
  CUI_CHECK_EQ (ctx.check_toggles, 2);

  /* Verify dynamic UI scale updates fixed layout track (40u -> 80px at 2.0x)
   */
  CUI_CHECK_EQ (cui_set_scale (2.0f), CUI_OK);
  cui_core_dispatch_window_resize (&win, 800, 600);
  CUI_CHECK_EQ (btn_save.base._priv.last_rect.height, 80);

  cui_core_dispatch_window_close (&win);
  CUI_CHECK_EQ (ctx.closes, 1);

  /* Strict zero-leak check after cui_shutdown() */
  cui_shutdown ();
  CUI_CHECK_EQ (cui_debug_live_allocations (), 0);
  CUI_CHECK_EQ (cui_debug_live_bytes (), 0);
  CUI_CHECK_EQ (cui_debug_live_handles (), 0);
  return 0;
}

int
main (void)
{
  CUI_RUN_TEST (test_full_widget_menu_layout_and_zero_leaks);
  CUI_TEST_SUMMARY ();
}
