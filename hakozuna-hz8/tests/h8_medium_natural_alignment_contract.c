#include "../include/h8.h"
#include "../src/h8_medium.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define H8_NATURAL_PAGE_BYTES 4096u

static int h8_check_class_geometry(uint32_t class_id, size_t* slots_out) {
  const H8MediumClassSpec* spec = h8_medium_class_spec(class_id);
  if (!spec || spec->slot_count == 0u || spec->slot_size == 0u ||
      spec->run_size == 0u || (spec->slot_size % H8_NATURAL_PAGE_BYTES) != 0u ||
      (spec->run_size % H8_NATURAL_PAGE_BYTES) != 0u) {
    fprintf(stderr, "medium geometry is not naturally page aligned: class=%u\n",
            class_id);
    return 0;
  }

  H8MediumRun* run = h8_medium_run_create_scaffold(class_id);
  if (!run || !run->base || run->slot_count != spec->slot_count ||
      run->slot_size != spec->slot_size) {
    fprintf(stderr, "medium scaffold creation failed: class=%u\n", class_id);
    if (run) h8_medium_run_destroy_scaffold(run);
    return 0;
  }

  for (size_t slot = 0; slot < run->slot_count; ++slot) {
    void* ptr = h8_medium_slot_ptr(run, slot);
    size_t round_trip = SIZE_MAX;
    if (!ptr || ((uintptr_t)ptr % H8_NATURAL_PAGE_BYTES) != 0u ||
        !h8_medium_slot_index_from_ptr_checked(run, ptr, &round_trip) ||
        round_trip != slot) {
      fprintf(stderr, "medium slot lost natural alignment: class=%u slot=%zu\n",
              class_id, slot);
      h8_medium_run_destroy_scaffold(run);
      return 0;
    }
  }
  if (slots_out) *slots_out += run->slot_count;
  h8_medium_run_destroy_scaffold(run);
  return 1;
}

static int h8_check_public_allocations(size_t* probes_out) {
  for (uint32_t class_id = 0; class_id < H8_MEDIUM_CLASS_COUNT; ++class_id) {
    const H8MediumClassSpec* spec = h8_medium_class_spec(class_id);
    if (!spec) return 0;

    const size_t probes[] = {
        spec->slot_size > H8_MEDIUM_MIN_SIZE ? spec->slot_size - 1u
                                             : H8_MEDIUM_MIN_SIZE,
        spec->slot_size,
    };
    for (size_t i = 0; i < sizeof(probes) / sizeof(probes[0]); ++i) {
      size_t size = probes[i];
      if (!h8_medium_size_supported(size)) continue;
      void* ptr = h8_malloc(size);
      if (!ptr || ((uintptr_t)ptr % H8_NATURAL_PAGE_BYTES) != 0u ||
          h8_route(ptr) != H8_ROUTE_VALID) {
        fprintf(stderr,
                "ordinary medium allocation lost natural alignment: class=%u "
                "size=%zu\n",
                class_id, size);
        if (ptr) h8_free(ptr);
        return 0;
      }
      memset(ptr, 0xA5, size);
      h8_free(ptr);
      if (probes_out) ++*probes_out;
    }
  }
  return 1;
}

int main(void) {
  size_t slot_count = 0;
  size_t probe_count = 0;
  h8_init();
  int ok = 1;
  for (uint32_t class_id = 0; class_id < H8_MEDIUM_CLASS_COUNT; ++class_id) {
    ok = ok && h8_check_class_geometry(class_id, &slot_count);
  }
  ok = ok && h8_check_public_allocations(&probe_count);
  h8_shutdown();
  printf("medium_natural_alignment_proof=%s classes=%u slots=%zu probes=%zu\n",
         ok ? "PASS" : "FAIL", H8_MEDIUM_CLASS_COUNT, slot_count,
         probe_count);
  return ok ? 0 : 1;
}
