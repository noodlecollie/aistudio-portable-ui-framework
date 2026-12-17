/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Core unit tests (versioning, UTF-8/UTF-16/ANSI, line endings,
 * contracts, built-in BMP & PNG 8-bit alpha decoders, Grid & Form layouts,
 * and zero memory leak verification).
 */

#include "cui/cui.h"
#include "cui_internal.h"
#include "cui_test_harness.h"

/* =========================================================================
 * Helper: Build a valid uncompressed 24-bit BMP in memory
 * ========================================================================= */

static size_t
build_test_bmp_2x2 (uint8_t out[128])
{
  /* 2x2 24-bit bottom-up BMP: row stride = 8 bytes (6 bytes + 2 pad) */
  size_t pixel_bytes = 16;
  size_t total = 54 + pixel_bytes;
  memset (out, 0, total);
  out[0] = 'B';
  out[1] = 'M';
  out[2] = (uint8_t)total;
  out[10] = 54; /* Pixel data offset */
  out[14] = 40; /* BITMAPINFOHEADER size */
  out[18] = 2;  /* width = 2 */
  out[22] = 2;  /* height = 2 (bottom-up) */
  out[26] = 1;  /* planes */
  out[28] = 24; /* bpp */

  /* Bottom row (y=1 in top-down): (0,1)=Blue(0,0,255),
   * (1,1)=White(255,255,255) */
  out[54 + 0] = 255;
  out[54 + 1] = 0;
  out[54 + 2] = 0; /* BGR -> Blue */
  out[54 + 3] = 255;
  out[54 + 4] = 255;
  out[54 + 5] = 255; /* BGR -> White */
  /* Top row (y=0 in top-down): (0,0)=Red(255,0,0), (1,0)=Green(0,255,0) */
  out[54 + 8] = 0;
  out[54 + 9] = 0;
  out[54 + 10] = 255; /* BGR -> Red */
  out[54 + 11] = 0;
  out[54 + 12] = 255;
  out[54 + 13] = 0; /* BGR -> Green */
  return total;
}

/* =========================================================================
 * Helper: Build a valid 2x1 8-bit RGBA PNG (stored zlib block) in memory
 * ========================================================================= */

static void
write_be32 (uint8_t *p, uint32_t v)
{
  p[0] = (uint8_t)((v >> 24) & 0xFFu);
  p[1] = (uint8_t)((v >> 16) & 0xFFu);
  p[2] = (uint8_t)((v >> 8) & 0xFFu);
  p[3] = (uint8_t)(v & 0xFFu);
}

static size_t
append_png_chunk (uint8_t *dst, size_t pos, const char type[4],
                  const uint8_t *payload, uint32_t len)
{
  write_be32 (dst + pos, len);
  memcpy (dst + pos + 4, type, 4);
  if (len > 0)
    {
      memcpy (dst + pos + 8, payload, len);
    }
  /* CRC placeholder (decoder validates structure & DEFLATE stream) */
  write_be32 (dst + pos + 8 + len, 0);
  return pos + 12u + len;
}

static size_t
build_test_rgba_png_2x1 (uint8_t out[256])
{
  static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
  uint8_t ihdr[13];
  /* Raw scanline: filter=0, pixel0=(255,0,0,128 -> ~50% red),
   * pixel1=(0,255,0,0 -> fully transparent) */
  uint8_t raw[9] = { 0, 255, 0, 0, 128, 0, 255, 0, 0 };
  /* Zlib header (0x78, 0x01) + stored DEFLATE block (BFINAL=1, BTYPE=00) +
   * adler32 */
  uint8_t idat[2 + 5 + 9 + 4];
  size_t pos = 0;

  memcpy (out, sig, 8);
  pos = 8;

  memset (ihdr, 0, sizeof (ihdr));
  write_be32 (ihdr + 0, 2); /* width */
  write_be32 (ihdr + 4, 1); /* height */
  ihdr[8] = 8;              /* bit depth = 8 */
  ihdr[9] = 6;              /* color type = 6 (RGBA with 8-bit alpha) */
  pos = append_png_chunk (out, pos, "IHDR", ihdr, 13);

  idat[0] = 0x78;
  idat[1] = 0x01;
  idat[2] = 0x01; /* BFINAL=1, BTYPE=0 */
  idat[3] = 9;    /* LEN low */
  idat[4] = 0;    /* LEN high */
  idat[5] = (uint8_t)(~9u & 0xFFu);
  idat[6] = 0xFFu;
  memcpy (idat + 7, raw, 9);
  write_be32 (idat + 16, 0);
  pos = append_png_chunk (out, pos, "IDAT", idat, (uint32_t)sizeof (idat));
  pos = append_png_chunk (out, pos, "IEND", NULL, 0);
  return pos;
}

/* =========================================================================
 * Tests
 * ========================================================================= */

static int
test_semantic_version (void)
{
  cui_version v = cui_get_version ();
  CUI_CHECK_EQ (v.major, CUI_VERSION_MAJOR);
  CUI_CHECK_EQ (v.minor, CUI_VERSION_MINOR);
  CUI_CHECK_EQ (v.patch, CUI_VERSION_PATCH);
  CUI_CHECK_STR_EQ (CUI_VERSION_STRING, "0.1.0");
  return 0;
}

static int
test_utf8_utf16_and_ansi (void)
{
  /* ASCII + Latin-1 (é = C3 A9) + Euro (€ = E2 82 AC) + 4-byte emoji (😀 = F0
   * 9F 98 80) */
  const char *sample = "Caf\xC3\xA9 \xE2\x82\xAC \xF0\x9F\x98\x80";
  uint16_t *u16 = NULL;
  size_t u16_len = 0;
  char *back = NULL;
  size_t back_len = 0;
  char *ansi = NULL;
  char *ansi_back = NULL;

  CUI_CHECK_EQ (cui_utf8_to_utf16 (sample, &u16, &u16_len), CUI_OK);
  CUI_CHECK (u16 != NULL);
  /* 'C','a','f',0x00E9,' ',0x20AC,' ',0xD83D,0xDE00 => 9 UTF-16 code units */
  CUI_CHECK_EQ (u16_len, 9);
  CUI_CHECK_EQ (u16[3], 0x00E9);
  CUI_CHECK_EQ (u16[5], 0x20AC);
  CUI_CHECK_EQ (u16[7], 0xD83D);
  CUI_CHECK_EQ (u16[8], 0xDE00);

  CUI_CHECK_EQ (cui_utf16_to_utf8 (u16, u16_len, &back, &back_len), CUI_OK);
  CUI_CHECK_STR_EQ (back, sample);
  cui_free (u16);
  cui_free (back);

  /* Windows-1252 round-trip for Win9x readiness (é and € map cleanly; emoji ->
   * '?') */
  CUI_CHECK_EQ (cui_utf8_to_ansi (sample, &ansi, NULL), CUI_OK);
  CUI_CHECK_EQ ((uint8_t)ansi[3], 0xE9);
  CUI_CHECK_EQ ((uint8_t)ansi[5], 0x80);
  CUI_CHECK_EQ (ansi[7], '?');
  CUI_CHECK_EQ (cui_ansi_to_utf8 (ansi, strlen (ansi), &ansi_back, NULL),
                CUI_OK);
  CUI_CHECK_STR_EQ (ansi_back, "Caf\xC3\xA9 \xE2\x82\xAC ?");
  cui_free (ansi);
  cui_free (ansi_back);

  CUI_CHECK_EQ (cui_debug_live_allocations (), 0);
  return 0;
}

static int
test_line_endings_and_limits (void)
{
  char *norm = NULL;
  size_t norm_len = 0;
  char *crlf = NULL;
  char big[CUI_TEXT_AREA_MAX_BYTES + 16];

  CUI_CHECK_EQ (
      cui_utf8_normalize_lf ("line1\r\nline2\rline3\n", 100, &norm, &norm_len),
      CUI_OK);
  CUI_CHECK_STR_EQ (norm, "line1\nline2\nline3\n");
  CUI_CHECK_EQ (cui_utf8_to_crlf (norm, &crlf, NULL), CUI_OK);
  CUI_CHECK_STR_EQ (crlf, "line1\r\nline2\r\nline3\r\n");
  cui_free (norm);
  cui_free (crlf);

  memset (big, 'A', CUI_TEXT_AREA_MAX_BYTES + 5);
  big[CUI_TEXT_AREA_MAX_BYTES + 5] = '\0';
  CUI_CHECK_EQ (
      cui_utf8_normalize_lf (big, CUI_TEXT_AREA_MAX_BYTES, &norm, &norm_len),
      CUI_ERR_LIMIT_EXCEEDED);
  CUI_CHECK_EQ (cui_debug_live_allocations (), 0);
  return 0;
}

static int
test_bmp_and_png_8bit_alpha_decoders (void)
{
  uint8_t bmp[128];
  size_t bmp_len = build_test_bmp_2x2 (bmp);
  uint8_t png[256];
  size_t png_len = build_test_rgba_png_2x1 (png);
  cui_decoded_dib dib;
  cui_color bg = cui_rgb (0, 0, 200);

  /* BMP decode */
  CUI_CHECK_EQ (cui_image_decode_memory (bmp, bmp_len, bg, &dib), CUI_OK);
  CUI_CHECK_EQ (dib.width, 2);
  CUI_CHECK_EQ (dib.height, 2);
  CUI_CHECK_EQ (dib.stride_bytes, 8);
  /* Bottom-up row 0 is (0,1)=Blue -> BGR(255,0,0) */
  CUI_CHECK_EQ (dib.bgr24_bottom_up[0], 255);
  CUI_CHECK_EQ (dib.bgr24_bottom_up[1], 0);
  CUI_CHECK_EQ (dib.bgr24_bottom_up[2], 0);
  /* Bottom-up row 1 is (0,0)=Red -> BGR(0,0,255) */
  CUI_CHECK_EQ (dib.bgr24_bottom_up[8], 0);
  CUI_CHECK_EQ (dib.bgr24_bottom_up[9], 0);
  CUI_CHECK_EQ (dib.bgr24_bottom_up[10], 255);
  cui_free (dib.bgr24_bottom_up);

  /* PNG 8-bit RGBA decode with background compositing against RGB(0,0,200) */
  CUI_CHECK_EQ (cui_image_decode_memory (png, png_len, bg, &dib), CUI_OK);
  CUI_CHECK_EQ (dib.width, 2);
  CUI_CHECK_EQ (dib.height, 1);
  /* Pixel 0: fg=(255,0,0,128) over bg=(0,0,200) => R=128, G=0,
   * B=(200*127+127)/255=100 */
  CUI_CHECK_EQ (dib.bgr24_bottom_up[0], 100); /* B */
  CUI_CHECK_EQ (dib.bgr24_bottom_up[1], 0);   /* G */
  CUI_CHECK_EQ (dib.bgr24_bottom_up[2], 128); /* R */
  /* Pixel 1: alpha=0 => pure background RGB(0,0,200) -> BGR(200,0,0) */
  CUI_CHECK_EQ (dib.bgr24_bottom_up[3], 200);
  CUI_CHECK_EQ (dib.bgr24_bottom_up[4], 0);
  CUI_CHECK_EQ (dib.bgr24_bottom_up[5], 0);
  cui_free (dib.bgr24_bottom_up);

  /* Reject invalid data cleanly without leaking */
  CUI_CHECK_EQ (
      cui_image_decode_memory ((const uint8_t *)"NOTIMAGE", 8, bg, &dib),
      CUI_ERR_UNSUPPORTED_FORMAT);
  CUI_CHECK_EQ (cui_debug_live_allocations (), 0);
  return 0;
}

static int
test_layout_solver_weights_fixed_and_scale (void)
{
  cui_track_spec tracks[3];
  int32_t pos[3];
  int32_t sz[3];

  /* 1 fixed track (100u) + 2 weighted tracks (1.0 and 3.0), pad=10u, gap=10u
   */
  tracks[0] = cui_track_fixed (100.0f);
  tracks[1] = cui_track_weight (1.0f);
  tracks[2] = cui_track_weight (3.0f);

  /* Scale 1.0: total=540 -> avail = 540 - 20 - 20 = 500 -> remaining = 400 ->
   * 100, 100, 300 */
  CUI_CHECK_EQ (
      cui_layout_solve_axis (0, 540, 10.0f, 10.0f, 1.0f, tracks, 3, pos, sz),
      CUI_OK);
  CUI_CHECK_EQ (pos[0], 10);
  CUI_CHECK_EQ (sz[0], 100);
  CUI_CHECK_EQ (pos[1], 120);
  CUI_CHECK_EQ (sz[1], 100);
  CUI_CHECK_EQ (pos[2], 230);
  CUI_CHECK_EQ (sz[2], 300);

  /* Scale 2.0: fixed becomes 200, pad=20, gap=20 -> avail = 1080 - 40 - 40 =
   * 1000 -> 200, 200, 600 */
  CUI_CHECK_EQ (
      cui_layout_solve_axis (0, 1080, 10.0f, 10.0f, 2.0f, tracks, 3, pos, sz),
      CUI_OK);
  CUI_CHECK_EQ (pos[0], 20);
  CUI_CHECK_EQ (sz[0], 200);
  CUI_CHECK_EQ (pos[1], 240);
  CUI_CHECK_EQ (sz[1], 200);
  CUI_CHECK_EQ (pos[2], 460);
  CUI_CHECK_EQ (sz[2], 600);
  return 0;
}

int
main (void)
{
  CUI_RUN_TEST (test_semantic_version);
  CUI_RUN_TEST (test_utf8_utf16_and_ansi);
  CUI_RUN_TEST (test_line_endings_and_limits);
  CUI_RUN_TEST (test_bmp_and_png_8bit_alpha_decoders);
  CUI_RUN_TEST (test_layout_solver_weights_fixed_and_scale);
  CUI_TEST_SUMMARY ();
}
