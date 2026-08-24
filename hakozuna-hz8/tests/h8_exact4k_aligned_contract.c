#include "../src/h8_internal.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "h8_test_thread.h"

enum {
  H8_EXACT4K_BLOCKS = 64,
  H8_EXACT4K_OWNER_BLOCKS = 16,
};

static bool h8_exact4k_is_aligned(void* ptr, size_t alignment) {
  return ptr != NULL &&
         (((uintptr_t)ptr & (alignment - 1u)) == 0u);
}

static bool h8_exact4k_check_live(void* ptr) {
  size_t usable = 0u;
  bool owned = false;
  if (h8_route(ptr) != H8_ROUTE_VALID) {
    return false;
  }
  if (!h8_usable_size_inner(ptr, &usable, &owned)) {
    return false;
  }
  return owned && usable == 4096u;
}

static bool h8_exact4k_contract_round(void) {
  void* blocks[H8_EXACT4K_BLOCKS] = {0};
  for (size_t i = 0u; i < H8_EXACT4K_BLOCKS; ++i) {
    blocks[i] = h8_malloc_aligned(4096u, 4096u);
    if (!h8_exact4k_is_aligned(blocks[i], 4096u) ||
        !h8_exact4k_check_live(blocks[i])) {
      return false;
    }
    if (h8_route((uint8_t*)blocks[i] + 1u) != H8_ROUTE_INVALID) {
      return false;
    }
  }

  for (size_t i = 0u; i < H8_EXACT4K_BLOCKS; ++i) {
    void* ptr = blocks[i];
    h8_free(ptr);
    if (h8_route(ptr) != H8_ROUTE_INVALID) {
      return false;
    }
  }
  return true;
}

static bool h8_exact4k_plain_round(void) {
  for (size_t i = 0u; i < H8_EXACT4K_BLOCKS; ++i) {
    void* ptr = h8_malloc(4096u);
    if (!h8_exact4k_is_aligned(ptr, 4096u) ||
        !h8_exact4k_check_live(ptr)) {
      return false;
    }
    memset(ptr, 0x5A, 4096u);
    h8_free(ptr);
    if (h8_route(ptr) != H8_ROUTE_INVALID) {
      return false;
    }
  }
  return true;
}

static bool h8_exact4k_reuse_round(void) {
  for (size_t i = 0u; i < 4096u; ++i) {
    void* ptr = h8_malloc_aligned(4096u, 4096u);
    if (!h8_exact4k_is_aligned(ptr, 4096u) ||
        !h8_exact4k_check_live(ptr)) {
      return false;
    }
    memset(ptr, 0xA5, 4096u);
    h8_free(ptr);
  }
  return true;
}

typedef struct H8Exact4KOwnerArgs {
  _Atomic int ready;
  int failed;
  void* blocks[H8_EXACT4K_OWNER_BLOCKS];
} H8Exact4KOwnerArgs;

static h8_test_thread_ret_t h8_exact4k_owner(void* arg) {
  H8Exact4KOwnerArgs* args = (H8Exact4KOwnerArgs*)arg;
  for (size_t i = 0u; i < H8_EXACT4K_OWNER_BLOCKS; ++i) {
    args->blocks[i] = h8_malloc_aligned(4096u, 4096u);
    if (!h8_exact4k_is_aligned(args->blocks[i], 4096u) ||
        !h8_exact4k_check_live(args->blocks[i])) {
      args->failed = 1;
      break;
    }
  }
  atomic_store_explicit(&args->ready, 1, memory_order_release);
  return H8_TEST_THREAD_RETVAL(args->failed);
}

static bool h8_exact4k_owner_exit_round(void) {
  H8Exact4KOwnerArgs args = {0};
  atomic_init(&args.ready, 0);
  h8_test_thread_t thread;
  if (h8_test_thread_create(&thread, h8_exact4k_owner, &args) != 0) {
    return false;
  }
  while (!atomic_load_explicit(&args.ready, memory_order_acquire)) {
    atomic_signal_fence(memory_order_seq_cst);
  }

  void* result = NULL;
  if (h8_test_thread_join(thread, &result) != 0 ||
      (uintptr_t)result != (uintptr_t)args.failed || args.failed != 0) {
    return false;
  }

  for (size_t i = 0u; i < H8_EXACT4K_OWNER_BLOCKS; ++i) {
    if (!h8_exact4k_is_aligned(args.blocks[i], 4096u) ||
        h8_route(args.blocks[i]) != H8_ROUTE_VALID) {
      return false;
    }
    h8_free(args.blocks[i]);
    if (h8_route(args.blocks[i]) != H8_ROUTE_INVALID) {
      return false;
    }
  }
  return true;
}

static bool h8_exact4k_reject_round(void) {
  return h8_malloc_aligned(2048u, 4096u) == NULL &&
         h8_malloc_aligned(4096u, 8192u) == NULL &&
         h8_malloc_aligned(4096u, 3u) == NULL;
}

int main(void) {
  h8_init();

  H8Stats stats = h8_stats();
  if (!stats.arena_reserved_bytes || (uintptr_t)h8g.arena_base % 4096u != 0u ||
      H8_SPAN_BYTES % 4096u != 0u ||
      h8_class_size(H8_CLASS_COUNT - 1u) != 4096u) {
    fprintf(stderr, "exact4k geometry proof failed\n");
    return 1;
  }

  bool ok = h8_exact4k_plain_round() && h8_exact4k_contract_round() &&
            h8_exact4k_reuse_round() &&
            h8_exact4k_owner_exit_round() && h8_exact4k_reject_round();
  printf("exact4k_aligned_contract=%s arena_base_mod4096=%zu\n",
         ok ? "PASS" : "FAIL", (size_t)((uintptr_t)h8g.arena_base % 4096u));
  return ok ? 0 : 1;
}
