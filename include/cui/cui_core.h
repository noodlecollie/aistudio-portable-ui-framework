/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Portable C99 Windows UI Framework
 * Core framework lifecycle, global UI scale, event loop, and diagnostics.
 */

#ifndef CUI_CORE_H
#define CUI_CORE_H

#include "cui/cui_types.h"
#include "cui/cui_version.h"

#ifdef __cplusplus
extern "C"
{
#endif

  struct cui_window;

  /* Returns the compiled semantic version of Cui. */
  cui_version cui_get_version (void);

  /*
   * Initializes the Cui framework and underlying platform subsystem.
   * Does not require any specific application entry point (main/WinMain).
   */
  cui_result cui_init (void);

  /*
   * Shuts down the Cui framework and frees ALL internally allocated memory and
   * OS handles owned by the framework.
   *
   * Must be called before application exit. After cui_shutdown() returns,
   * cui_debug_live_allocations() and cui_debug_live_handles() are guaranteed
   * to be zero.
   */
  void cui_shutdown (void);

  /*
   * Sets the framework-wide manual UI scale factor (clamped/validated within
   * [CUI_SCALE_MIN, CUI_SCALE_MAX]). Immediately updates active windows and
   * re-solves layouts.
   */
  cui_result cui_set_scale (float scale);

  /* Returns the current framework-wide manual UI scale factor (default 1.0f).
   */
  float cui_get_scale (void);

  /* Converts DPI-independent units to physical pixels using the current scale.
   */
  int32_t cui_scale_units (cui_unit units);

  /*
   * Runs the callback-driven UI event loop until cui_quit() is called or the
   * top-level window is closed.
   */
  cui_result cui_run (struct cui_window *window);

  /* Requests termination of the active cui_run() event loop. */
  void cui_quit (void);

  /*
   * Processes all currently pending platform events without blocking.
   * Primarily useful for custom application loops and automated tests.
   */
  cui_result cui_poll_events (struct cui_window *window);

  /*
   * Diagnostic counters for automated leak verification tests.
   * Return the count of live internal heap allocations and live tracked OS
   * handles (HWND, HMENU, HBITMAP, HFONT, etc.).
   */
  size_t cui_debug_live_allocations (void);
  size_t cui_debug_live_bytes (void);
  size_t cui_debug_live_handles (void);

#ifdef __cplusplus
}
#endif

#endif /* CUI_CORE_H */
