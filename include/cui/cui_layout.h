/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Portable C99 Windows UI Framework
 * Adaptive Grid and Form Layout helpers.
 *
 * Sizing model (Iteration 1):
 * - Every row and column track has a proportional weight (default 1.0f).
 * - Any track may specify an optional fixed size override in DPI-independent
 *   units (`fixed_size > 0.0f`).
 * - Fixed tracks claim their scaled pixel size first; remaining space is
 *   distributed proportionally across all non-fixed tracks.
 */

#ifndef CUI_LAYOUT_H
#define CUI_LAYOUT_H

#include "cui/cui_types.h"
#include "cui/cui_version.h"

#ifdef __cplusplus
extern "C"
{
#endif

  /* Track sizing rule for a row or column. */
  typedef struct cui_track_spec
  {
    float weight;        /* Proportional weight when fixed_size <= 0.0f */
    cui_unit fixed_size; /* If > 0.0f, overrides weight with a fixed
                            DPI-independent size */
  } cui_track_spec;

  static inline cui_track_spec
  cui_track_weight (float weight)
  {
    cui_track_spec spec;
    spec.weight = weight > 0.0f ? weight : 1.0f;
    spec.fixed_size = 0.0f;
    return spec;
  }

  static inline cui_track_spec
  cui_track_fixed (cui_unit units)
  {
    cui_track_spec spec;
    spec.weight = 0.0f;
    spec.fixed_size = units > 0.0f ? units : 0.0f;
    return spec;
  }

  /* =========================================================================
   * Grid Layout
   * =========================================================================
   */

  typedef struct cui_grid_item
  {
    cui_widget_header *widget;
    uint32_t row;
    uint32_t col;
    uint32_t row_span;
    uint32_t col_span;
  } cui_grid_item;

  typedef struct cui_grid_layout
  {
    cui_widget_header base;

    /* Public configuration fields (safe to set directly before layout) */
    cui_unit padding; /* Outer margin in DPI-independent units */
    cui_unit gap_x;   /* Horizontal spacing between columns in DPI-independent
                         units */
    cui_unit
        gap_y; /* Vertical spacing between rows in DPI-independent units */

    /* Private framework state - DO NOT MODIFY EXTERNALLY */
    struct
    {
      uint32_t row_count;
      uint32_t col_count;
      cui_track_spec rows[CUI_MAX_LAYOUT_TRACKS];
      cui_track_spec cols[CUI_MAX_LAYOUT_TRACKS];
      cui_grid_item items[CUI_MAX_LAYOUT_ITEMS];
      size_t item_count;
    } _priv;
  } cui_grid_layout;

  cui_result cui_grid_init (cui_grid_layout *grid, uint32_t rows,
                            uint32_t cols);
  cui_result cui_grid_set_row (cui_grid_layout *grid, uint32_t row,
                               cui_track_spec spec);
  cui_result cui_grid_set_col (cui_grid_layout *grid, uint32_t col,
                               cui_track_spec spec);
  cui_result cui_grid_add (cui_grid_layout *grid, cui_widget_header *widget,
                           uint32_t row, uint32_t col);
  cui_result cui_grid_add_span (cui_grid_layout *grid,
                                cui_widget_header *widget, uint32_t row,
                                uint32_t col, uint32_t row_span,
                                uint32_t col_span);

  /* =========================================================================
   * Form Layout (2-Column Label + Control Helper)
   * =========================================================================
   */

  typedef struct cui_form_row
  {
    cui_widget_header *label_widget;
    cui_widget_header *field_widget;
    cui_track_spec row_spec;
  } cui_form_row;

  typedef struct cui_form_layout
  {
    cui_widget_header base;

    /* Public configuration fields */
    cui_unit padding;         /* Outer padding in DPI-independent units */
    cui_unit col_gap;         /* Gap between label and field columns */
    cui_unit row_gap;         /* Gap between rows */
    cui_track_spec label_col; /* Weight or fixed override for label column */
    cui_track_spec field_col; /* Weight or fixed override for field column */

    /* Private framework state - DO NOT MODIFY EXTERNALLY */
    struct
    {
      cui_form_row rows[CUI_MAX_LAYOUT_TRACKS];
      size_t row_count;
    } _priv;
  } cui_form_layout;

  cui_result cui_form_init (cui_form_layout *form);
  cui_result cui_form_add_row (cui_form_layout *form,
                               cui_widget_header *label_widget,
                               cui_widget_header *field_widget,
                               cui_track_spec row_spec);

  /* =========================================================================
   * Pure Layout Solver (Also Directly Testable Without OS Windows)
   * =========================================================================
   */

  /*
   * Computes track positions and sizes along a single axis (horizontal or
   * vertical) given total pixel extent, scale factor, spacing in units, and
   * track specifications.
   */
  cui_result cui_layout_solve_axis (int32_t origin_px, int32_t total_px,
                                    cui_unit padding_units, cui_unit gap_units,
                                    float scale, const cui_track_spec *tracks,
                                    uint32_t count, int32_t *out_pos,
                                    int32_t *out_size);

#ifdef __cplusplus
}
#endif

#endif /* CUI_LAYOUT_H */
