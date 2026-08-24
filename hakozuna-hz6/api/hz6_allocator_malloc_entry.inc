void* hz6_malloc(Hz6Allocator* allocator, size_t size) {
  if (!allocator) {
    return NULL;
  }
  if (!hz6_owner_is_alive(&allocator->owner, allocator->owner.token)) {
    return NULL;
  }
#if HZ6_SHARED_ROUTE_DIRECTORY_L1 && \
    HZ6_SHARED_ROUTE_DIRECTORY_TOMBSTONE_MAINTENANCE_L1
  hz6_shared_route_directory_maintain_tombstones();
#endif
#if HZ6_ROUTE_DOMAIN_SYNC_L1 && HZ6_ROUTE_COMPACT_DEFER_REMOTE_L1
  hz6_allocator_route_maintain_tombstones(allocator);
#endif

  uint16_t class_id = 0;
  const Hz6FrontOps* front = NULL;
#if HZ6_TOY_PRECLASSIFIED_MALLOC_L1
  if (size <= 4096u) {
    class_id = hz6_allocator_toy_class_for_small_size(size);
    front = hz6_toy_front_ops();
  } else
#endif
  {
    front = hz6_front_for_allocation(size, 16, &class_id);
  }
  if (!front || !front->alloc) {
    ++allocator->stats.alloc_fail;
    return NULL;
  }

#if HZ6_SAME_OWNER_FAST_L1 || HZ6_LOCAL_CACHE_DIRECT_ALLOC_L1
  Hz6ObjectDescriptor* direct_descriptor = NULL;
  hz6_toy_small_hotpath_diag_malloc_fast_attempt(allocator, front->front_id,
                                                 class_id);
  void* direct_ptr = NULL;
#if HZ6_LOCAL_CACHE_DIRECT_ALLOC_L1
#if HZ6_MIDPAGE_DIRECT_LOCAL_SKIP_TRANSFER_FIRST_L1 && \
    HZ6_LOCAL_CACHE_DIRECT_REUSE_L1
  if (HZ6_MIDPAGE_SKIP_TRANSFER_UNLIKELY(front->front_id ==
                                         HZ6_FRONT_MIDPAGE)) {
    direct_ptr = hz6_allocator_midpage_direct_local_alloc_skip_transfer(
        allocator, class_id, &direct_descriptor);
  } else
#endif
  {
    direct_ptr = hz6_allocator_direct_local_alloc(
        allocator, front->front_id, class_id, &direct_descriptor);
  }
#endif
#if HZ6_SAME_OWNER_FAST_L1
  if (!direct_ptr) {
    direct_ptr = hz6_allocator_same_owner_fast_alloc_inline(
        allocator, front->front_id, class_id);
  }
#endif
  if (direct_ptr) {
    if (front->front_id == HZ6_FRONT_MIDPAGE) {
#if HZ6_DIAGNOSTIC_PROBES
      ++allocator->stats.midpage_active_map_register_direct;
#endif
      hz6_midpage_active_map_register(
          allocator, front->front_id, class_id, direct_ptr, direct_descriptor);
    }
    hz6_toy_small_active_map_register(
        allocator, front->front_id, class_id, direct_ptr, direct_descriptor);
    hz6_toy_small_hotpath_diag_malloc_fast_hit(allocator, front->front_id,
                                               class_id);
    return direct_ptr;
  }
  hz6_allocator_remote_pending_note_frontcache_miss(
      allocator, front->front_id, class_id);
#if HZ6_MIDPAGE_PREFILL_DIRECT_REUSE_L1 && HZ6_LOCAL_CACHE_DIRECT_ALLOC_L1
  if (front->front_id == HZ6_FRONT_MIDPAGE &&
      hz6_midpage_prefill_run(allocator, class_id) != 0) {
    direct_descriptor = NULL;
    direct_ptr = hz6_allocator_direct_local_alloc(
        allocator, front->front_id, class_id, &direct_descriptor);
    if (direct_ptr) {
#if HZ6_DIAGNOSTIC_PROBES
      ++allocator->stats.midpage_active_map_register_direct;
#endif
      hz6_midpage_active_map_register(
          allocator, front->front_id, class_id, direct_ptr,
          direct_descriptor);
      hz6_toy_small_hotpath_diag_malloc_fast_hit(allocator, front->front_id,
                                                 class_id);
      return direct_ptr;
    }
  }
#endif
#endif

  hz6_toy_small_hotpath_diag_malloc_front_dispatch(allocator, front->front_id,
                                                   class_id);
  hz6_allocator_remote_pending_note_front_dispatch(
      allocator, front->front_id, class_id);
#if HZ6_MIDPAGE_ALLOC_DESCRIPTOR_OUT_L1
  if (front->front_id == HZ6_FRONT_MIDPAGE) {
    Hz6ObjectDescriptor* midpage_descriptor = NULL;
    void* midpage_ptr = hz6_midpage_alloc_with_descriptor(
        allocator, class_id, size, &midpage_descriptor);
    if (!midpage_ptr) {
      ++allocator->stats.alloc_fail;
      return NULL;
    }
    if (midpage_descriptor) {
#if HZ6_DIAGNOSTIC_PROBES
      ++allocator->stats.midpage_active_map_register_front_alloc;
#endif
      hz6_midpage_active_map_register(allocator, front->front_id, class_id,
                                      midpage_ptr, midpage_descriptor);
    } else {
#if HZ6_DIAGNOSTIC_PROBES
      ++allocator->stats.midpage_active_map_register_route_fallback;
#endif
      hz6_midpage_active_map_register_route(allocator, front->front_id,
                                            class_id, midpage_ptr);
    }
    return midpage_ptr;
  }
#endif
  void* ptr = front->alloc(allocator, class_id, size);
  if (!ptr) {
    ++allocator->stats.alloc_fail;
  } else if (front->front_id == HZ6_FRONT_MIDPAGE) {
#if HZ6_DIAGNOSTIC_PROBES
    ++allocator->stats.midpage_active_map_register_route_fallback;
#endif
    hz6_midpage_active_map_register_route(
        allocator, front->front_id, class_id, ptr);
  }
  return ptr;
}
