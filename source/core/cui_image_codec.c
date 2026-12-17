/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Built-in zero-dependency C99 BMP and PNG decoders.
 *
 * Supports:
 * - Uncompressed 24-bit and 32-bit BMP (top-down and bottom-up).
 * - PNG (non-interlaced, 8-bit depth: Grayscale, RGB, Palette,
 * Grayscale+Alpha, and RGBA with 8-bit alpha channel, plus tRNS chunk for
 * palette/RGB/gray).
 * - Composites 8-bit alpha against the control's background color at load time
 *   into a DWORD-aligned bottom-up 24-bit BGR DIB for identical rendering on
 *   Windows NT 3.1 through Windows 11.
 */

#include "cui_internal.h"
#include <string.h>

static uint16_t
read_le16 (const uint8_t *p)
{
  return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t
read_le32 (const uint8_t *p)
{
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}

static uint32_t
read_be32 (const uint8_t *p)
{
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16)
         | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint8_t
composite_channel (uint8_t fg, uint8_t bg, uint8_t alpha)
{
  uint32_t a = (uint32_t)alpha;
  uint32_t inv = 255u - a;
  return (uint8_t)((fg * a + bg * inv + 127u) / 255u);
}

static cui_result
alloc_dib_from_rgba (const uint8_t *rgba_top_down, uint32_t width,
                     uint32_t height, cui_color bg, cui_decoded_dib *out_dib)
{
  size_t stride;
  size_t total;
  uint8_t *dib;
  uint32_t y;

  if (width == 0 || height == 0 || width > CUI_IMAGE_MAX_DIMENSION
      || height > CUI_IMAGE_MAX_DIMENSION)
    {
      return CUI_ERR_LIMIT_EXCEEDED;
    }

  stride = (((size_t)width * 3u) + 3u) & ~((size_t)3u);
  if (stride > ((size_t)-1) / (size_t)height)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }
  total = stride * (size_t)height;
  dib = (uint8_t *)cui_calloc (1, total);
  if (!dib)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }

  for (y = 0; y < height; ++y)
    {
      const uint8_t *src_row
          = rgba_top_down + ((size_t)y * (size_t)width * 4u);
      /* Bottom-up DIB row order */
      uint8_t *dst_row = dib + ((size_t)(height - 1u - y) * stride);
      uint32_t x;
      for (x = 0; x < width; ++x)
        {
          uint8_t r = src_row[x * 4u + 0u];
          uint8_t g = src_row[x * 4u + 1u];
          uint8_t b = src_row[x * 4u + 2u];
          uint8_t a = src_row[x * 4u + 3u];
          dst_row[x * 3u + 0u] = composite_channel (b, bg.b, a);
          dst_row[x * 3u + 1u] = composite_channel (g, bg.g, a);
          dst_row[x * 3u + 2u] = composite_channel (r, bg.r, a);
        }
    }

  out_dib->width = width;
  out_dib->height = height;
  out_dib->stride_bytes = stride;
  out_dib->bgr24_bottom_up = dib;
  return CUI_OK;
}

/* =========================================================================
 * BMP Decoder (Uncompressed 24-bit and 32-bit DIB)
 * ========================================================================= */

static cui_result
decode_bmp (const uint8_t *data, size_t size, cui_color bg,
            cui_decoded_dib *out_dib)
{
  uint32_t pixel_offset;
  uint32_t dib_size;
  int32_t raw_w;
  int32_t raw_h;
  uint16_t planes;
  uint16_t bpp;
  uint32_t compression;
  uint32_t width;
  uint32_t height;
  bool top_down;
  size_t src_stride;
  uint8_t *rgba;
  uint32_t y;
  cui_result res;

  if (size < 54u || data[0] != 'B' || data[1] != 'M')
    {
      return CUI_ERR_CORRUPT_DATA;
    }

  pixel_offset = read_le32 (data + 10);
  dib_size = read_le32 (data + 14);
  if (dib_size < 40u || pixel_offset >= size)
    {
      return CUI_ERR_UNSUPPORTED_FORMAT;
    }

  raw_w = (int32_t)read_le32 (data + 18);
  raw_h = (int32_t)read_le32 (data + 22);
  planes = read_le16 (data + 26);
  bpp = read_le16 (data + 28);
  compression = read_le32 (data + 30);

  if (planes != 1u || compression != 0u || (bpp != 24u && bpp != 32u))
    {
      return CUI_ERR_UNSUPPORTED_FORMAT;
    }
  if (raw_w <= 0 || raw_h == 0)
    {
      return CUI_ERR_CORRUPT_DATA;
    }

  top_down = (raw_h < 0);
  width = (uint32_t)raw_w;
  height = top_down ? (uint32_t)(-(int64_t)raw_h) : (uint32_t)raw_h;

  if (width > CUI_IMAGE_MAX_DIMENSION || height > CUI_IMAGE_MAX_DIMENSION)
    {
      return CUI_ERR_LIMIT_EXCEEDED;
    }

  src_stride = (((size_t)width * ((size_t)bpp / 8u)) + 3u) & ~((size_t)3u);
  if (src_stride > (size - pixel_offset) / (size_t)height)
    {
      return CUI_ERR_CORRUPT_DATA;
    }

  rgba = (uint8_t *)cui_alloc ((size_t)width * (size_t)height * 4u);
  if (!rgba)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }

  for (y = 0; y < height; ++y)
    {
      uint32_t src_y = top_down ? y : (height - 1u - y);
      const uint8_t *src_row
          = data + pixel_offset + ((size_t)src_y * src_stride);
      uint8_t *dst_row = rgba + ((size_t)y * (size_t)width * 4u);
      uint32_t x;
      for (x = 0; x < width; ++x)
        {
          if (bpp == 24u)
            {
              dst_row[x * 4u + 0u] = src_row[x * 3u + 2u];
              dst_row[x * 4u + 1u] = src_row[x * 3u + 1u];
              dst_row[x * 4u + 2u] = src_row[x * 3u + 0u];
              dst_row[x * 4u + 3u] = 255u;
            }
          else
            {
              dst_row[x * 4u + 0u] = src_row[x * 4u + 2u];
              dst_row[x * 4u + 1u] = src_row[x * 4u + 1u];
              dst_row[x * 4u + 2u] = src_row[x * 4u + 0u];
              dst_row[x * 4u + 3u] = 255u;
            }
        }
    }

  res = alloc_dib_from_rgba (rgba, width, height, bg, out_dib);
  cui_free (rgba);
  return res;
}

/* =========================================================================
 * Minimal RFC 1950 / RFC 1951 (Zlib / DEFLATE) Inflate Implementation
 * ========================================================================= */

typedef struct cui_bit_reader
{
  const uint8_t *data;
  size_t size;
  size_t byte_pos;
  uint32_t bit_buf;
  int bit_count;
} cui_bit_reader;

static bool
br_ensure (cui_bit_reader *br, int bits)
{
  while (br->bit_count < bits)
    {
      if (br->byte_pos >= br->size)
        {
          return false;
        }
      br->bit_buf |= ((uint32_t)br->data[br->byte_pos++]) << br->bit_count;
      br->bit_count += 8;
    }
  return true;
}

static bool
br_read_bits (cui_bit_reader *br, int bits, uint32_t *out_val)
{
  if (bits == 0)
    {
      *out_val = 0;
      return true;
    }
  if (!br_ensure (br, bits))
    {
      return false;
    }
  *out_val = br->bit_buf & ((1u << bits) - 1u);
  br->bit_buf >>= bits;
  br->bit_count -= bits;
  return true;
}

static void
br_align_byte (cui_bit_reader *br)
{
  int discard = br->bit_count & 7;
  if (discard > 0)
    {
      br->bit_buf >>= discard;
      br->bit_count -= discard;
    }
}

#define CUI_HUFF_MAX_BITS 15
#define CUI_HUFF_MAX_SYMS 288

typedef struct cui_huff_tree
{
  uint16_t counts[CUI_HUFF_MAX_BITS + 1];
  uint16_t symbols[CUI_HUFF_MAX_SYMS];
  int max_bits;
} cui_huff_tree;

static bool
huff_build (cui_huff_tree *tree, const uint8_t *lengths, int num_syms)
{
  uint16_t offsets[CUI_HUFF_MAX_BITS + 1];
  int i;
  int sum = 0;

  memset (tree->counts, 0, sizeof (tree->counts));
  tree->max_bits = 0;

  for (i = 0; i < num_syms; ++i)
    {
      if (lengths[i] > CUI_HUFF_MAX_BITS)
        {
          return false;
        }
      if (lengths[i] > 0)
        {
          tree->counts[lengths[i]]++;
          if (lengths[i] > tree->max_bits)
            {
              tree->max_bits = lengths[i];
            }
        }
    }

  offsets[0] = 0;
  for (i = 1; i <= CUI_HUFF_MAX_BITS; ++i)
    {
      offsets[i] = (uint16_t)sum;
      sum += tree->counts[i];
    }
  if (sum > CUI_HUFF_MAX_SYMS)
    {
      return false;
    }

  for (i = 0; i < num_syms; ++i)
    {
      if (lengths[i] > 0)
        {
          tree->symbols[offsets[lengths[i]]++] = (uint16_t)i;
        }
    }
  return true;
}

static bool
huff_decode (cui_bit_reader *br, const cui_huff_tree *tree, int *out_sym)
{
  int code = 0;
  int first = 0;
  int index = 0;
  int len;

  for (len = 1; len <= tree->max_bits; ++len)
    {
      uint32_t bit = 0;
      int count;
      if (!br_read_bits (br, 1, &bit))
        {
          return false;
        }
      code = (code << 1) | (int)bit;
      count = (int)tree->counts[len];
      if (code - count < first)
        {
          *out_sym = (int)tree->symbols[index + (code - first)];
          return true;
        }
      index += count;
      first = (first + count) << 1;
    }
  return false;
}

static bool
out_append_byte (uint8_t **buf, size_t *len, size_t *cap, uint8_t b,
                 size_t max_out)
{
  if (*len >= max_out)
    {
      return false;
    }
  if (*len >= *cap)
    {
      size_t new_cap = (*cap == 0) ? 4096u : (*cap * 2u);
      uint8_t *nb;
      if (new_cap > max_out)
        {
          new_cap = max_out;
        }
      nb = (uint8_t *)cui_realloc (*buf, new_cap);
      if (!nb)
        {
          return false;
        }
      *buf = nb;
      *cap = new_cap;
    }
  (*buf)[(*len)++] = b;
  return true;
}

static bool
inflate_huffman_block (cui_bit_reader *br, const cui_huff_tree *litlen_tree,
                       const cui_huff_tree *dist_tree, uint8_t **out_buf,
                       size_t *out_len, size_t *out_cap, size_t max_out)
{
  static const uint16_t len_base[29]
      = { 3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
          31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
  static const uint8_t len_extra[29]
      = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
          2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
  static const uint16_t dist_base[30]
      = { 1,    2,    3,    4,    5,    7,    9,    13,    17,    25,
          33,   49,   65,   97,   129,  193,  257,  385,   513,   769,
          1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
  static const uint8_t dist_extra[30]
      = { 0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
          6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };

  for (;;)
    {
      int sym = 0;
      if (!huff_decode (br, litlen_tree, &sym))
        {
          return false;
        }
      if (sym < 256)
        {
          if (!out_append_byte (out_buf, out_len, out_cap, (uint8_t)sym,
                                max_out))
            {
              return false;
            }
        }
      else if (sym == 256)
        {
          return true;
        }
      else if (sym <= 285)
        {
          int lidx = sym - 257;
          uint32_t extra = 0;
          uint32_t match_len;
          int dsym = 0;
          uint32_t match_dist;
          uint32_t k;

          if (!br_read_bits (br, (int)len_extra[lidx], &extra))
            {
              return false;
            }
          match_len = (uint32_t)len_base[lidx] + extra;

          if (!huff_decode (br, dist_tree, &dsym) || dsym < 0 || dsym >= 30)
            {
              return false;
            }
          extra = 0;
          if (!br_read_bits (br, (int)dist_extra[dsym], &extra))
            {
              return false;
            }
          match_dist = (uint32_t)dist_base[dsym] + extra;
          if (match_dist == 0 || (size_t)match_dist > *out_len)
            {
              return false;
            }

          for (k = 0; k < match_len; ++k)
            {
              uint8_t b = (*out_buf)[*out_len - (size_t)match_dist];
              if (!out_append_byte (out_buf, out_len, out_cap, b, max_out))
                {
                  return false;
                }
            }
        }
      else
        {
          return false;
        }
    }
}

static cui_result
zlib_inflate (const uint8_t *zdata, size_t zsize, size_t expected_max,
              uint8_t **out_data, size_t *out_len)
{
  cui_bit_reader br;
  uint8_t *buf = NULL;
  size_t len = 0;
  size_t cap = 0;
  uint8_t cmf;
  uint8_t flg;
  uint32_t bfinal = 0;

  if (zsize < 6u)
    {
      return CUI_ERR_CORRUPT_DATA;
    }

  cmf = zdata[0];
  flg = zdata[1];
  if ((cmf & 0x0Fu) != 8u
      || ((((uint32_t)cmf << 8) | (uint32_t)flg) % 31u) != 0u)
    {
      return CUI_ERR_CORRUPT_DATA;
    }
  if ((flg & 0x20u) != 0u)
    {
      return CUI_ERR_UNSUPPORTED_FORMAT; /* Preset dictionary unsupported */
    }

  br.data = zdata + 2;
  br.size = zsize - 2;
  br.byte_pos = 0;
  br.bit_buf = 0;
  br.bit_count = 0;

  while (!bfinal)
    {
      uint32_t btype = 0;
      if (!br_read_bits (&br, 1, &bfinal) || !br_read_bits (&br, 2, &btype))
        {
          cui_free (buf);
          return CUI_ERR_CORRUPT_DATA;
        }

      if (btype == 0u)
        {
          uint32_t block_len = 0;
          uint32_t block_nlen = 0;
          uint32_t i;
          br_align_byte (&br);
          if (!br_read_bits (&br, 16, &block_len)
              || !br_read_bits (&br, 16, &block_nlen))
            {
              cui_free (buf);
              return CUI_ERR_CORRUPT_DATA;
            }
          if ((block_len & 0xFFFFu) != ((~block_nlen) & 0xFFFFu))
            {
              cui_free (buf);
              return CUI_ERR_CORRUPT_DATA;
            }
          for (i = 0; i < block_len; ++i)
            {
              uint32_t byte_val = 0;
              if (!br_read_bits (&br, 8, &byte_val)
                  || !out_append_byte (&buf, &len, &cap, (uint8_t)byte_val,
                                       expected_max))
                {
                  cui_free (buf);
                  return CUI_ERR_CORRUPT_DATA;
                }
            }
        }
      else if (btype == 1u)
        {
          uint8_t lit_lengths[288];
          uint8_t dist_lengths[32];
          cui_huff_tree lit_tree;
          cui_huff_tree dist_tree;
          int i;

          for (i = 0; i <= 143; ++i)
            lit_lengths[i] = 8;
          for (i = 144; i <= 255; ++i)
            lit_lengths[i] = 9;
          for (i = 256; i <= 279; ++i)
            lit_lengths[i] = 7;
          for (i = 280; i <= 287; ++i)
            lit_lengths[i] = 8;
          for (i = 0; i < 32; ++i)
            dist_lengths[i] = 5;

          if (!huff_build (&lit_tree, lit_lengths, 288)
              || !huff_build (&dist_tree, dist_lengths, 32)
              || !inflate_huffman_block (&br, &lit_tree, &dist_tree, &buf,
                                         &len, &cap, expected_max))
            {
              cui_free (buf);
              return CUI_ERR_CORRUPT_DATA;
            }
        }
      else if (btype == 2u)
        {
          static const uint8_t cl_order[19]
              = { 16, 17, 18, 0, 8,  7, 9,  6, 10, 5,
                  11, 4,  12, 3, 13, 2, 14, 1, 15 };
          uint32_t hlit = 0, hdist = 0, hclen = 0;
          uint8_t cl_lengths[19];
          uint8_t lengths[288 + 32];
          cui_huff_tree cl_tree;
          cui_huff_tree lit_tree;
          cui_huff_tree dist_tree;
          uint32_t i;
          uint32_t total_codes;

          if (!br_read_bits (&br, 5, &hlit) || !br_read_bits (&br, 5, &hdist)
              || !br_read_bits (&br, 4, &hclen))
            {
              cui_free (buf);
              return CUI_ERR_CORRUPT_DATA;
            }
          hlit += 257u;
          hdist += 1u;
          hclen += 4u;
          if (hlit > 286u || hdist > 30u)
            {
              cui_free (buf);
              return CUI_ERR_CORRUPT_DATA;
            }

          memset (cl_lengths, 0, sizeof (cl_lengths));
          for (i = 0; i < hclen; ++i)
            {
              uint32_t v = 0;
              if (!br_read_bits (&br, 3, &v))
                {
                  cui_free (buf);
                  return CUI_ERR_CORRUPT_DATA;
                }
              cl_lengths[cl_order[i]] = (uint8_t)v;
            }
          if (!huff_build (&cl_tree, cl_lengths, 19))
            {
              cui_free (buf);
              return CUI_ERR_CORRUPT_DATA;
            }

          total_codes = hlit + hdist;
          i = 0;
          while (i < total_codes)
            {
              int sym = 0;
              if (!huff_decode (&br, &cl_tree, &sym))
                {
                  cui_free (buf);
                  return CUI_ERR_CORRUPT_DATA;
                }
              if (sym < 16)
                {
                  lengths[i++] = (uint8_t)sym;
                }
              else if (sym == 16)
                {
                  uint32_t rep = 0;
                  uint8_t prev;
                  if (i == 0 || !br_read_bits (&br, 2, &rep))
                    {
                      cui_free (buf);
                      return CUI_ERR_CORRUPT_DATA;
                    }
                  rep += 3u;
                  prev = lengths[i - 1u];
                  while (rep-- > 0 && i < total_codes)
                    {
                      lengths[i++] = prev;
                    }
                }
              else if (sym == 17)
                {
                  uint32_t rep = 0;
                  if (!br_read_bits (&br, 3, &rep))
                    {
                      cui_free (buf);
                      return CUI_ERR_CORRUPT_DATA;
                    }
                  rep += 3u;
                  while (rep-- > 0 && i < total_codes)
                    {
                      lengths[i++] = 0;
                    }
                }
              else if (sym == 18)
                {
                  uint32_t rep = 0;
                  if (!br_read_bits (&br, 7, &rep))
                    {
                      cui_free (buf);
                      return CUI_ERR_CORRUPT_DATA;
                    }
                  rep += 11u;
                  while (rep-- > 0 && i < total_codes)
                    {
                      lengths[i++] = 0;
                    }
                }
              else
                {
                  cui_free (buf);
                  return CUI_ERR_CORRUPT_DATA;
                }
            }

          if (!huff_build (&lit_tree, lengths, (int)hlit)
              || !huff_build (&dist_tree, lengths + hlit, (int)hdist)
              || !inflate_huffman_block (&br, &lit_tree, &dist_tree, &buf,
                                         &len, &cap, expected_max))
            {
              cui_free (buf);
              return CUI_ERR_CORRUPT_DATA;
            }
        }
      else
        {
          cui_free (buf);
          return CUI_ERR_CORRUPT_DATA;
        }
    }

  *out_data = buf;
  *out_len = len;
  return CUI_OK;
}

/* =========================================================================
 * PNG Decoder (8-bit Grayscale, RGB, Palette, Grayscale+Alpha, RGBA)
 * ========================================================================= */

static uint8_t
paeth_predictor (int a, int b, int c)
{
  int p = a + b - c;
  int pa = p - a;
  int pb = p - b;
  int pc = p - c;
  if (pa < 0)
    pa = -pa;
  if (pb < 0)
    pb = -pb;
  if (pc < 0)
    pc = -pc;
  if (pa <= pb && pa <= pc)
    return (uint8_t)a;
  if (pb <= pc)
    return (uint8_t)b;
  return (uint8_t)c;
}

static cui_result
decode_png (const uint8_t *data, size_t size, cui_color bg,
            cui_decoded_dib *out_dib)
{
  static const uint8_t png_sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
  size_t pos = 8;
  bool have_ihdr = false;
  bool have_iend = false;
  uint32_t width = 0;
  uint32_t height = 0;
  uint8_t bit_depth = 0;
  uint8_t color_type = 0;

  uint8_t palette[256 * 3];
  size_t palette_entries = 0;
  uint8_t trns_alpha[256];
  bool has_trns = false;
  uint16_t trns_rgb[3] = { 0, 0, 0 };

  uint8_t *idat_buf = NULL;
  size_t idat_len = 0;

  size_t bpp = 0;
  size_t row_bytes = 0;
  size_t expected_raw = 0;
  uint8_t *raw = NULL;
  size_t raw_len = 0;
  uint8_t *rgba = NULL;
  uint32_t y;
  cui_result res;

  if (size < 33u || memcmp (data, png_sig, 8) != 0)
    {
      return CUI_ERR_CORRUPT_DATA;
    }

  memset (palette, 0, sizeof (palette));
  memset (trns_alpha, 255, sizeof (trns_alpha));

  while (pos + 12u <= size)
    {
      uint32_t chunk_len = read_be32 (data + pos);
      const uint8_t *ctype = data + pos + 4u;
      const uint8_t *cdata = data + pos + 8u;

      if (chunk_len > size - (pos + 12u))
        {
          cui_free (idat_buf);
          return CUI_ERR_CORRUPT_DATA;
        }

      if (memcmp (ctype, "IHDR", 4) == 0)
        {
          if (chunk_len != 13u || have_ihdr)
            {
              cui_free (idat_buf);
              return CUI_ERR_CORRUPT_DATA;
            }
          width = read_be32 (cdata + 0);
          height = read_be32 (cdata + 4);
          bit_depth = cdata[8];
          color_type = cdata[9];
          if (cdata[10] != 0 || cdata[11] != 0 || cdata[12] != 0)
            {
              cui_free (idat_buf);
              return CUI_ERR_UNSUPPORTED_FORMAT; /* Only standard
                                                    non-interlaced */
            }
          if (bit_depth != 8u
              || (color_type != 0u && color_type != 2u && color_type != 3u
                  && color_type != 4u && color_type != 6u))
            {
              cui_free (idat_buf);
              return CUI_ERR_UNSUPPORTED_FORMAT;
            }
          if (width == 0 || height == 0 || width > CUI_IMAGE_MAX_DIMENSION
              || height > CUI_IMAGE_MAX_DIMENSION)
            {
              cui_free (idat_buf);
              return CUI_ERR_LIMIT_EXCEEDED;
            }
          have_ihdr = true;
        }
      else if (memcmp (ctype, "PLTE", 4) == 0)
        {
          if ((chunk_len % 3u) != 0u || chunk_len > 256u * 3u)
            {
              cui_free (idat_buf);
              return CUI_ERR_CORRUPT_DATA;
            }
          memcpy (palette, cdata, chunk_len);
          palette_entries = chunk_len / 3u;
        }
      else if (memcmp (ctype, "tRNS", 4) == 0)
        {
          has_trns = true;
          if (color_type == 3u)
            {
              size_t n = (chunk_len > 256u) ? 256u : (size_t)chunk_len;
              memcpy (trns_alpha, cdata, n);
            }
          else if (color_type == 0u && chunk_len == 2u)
            {
              trns_rgb[0] = (uint16_t)(((uint16_t)cdata[0] << 8) | cdata[1]);
            }
          else if (color_type == 2u && chunk_len == 6u)
            {
              trns_rgb[0] = (uint16_t)(((uint16_t)cdata[0] << 8) | cdata[1]);
              trns_rgb[1] = (uint16_t)(((uint16_t)cdata[2] << 8) | cdata[3]);
              trns_rgb[2] = (uint16_t)(((uint16_t)cdata[4] << 8) | cdata[5]);
            }
        }
      else if (memcmp (ctype, "IDAT", 4) == 0)
        {
          uint8_t *nb;
          if (chunk_len > ((size_t)-1) - idat_len)
            {
              cui_free (idat_buf);
              return CUI_ERR_OUT_OF_MEMORY;
            }
          nb = (uint8_t *)cui_realloc (idat_buf, idat_len + chunk_len);
          if (!nb)
            {
              cui_free (idat_buf);
              return CUI_ERR_OUT_OF_MEMORY;
            }
          idat_buf = nb;
          if (chunk_len > 0)
            {
              memcpy (idat_buf + idat_len, cdata, chunk_len);
              idat_len += chunk_len;
            }
        }
      else if (memcmp (ctype, "IEND", 4) == 0)
        {
          have_iend = true;
          break;
        }

      pos += 12u + (size_t)chunk_len;
    }

  if (!have_ihdr || !have_iend || !idat_buf || idat_len == 0)
    {
      cui_free (idat_buf);
      return CUI_ERR_CORRUPT_DATA;
    }

  switch (color_type)
    {
    case 0u:
      bpp = 1u;
      break;
    case 2u:
      bpp = 3u;
      break;
    case 3u:
      bpp = 1u;
      break;
    case 4u:
      bpp = 2u;
      break;
    case 6u:
      bpp = 4u;
      break;
    default:
      cui_free (idat_buf);
      return CUI_ERR_UNSUPPORTED_FORMAT;
    }

  row_bytes = (size_t)width * bpp;
  expected_raw = (row_bytes + 1u) * (size_t)height;

  res = zlib_inflate (idat_buf, idat_len, expected_raw, &raw, &raw_len);
  cui_free (idat_buf);
  if (res != CUI_OK)
    {
      return res;
    }
  if (raw_len != expected_raw)
    {
      cui_free (raw);
      return CUI_ERR_CORRUPT_DATA;
    }

  /* Unfilter scanlines in place */
  for (y = 0; y < height; ++y)
    {
      uint8_t *row = raw + (size_t)y * (row_bytes + 1u);
      uint8_t filter = row[0];
      uint8_t *cur = row + 1;
      const uint8_t *prev
          = (y > 0) ? (raw + (size_t)(y - 1u) * (row_bytes + 1u) + 1u) : NULL;
      size_t i;

      if (filter == 0u)
        {
          continue;
        }
      else if (filter == 1u)
        {
          for (i = bpp; i < row_bytes; ++i)
            {
              cur[i] = (uint8_t)(cur[i] + cur[i - bpp]);
            }
        }
      else if (filter == 2u)
        {
          if (prev)
            {
              for (i = 0; i < row_bytes; ++i)
                {
                  cur[i] = (uint8_t)(cur[i] + prev[i]);
                }
            }
        }
      else if (filter == 3u)
        {
          for (i = 0; i < row_bytes; ++i)
            {
              int a = (i >= bpp) ? (int)cur[i - bpp] : 0;
              int b = prev ? (int)prev[i] : 0;
              cur[i] = (uint8_t)(cur[i] + ((a + b) >> 1));
            }
        }
      else if (filter == 4u)
        {
          for (i = 0; i < row_bytes; ++i)
            {
              int a = (i >= bpp) ? (int)cur[i - bpp] : 0;
              int b = prev ? (int)prev[i] : 0;
              int c = (prev && i >= bpp) ? (int)prev[i - bpp] : 0;
              cur[i] = (uint8_t)(cur[i] + paeth_predictor (a, b, c));
            }
        }
      else
        {
          cui_free (raw);
          return CUI_ERR_CORRUPT_DATA;
        }
    }

  rgba = (uint8_t *)cui_alloc ((size_t)width * (size_t)height * 4u);
  if (!rgba)
    {
      cui_free (raw);
      return CUI_ERR_OUT_OF_MEMORY;
    }

  for (y = 0; y < height; ++y)
    {
      const uint8_t *src = raw + (size_t)y * (row_bytes + 1u) + 1u;
      uint8_t *dst = rgba + (size_t)y * (size_t)width * 4u;
      uint32_t x;
      for (x = 0; x < width; ++x)
        {
          if (color_type == 6u)
            {
              dst[x * 4u + 0u] = src[x * 4u + 0u];
              dst[x * 4u + 1u] = src[x * 4u + 1u];
              dst[x * 4u + 2u] = src[x * 4u + 2u];
              dst[x * 4u + 3u] = src[x * 4u + 3u];
            }
          else if (color_type == 2u)
            {
              uint8_t r = src[x * 3u + 0u];
              uint8_t g = src[x * 3u + 1u];
              uint8_t b = src[x * 3u + 2u];
              uint8_t a = (has_trns && r == trns_rgb[0] && g == trns_rgb[1]
                           && b == trns_rgb[2])
                              ? 0u
                              : 255u;
              dst[x * 4u + 0u] = r;
              dst[x * 4u + 1u] = g;
              dst[x * 4u + 2u] = b;
              dst[x * 4u + 3u] = a;
            }
          else if (color_type == 4u)
            {
              uint8_t v = src[x * 2u + 0u];
              dst[x * 4u + 0u] = v;
              dst[x * 4u + 1u] = v;
              dst[x * 4u + 2u] = v;
              dst[x * 4u + 3u] = src[x * 2u + 1u];
            }
          else if (color_type == 0u)
            {
              uint8_t v = src[x];
              dst[x * 4u + 0u] = v;
              dst[x * 4u + 1u] = v;
              dst[x * 4u + 2u] = v;
              dst[x * 4u + 3u] = (has_trns && v == trns_rgb[0]) ? 0u : 255u;
            }
          else
            { /* Palette */
              uint8_t idx = src[x];
              if ((size_t)idx >= palette_entries)
                {
                  cui_free (raw);
                  cui_free (rgba);
                  return CUI_ERR_CORRUPT_DATA;
                }
              dst[x * 4u + 0u] = palette[(size_t)idx * 3u + 0u];
              dst[x * 4u + 1u] = palette[(size_t)idx * 3u + 1u];
              dst[x * 4u + 2u] = palette[(size_t)idx * 3u + 2u];
              dst[x * 4u + 3u] = trns_alpha[idx];
            }
        }
    }

  cui_free (raw);
  res = alloc_dib_from_rgba (rgba, width, height, bg, out_dib);
  cui_free (rgba);
  return res;
}

cui_result
cui_image_decode_memory (const uint8_t *data, size_t size,
                         cui_color background, cui_decoded_dib *out_dib)
{
  if (!data || size < 8u || !out_dib)
    {
      return CUI_ERR_INVALID_ARG;
    }
  memset (out_dib, 0, sizeof (*out_dib));

  if (data[0] == 'B' && data[1] == 'M')
    {
      return decode_bmp (data, size, background, out_dib);
    }
  if (data[0] == 137u && data[1] == 'P' && data[2] == 'N' && data[3] == 'G')
    {
      return decode_png (data, size, background, out_dib);
    }
  return CUI_ERR_UNSUPPORTED_FORMAT;
}
