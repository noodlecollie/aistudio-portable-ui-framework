/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Pure-C99 UTF-8 / UTF-16LE / ANSI codecs and line-ending normalizers.
 *
 * Never relies on Win32 CP_UTF8 (absent on Windows NT 3.1 and Windows 95).
 */

#include "cui_internal.h"
#include <string.h>

/* Decodes a single UTF-8 codepoint starting at *p. Returns U+FFFD on invalid
 * bytes. */
static uint32_t
utf8_next_cp (const uint8_t **p)
{
  const uint8_t *s = *p;
  uint8_t b0 = s[0];

  if (b0 < 0x80u)
    {
      *p = s + 1;
      return (uint32_t)b0;
    }
  if ((b0 & 0xE0u) == 0xC0u)
    {
      uint8_t b1 = s[1];
      if ((b1 & 0xC0u) == 0x80u)
        {
          uint32_t cp = ((uint32_t)(b0 & 0x1Fu) << 6) | (uint32_t)(b1 & 0x3Fu);
          if (cp >= 0x80u)
            {
              *p = s + 2;
              return cp;
            }
        }
      *p = s + 1;
      return 0xFFFDu;
    }
  if ((b0 & 0xF0u) == 0xE0u)
    {
      uint8_t b1 = s[1];
      uint8_t b2 = (b1 != 0) ? s[2] : 0;
      if ((b1 & 0xC0u) == 0x80u && (b2 & 0xC0u) == 0x80u)
        {
          uint32_t cp = ((uint32_t)(b0 & 0x0Fu) << 12)
                        | ((uint32_t)(b1 & 0x3Fu) << 6)
                        | (uint32_t)(b2 & 0x3Fu);
          if (cp >= 0x800u && !(cp >= 0xD800u && cp <= 0xDFFFu))
            {
              *p = s + 3;
              return cp;
            }
        }
      *p = s + 1;
      return 0xFFFDu;
    }
  if ((b0 & 0xF8u) == 0xF0u)
    {
      uint8_t b1 = s[1];
      uint8_t b2 = (b1 != 0) ? s[2] : 0;
      uint8_t b3 = (b2 != 0) ? s[3] : 0;
      if ((b1 & 0xC0u) == 0x80u && (b2 & 0xC0u) == 0x80u
          && (b3 & 0xC0u) == 0x80u)
        {
          uint32_t cp
              = ((uint32_t)(b0 & 0x07u) << 18) | ((uint32_t)(b1 & 0x3Fu) << 12)
                | ((uint32_t)(b2 & 0x3Fu) << 6) | (uint32_t)(b3 & 0x3Fu);
          if (cp >= 0x10000u && cp <= 0x10FFFFu)
            {
              *p = s + 4;
              return cp;
            }
        }
      *p = s + 1;
      return 0xFFFDu;
    }

  *p = s + 1;
  return 0xFFFDu;
}

static size_t
utf8_encode_cp (uint32_t cp, uint8_t out[4])
{
  if (cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu))
    {
      cp = 0xFFFDu;
    }
  if (cp < 0x80u)
    {
      out[0] = (uint8_t)cp;
      return 1;
    }
  if (cp < 0x800u)
    {
      out[0] = (uint8_t)(0xC0u | (cp >> 6));
      out[1] = (uint8_t)(0x80u | (cp & 0x3Fu));
      return 2;
    }
  if (cp < 0x10000u)
    {
      out[0] = (uint8_t)(0xE0u | (cp >> 12));
      out[1] = (uint8_t)(0x80u | ((cp >> 6) & 0x3Fu));
      out[2] = (uint8_t)(0x80u | (cp & 0x3Fu));
      return 3;
    }
  out[0] = (uint8_t)(0xF0u | (cp >> 18));
  out[1] = (uint8_t)(0x80u | ((cp >> 12) & 0x3Fu));
  out[2] = (uint8_t)(0x80u | ((cp >> 6) & 0x3Fu));
  out[3] = (uint8_t)(0x80u | (cp & 0x3Fu));
  return 4;
}

cui_result
cui_utf8_copy_bounded (const char *src, size_t max_bytes, char **out_copy,
                       size_t *out_len)
{
  const uint8_t *p;
  size_t needed = 0;
  char *buf;
  size_t pos = 0;

  if (!out_copy)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (!src)
    {
      src = "";
    }

  p = (const uint8_t *)src;
  while (*p != 0)
    {
      uint8_t tmp[4];
      uint32_t cp = utf8_next_cp (&p);
      needed += utf8_encode_cp (cp, tmp);
      if (needed > max_bytes)
        {
          return CUI_ERR_LIMIT_EXCEEDED;
        }
    }

  buf = (char *)cui_alloc (needed + 1);
  if (!buf)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }

  p = (const uint8_t *)src;
  while (*p != 0)
    {
      uint8_t tmp[4];
      uint32_t cp = utf8_next_cp (&p);
      size_t n = utf8_encode_cp (cp, tmp);
      memcpy (buf + pos, tmp, n);
      pos += n;
    }
  buf[pos] = '\0';

  *out_copy = buf;
  if (out_len)
    {
      *out_len = pos;
    }
  return CUI_OK;
}

cui_result
cui_utf8_normalize_lf (const char *src, size_t max_bytes, char **out_copy,
                       size_t *out_len)
{
  const uint8_t *p;
  size_t needed = 0;
  char *buf;
  size_t pos = 0;

  if (!out_copy)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (!src)
    {
      src = "";
    }

  p = (const uint8_t *)src;
  while (*p != 0)
    {
      uint8_t tmp[4];
      uint32_t cp = utf8_next_cp (&p);
      if (cp == '\r')
        {
          if (*p == '\n')
            {
              p += 1;
            }
          cp = '\n';
        }
      needed += utf8_encode_cp (cp, tmp);
      if (needed > max_bytes)
        {
          return CUI_ERR_LIMIT_EXCEEDED;
        }
    }

  buf = (char *)cui_alloc (needed + 1);
  if (!buf)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }

  p = (const uint8_t *)src;
  while (*p != 0)
    {
      uint8_t tmp[4];
      uint32_t cp = utf8_next_cp (&p);
      size_t n;
      if (cp == '\r')
        {
          if (*p == '\n')
            {
              p += 1;
            }
          cp = '\n';
        }
      n = utf8_encode_cp (cp, tmp);
      memcpy (buf + pos, tmp, n);
      pos += n;
    }
  buf[pos] = '\0';

  *out_copy = buf;
  if (out_len)
    {
      *out_len = pos;
    }
  return CUI_OK;
}

cui_result
cui_utf8_to_crlf (const char *src, char **out_copy, size_t *out_len)
{
  const char *p;
  size_t needed = 0;
  char *buf;
  size_t pos = 0;

  if (!out_copy)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (!src)
    {
      src = "";
    }

  for (p = src; *p != '\0'; ++p)
    {
      if (*p == '\n')
        {
          needed += 2;
        }
      else if (*p == '\r')
        {
          needed += 2;
          if (p[1] == '\n')
            {
              ++p;
            }
        }
      else
        {
          needed += 1;
        }
    }

  buf = (char *)cui_alloc (needed + 1);
  if (!buf)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }

  for (p = src; *p != '\0'; ++p)
    {
      if (*p == '\n')
        {
          buf[pos++] = '\r';
          buf[pos++] = '\n';
        }
      else if (*p == '\r')
        {
          buf[pos++] = '\r';
          buf[pos++] = '\n';
          if (p[1] == '\n')
            {
              ++p;
            }
        }
      else
        {
          buf[pos++] = *p;
        }
    }
  buf[pos] = '\0';

  *out_copy = buf;
  if (out_len)
    {
      *out_len = pos;
    }
  return CUI_OK;
}

cui_result
cui_utf8_to_utf16 (const char *utf8, uint16_t **out_utf16, size_t *out_units)
{
  const uint8_t *p;
  size_t count = 0;
  uint16_t *buf;
  size_t pos = 0;

  if (!out_utf16)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (!utf8)
    {
      utf8 = "";
    }

  p = (const uint8_t *)utf8;
  while (*p != 0)
    {
      uint32_t cp = utf8_next_cp (&p);
      count += (cp > 0xFFFFu) ? 2u : 1u;
    }

  buf = (uint16_t *)cui_alloc ((count + 1) * sizeof (uint16_t));
  if (!buf)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }

  p = (const uint8_t *)utf8;
  while (*p != 0)
    {
      uint32_t cp = utf8_next_cp (&p);
      if (cp <= 0xFFFFu)
        {
          buf[pos++] = (uint16_t)cp;
        }
      else
        {
          uint32_t v = cp - 0x10000u;
          buf[pos++] = (uint16_t)(0xD800u + (v >> 10));
          buf[pos++] = (uint16_t)(0xDC00u + (v & 0x3FFu));
        }
    }
  buf[pos] = 0;

  *out_utf16 = buf;
  if (out_units)
    {
      *out_units = pos;
    }
  return CUI_OK;
}

cui_result
cui_utf16_to_utf8 (const uint16_t *utf16, size_t units, char **out_utf8,
                   size_t *out_bytes)
{
  size_t i;
  size_t needed = 0;
  char *buf;
  size_t pos = 0;

  if (!out_utf8)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (!utf16)
    {
      units = 0;
    }

  for (i = 0; i < units; ++i)
    {
      uint8_t tmp[4];
      uint32_t cp = utf16[i];
      if (cp >= 0xD800u && cp <= 0xDBFFu && (i + 1) < units)
        {
          uint32_t lo = utf16[i + 1];
          if (lo >= 0xDC00u && lo <= 0xDFFFu)
            {
              cp = 0x10000u + (((cp - 0xD800u) << 10) | (lo - 0xDC00u));
              ++i;
            }
          else
            {
              cp = 0xFFFDu;
            }
        }
      else if (cp >= 0xDC00u && cp <= 0xDFFFu)
        {
          cp = 0xFFFDu;
        }
      needed += utf8_encode_cp (cp, tmp);
    }

  buf = (char *)cui_alloc (needed + 1);
  if (!buf)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }

  for (i = 0; i < units; ++i)
    {
      uint8_t tmp[4];
      uint32_t cp = utf16[i];
      size_t n;
      if (cp >= 0xD800u && cp <= 0xDBFFu && (i + 1) < units)
        {
          uint32_t lo = utf16[i + 1];
          if (lo >= 0xDC00u && lo <= 0xDFFFu)
            {
              cp = 0x10000u + (((cp - 0xD800u) << 10) | (lo - 0xDC00u));
              ++i;
            }
          else
            {
              cp = 0xFFFDu;
            }
        }
      else if (cp >= 0xDC00u && cp <= 0xDFFFu)
        {
          cp = 0xFFFDu;
        }
      n = utf8_encode_cp (cp, tmp);
      memcpy (buf + pos, tmp, n);
      pos += n;
    }
  buf[pos] = '\0';

  *out_utf8 = buf;
  if (out_bytes)
    {
      *out_bytes = pos;
    }
  return CUI_OK;
}

/* Windows-1252 high table (0x80..0x9F) for Win9x ANSI bridge readiness. */
static const uint16_t s_cp1252_80_9f[32]
    = { 0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
        0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
        0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
        0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178 };

static uint8_t
cp_to_cp1252 (uint32_t cp)
{
  size_t i;
  if (cp <= 0x7Fu || (cp >= 0xA0u && cp <= 0xFFu))
    {
      return (uint8_t)cp;
    }
  for (i = 0; i < 32; ++i)
    {
      if (s_cp1252_80_9f[i] == cp)
        {
          return (uint8_t)(0x80u + i);
        }
    }
  return (uint8_t)'?';
}

cui_result
cui_utf8_to_ansi (const char *utf8, char **out_ansi, size_t *out_bytes)
{
  const uint8_t *p;
  size_t count = 0;
  char *buf;
  size_t pos = 0;

  if (!out_ansi)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (!utf8)
    {
      utf8 = "";
    }

  p = (const uint8_t *)utf8;
  while (*p != 0)
    {
      (void)utf8_next_cp (&p);
      count += 1;
    }

  buf = (char *)cui_alloc (count + 1);
  if (!buf)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }

  p = (const uint8_t *)utf8;
  while (*p != 0)
    {
      uint32_t cp = utf8_next_cp (&p);
      buf[pos++] = (char)cp_to_cp1252 (cp);
    }
  buf[pos] = '\0';

  *out_ansi = buf;
  if (out_bytes)
    {
      *out_bytes = pos;
    }
  return CUI_OK;
}

cui_result
cui_ansi_to_utf8 (const char *ansi, size_t bytes, char **out_utf8,
                  size_t *out_bytes)
{
  size_t i;
  size_t needed = 0;
  char *buf;
  size_t pos = 0;

  if (!out_utf8)
    {
      return CUI_ERR_INVALID_ARG;
    }
  if (!ansi)
    {
      bytes = 0;
    }

  for (i = 0; i < bytes; ++i)
    {
      uint8_t b = (uint8_t)ansi[i];
      uint32_t cp = (b >= 0x80u && b <= 0x9Fu)
                        ? (uint32_t)s_cp1252_80_9f[b - 0x80u]
                        : (uint32_t)b;
      uint8_t tmp[4];
      needed += utf8_encode_cp (cp, tmp);
    }

  buf = (char *)cui_alloc (needed + 1);
  if (!buf)
    {
      return CUI_ERR_OUT_OF_MEMORY;
    }

  for (i = 0; i < bytes; ++i)
    {
      uint8_t b = (uint8_t)ansi[i];
      uint32_t cp = (b >= 0x80u && b <= 0x9Fu)
                        ? (uint32_t)s_cp1252_80_9f[b - 0x80u]
                        : (uint32_t)b;
      uint8_t tmp[4];
      size_t n = utf8_encode_cp (cp, tmp);
      memcpy (buf + pos, tmp, n);
      pos += n;
    }
  buf[pos] = '\0';

  *out_utf8 = buf;
  if (out_bytes)
    {
      *out_bytes = pos;
    }
  return CUI_OK;
}
