/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Minimal zero-dependency C99 test harness.
 */

#ifndef CUI_TEST_HARNESS_H
#define CUI_TEST_HARNESS_H

#include <stdio.h>
#include <string.h>

static int g_cui_tests_run = 0;
static int g_cui_tests_failed = 0;

#define CUI_CHECK(cond)                                                       \
  do                                                                          \
    {                                                                         \
      if (!(cond))                                                            \
        {                                                                     \
          printf ("  [FAIL] %s:%d: %s\n", __FILE__, __LINE__, #cond);         \
          return 1;                                                           \
        }                                                                     \
    }                                                                         \
  while (0)

#define CUI_CHECK_EQ(a, b)                                                    \
  do                                                                          \
    {                                                                         \
      long long _va = (long long)(a);                                         \
      long long _vb = (long long)(b);                                         \
      if (_va != _vb)                                                         \
        {                                                                     \
          printf ("  [FAIL] %s:%d: %s (%lld) != %s (%lld)\n", __FILE__,       \
                  __LINE__, #a, _va, #b, _vb);                                \
          return 1;                                                           \
        }                                                                     \
    }                                                                         \
  while (0)

#define CUI_CHECK_STR_EQ(a, b)                                                \
  do                                                                          \
    {                                                                         \
      const char *_sa = (a);                                                  \
      const char *_sb = (b);                                                  \
      if (!_sa || !_sb || strcmp (_sa, _sb) != 0)                             \
        {                                                                     \
          printf ("  [FAIL] %s:%d: \"%s\" != \"%s\"\n", __FILE__, __LINE__,   \
                  _sa ? _sa : "(null)", _sb ? _sb : "(null)");                \
          return 1;                                                           \
        }                                                                     \
    }                                                                         \
  while (0)

#define CUI_RUN_TEST(fn)                                                      \
  do                                                                          \
    {                                                                         \
      int _r;                                                                 \
      g_cui_tests_run++;                                                      \
      printf ("[TEST] %s\n", #fn);                                            \
      _r = fn ();                                                             \
      if (_r != 0)                                                            \
        {                                                                     \
          g_cui_tests_failed++;                                               \
        }                                                                     \
      else                                                                    \
        {                                                                     \
          printf ("  [OK]\n");                                                \
        }                                                                     \
    }                                                                         \
  while (0)

#define CUI_TEST_SUMMARY()                                                    \
  do                                                                          \
    {                                                                         \
      printf ("\nSummary: %d/%d tests passed.\n",                             \
              g_cui_tests_run - g_cui_tests_failed, g_cui_tests_run);         \
      return (g_cui_tests_failed == 0) ? 0 : 1;                               \
    }                                                                         \
  while (0)

#endif /* CUI_TEST_HARNESS_H */
