/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Portable C99 Windows UI Framework
 * Semantic versioning and public API contract definitions.
 */

#ifndef CUI_VERSION_H
#define CUI_VERSION_H

/*
 * Semantic version of the Cui API.
 *
 * Versioning policy:
 * - Breaking changes to any control or layout contract increment
 *   CUI_VERSION_MINOR.
 * - Non-breaking bug fixes increment CUI_VERSION_PATCH.
 * - Major architectural milestones increment CUI_VERSION_MAJOR.
 * - Applications may inspect these macros or call cui_get_version() at
 * runtime.
 */
#define CUI_VERSION_MAJOR 0u
#define CUI_VERSION_MINOR 1u
#define CUI_VERSION_PATCH 0u
#define CUI_VERSION_STRING "0.1.0"

/*
 * Iteration 1 API Contract Constants
 *
 * These limits are enforced identically by the Cui API layer across all
 * supported platforms (from Windows NT 3.1 through Windows 11, and future
 * Windows 9x/ME backends).
 */

/* Maximum UTF-8 byte length (excluding NUL terminator) in a cui_text_area. */
#define CUI_TEXT_AREA_MAX_BYTES 32767u

/* Maximum UTF-8 byte length (excluding NUL terminator) for labels, buttons,
 * window titles, and menu item labels. */
#define CUI_SHORT_TEXT_MAX_BYTES 1023u

/* Maximum dimensions supported by a single cui_grid_layout or cui_form_layout.
 */
#define CUI_MAX_LAYOUT_TRACKS 32u
#define CUI_MAX_LAYOUT_ITEMS 128u

/* Maximum items per menu / submenu container. */
#define CUI_MAX_MENU_ITEMS 64u

/* Maximum image dimension (width or height in pixels) accepted by decoders. */
#define CUI_IMAGE_MAX_DIMENSION 4096u

/* Valid range for the framework-wide manual UI scale factor. */
#define CUI_SCALE_MIN 0.5f
#define CUI_SCALE_MAX 4.0f

#endif /* CUI_VERSION_H */
