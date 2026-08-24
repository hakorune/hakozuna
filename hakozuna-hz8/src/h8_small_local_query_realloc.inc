static bool h8_small_usable_size(void* ptr, size_t* usable_out) {
  if (!h8_arena_contains(ptr)) {
    return false;
  }
  H8Span* span = atomic_load_explicit(
      &h8g.spans[h8_span_index_from_ptr(ptr)], memory_order_acquire);
  if (!span || h8_span_state_load(span) == H8_SPAN_RETIRED) {
    return false;
  }
  size_t slot = 0;
  if (!h8_slot_index_from_ptr_checked(span, ptr, &slot)) {
    return false;
  }
  uint32_t state = h8_slot_state_load_hot(span, slot);
  if (h8_slot_state_tag(state) != (H8_SLOT_ALLOCATED >> H8_SLOT_TAG_SHIFT) ||
      h8_bitmap_test(span->pending_bits, slot)) {
    return false;
  }
  *usable_out = h8_class_size(span->class_id);
  return true;
}

bool h8_usable_size_inner(void* ptr, size_t* usable_out, bool* owned_out) {
  if (owned_out) {
    *owned_out = false;
  }
  if (usable_out) {
    *usable_out = 0;
  }
  if (!ptr) {
    return false;
  }
  h8_init();
  if (h8_arena_contains(ptr)) {
    if (owned_out) {
      *owned_out = true;
    }
    return h8_small_usable_size(ptr, usable_out);
  }
#if defined(H8_LARGE_DIRECT_OWNED_L1)
  bool direct_maybe = h8_direct_large_maybe_contains_hot(ptr);
  bool direct_owned = false;
  if (direct_maybe &&
      h8_direct_large_usable_size_exact_inner(ptr, usable_out,
                                              &direct_owned)) {
    if (owned_out) {
      *owned_out = true;
    }
    return true;
  }
  if (direct_owned) {
    if (owned_out) {
      *owned_out = true;
    }
    return false;
  }
#endif
#if defined(H8_MEDIUM_PAGE8K_REMOTE_BEHAVIOR_L1)
  bool page_owned = false;
  if (h8_medium_page_backend_usable_size(ptr, usable_out, &page_owned)) {
    if (owned_out) *owned_out = true;
    return true;
  }
  if (page_owned) {
    if (owned_out) *owned_out = true;
    return false;
  }
#endif
  bool medium_owned = false;
  if (h8_medium_usable_size_inner(ptr, usable_out, &medium_owned)) {
    if (owned_out) {
      *owned_out = true;
    }
    return true;
  }
  if (medium_owned) {
    if (owned_out) {
      *owned_out = true;
    }
    return false;
  }
#if defined(H8_LARGE_DIRECT_OWNED_L1)
  if (direct_maybe &&
      h8_direct_large_usable_size_inner(ptr, usable_out, &direct_owned)) {
    if (owned_out) {
      *owned_out = true;
    }
    return true;
  }
  if (direct_owned && owned_out) {
    *owned_out = true;
  }
#endif
  return false;
}

void* h8_realloc_inner(void* ptr, size_t size) {
  if (!ptr) {
    return h8_malloc_inner(size);
  }
  if (size == 0) {
    h8_free_inner(ptr);
    return NULL;
  }
  if (H8_UNLIKELY(!atomic_load_explicit(&h8g.ready, memory_order_acquire))) {
    return h8_sys_realloc(ptr, size);
  }

  size_t old_size = 0;
  bool owned = false;
  if (h8_arena_contains(ptr)) {
    owned = true;
    if (!h8_small_usable_size(ptr, &old_size)) {
      errno = EINVAL;
      return NULL;
    }
  } else {
#if defined(H8_MEDIUM_PAGE8K_REMOTE_BEHAVIOR_L1)
    bool page_owned = false;
    bool page_valid = h8_medium_page_backend_usable_size(
        ptr, &old_size, &page_owned);
    if (page_valid) {
      owned = true;
    } else if (page_owned) {
      errno = EINVAL;
      return NULL;
    }
#endif
#if defined(H8_LARGE_DIRECT_OWNED_L1)
    bool direct_maybe = h8_direct_large_maybe_contains_hot(ptr);
    bool direct_owned = false;
    if (direct_maybe &&
        h8_direct_large_usable_size_exact_inner(ptr, &old_size,
                                                &direct_owned)) {
      owned = true;
    } else if (direct_owned) {
      errno = EINVAL;
      return NULL;
    }
#endif
    bool medium_owned = false;
    if (!owned && h8_medium_usable_size_inner(ptr, &old_size, &medium_owned)) {
      owned = true;
    } else if (medium_owned) {
      errno = EINVAL;
      return NULL;
    } else if (!owned) {
#if defined(H8_LARGE_DIRECT_OWNED_L1)
      if (direct_maybe &&
          h8_direct_large_usable_size_inner(ptr, &old_size, &direct_owned)) {
        owned = true;
      } else if (direct_owned) {
        errno = EINVAL;
        return NULL;
      }
#endif
    }
  }

  if (!owned) {
    return h8_sys_realloc(ptr, size);
  }

#if defined(H8_MEDIUM_PAGE8K_REMOTE_BEHAVIOR_L1)
  if (size == old_size && h8_medium_page_backend_route(ptr) == H8_ROUTE_VALID) {
    return ptr;
  }
#endif

  void* next = h8_malloc_inner(size);
  if (!next) {
    return NULL;
  }
  size_t copy_size = old_size < size ? old_size : size;
  memcpy(next, ptr, copy_size);
  h8_free_inner(ptr);
  return next;
}
