/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Minimal C99 compatibility shim & 32-bit compiler helper routines for
 * Windows NT 3.1 (`crtdll.dll`).
 *
 * Bridges C99 library functions missing from 1993 crtdll.dll (`snprintf`,
 * `vsnprintf`, `strtoll`, `strtoull`, `strtof`) and compiler-emitted 32-bit
 * helpers (`___chkstk_ms`, 64-bit integer div/mod) so application and
 * framework code compile cleanly under Clang + MinGW-w64 with `-nostdlib
 * -lcrtdll`.
 */

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <limits.h>

/* Imported from stock NT 3.1 crtdll.dll */
extern int _vsnprintf (char *buf, size_t count, const char *fmt, va_list ap);
extern double strtod (const char *nptr, char **endptr);

/* =========================================================================
 * C99 vsnprintf / snprintf with guaranteed NUL-termination
 * ========================================================================= */

int
vsnprintf (char *buf, size_t size, const char *fmt, va_list ap)
{
  int written;
  if (!fmt)
    {
      return -1;
    }
  if (!buf || size == 0)
    {
      char scratch[1024];
      written = _vsnprintf (scratch, sizeof (scratch) - 1u, fmt, ap);
      return (written < 0) ? (int)(sizeof (scratch) - 1u) : written;
    }
  written = _vsnprintf (buf, size - 1u, fmt, ap);
  if (written < 0)
    {
      buf[size - 1u] = '\0';
      return (int)(size - 1u);
    }
  buf[(size_t)written < size ? (size_t)written : (size - 1u)] = '\0';
  return written;
}

int
snprintf (char *buf, size_t size, const char *fmt, ...)
{
  va_list ap;
  int res;
  va_start (ap, fmt);
  res = vsnprintf (buf, size, fmt, ap);
  va_end (ap);
  return res;
}

/* =========================================================================
 * C99 strtoll / strtoull / strtof
 * ========================================================================= */

static int
nt31_isspace (int c)
{
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v'
         || c == '\f';
}

static int
nt31_digit_val (int c)
{
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'z')
    return (c - 'a') + 10;
  if (c >= 'A' && c <= 'Z')
    return (c - 'A') + 10;
  return -1;
}

unsigned long long
strtoull (const char *nptr, char **endptr, int base)
{
  const char *p = nptr;
  int neg = 0;
  unsigned long long acc = 0;
  int any = 0;

  while (nt31_isspace ((unsigned char)*p))
    {
      ++p;
    }
  if (*p == '-')
    {
      neg = 1;
      ++p;
    }
  else if (*p == '+')
    {
      ++p;
    }

  if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X'))
    {
      p += 2;
      base = 16;
    }
  else if (base == 0)
    {
      base = (*p == '0') ? 8 : 10;
    }

  while (*p != '\0')
    {
      int d = nt31_digit_val ((unsigned char)*p);
      if (d < 0 || d >= base)
        {
          break;
        }
      any = 1;
      acc = (acc * (unsigned long long)base) + (unsigned long long)d;
      ++p;
    }

  if (endptr)
    {
      *endptr = (char *)(any ? p : nptr);
    }
  return neg ? (0ULL - acc) : acc;
}

long long
strtoll (const char *nptr, char **endptr, int base)
{
  const char *p = nptr;
  int neg = 0;
  unsigned long long uval;
  char *end = NULL;

  while (nt31_isspace ((unsigned char)*p))
    {
      ++p;
    }
  if (*p == '-')
    {
      neg = 1;
      ++p;
    }
  else if (*p == '+')
    {
      ++p;
    }

  uval = strtoull (p, &end, base);
  if (endptr)
    {
      *endptr = (end == p) ? (char *)nptr : end;
    }
  if (neg)
    {
      return -(long long)uval;
    }
  return (long long)uval;
}

float
strtof (const char *nptr, char **endptr)
{
  return (float)strtod (nptr, endptr);
}

/* =========================================================================
 * 32-bit x86 Compiler-Emitted Helpers (Stack Probe & 64-bit Div/Mod)
 * ========================================================================= */

#if defined(__i386__) && (defined(__clang__) || defined(__GNUC__))

/*
 * MinGW/Clang stack-probing helper emitted whenever a function allocates more
 * than 4 KB of stack space (e.g., stack-allocated Cui structs).
 * Input: EAX = byte count to probe. Preserves all registers.
 */
/* clang-format off */
__asm__ (".globl ___chkstk_ms\n"
         "___chkstk_ms:\n"
         "  pushl %ecx\n"
         "  pushl %eax\n"
         "  cmpl  $0x1000, %eax\n"
         "  leal  12(%esp), %ecx\n"
         "  jb    2f\n"
         "1:\n"
         "  subl  $0x1000, %ecx\n"
         "  orl   $0x0, (%ecx)\n"
         "  subl  $0x1000, %eax\n"
         "  cmpl  $0x1000, %eax\n"
         "  ja    1b\n"
         "2:\n"
         "  subl  %eax, %ecx\n"
         "  orl   $0x0, (%ecx)\n"
         "  popl  %eax\n"
         "  popl  %ecx\n"
         "  ret\n");

/*
 * Clang/MinGW i386 stack-probing and allocation helper (__alloca / ___chkstk).
 * Input: EAX = byte count to allocate.
 * Output: ESP decremented by EAX with every 4 KB page probed.
 * Preserves ECX and all callee-saved registers (clobbers EAX and EFLAGS).
 * Unlike ___chkstk_ms, this helper adjusts ESP before returning.
 */
__asm__ (".globl __alloca\n"
         ".globl ___chkstk\n"
         "__alloca:\n"
         "___chkstk:\n"
         "  pushl %ecx\n"
         "  leal  8(%esp), %ecx\n"
         "  cmpl  $0x1000, %eax\n"
         "  jb    2f\n"
         "1:\n"
         "  subl  $0x1000, %ecx\n"
         "  orl   $0x0, (%ecx)\n"
         "  subl  $0x1000, %eax\n"
         "  cmpl  $0x1000, %eax\n"
         "  ja    1b\n"
         "2:\n"
         "  subl  %eax, %ecx\n"
         "  orl   $0x0, (%ecx)\n"
         "  movl  %esp, %eax\n"
         "  movl  %ecx, %esp\n"
         "  movl  (%eax), %ecx\n"
         "  movl  4(%eax), %eax\n"
         "  pushl %eax\n"
         "  ret\n");
/* clang-format on */

static void
udivmod64 (uint64_t num, uint64_t den, uint64_t *q_out, uint64_t *r_out)
{
  uint64_t q = 0;
  uint64_t r = 0;
  int i;
  if (den == 0)
    {
      if (q_out)
        *q_out = 0;
      if (r_out)
        *r_out = 0;
      return;
    }
  for (i = 63; i >= 0; --i)
    {
      r = (r << 1) | ((num >> i) & 1ULL);
      if (r >= den)
        {
          r -= den;
          q |= (1ULL << i);
        }
    }
  if (q_out)
    *q_out = q;
  if (r_out)
    *r_out = r;
}

uint64_t
__udivdi3 (uint64_t a, uint64_t b)
{
  uint64_t q = 0;
  udivmod64 (a, b, &q, NULL);
  return q;
}

uint64_t
__umoddi3 (uint64_t a, uint64_t b)
{
  uint64_t r = 0;
  udivmod64 (a, b, NULL, &r);
  return r;
}

int64_t
__divdi3 (int64_t a, int64_t b)
{
  int neg = ((a < 0) ^ (b < 0));
  uint64_t ua = (a < 0) ? (0ULL - (uint64_t)a) : (uint64_t)a;
  uint64_t ub = (b < 0) ? (0ULL - (uint64_t)b) : (uint64_t)b;
  uint64_t q = __udivdi3 (ua, ub);
  return neg ? -(int64_t)q : (int64_t)q;
}

int64_t
__moddi3 (int64_t a, int64_t b)
{
  int neg = (a < 0);
  uint64_t ua = (a < 0) ? (0ULL - (uint64_t)a) : (uint64_t)a;
  uint64_t ub = (b < 0) ? (0ULL - (uint64_t)b) : (uint64_t)b;
  uint64_t r = __umoddi3 (ua, ub);
  return neg ? -(int64_t)r : (int64_t)r;
}

/*
 * MinGW/Clang may emit a call to __main (COFF symbol ___main) from main()
 * when targeting i686-w64-mingw32. Provide a no-op stub under -nostdlib.
 */
void
__main (void)
{
}

/*
 * Some MinGW-w64 <stdio.h> configurations redirect snprintf/vsnprintf to
 * __ms_* or __mingw_* helper symbols that normally live in libmingwex.a.
 * Forward them to our crtdll-backed C99 vsnprintf implementation.
 */
int
__ms_vsnprintf (char *buf, size_t size, const char *fmt, va_list ap)
{
  return vsnprintf (buf, size, fmt, ap);
}

int
__ms_snprintf (char *buf, size_t size, const char *fmt, ...)
{
  va_list ap;
  int res;
  va_start (ap, fmt);
  res = vsnprintf (buf, size, fmt, ap);
  va_end (ap);
  return res;
}

int
__mingw_vsnprintf (char *buf, size_t size, const char *fmt, va_list ap)
{
  return vsnprintf (buf, size, fmt, ap);
}

int
__mingw_snprintf (char *buf, size_t size, const char *fmt, ...)
{
  va_list ap;
  int res;
  va_start (ap, fmt);
  res = vsnprintf (buf, size, fmt, ap);
  va_end (ap);
  return res;
}

#endif /* __i386__ */
