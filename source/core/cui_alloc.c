/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Centralized tracked allocator and OS handle registry.
 */

#include "cui_internal.h"
#include <stdlib.h>
#include <string.h>

#define CUI_ALLOC_MAGIC 0x43554941u /* 'CUIA' */

typedef struct cui_alloc_header
{
  uint32_t magic;
  size_t size;
  /* Keep 8-byte alignment for payload on 32-bit and 64-bit platforms */
  uint32_t _pad;
} cui_alloc_header;

static size_t s_live_allocs = 0;
static size_t s_live_bytes = 0;
static size_t s_live_handles = 0;

void
cui_alloc_reset_for_init (void)
{
  /* Counters are expected to be zero across clean init/shutdown cycles. */
}

void *
cui_alloc (size_t size)
{
  cui_alloc_header *hdr;
  size_t total;

  if (size == 0)
    {
      size = 1;
    }
  if (size > ((size_t)-1) - sizeof (cui_alloc_header))
    {
      return NULL;
    }
  total = sizeof (cui_alloc_header) + size;
  hdr = (cui_alloc_header *)malloc (total);
  if (!hdr)
    {
      return NULL;
    }
  hdr->magic = CUI_ALLOC_MAGIC;
  hdr->size = size;
  hdr->_pad = 0;
  s_live_allocs += 1;
  s_live_bytes += size;
  return (void *)(hdr + 1);
}

void *
cui_calloc (size_t count, size_t size)
{
  size_t total;
  void *ptr;

  if (count == 0 || size == 0)
    {
      return cui_alloc (1);
    }
  if (count > ((size_t)-1) / size)
    {
      return NULL;
    }
  total = count * size;
  ptr = cui_alloc (total);
  if (ptr)
    {
      memset (ptr, 0, total);
    }
  return ptr;
}

void *
cui_realloc (void *ptr, size_t new_size)
{
  cui_alloc_header *old_hdr;
  cui_alloc_header *new_hdr;
  size_t old_size;
  size_t total;

  if (!ptr)
    {
      return cui_alloc (new_size);
    }
  if (new_size == 0)
    {
      cui_free (ptr);
      return NULL;
    }
  old_hdr = ((cui_alloc_header *)ptr) - 1;
  if (old_hdr->magic != CUI_ALLOC_MAGIC)
    {
      return NULL;
    }
  old_size = old_hdr->size;
  if (new_size > ((size_t)-1) - sizeof (cui_alloc_header))
    {
      return NULL;
    }
  total = sizeof (cui_alloc_header) + new_size;
  new_hdr = (cui_alloc_header *)realloc (old_hdr, total);
  if (!new_hdr)
    {
      return NULL;
    }
  new_hdr->magic = CUI_ALLOC_MAGIC;
  new_hdr->size = new_size;
  s_live_bytes = (s_live_bytes - old_size) + new_size;
  return (void *)(new_hdr + 1);
}

void
cui_free (void *ptr)
{
  cui_alloc_header *hdr;

  if (!ptr)
    {
      return;
    }
  hdr = ((cui_alloc_header *)ptr) - 1;
  if (hdr->magic != CUI_ALLOC_MAGIC)
    {
      return;
    }
  hdr->magic = 0;
  if (s_live_allocs > 0)
    {
      s_live_allocs -= 1;
    }
  if (s_live_bytes >= hdr->size)
    {
      s_live_bytes -= hdr->size;
    }
  else
    {
      s_live_bytes = 0;
    }
  free (hdr);
}

char *
cui_strdup_n (const char *s, size_t len)
{
  char *copy;
  if (!s)
    {
      s = "";
      len = 0;
    }
  copy = (char *)cui_alloc (len + 1);
  if (!copy)
    {
      return NULL;
    }
  if (len > 0)
    {
      memcpy (copy, s, len);
    }
  copy[len] = '\0';
  return copy;
}

char *
cui_strdup (const char *s)
{
  if (!s)
    {
      return cui_strdup_n ("", 0);
    }
  return cui_strdup_n (s, strlen (s));
}

void
cui_handle_track_inc (void)
{
  s_live_handles += 1;
}

void
cui_handle_track_dec (void)
{
  if (s_live_handles > 0)
    {
      s_live_handles -= 1;
    }
}

size_t
cui_debug_live_allocations (void)
{
  return s_live_allocs;
}

size_t
cui_debug_live_bytes (void)
{
  return s_live_bytes;
}

size_t
cui_debug_live_handles (void)
{
  return s_live_handles;
}
