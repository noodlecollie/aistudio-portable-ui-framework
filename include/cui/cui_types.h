/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Portable C99 Windows UI Framework
 * Fundamental types, units, colors, and status codes.
 */

#ifndef CUI_TYPES_H
#define CUI_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

  /*
   * DPI-independent UI measurement unit.
   * At cui_get_scale() == 1.0f, 1.0 cui_unit maps to 1 physical pixel.
   */
  typedef float cui_unit;

  /* Status codes returned by Cui API functions. */
  typedef enum cui_result
  {
    CUI_OK = 0,
    CUI_ERR_INVALID_ARG = -1,
    CUI_ERR_NOT_INITIALIZED = -2,
    CUI_ERR_ALREADY_INITIALIZED = -3,
    CUI_ERR_OUT_OF_MEMORY = -4,
    CUI_ERR_PLATFORM = -5,
    CUI_ERR_LIMIT_EXCEEDED = -6,
    CUI_ERR_UNSUPPORTED_FORMAT = -7,
    CUI_ERR_CORRUPT_DATA = -8,
    CUI_ERR_IO = -9,
    CUI_ERR_STATE = -10
  } cui_result;

  /* Horizontal text alignment for labels and layout cells. */
  typedef enum cui_align
  {
    CUI_ALIGN_LEFT = 0,
    CUI_ALIGN_CENTER = 1,
    CUI_ALIGN_RIGHT = 2
  } cui_align;

  /* Runtime semantic version structure. */
  typedef struct cui_version
  {
    uint32_t major;
    uint32_t minor;
    uint32_t patch;
  } cui_version;

  /* 24-bit RGB color (0..255 per channel). */
  typedef struct cui_color
  {
    uint8_t r;
    uint8_t g;
    uint8_t b;
  } cui_color;

  /* Convenience helper to construct a cui_color in strict C99. */
  static inline cui_color
  cui_rgb (uint8_t r, uint8_t g, uint8_t b)
  {
    cui_color c;
    c.r = r;
    c.g = g;
    c.b = b;
    return c;
  }

  /* Rectangle in physical pixels (computed by layout solver / platform). */
  typedef struct cui_rect
  {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
  } cui_rect;

  /* Size in DPI-independent units. */
  typedef struct cui_size
  {
    cui_unit width;
    cui_unit height;
  } cui_size;

  /* Control kind discriminator used by layouts and internal dispatch. */
  typedef enum cui_widget_kind
  {
    CUI_WIDGET_NONE = 0,
    CUI_WIDGET_LABEL = 1,
    CUI_WIDGET_BUTTON = 2,
    CUI_WIDGET_TEXT_AREA = 3,
    CUI_WIDGET_IMAGE = 4,
    CUI_WIDGET_GRID_LAYOUT = 5,
    CUI_WIDGET_FORM_LAYOUT = 6
  } cui_widget_kind;

  /*
   * Common widget header embedded as the first member of every control and
   * layout struct so layouts can host controls and nested layouts uniformly.
   *
   * WARNING: Modifying any field inside `_priv` directly from application code
   * is a programmer error and results in undefined behavior.
   */
  typedef struct cui_widget_header
  {
    struct
    {
      cui_widget_kind kind;
      void *native_handle;
      void *owner_window;
      cui_rect last_rect;
      bool created;
      bool visible;
      bool enabled;
      uint32_t control_id;
    } _priv;
  } cui_widget_header;

#ifdef __cplusplus
}
#endif

#endif /* CUI_TYPES_H */
