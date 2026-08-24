void h8_page8k_remote_thread_shutdown(void) {
  H8Page8KRemoteOwner* owner = g_current_owner;
  if (!owner) return;
  g_current_owner = NULL;
  (void)h8_page8k_remote_owner_close(owner);
  h8_page8k_remote_owner_destroy(owner);
}

bool h8_page8k_remote_accepts_size(size_t size) {
#if defined(H8_MEDIUM_PAGE_GENERAL_GEOMETRY_L1)
  return h8_page8k_geometry_for_size(size, NULL, NULL, NULL);
#elif defined(H8_MEDIUM_PAGE8K_RANGE4097_L1)
  return size >= 4097u && size <= H8_PAGE8K_BYTES;
#else
  return size == H8_PAGE8K_BYTES;
#endif
}

static H8Page8KRemoteOwner* h8_page8k_current_owner(void) {
  if (!g_current_owner) {
    H8_PAGE8K_STAT_INC(owner_create);
    uint32_t token =
        atomic_fetch_add_explicit(&g_next_owner_token, 1u, memory_order_relaxed);
    g_current_owner = h8_page8k_remote_owner_create(token);
  }
  return g_current_owner;
}

void* h8_page8k_remote_malloc_current(size_t size) {
  if (!h8_page8k_remote_accepts_size(size)) return NULL;
  H8_PAGE8K_STAT_INC(dispatch_alloc_attempt);
#if defined(H8_MEDIUM_PAGE8K_RANGE4097_L1)
  H8_PAGE8K_STAT_INC(range_eligible_alloc);
#endif
  H8Page8KRemoteOwner* owner = h8_page8k_current_owner();
  if (!owner) return NULL;
  uint8_t class_id = 0u;
#if defined(H8_MEDIUM_PAGE_GENERAL_GEOMETRY_L1)
  uint8_t slot_count;
  uint16_t slot_size;
  if (!h8_page8k_geometry_for_size(size, &class_id, &slot_size, &slot_count))
    return NULL;
#endif
  H8Page8KRemotePage** active =
      h8_page8k_owner_active_slot(owner, class_id);
  if (*active) {
    void* ptr = h8_page8k_remote_alloc(owner, *active);
    if (ptr) {
      H8_PAGE8K_STAT_INC(dispatch_alloc_served);
      H8_PAGE8K_STAT_INC(range_served_alloc);
      return ptr;
    }
  }
  for (;;) {
    H8Page8KRemotePage* page = h8_page8k_available_pop(owner, class_id);
    if (!page) break;
    *active = page;
    void* ptr = h8_page8k_remote_alloc(owner, page);
    if (ptr) {
      H8_PAGE8K_STAT_INC(dispatch_alloc_served);
      H8_PAGE8K_STAT_INC(range_served_alloc);
      return ptr;
    }
    *active = NULL;
  }
  h8_page8k_remote_drain(owner);
  if (*active) {
    void* ptr = h8_page8k_remote_alloc(owner, *active);
    if (ptr) {
      H8_PAGE8K_STAT_INC(dispatch_alloc_served);
      H8_PAGE8K_STAT_INC(range_served_alloc);
      return ptr;
    }
  }
  for (;;) {
    H8Page8KRemotePage* page = h8_page8k_available_pop(owner, class_id);
    if (!page) break;
    *active = page;
    void* ptr = h8_page8k_remote_alloc(owner, page);
    if (ptr) {
      H8_PAGE8K_STAT_INC(dispatch_alloc_served);
      H8_PAGE8K_STAT_INC(range_served_alloc);
      return ptr;
    }
    *active = NULL;
  }
  if (h8_page8k_remote_adopt_one_class(owner, class_id) && *active) {
    void* ptr = h8_page8k_remote_alloc(owner, *active);
    if (ptr) {
      H8_PAGE8K_STAT_INC(dispatch_alloc_served);
      H8_PAGE8K_STAT_INC(range_served_alloc);
      return ptr;
    }
  }
  if (owner->page_count >= H8_PAGE8K_OWNER_PAGE_CAP) {
    H8_PAGE8K_STAT_INC(page_cap_reject);
    return NULL;
  }
  H8Page8KRemotePage* page;
#if defined(H8_MEDIUM_PAGE_GENERAL_GEOMETRY_L1)
  page = h8_page8k_remote_page_create_geometry(owner, class_id, slot_size,
                                                slot_count);
#else
  page = h8_page8k_remote_page_create(owner);
#endif
  if (!page) return NULL;
  void* ptr = h8_page8k_remote_alloc(owner, page);
  if (ptr) {
    H8_PAGE8K_STAT_INC(dispatch_alloc_served);
    H8_PAGE8K_STAT_INC(range_served_alloc);
  }
  return ptr;
}

bool h8_page8k_remote_free_current(void* ptr, bool* owned_out) {
#if defined(H8_MEDIUM_PAGE8K_TARGET_DISPATCH_L1)
  H8_PAGE8K_STAT_INC(dispatch_free_attempt);
  if (g_current_owner) H8_PAGE8K_STAT_INC(dispatch_free_owner_present);
  bool owned = false;
  bool freed = h8_page8k_remote_free(g_current_owner, ptr, &owned);
  if (owned) H8_PAGE8K_STAT_INC(dispatch_free_owned);
  else H8_PAGE8K_STAT_INC(dispatch_free_miss);
  if (freed) H8_PAGE8K_STAT_INC(dispatch_free_success);
  if (owned_out) *owned_out = owned;
  return freed;
#else
  H8Page8KRemoteOwner* owner = h8_page8k_current_owner();
  if (!owner) {
    if (owned_out) *owned_out = false;
    return false;
  }
  return h8_page8k_remote_free(owner, ptr, owned_out);
#endif
}

size_t h8_page8k_remote_drain_all_control(void) {
  size_t total = 0u;
  size_t owner_visits = 0u;
  h8_platform_mutex_lock(&g_owner_list_lock);
  for (H8Page8KRemoteOwner* owner = g_owner_list;
       owner && owner_visits < 1024u;
       owner = owner->global_next) {
    ++owner_visits;
    if (!owner->permanent && owner != g_current_owner) {
      H8_PAGE8K_STAT_INC(drain_all_skipped_live);
      continue;
    }
    for (size_t pass = 0u; pass < 4u; ++pass) {
      size_t drained = h8_page8k_remote_drain(owner);
      total += drained;
      if (drained == 0u) break;
      if (pass == 3u) H8_PAGE8K_STAT_INC(drain_all_limit);
    }
  }
  H8_PAGE8K_STAT_ADD(drain_all_owner_visits, owner_visits);
  if (owner_visits == 1024u) H8_PAGE8K_STAT_INC(drain_all_limit);
  h8_platform_mutex_unlock(&g_owner_list_lock);
  return total;
}
