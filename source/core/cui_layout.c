/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Platform-independent Grid & Form layout solver.
 */

#include "cui_internal.h"
#include <string.h>

static int32_t
round_scale (cui_unit units, float scale)
{
  float v = units * scale;
  if (v <= 0.0f)
    {
      return 0;
    }
  return (int32_t)(v + 0.5f);
}

cui_result
cui_layout_solve_axis (int32_t origin_px, int32_t total_px,
                       cui_unit padding_units, cui_unit gap_units, float scale,
                       const cui_track_spec *tracks, uint32_t count,
                       int32_t *out_pos, int32_t *out_size)
{
  int32_t pad_px;
  int32_t gap_px;
  int32_t avail_px;
  int32_t fixed_sum = 0;
  float weight_sum = 0.0f;
  int32_t remaining_px;
  int32_t distributed_px = 0;
  uint32_t last_weighted = count;
  uint32_t i;
  int32_t cursor;

  if (!tracks || !out_pos || !out_size || count == 0
      || count > CUI_MAX_LAYOUT_TRACKS)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (scale <= 0.0f)
    {
      return CUI_ERR_INVALID_ARG;
    }

  pad_px = round_scale (padding_units, scale);
  gap_px = round_scale (gap_units, scale);

  avail_px = total_px - (2 * pad_px) - ((int32_t)(count - 1u) * gap_px);
  if (avail_px < 0)
    {
      avail_px = 0;
    }

  for (i = 0; i < count; ++i)
    {
      if (tracks[i].fixed_size > 0.0f)
        {
          int32_t sz = round_scale (tracks[i].fixed_size, scale);
          out_size[i] = sz;
          fixed_sum += sz;
        }
      else
        {
          float w = (tracks[i].weight > 0.0f) ? tracks[i].weight : 1.0f;
          out_size[i] = 0;
          weight_sum += w;
          last_weighted = i;
        }
    }

  remaining_px = avail_px - fixed_sum;
  if (remaining_px < 0)
    {
      remaining_px = 0;
    }

  if (weight_sum > 0.0f)
    {
      for (i = 0; i < count; ++i)
        {
          if (tracks[i].fixed_size <= 0.0f)
            {
              float w = (tracks[i].weight > 0.0f) ? tracks[i].weight : 1.0f;
              int32_t sz;
              if (i == last_weighted)
                {
                  sz = remaining_px - distributed_px;
                  if (sz < 0)
                    {
                      sz = 0;
                    }
                }
              else
                {
                  sz = (int32_t)(((double)remaining_px * (double)w)
                                 / (double)weight_sum);
                  distributed_px += sz;
                }
              out_size[i] = sz;
            }
        }
    }

  cursor = origin_px + pad_px;
  for (i = 0; i < count; ++i)
    {
      out_pos[i] = cursor;
      cursor += out_size[i] + gap_px;
    }
  return CUI_OK;
}

/* =========================================================================
 * Grid Layout API
 * ========================================================================= */

cui_result
cui_grid_init (cui_grid_layout *grid, uint32_t rows, uint32_t cols)
{
  uint32_t i;

  if (!grid || rows == 0 || cols == 0 || rows > CUI_MAX_LAYOUT_TRACKS
      || cols > CUI_MAX_LAYOUT_TRACKS)
    {
      return CUI_ERR_INVALID_ARG;
    }

  memset (grid, 0, sizeof (*grid));
  grid->base._priv.kind = CUI_WIDGET_GRID_LAYOUT;
  grid->base._priv.visible = true;
  grid->base._priv.enabled = true;
  grid->padding = 8.0f;
  grid->gap_x = 8.0f;
  grid->gap_y = 8.0f;
  grid->_priv.row_count = rows;
  grid->_priv.col_count = cols;

  for (i = 0; i < rows; ++i)
    {
      grid->_priv.rows[i] = cui_track_weight (1.0f);
    }
  for (i = 0; i < cols; ++i)
    {
      grid->_priv.cols[i] = cui_track_weight (1.0f);
    }
  return CUI_OK;
}

cui_result
cui_grid_set_row (cui_grid_layout *grid, uint32_t row, cui_track_spec spec)
{
  if (!grid || row >= grid->_priv.row_count)
    {
      return CUI_ERR_INVALID_ARG;
    }
  grid->_priv.rows[row] = spec;
  return CUI_OK;
}

cui_result
cui_grid_set_col (cui_grid_layout *grid, uint32_t col, cui_track_spec spec)
{
  if (!grid || col >= grid->_priv.col_count)
    {
      return CUI_ERR_INVALID_ARG;
    }
  grid->_priv.cols[col] = spec;
  return CUI_OK;
}

cui_result
cui_grid_add_span (cui_grid_layout *grid, cui_widget_header *widget,
                   uint32_t row, uint32_t col, uint32_t row_span,
                   uint32_t col_span)
{
  cui_grid_item *item;

  if (!grid || !widget || row_span == 0 || col_span == 0)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (row >= grid->_priv.row_count || col >= grid->_priv.col_count
      || row + row_span > grid->_priv.row_count
      || col + col_span > grid->_priv.col_count)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (grid->_priv.item_count >= CUI_MAX_LAYOUT_ITEMS)
    {
      return CUI_ERR_LIMIT_EXCEEDED;
    }

  item = &grid->_priv.items[grid->_priv.item_count++];
  item->widget = widget;
  item->row = row;
  item->col = col;
  item->row_span = row_span;
  item->col_span = col_span;
  return CUI_OK;
}

cui_result
cui_grid_add (cui_grid_layout *grid, cui_widget_header *widget, uint32_t row,
              uint32_t col)
{
  return cui_grid_add_span (grid, widget, row, col, 1u, 1u);
}

/* =========================================================================
 * Form Layout API
 * ========================================================================= */

cui_result
cui_form_init (cui_form_layout *form)
{
  if (!form)
    {
      return CUI_ERR_INVALID_ARG;
    }
  memset (form, 0, sizeof (*form));
  form->base._priv.kind = CUI_WIDGET_FORM_LAYOUT;
  form->base._priv.visible = true;
  form->base._priv.enabled = true;
  form->padding = 8.0f;
  form->col_gap = 8.0f;
  form->row_gap = 6.0f;
  form->label_col = cui_track_fixed (120.0f);
  form->field_col = cui_track_weight (1.0f);
  return CUI_OK;
}

cui_result
cui_form_add_row (cui_form_layout *form, cui_widget_header *label_widget,
                  cui_widget_header *field_widget, cui_track_spec row_spec)
{
  cui_form_row *row;

  if (!form || (!label_widget && !field_widget))
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (form->_priv.row_count >= CUI_MAX_LAYOUT_TRACKS)
    {
      return CUI_ERR_LIMIT_EXCEEDED;
    }

  row = &form->_priv.rows[form->_priv.row_count++];
  row->label_widget = label_widget;
  row->field_widget = field_widget;
  row->row_spec = row_spec;
  return CUI_OK;
}

/* =========================================================================
 * Recursive Widget Realization & Layout Application
 * ========================================================================= */

cui_result
cui_layout_realize_tree (cui_window *win, cui_widget_header *node)
{
  size_t i;
  cui_result res;

  if (!win || !node)
    {
      return CUI_OK;
    }

  if (node->_priv.kind == CUI_WIDGET_GRID_LAYOUT)
    {
      cui_grid_layout *grid = (cui_grid_layout *)node;
      node->_priv.owner_window = win;
      node->_priv.created = true;
      for (i = 0; i < grid->_priv.item_count; ++i)
        {
          res = cui_layout_realize_tree (win, grid->_priv.items[i].widget);
          if (res != CUI_OK)
            {
              return res;
            }
        }
      return CUI_OK;
    }

  if (node->_priv.kind == CUI_WIDGET_FORM_LAYOUT)
    {
      cui_form_layout *form = (cui_form_layout *)node;
      node->_priv.owner_window = win;
      node->_priv.created = true;
      for (i = 0; i < form->_priv.row_count; ++i)
        {
          if (form->_priv.rows[i].label_widget)
            {
              res = cui_layout_realize_tree (win,
                                             form->_priv.rows[i].label_widget);
              if (res != CUI_OK)
                {
                  return res;
                }
            }
          if (form->_priv.rows[i].field_widget)
            {
              res = cui_layout_realize_tree (win,
                                             form->_priv.rows[i].field_widget);
              if (res != CUI_OK)
                {
                  return res;
                }
            }
        }
      return CUI_OK;
    }

  /* Leaf control */
  if (!node->_priv.created)
    {
      node->_priv.owner_window = win;
      if (node->_priv.control_id == 0)
        {
          node->_priv.control_id = g_cui.next_control_id++;
        }
      cui_core_register_widget (node);
      res = g_cui.backend->widget_create (win, node);
      if (res != CUI_OK)
        {
          return res;
        }
      node->_priv.created = true;
    }
  return CUI_OK;
}

cui_result
cui_layout_apply_tree (cui_widget_header *node, cui_rect bounds, float scale)
{
  if (!node)
    {
      return CUI_OK;
    }
  node->_priv.last_rect = bounds;

  if (node->_priv.kind == CUI_WIDGET_GRID_LAYOUT)
    {
      cui_grid_layout *grid = (cui_grid_layout *)node;
      int32_t col_pos[CUI_MAX_LAYOUT_TRACKS];
      int32_t col_size[CUI_MAX_LAYOUT_TRACKS];
      int32_t row_pos[CUI_MAX_LAYOUT_TRACKS];
      int32_t row_size[CUI_MAX_LAYOUT_TRACKS];
      size_t i;
      cui_result res;

      res = cui_layout_solve_axis (bounds.x, bounds.width, grid->padding,
                                   grid->gap_x, scale, grid->_priv.cols,
                                   grid->_priv.col_count, col_pos, col_size);
      if (res != CUI_OK)
        {
          return res;
        }
      res = cui_layout_solve_axis (bounds.y, bounds.height, grid->padding,
                                   grid->gap_y, scale, grid->_priv.rows,
                                   grid->_priv.row_count, row_pos, row_size);
      if (res != CUI_OK)
        {
          return res;
        }

      for (i = 0; i < grid->_priv.item_count; ++i)
        {
          const cui_grid_item *it = &grid->_priv.items[i];
          uint32_t end_col = it->col + it->col_span - 1u;
          uint32_t end_row = it->row + it->row_span - 1u;
          cui_rect cell;
          cell.x = col_pos[it->col];
          cell.y = row_pos[it->row];
          cell.width = (col_pos[end_col] + col_size[end_col]) - cell.x;
          cell.height = (row_pos[end_row] + row_size[end_row]) - cell.y;
          res = cui_layout_apply_tree (it->widget, cell, scale);
          if (res != CUI_OK)
            {
              return res;
            }
        }
      return CUI_OK;
    }

  if (node->_priv.kind == CUI_WIDGET_FORM_LAYOUT)
    {
      cui_form_layout *form = (cui_form_layout *)node;
      cui_track_spec cols[2];
      cui_track_spec rows[CUI_MAX_LAYOUT_TRACKS];
      int32_t col_pos[2];
      int32_t col_size[2];
      int32_t row_pos[CUI_MAX_LAYOUT_TRACKS];
      int32_t row_size[CUI_MAX_LAYOUT_TRACKS];
      size_t i;
      cui_result res;

      if (form->_priv.row_count == 0)
        {
          return CUI_OK;
        }

      cols[0] = form->label_col;
      cols[1] = form->field_col;
      for (i = 0; i < form->_priv.row_count; ++i)
        {
          rows[i] = form->_priv.rows[i].row_spec;
        }

      res = cui_layout_solve_axis (bounds.x, bounds.width, form->padding,
                                   form->col_gap, scale, cols, 2u, col_pos,
                                   col_size);
      if (res != CUI_OK)
        {
          return res;
        }
      res = cui_layout_solve_axis (
          bounds.y, bounds.height, form->padding, form->row_gap, scale, rows,
          (uint32_t)form->_priv.row_count, row_pos, row_size);
      if (res != CUI_OK)
        {
          return res;
        }

      for (i = 0; i < form->_priv.row_count; ++i)
        {
          if (form->_priv.rows[i].label_widget)
            {
              cui_rect r;
              r.x = col_pos[0];
              r.y = row_pos[i];
              r.width = col_size[0];
              r.height = row_size[i];
              res = cui_layout_apply_tree (form->_priv.rows[i].label_widget, r,
                                           scale);
              if (res != CUI_OK)
                {
                  return res;
                }
            }
          if (form->_priv.rows[i].field_widget)
            {
              cui_rect r;
              r.x = col_pos[1];
              r.y = row_pos[i];
              r.width = col_size[1];
              r.height = row_size[i];
              res = cui_layout_apply_tree (form->_priv.rows[i].field_widget, r,
                                           scale);
              if (res != CUI_OK)
                {
                  return res;
                }
            }
        }
      return CUI_OK;
    }

  if (node->_priv.created && g_cui.backend && g_cui.backend->widget_set_rect)
    {
      return g_cui.backend->widget_set_rect (node, bounds);
    }
  return CUI_OK;
}
