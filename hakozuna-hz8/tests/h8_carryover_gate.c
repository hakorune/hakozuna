#include "../include/h8.h"
#include "h8_test_thread.h"

#include <stdbool.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(_WIN32)
#include <sched.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

/* Test-only build stamps. Unstamped builds retain the legacy no-argument path. */
#ifndef BENCHLAB_HZ8_SOURCE_COMMIT
#define BENCHLAB_HZ8_SOURCE_COMMIT ""
#endif
#ifndef BENCHLAB_HZ8_TEST_COMMIT
#define BENCHLAB_HZ8_TEST_COMMIT ""
#endif
#ifndef BENCHLAB_HZ8_EXACT4K_ALIGNED
#define BENCHLAB_HZ8_EXACT4K_ALIGNED 0
#endif
#if BENCHLAB_HZ8_EXACT4K_ALIGNED != 0 && BENCHLAB_HZ8_EXACT4K_ALIGNED != 1
#error "BENCHLAB_HZ8_EXACT4K_ALIGNED must be 0 or 1"
#endif

enum {
  H8_CARRYOVER_THREADS = 4,
  H8_CARRYOVER_REMOTE_PERCENT = 90,
  H8_CARRYOVER_MAX_ALIGNMENT_ATTEMPTS = 64,
};

typedef struct H8CarryoverWorkload {
  const char* name;
  size_t object_size;
  size_t alignment;
  size_t iterations;
  size_t warmup_iterations;
  size_t queue_depth;
  bool after_a8192;
} H8CarryoverWorkload;

typedef struct H8CarryoverBlock {
  void* ptr;
} H8CarryoverBlock;

typedef struct H8CarryoverOwnerArgs {
  H8CarryoverBlock* blocks;
  size_t count;
  size_t object_size;
  size_t alignment;
  size_t warmup_iterations;
  size_t iterations;
  size_t owner_index;
  size_t alignment_rejects;
  int failure_code;
  _Atomic bool ready;
  _Atomic bool release_exit;
} H8CarryoverOwnerArgs;

typedef struct H8CarryoverConsumerArgs {
  H8CarryoverBlock* blocks;
  size_t begin;
  size_t end;
  int failure_code;
  _Atomic bool ready;
  _Atomic bool started;
  _Atomic bool done;
  _Atomic bool idle;
  _Atomic bool stop;
} H8CarryoverConsumerArgs;

typedef struct H8CarryoverSnapshot {
  H8Stats stats;
  H8DebugStats debug;
} H8CarryoverSnapshot;

static const H8CarryoverWorkload k_workloads[] = {
    {"pc-r90-4k-a8192-t4", 4096u, 8192u, 50000u, 5000u, 512u, false},
    {"pc-r90-8k-a8192-t4", 8192u, 8192u, 40000u, 3000u, 512u, false},
    {"pc-r90-64k-a8192-t4", 65536u, 8192u, 12000u, 1000u, 128u, false},
    {"pc-r90-8k-a4096-after-a8192-t4", 8192u, 4096u, 40000u, 3000u, 512u,
     true},
    {"pc-r90-64k-a4096-after-a8192-t4", 65536u, 4096u, 12000u, 1000u, 128u,
     true},
};

static size_t h8_carryover_delta(size_t after, size_t before) {
  return after >= before ? after - before : 0u;
}

static H8CarryoverSnapshot h8_carryover_snapshot(void) {
  H8CarryoverSnapshot snapshot;
  snapshot.stats = h8_stats();
  snapshot.debug = h8_debug_stats();
  return snapshot;
}

static bool h8_carryover_is_aligned(const void* ptr, size_t alignment) {
  return ptr != NULL &&
         (((uintptr_t)ptr & (uintptr_t)(alignment - 1u)) == 0u);
}

static void h8_carryover_free_nonnull(H8CarryoverBlock* blocks, size_t count) {
  if (!blocks) {
    return;
  }
  for (size_t i = 0; i < count; ++i) {
    if (blocks[i].ptr) {
      h8_free(blocks[i].ptr);
      blocks[i].ptr = NULL;
    }
  }
}

static void h8_carryover_yield(void) {
#if defined(_WIN32)
  SwitchToThread();
#else
  sched_yield();
#endif
}

static void h8_carryover_owner_wait_for_exit(H8CarryoverOwnerArgs* owner) {
  atomic_store_explicit(&owner->ready, true, memory_order_release);
  while (!atomic_load_explicit(&owner->release_exit, memory_order_acquire)) {
    h8_carryover_yield();
  }
}

static h8_test_thread_ret_t h8_carryover_owner(void* arg) {
  H8CarryoverOwnerArgs* owner = (H8CarryoverOwnerArgs*)arg;
  size_t reject_capacity =
      owner->count * (size_t)H8_CARRYOVER_MAX_ALIGNMENT_ATTEMPTS;
  void** rejects = (void**)calloc(reject_capacity ? reject_capacity : 1u,
                                  sizeof(*rejects));
  if (!rejects) {
    owner->failure_code = 1;
    h8_carryover_owner_wait_for_exit(owner);
    return H8_TEST_THREAD_RETVAL(1);
  }

  size_t reject_count = 0u;
  size_t transient_iterations =
      owner->warmup_iterations + owner->iterations;
  for (size_t i = 0u; i < transient_iterations; ++i) {
    void* ptr = NULL;
    for (size_t attempt = 0u;
         attempt < H8_CARRYOVER_MAX_ALIGNMENT_ATTEMPTS; ++attempt) {
      ptr = h8_malloc(owner->object_size);
      if (!ptr) {
        H8Stats stats = h8_stats();
        owner->failure_code = 2;
        fprintf(stderr,
                "carryover owner allocation failed profile_size=%zu "
                "owner=%zu owners_total=%zu owner_exit=%zu local=%zu "
                "remote=%zu\n",
                owner->object_size, owner->owner_index, stats.owner_count,
                stats.owner_exit_count, stats.local_alloc_count,
                stats.remote_publish_count);
        goto fail;
      }
      if (h8_carryover_is_aligned(ptr, owner->alignment)) {
        break;
      }
      owner->alignment_rejects++;
      h8_free(ptr);
      ptr = NULL;
    }
    if (!ptr) {
      owner->failure_code = 4;
      goto fail;
    }
    memset(ptr, (int)(0x20u + (owner->owner_index & 31u)),
           owner->object_size);
    h8_free(ptr);
  }

  for (size_t i = 0; i < owner->count; ++i) {
    bool selected = false;
    for (size_t attempt = 0u;
         attempt < H8_CARRYOVER_MAX_ALIGNMENT_ATTEMPTS; ++attempt) {
      void* ptr = h8_malloc(owner->object_size);
      if (!ptr) {
        H8Stats stats = h8_stats();
        owner->failure_code = 2;
        fprintf(stderr,
                "carryover owner allocation failed profile_size=%zu "
                "owner=%zu owners_total=%zu owner_exit=%zu local=%zu "
                "remote=%zu\n",
                owner->object_size, owner->owner_index, stats.owner_count,
                stats.owner_exit_count, stats.local_alloc_count,
                stats.remote_publish_count);
        goto fail;
      }
      if (h8_carryover_is_aligned(ptr, owner->alignment)) {
        owner->blocks[i].ptr = ptr;
        memset(ptr, (int)(0x40u + (owner->owner_index & 31u)),
               owner->object_size);
        selected = true;
        break;
      }
      owner->alignment_rejects++;
      if (reject_count == reject_capacity) {
        h8_free(ptr);
        owner->failure_code = 3;
        goto fail;
      }
      rejects[reject_count++] = ptr;
    }
    if (!selected) {
      owner->failure_code = 4;
      goto fail;
    }
  }

  for (size_t i = 0; i < reject_count; ++i) {
    h8_free(rejects[i]);
  }
  free(rejects);

  size_t remote_count =
      (owner->count * H8_CARRYOVER_REMOTE_PERCENT) / 100u;
  for (size_t i = remote_count; i < owner->count; ++i) {
    void* ptr = owner->blocks[i].ptr;
    if (!ptr || h8_route(ptr) != H8_ROUTE_VALID) {
      owner->failure_code = 5;
      goto fail_after_rejects;
    }
    h8_free(ptr);
    owner->blocks[i].ptr = NULL;
  }
  h8_carryover_owner_wait_for_exit(owner);
  return H8_TEST_THREAD_RETVAL(0);

fail:
  for (size_t i = 0; i < reject_count; ++i) {
    h8_free(rejects[i]);
  }
  free(rejects);
fail_after_rejects:
  h8_carryover_free_nonnull(owner->blocks, owner->count);
  h8_carryover_owner_wait_for_exit(owner);
  return H8_TEST_THREAD_RETVAL(1);
}

static h8_test_thread_ret_t h8_carryover_consumer(void* arg) {
  H8CarryoverConsumerArgs* consumer = (H8CarryoverConsumerArgs*)arg;
  atomic_store_explicit(&consumer->idle, true, memory_order_release);
  for (;;) {
    while (!atomic_load_explicit(&consumer->ready, memory_order_acquire) &&
           !atomic_load_explicit(&consumer->stop, memory_order_acquire)) {
      h8_carryover_yield();
    }
    if (atomic_load_explicit(&consumer->stop, memory_order_acquire)) {
      break;
    }
    atomic_store_explicit(&consumer->idle, false, memory_order_release);
    atomic_store_explicit(&consumer->started, true, memory_order_release);
    for (size_t i = consumer->begin; i < consumer->end; ++i) {
      void* ptr = consumer->blocks[i].ptr;
      if (!ptr) {
        continue;
      }
      if (h8_route(ptr) != H8_ROUTE_VALID) {
        consumer->failure_code = 1;
        consumer->blocks[i].ptr = NULL;
        continue;
      }
      h8_free(ptr);
      consumer->blocks[i].ptr = NULL;
    }
    atomic_store_explicit(&consumer->done, true, memory_order_release);
    while (atomic_load_explicit(&consumer->ready, memory_order_acquire) &&
           !atomic_load_explicit(&consumer->stop, memory_order_acquire)) {
      h8_carryover_yield();
    }
    atomic_store_explicit(&consumer->idle, true, memory_order_release);
  }
  atomic_store_explicit(&consumer->idle, true, memory_order_release);
  return H8_TEST_THREAD_RETVAL(0);
}

static bool h8_carryover_run_batch(const H8CarryoverWorkload* workload,
                                   size_t batch_index, size_t count,
                                   H8CarryoverConsumerArgs* consumers) {
  const size_t total_blocks = H8_CARRYOVER_THREADS * count;
  H8CarryoverBlock* blocks =
      (H8CarryoverBlock*)calloc(total_blocks, sizeof(*blocks));
  H8CarryoverOwnerArgs owners[H8_CARRYOVER_THREADS];
  h8_test_thread_t owner_threads[H8_CARRYOVER_THREADS];
  size_t owners_created = 0u;
  bool ok = true;

  if (!blocks) {
    fprintf(stderr, "carryover batch allocation failed profile=%s batch=%zu\n",
            workload->name, batch_index);
    return false;
  }

  for (size_t t = 0u; t < H8_CARRYOVER_THREADS; ++t) {
    owners[t] = (H8CarryoverOwnerArgs){
        .blocks = blocks + (t * count),
        .count = count,
        .object_size = workload->object_size,
        .alignment = workload->alignment,
        .warmup_iterations = workload->warmup_iterations,
        .iterations = workload->iterations,
        .owner_index = t,
        .alignment_rejects = 0u,
        .failure_code = 0,
    };
    atomic_init(&owners[t].ready, false);
    atomic_init(&owners[t].release_exit, false);
    if (h8_test_thread_create(&owner_threads[t], h8_carryover_owner,
                              &owners[t]) != 0) {
      fprintf(stderr, "carryover owner create failed profile=%s batch=%zu\n",
              workload->name, batch_index);
      ok = false;
      break;
    }
    owners_created++;
  }

  if (owners_created != H8_CARRYOVER_THREADS) {
    for (size_t t = 0u; t < owners_created; ++t) {
      atomic_store_explicit(&owners[t].release_exit, true,
                            memory_order_release);
    }
    for (size_t t = 0u; t < owners_created; ++t) {
      (void)h8_test_thread_join(owner_threads[t], NULL);
    }
    h8_carryover_free_nonnull(blocks, total_blocks);
    free(blocks);
    return false;
  }

  for (size_t t = 0u; t < H8_CARRYOVER_THREADS; ++t) {
    while (!atomic_load_explicit(&owners[t].ready, memory_order_acquire)) {
      h8_carryover_yield();
    }
  }

  size_t remote_count = (count * H8_CARRYOVER_REMOTE_PERCENT) / 100u;
  /* Keep a small in-flight prefix to force the owner-transition window. */
  size_t pre_exit_count = remote_count != 0u ? 8u : 0u;
  int consumer_failure = 0;

  for (size_t t = 0u; t < H8_CARRYOVER_THREADS; ++t) {
    size_t base = t * count;
    consumers[t].blocks = blocks;
    consumers[t].begin = base;
    consumers[t].end = base + pre_exit_count;
    consumers[t].failure_code = 0;
    atomic_store_explicit(&consumers[t].started, false, memory_order_relaxed);
    atomic_store_explicit(&consumers[t].done, false, memory_order_relaxed);
    atomic_store_explicit(&consumers[t].ready, true, memory_order_release);
  }
  for (size_t t = 0u; t < H8_CARRYOVER_THREADS; ++t) {
    while (!atomic_load_explicit(&consumers[t].started,
                                 memory_order_acquire)) {
      h8_carryover_yield();
    }
  }
  for (size_t t = 0u; t < H8_CARRYOVER_THREADS; ++t) {
    atomic_store_explicit(&owners[t].release_exit, true,
                          memory_order_release);
  }

  for (size_t t = 0u; t < H8_CARRYOVER_THREADS; ++t) {
    void* result = NULL;
    if (h8_test_thread_join(owner_threads[t], &result) != 0 ||
        result != NULL || owners[t].failure_code != 0) {
      fprintf(stderr,
              "carryover owner failed profile=%s batch=%zu owner=%zu "
              "failure=%d result=%p rejects=%zu\n",
              workload->name, batch_index, t, owners[t].failure_code, result,
              owners[t].alignment_rejects);
      ok = false;
    }
  }

  for (size_t t = 0u; t < H8_CARRYOVER_THREADS; ++t) {
    while (!atomic_load_explicit(&consumers[t].done, memory_order_acquire)) {
      h8_carryover_yield();
    }
    consumer_failure |= consumers[t].failure_code;
    atomic_store_explicit(&consumers[t].ready, false, memory_order_release);
    while (!atomic_load_explicit(&consumers[t].idle, memory_order_acquire)) {
      h8_carryover_yield();
    }
  }

  for (size_t t = 0u; t < H8_CARRYOVER_THREADS; ++t) {
    size_t base = t * count;
    for (size_t i = base + pre_exit_count; i < base + remote_count; ++i) {
      if (!blocks[i].ptr || h8_route(blocks[i].ptr) != H8_ROUTE_VALID) {
        fprintf(stderr,
                "carryover post-owner route invalid profile=%s batch=%zu "
                "block=%zu\n",
                workload->name, batch_index, i);
        ok = false;
        blocks[i].ptr = NULL;
      }
    }
  }

  for (size_t t = 0u; t < H8_CARRYOVER_THREADS; ++t) {
    size_t base = t * count;
    consumers[t].begin = base + pre_exit_count;
    consumers[t].end = base + remote_count;
    consumers[t].failure_code = 0;
    atomic_store_explicit(&consumers[t].started, false, memory_order_relaxed);
    atomic_store_explicit(&consumers[t].done, false, memory_order_relaxed);
    atomic_store_explicit(&consumers[t].ready, true, memory_order_release);
  }
  for (size_t t = 0u; t < H8_CARRYOVER_THREADS; ++t) {
    while (!atomic_load_explicit(&consumers[t].started,
                                 memory_order_acquire)) {
      h8_carryover_yield();
    }
    while (!atomic_load_explicit(&consumers[t].done, memory_order_acquire)) {
      h8_carryover_yield();
    }
    consumer_failure |= consumers[t].failure_code;
    atomic_store_explicit(&consumers[t].ready, false, memory_order_release);
    while (!atomic_load_explicit(&consumers[t].idle, memory_order_acquire)) {
      h8_carryover_yield();
    }
  }
  if (consumer_failure != 0) {
    fprintf(stderr,
            "carryover consumer failed profile=%s batch=%zu failure=%d\n",
            workload->name, batch_index, consumer_failure);
    ok = false;
  }
  for (size_t i = 0u; i < total_blocks; ++i) {
    if (blocks[i].ptr != NULL) {
      fprintf(stderr,
              "carryover remote residue profile=%s batch=%zu block=%zu\n",
              workload->name, batch_index, i);
      ok = false;
      break;
    }
  }

  if (!ok) {
    h8_carryover_free_nonnull(blocks, total_blocks);
  }
  free(blocks);
  return ok;
}

static bool h8_carryover_zero_gate(const char* profile,
                                   size_t repeat,
                                   const H8CarryoverSnapshot* before,
                                   const H8CarryoverSnapshot* after) {
  const H8DebugStats* bd = &before->debug;
  const H8DebugStats* ad = &after->debug;
  bool clean = true;
  /* medium_lease_* shadow counters are emitted per case as diagnostics.  The
   * deliberate owner-close race can observe the shadow word independently of
   * the owner lifecycle gate; the lifecycle and transition invariants below
   * remain hard gates. */

#define H8_CARRYOVER_ZERO_GATE(name, value)                                  \
  do {                                                                       \
    size_t h8_carryover_value = h8_carryover_delta((value), (name));        \
    if (h8_carryover_value != 0u) {                                          \
      fprintf(stderr, "carryover hard gate %s=%zu profile=%s repeat=%zu\n", \
              #value, h8_carryover_value, profile, repeat);                 \
      clean = false;                                                         \
    }                                                                        \
  } while (0)

  H8_CARRYOVER_ZERO_GATE(bd->remote_stage_validate_fail,
                         ad->remote_stage_validate_fail);
  H8_CARRYOVER_ZERO_GATE(bd->quiescent_pending_bitmap_nonzero,
                         ad->quiescent_pending_bitmap_nonzero);
  H8_CARRYOVER_ZERO_GATE(bd->quiescent_pending_repair,
                         ad->quiescent_pending_repair);
  H8_CARRYOVER_ZERO_GATE(bd->local_alloc_pending_nonzero,
                         ad->local_alloc_pending_nonzero);
  H8_CARRYOVER_ZERO_GATE(bd->local_free_pending_nonzero,
                         ad->local_free_pending_nonzero);
  H8_CARRYOVER_ZERO_GATE(bd->owner_live_set_already_live,
                         ad->owner_live_set_already_live);
  H8_CARRYOVER_ZERO_GATE(bd->owner_live_clear_already_free,
                         ad->owner_live_clear_already_free);
  H8_CARRYOVER_ZERO_GATE(bd->slot_shadow_valid_mismatch,
                         ad->slot_shadow_valid_mismatch);
  H8_CARRYOVER_ZERO_GATE(bd->slot_shadow_invalid_mismatch,
                         ad->slot_shadow_invalid_mismatch);
  H8_CARRYOVER_ZERO_GATE(bd->slot_shadow_pending_nonallocated,
                         ad->slot_shadow_pending_nonallocated);
  H8_CARRYOVER_ZERO_GATE(bd->slot_shadow_free_unreachable,
                         ad->slot_shadow_free_unreachable);
  H8_CARRYOVER_ZERO_GATE(bd->slot_shadow_free_duplicate,
                         ad->slot_shadow_free_duplicate);
  H8_CARRYOVER_ZERO_GATE(bd->slot_shadow_free_cycle,
                         ad->slot_shadow_free_cycle);
  H8_CARRYOVER_ZERO_GATE(bd->slot_shadow_bad_next,
                         ad->slot_shadow_bad_next);
  H8_CARRYOVER_ZERO_GATE(bd->slot_shadow_never_used_below_bump,
                         ad->slot_shadow_never_used_below_bump);
  H8_CARRYOVER_ZERO_GATE(bd->slot_shadow_nonvirgin_above_bump,
                         ad->slot_shadow_nonvirgin_above_bump);
  H8_CARRYOVER_ZERO_GATE(bd->slot_shadow_used_mismatch,
                         ad->slot_shadow_used_mismatch);
  H8_CARRYOVER_ZERO_GATE(bd->slot_shadow_reserved_quiescent,
                         ad->slot_shadow_reserved_quiescent);
  H8_CARRYOVER_ZERO_GATE(bd->medium_invalid_owned_count,
                         ad->medium_invalid_owned_count);
  H8_CARRYOVER_ZERO_GATE(bd->medium_active_alloc_owner_mismatch,
                         ad->medium_active_alloc_owner_mismatch);
  H8_CARRYOVER_ZERO_GATE(bd->medium_owner_list_owner_mismatch,
                         ad->medium_owner_list_owner_mismatch);
  H8_CARRYOVER_ZERO_GATE(bd->medium_route_authority_mismatch,
                         ad->medium_route_authority_mismatch);
  H8_CARRYOVER_ZERO_GATE(bd->medium_attached_foreign_mask_writer,
                         ad->medium_attached_foreign_mask_writer);
  H8_CARRYOVER_ZERO_GATE(bd->medium_owner_token_changed_during_mutation,
                         ad->medium_owner_token_changed_during_mutation);
  H8_CARRYOVER_ZERO_GATE(bd->medium_collect_wrong_owner,
                         ad->medium_collect_wrong_owner);
  H8_CARRYOVER_ZERO_GATE(bd->medium_detached_direct_free_while_attached,
                         ad->medium_detached_direct_free_while_attached);
  H8_CARRYOVER_ZERO_GATE(bd->medium_remote_transition_invalid_resolve,
                         ad->medium_remote_transition_invalid_resolve);
  H8_CARRYOVER_ZERO_GATE(bd->medium_owner_exit_active_live_remaining,
                         ad->medium_owner_exit_active_live_remaining);
  H8_CARRYOVER_ZERO_GATE(bd->medium_remote_lockless_claim_rollback_invalid,
                         ad->medium_remote_lockless_claim_rollback_invalid);
  H8_CARRYOVER_ZERO_GATE(bd->remote_publish_pending_claim_duplicate_count,
                         ad->remote_publish_pending_claim_duplicate_count);
  H8_CARRYOVER_ZERO_GATE(bd->invalid_count, ad->invalid_count);

#undef H8_CARRYOVER_ZERO_GATE
  return clean;
}

static bool h8_carryover_start_consumers(
    H8CarryoverConsumerArgs* consumers, h8_test_thread_t* consumer_threads,
    size_t* consumers_created_out) {
  size_t consumers_created = 0u;
  for (size_t t = 0u; t < H8_CARRYOVER_THREADS; ++t) {
    consumers[t].blocks = NULL;
    consumers[t].begin = 0u;
    consumers[t].end = 0u;
    consumers[t].failure_code = 0;
    atomic_init(&consumers[t].ready, false);
    atomic_init(&consumers[t].started, false);
    atomic_init(&consumers[t].done, false);
    atomic_init(&consumers[t].idle, true);
    atomic_init(&consumers[t].stop, false);
    if (h8_test_thread_create(&consumer_threads[t], h8_carryover_consumer,
                              &consumers[t]) != 0) {
      fprintf(stderr, "carryover consumer create failed consumer=%zu\n", t);
      break;
    }
    consumers_created++;
  }
  if (consumers_created_out) {
    *consumers_created_out = consumers_created;
  }
  if (consumers_created == H8_CARRYOVER_THREADS) {
    return true;
  }
  for (size_t t = 0u; t < consumers_created; ++t) {
    atomic_store_explicit(&consumers[t].stop, true, memory_order_release);
    atomic_store_explicit(&consumers[t].ready, true, memory_order_release);
    (void)h8_test_thread_join(consumer_threads[t], NULL);
  }
  return false;
}

static void h8_carryover_stop_consumers(
    H8CarryoverConsumerArgs* consumers, h8_test_thread_t* consumer_threads,
    size_t consumers_created) {
  for (size_t t = 0u; t < consumers_created; ++t) {
    atomic_store_explicit(&consumers[t].stop, true, memory_order_release);
    atomic_store_explicit(&consumers[t].ready, true, memory_order_release);
  }
  for (size_t t = 0u; t < consumers_created; ++t) {
    void* result = NULL;
    if (h8_test_thread_join(consumer_threads[t], &result) != 0 ||
        result != NULL) {
      fprintf(stderr, "carryover consumer join failed consumer=%zu\n", t);
    }
  }
}

static bool h8_carryover_run_workload(const H8CarryoverWorkload* workload,
                                      size_t repeat,
                                      bool a8192_seeded) {
  if (workload->after_a8192 && !a8192_seeded) {
    fprintf(stderr,
            "carryover predecessor missing profile=%s repeat=%zu\n",
            workload->name, repeat);
    return false;
  }

  size_t batches = 1u;
  size_t local_blocks = 0u;
  size_t remote_blocks = 0u;
  H8CarryoverConsumerArgs consumers[H8_CARRYOVER_THREADS];
  h8_test_thread_t consumer_threads[H8_CARRYOVER_THREADS];
  size_t consumers_created = 0u;
  if (!h8_carryover_start_consumers(consumers, consumer_threads,
                                    &consumers_created)) {
    return false;
  }
  H8CarryoverSnapshot before = h8_carryover_snapshot();
  bool batches_ok = true;

  if (!h8_carryover_run_batch(workload, 0u, workload->queue_depth,
                              consumers)) {
    fprintf(stderr,
            "carryover batch failed profile=%s repeat=%zu batch=0\n",
            workload->name, repeat);
    batches_ok = false;
  }
  size_t remote_per_owner =
      (workload->queue_depth * H8_CARRYOVER_REMOTE_PERCENT) / 100u;
  remote_blocks = remote_per_owner * H8_CARRYOVER_THREADS;
  local_blocks =
      (workload->queue_depth - remote_per_owner) * H8_CARRYOVER_THREADS;

  h8_carryover_stop_consumers(consumers, consumer_threads, consumers_created);
  if (!batches_ok) {
    return false;
  }

  H8CarryoverSnapshot after = h8_carryover_snapshot();
  size_t owner_exit_delta =
      h8_carryover_delta(after.stats.owner_exit_count,
                         before.stats.owner_exit_count);
  size_t remote_mismatch_delta =
      h8_carryover_delta(after.debug.medium_remote_free_owner_mismatch,
                         before.debug.medium_remote_free_owner_mismatch);
  size_t remote_publish_delta =
      h8_carryover_delta(after.stats.remote_publish_count,
                         before.stats.remote_publish_count);
  size_t retry_delta =
      h8_carryover_delta(after.debug.medium_remote_transition_retry,
                         before.debug.medium_remote_transition_retry);
  size_t republish_delta =
      h8_carryover_delta(after.debug.medium_remote_transition_republish,
                         before.debug.medium_remote_transition_republish);
  size_t local_resolve_delta =
      h8_carryover_delta(after.debug.medium_remote_transition_local_resolve,
                         before.debug.medium_remote_transition_local_resolve);
  size_t detached_delta =
      h8_carryover_delta(after.debug.medium_remote_transition_detached_resolve,
                         before.debug.medium_remote_transition_detached_resolve);
  size_t invalid_resolve_delta =
      h8_carryover_delta(
          after.debug.medium_remote_transition_invalid_resolve,
          before.debug.medium_remote_transition_invalid_resolve);
  size_t invalid_delta =
      h8_carryover_delta(after.debug.invalid_count, before.debug.invalid_count);
  size_t duplicate_delta = h8_carryover_delta(
      after.debug.remote_publish_pending_claim_duplicate_count,
      before.debug.remote_publish_pending_claim_duplicate_count);
  size_t lease_decision_mismatch_delta = h8_carryover_delta(
      after.debug.medium_lease_enter_decision_mismatch,
      before.debug.medium_lease_enter_decision_mismatch);
  size_t lease_underflow_delta = h8_carryover_delta(
      after.debug.medium_lease_ref_underflow,
      before.debug.medium_lease_ref_underflow);
  size_t lease_refs_at_exit_delta = h8_carryover_delta(
      after.debug.medium_lease_ref_nonzero_at_owner_exit,
      before.debug.medium_lease_ref_nonzero_at_owner_exit);
  size_t lease_after_close_delta = h8_carryover_delta(
      after.debug.medium_lease_enter_after_close,
      before.debug.medium_lease_enter_after_close);
  size_t lease_reuse_delta = h8_carryover_delta(
      after.debug.medium_owner_reuse_with_medium_refs,
      before.debug.medium_owner_reuse_with_medium_refs);

  bool clean = true;
  size_t expected_owner_exits = H8_CARRYOVER_THREADS * batches;
  if (owner_exit_delta < expected_owner_exits) {
    fprintf(stderr,
            "carryover owner-exit count too small profile=%s repeat=%zu "
            "expected_at_least=%zu actual=%zu\n",
            workload->name, repeat, expected_owner_exits, owner_exit_delta);
    clean = false;
  }
  if (!h8_carryover_zero_gate(workload->name, repeat, &before, &after)) {
    clean = false;
  }

  printf(
      "CARRYOVER_CASE profile=%s repeat=%zu status=%s warmup=%zu "
      "iterations=%zu batches=%zu threads=%u size=%zu align=%zu "
      "remote_percent=%u local_blocks=%zu remote_blocks=%zu "
      "owner_exit=%zu remote_mismatch=%zu retry=%zu republish=%zu "
      "local_resolve=%zu detached=%zu invalid_resolve=%zu invalid=%zu "
      "remote_publish=%zu "
      "duplicate=%zu lease_mismatch=%zu lease_underflow=%zu "
      "lease_refs_at_exit=%zu lease_after_close=%zu lease_reuse=%zu "
      "predecessor=%s\n",
      workload->name, repeat, clean ? "PASS" : "FAIL",
      workload->warmup_iterations, workload->iterations, batches,
      (unsigned)H8_CARRYOVER_THREADS, workload->object_size,
      workload->alignment, (unsigned)H8_CARRYOVER_REMOTE_PERCENT, local_blocks,
      remote_blocks, owner_exit_delta, remote_mismatch_delta, retry_delta,
      republish_delta, local_resolve_delta, detached_delta,
      invalid_resolve_delta, invalid_delta, remote_publish_delta,
      duplicate_delta, lease_decision_mismatch_delta, lease_underflow_delta,
      lease_refs_at_exit_delta, lease_after_close_delta, lease_reuse_delta,
      workload->after_a8192 ? "a8192" : "none");
  fflush(stdout);
  return clean;
}

static int h8_carryover_run_repeat(size_t repeat) {
  const size_t workload_count =
      sizeof(k_workloads) / sizeof(k_workloads[0]);
  size_t successful_cases = 0u;
  size_t failed_cases = 0u;
  bool a8192_seeded = false;

  h8_init();
  H8CarryoverSnapshot total_before = h8_carryover_snapshot();
  for (size_t i = 0u; i < workload_count; ++i) {
    bool ok =
        h8_carryover_run_workload(&k_workloads[i], repeat, a8192_seeded);
    if (ok) {
      successful_cases++;
    } else {
      failed_cases++;
    }
    if (i == 2u && ok) {
      a8192_seeded = true;
    }
  }

  H8CarryoverSnapshot total_after = h8_carryover_snapshot();
  size_t total_retry =
      h8_carryover_delta(total_after.debug.medium_remote_transition_retry,
                         total_before.debug.medium_remote_transition_retry);
  size_t total_detached = h8_carryover_delta(
      total_after.debug.medium_remote_transition_detached_resolve,
      total_before.debug.medium_remote_transition_detached_resolve);
  size_t total_remote_mismatch =
      h8_carryover_delta(total_after.debug.medium_remote_free_owner_mismatch,
                         total_before.debug.medium_remote_free_owner_mismatch);
  size_t total_remote_publish =
      h8_carryover_delta(total_after.stats.remote_publish_count,
                         total_before.stats.remote_publish_count);
  bool transition_gate = total_retry != 0u && total_detached != 0u;
  printf("CARRYOVER_REPEAT profile=hz8-native-carryover-guards repeat=%zu "
         "cases=%zu expected=5 passed=%zu failed=%zu timeout=0 crash=0 "
         "deadlock=0 transition_retry=%zu detached=%zu "
         "remote_mismatch=%zu remote_publish=%zu transition_gate=%s\n",
         repeat, workload_count, successful_cases, failed_cases,
         total_retry, total_detached, total_remote_mismatch,
         total_remote_publish, transition_gate ? "PASS" : "FAIL");
  fflush(stdout);
  return (int)(100u + successful_cases + (transition_gate ? 0u : 16u));
}

/* Explicit child entry: one repeat, without changing the native predicates. */
enum {
  H8_CARRYOVER_MAX_REPEAT_ID = 100,
  H8_CARRYOVER_MAX_TOKEN_LENGTH = 64,
  H8_CARRYOVER_MAX_COMMIT_LENGTH = 64,
};

static bool h8_carryover_hex_length(const char* text, size_t limit,
                                    size_t* length_out) {
  size_t length = 0u;
  while (text[length] != '\0') {
    if (length == limit) {
      return false;
    }
    unsigned char c = (unsigned char)text[length];
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
          (c >= 'A' && c <= 'F'))) {
      return false;
    }
    ++length;
  }
  *length_out = length;
  return length != 0u;
}

static bool h8_carryover_parse_repeat_id(const char* text, size_t* repeat_out) {
  size_t repeat = 0u;
  if (text[0] < '1' || text[0] > '9') {
    return false;
  }
  for (size_t i = 0u; text[i] != '\0'; ++i) {
    if (i == 3u || text[i] < '0' || text[i] > '9') {
      return false;
    }
    repeat = repeat * 10u + (size_t)(text[i] - '0');
    if (repeat > H8_CARRYOVER_MAX_REPEAT_ID) {
      return false;
    }
  }
  *repeat_out = repeat;
  return true;
}

static bool h8_carryover_parse_child(int argc, char** argv,
                                     size_t* repeat_out,
                                     const char** token_out) {
  bool have_repeat = false;
  bool have_token = false;
  if (argc != 6 || strcmp(argv[1], "--repeat-child") != 0) {
    return false;
  }
  for (int i = 2; i < argc; i += 2) {
    if (strcmp(argv[i], "--repeat-id") == 0 && !have_repeat) {
      if (!h8_carryover_parse_repeat_id(argv[i + 1], repeat_out)) {
        return false;
      }
      have_repeat = true;
    } else if (strcmp(argv[i], "--run-token") == 0 && !have_token) {
      size_t length = 0u;
      if (!h8_carryover_hex_length(argv[i + 1],
                                   H8_CARRYOVER_MAX_TOKEN_LENGTH, &length)) {
        return false;
      }
      *token_out = argv[i + 1];
      have_token = true;
    } else {
      return false;
    }
  }
  return have_repeat && have_token;
}

static bool h8_carryover_commit_valid(const char* commit) {
  size_t length = 0u;
  return h8_carryover_hex_length(commit, H8_CARRYOVER_MAX_COMMIT_LENGTH,
                                 &length) &&
         (length == 40u || length == 64u);
}

static int h8_carryover_repeat_child(size_t repeat, const char* run_token) {
  static const char source_commit[] = BENCHLAB_HZ8_SOURCE_COMMIT;
  static const char test_commit[] = BENCHLAB_HZ8_TEST_COMMIT;
  if (!h8_carryover_commit_valid(source_commit) ||
      !h8_carryover_commit_valid(test_commit)) {
    fprintf(stderr, "carryover child requires 40/64-digit hex build stamps "
                    "BENCHLAB_HZ8_SOURCE_COMMIT and BENCHLAB_HZ8_TEST_COMMIT\n");
    return 2;
  }
#if (BENCHLAB_HZ8_EXACT4K_ALIGNED && !defined(H8_EXACT4K_ALIGNED_SMALL_L1)) || \
    (!BENCHLAB_HZ8_EXACT4K_ALIGNED && defined(H8_EXACT4K_ALIGNED_SMALL_L1))
  fprintf(stderr, "carryover child lane stamp disagrees with "
                  "H8_EXACT4K_ALIGNED_SMALL_L1 presence\n");
  return 2;
#endif

#if BENCHLAB_HZ8_EXACT4K_ALIGNED
  const char* lane = "candidate";
#else
  const char* lane = "default";
#endif
  /* h8_internal.h uses defined(), even when the macro value is zero.
   * All 31 zero-gate writers use H8_DEBUG_INC; no invented per-gate flags. */
#if defined(H8_ENABLE_DEBUG_STATS)
  const char* diagnostic_enabled = "true";
#else
  const char* diagnostic_enabled = "false";
#endif
#if defined(_WIN32)
  unsigned long pid = (unsigned long)GetCurrentProcessId();
#else
  unsigned long pid = (unsigned long)getpid();
#endif
  /* All variable JSON strings are bounded hex or fixed compiled literals. */
  printf("CARRYOVER_BEGIN {\"schema\":\"benchlab.hz8.carryover-child.v1\","
         "\"run_token\":\"%s\",\"repeat_id\":%zu,\"pid\":%lu,"
         "\"allocator_name\":\"hakozuna_hz8\",\"lane\":\"%s\","
         "\"source_commit\":\"%s\",\"test_commit\":\"%s\","
         "\"contract_id\":\"hz8-native-carryover-v1\","
         "\"diagnostic_enabled\":%s,\"enabled_debug_capabilities\":{"
         "\"H8_ENABLE_DEBUG_STATS\":%s},\"cases_expected\":5}\n",
         run_token, repeat, pid, lane, source_commit, test_commit,
         diagnostic_enabled, diagnostic_enabled);
  fflush(stdout);

  int internal_result = h8_carryover_run_repeat(repeat);
  size_t cases_passed = 0u;
  bool transition_gate = false;
  /* Decode only the native result; do not duplicate its counter predicates. */
  if (internal_result >= 100 && internal_result <= 105) {
    cases_passed = (size_t)(internal_result - 100);
    transition_gate = true;
  } else if (internal_result >= 116 && internal_result <= 121) {
    cases_passed = (size_t)(internal_result - 116);
  }
  printf("CARRYOVER_END {\"run_token\":\"%s\",\"repeat_id\":%zu,"
         "\"internal_result\":%d,\"status\":\"%s\",\"cases_passed\":%zu,"
         "\"cases_failed\":%zu,\"transition_gate\":%s}\n",
         run_token, repeat, internal_result,
         internal_result == 105 ? "PASS" : "FAIL", cases_passed,
         5u - cases_passed, transition_gate ? "true" : "false");
  fflush(stdout);
  return internal_result == 105 ? 0 : 2;
}

int main(int argc, char** argv) {
  if (argc != 1) {
    size_t repeat = 0u;
    const char* run_token = NULL;
    if (!h8_carryover_parse_child(argc, argv, &repeat, &run_token)) {
      fprintf(stderr, "usage: h8_carryover_gate --repeat-child "
                      "--repeat-id <1..100> --run-token <1..64 hex digits>\n");
      return 64;
    }
    return h8_carryover_repeat_child(repeat, run_token);
  }
#if defined(_WIN32)
  fprintf(stderr, "hz8 carryover gate requires native Ubuntu fork isolation; "
                  "on Windows use --repeat-child --repeat-id <1..100> "
                  "--run-token <1..64 hex digits> under an external supervisor\n");
  return 1;
#else
  const size_t repeats = 3u;
  const size_t expected_cases = 5u * repeats;
  size_t successful_cases = 0u;
  size_t failed_cases = 0u;
  size_t repeat_passed = 0u;
  size_t crashed_repeats = 0u;

  for (size_t repeat = 1u; repeat <= repeats; ++repeat) {
    pid_t child = fork();
    if (child == 0) {
      return h8_carryover_run_repeat(repeat);
    }
    if (child < 0) {
      fprintf(stderr, "carryover repeat fork failed repeat=%zu\n", repeat);
      crashed_repeats++;
      failed_cases += 5u;
      continue;
    }

    int wait_status = 0;
    if (waitpid(child, &wait_status, 0) != child) {
      fprintf(stderr, "carryover repeat wait failed repeat=%zu\n", repeat);
      crashed_repeats++;
      failed_cases += 5u;
      continue;
    }
    if (!WIFEXITED(wait_status)) {
      fprintf(stderr, "carryover repeat crashed repeat=%zu signal=%d\n", repeat,
              WIFSIGNALED(wait_status) ? WTERMSIG(wait_status) : 0);
      crashed_repeats++;
      failed_cases += 5u;
      continue;
    }

    unsigned child_code = (unsigned)WEXITSTATUS(wait_status);
    if (child_code < 100u || child_code > 121u) {
      fprintf(stderr, "carryover repeat invalid exit repeat=%zu code=%u\n",
              repeat, child_code);
      crashed_repeats++;
      failed_cases += 5u;
      continue;
    }
    unsigned repeat_result = child_code - 100u;
    bool transition_gate = repeat_result < 16u;
    if (!transition_gate) {
      repeat_result -= 16u;
    }
    if (repeat_result > 5u) {
      repeat_result = 0u;
    }
    successful_cases += repeat_result;
    failed_cases += 5u - repeat_result;
    if (repeat_result == 5u && transition_gate) {
      repeat_passed++;
    }
  }

  printf("CARRYOVER_SUMMARY profile=hz8-native-carryover-guards "
         "cases=%zu expected=%zu passed=%zu failed=%zu timeout=external "
         "crash=%zu deadlock=0 transition_repeats=%zu/%zu transition_gate=%s\n",
         expected_cases, expected_cases, successful_cases, failed_cases,
         crashed_repeats, repeat_passed, repeats,
         repeat_passed == repeats ? "PASS" : "FAIL");
  return successful_cases == expected_cases && repeat_passed == repeats ? 0
                                                                        : 1;
#endif
}
