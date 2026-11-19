#include "h8_internal.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

static bool h8_aligned_is_power_of_two(size_t value) {
  return value != 0u && (value & (value - 1u)) == 0u;
}

static bool h8_exact4k_small_shape(size_t size, size_t alignment) {
#if defined(H8_EXACT4K_ALIGNED_SMALL_L1)
  return size == 4096u && alignment >= 32u && alignment <= 4096u;
#else
  (void)size;
  (void)alignment;
  return false;
#endif
}

void* h8_malloc_aligned(size_t size, size_t alignment) {
  if (!h8_aligned_is_power_of_two(alignment)) {
    return NULL;
  }

  if (alignment <= 16u) {
    return h8_malloc_inner(size);
  }

  if (!h8_exact4k_small_shape(size, alignment)) {
    return NULL;
  }

#if defined(H8_EXACT4K_ENTRY_DIRECT_L1)
  /* Shape proven above: size == 4096, 32 <= alignment <= 4096, power of two.
   * The entry keeps the fail-closed alignment check. */
  return h8_exact4k_aligned_entry(alignment);
#else
  void* ptr = h8_malloc_inner(size);
  if (!ptr) {
    return NULL;
  }

  /* The geometry proof remains the authority; this is a fail-closed guard. */
  if (((uintptr_t)ptr & (alignment - 1u)) != 0u) {
    h8_free_inner(ptr);
    return NULL;
  }
  return ptr;
#endif
}
