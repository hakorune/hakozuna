int hz6_allocator_remote_pending_external_ticket_publish(
    Hz6Allocator* allocator,
    Hz6ObjectDescriptor* descriptor,
    void* ptr,
    uint32_t generation,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_INBOX_CORE_L1 && \
    HZ6_REMOTE_PENDING_EXTERNAL_TICKET_L1
  uint64_t bit = 0;
  uint16_t key_index = 0;
  if (!allocator || !descriptor || !ptr ||
      class_id >= HZ6_FRONT_CACHE_CLASS_COUNT ||
      !hz6_remote_pending_key_bit(front_id, class_id, &key_index, &bit)) {
    return 0;
  }
  (void)key_index;
	  HZ6_REMOTE_PENDING_STAT_INC(allocator,
	                              remote_pending_external_ticket_attempt);
	  if (!hz6_owner_is_alive(&allocator->owner, allocator->owner.token)) {
	    HZ6_REMOTE_PENDING_STAT_INC(
	        allocator, remote_pending_enqueue_after_owner_dying);
	    HZ6_REMOTE_PENDING_STAT_INC(
	        allocator, remote_pending_external_ticket_owner_mismatch);
	    return 0;
	  }
	  uint32_t inline_index = 0;
  if (hz6_remote_pending_descriptor_index(allocator, descriptor,
                                          &inline_index)) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_storage_mismatch);
    return 0;
  }
  if (descriptor->ptr != ptr || descriptor->generation != generation ||
      descriptor->class_id != class_id ||
      descriptor->state != HZ6_STATE_ACTIVE) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_state_mismatch);
    return 0;
  }
  if (!hz6_allocator_descriptor_owner_equal_at(
          allocator, descriptor, allocator->owner.token,
          HZ6_OWNER_EQUAL_SITE_REMOTE_PENDING)) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_owner_mismatch);
    return 0;
  }
  Hz6OwnerToken storage_owner_token = {0};
#if HZ6_DESCRIPTOR_STORAGE_OWNER16_L1 || HZ6_DIAGNOSTIC_PROBES || \
    HZ6_OWNER_SOURCE_SIDE_META_DRYRUN || HZ6_OWNER_SOURCE_SIDE_META_L2
  Hz6Allocator* storage =
      hz6_allocator_descriptor_storage_owner(allocator, descriptor, NULL);
  if (!storage) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_storage_mismatch);
    return 0;
  }
  storage_owner_token = storage->owner.token;
#else
  HZ6_REMOTE_PENDING_STAT_INC(
      allocator, remote_pending_external_ticket_storage_mismatch);
  return 0;
#endif
  uint16_t front_index = 0;
  if (!hz6_remote_pending_front_ordinal(front_id, &front_index)) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_state_mismatch);
    return 0;
  }
  if (!hz6_remote_pending_storage_ensure(allocator)) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_state_mismatch);
    return 0;
  }

  hz6_remote_pending_external_lock(allocator);
#if HZ6_REMOTE_PENDING_EXTERNAL_LOCKED_REVALIDATE_L1
  if (descriptor->ptr != ptr || descriptor->generation != generation ||
      descriptor->class_id != class_id ||
      descriptor->state != HZ6_STATE_ACTIVE ||
      !hz6_allocator_descriptor_owner_equal_at(
          allocator, descriptor, allocator->owner.token,
          HZ6_OWNER_EQUAL_SITE_REMOTE_PENDING)) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_locked_revalidate_fail);
    hz6_remote_pending_external_unlock(allocator);
    return 0;
  }
  HZ6_REMOTE_PENDING_STAT_INC(
      allocator, remote_pending_external_ticket_duplicate_scan_skip);
#elif HZ6_REMOTE_PENDING_EXTERNAL_DUP_INDEX_L1
  size_t duplicate_probes = 0;
  uint32_t duplicate_ticket = 0;
  if (hz6_remote_pending_external_dup_index_find(allocator, descriptor,
                                                 generation,
                                                 &duplicate_ticket,
                                                 &duplicate_probes)) {
    (void)duplicate_ticket;
    hz6_remote_pending_external_note_duplicate_probes(allocator,
                                                      duplicate_probes);
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_duplicate);
    hz6_remote_pending_external_unlock(allocator);
    return 0;
  }
  hz6_remote_pending_external_note_duplicate_probes(allocator,
                                                    duplicate_probes);
#else
  size_t duplicate_probes = 0;
  for (size_t i = 0; i < HZ6_REMOTE_PENDING_EXTERNAL_TICKET_CAPACITY; ++i) {
    ++duplicate_probes;
    Hz6RemotePendingExternalTicket* ticket =
        &HZ6_RP_EXTERNAL_TICKETS(allocator)[i];
    if (ticket->state != HZ6_REMOTE_PENDING_SLOT_NONE &&
        ticket->descriptor == descriptor &&
        ticket->generation == generation) {
      hz6_remote_pending_external_note_duplicate_probes(allocator,
                                                        duplicate_probes);
      HZ6_REMOTE_PENDING_STAT_INC(
          allocator, remote_pending_external_ticket_duplicate);
      hz6_remote_pending_external_unlock(allocator);
      return 0;
    }
  }
  hz6_remote_pending_external_note_duplicate_probes(allocator,
                                                    duplicate_probes);
#endif
  uint32_t ticket_index = HZ6_RP_EXTERNAL_FREE_HEAD(allocator);
  if (ticket_index == HZ6_REMOTE_PENDING_INDEX_NONE ||
      ticket_index >= HZ6_REMOTE_PENDING_EXTERNAL_TICKET_CAPACITY) {
    HZ6_REMOTE_PENDING_STAT_INC(allocator,
                                remote_pending_external_ticket_full);
    hz6_remote_pending_external_unlock(allocator);
    return 0;
  }
  Hz6RemotePendingExternalTicket* ticket =
      &HZ6_RP_EXTERNAL_TICKETS(allocator)[ticket_index];
  HZ6_RP_EXTERNAL_FREE_HEAD(allocator) = ticket->next;
  ticket->ptr = ptr;
  ticket->descriptor = descriptor;
  ticket->generation = generation;
  ticket->bytes = descriptor->bytes;
  ticket->owner_token = allocator->owner.token;
  ticket->descriptor_storage_owner_token = storage_owner_token;
  ticket->front_id = front_id;
  ticket->class_id = class_id;
  ticket->state = HZ6_REMOTE_PENDING_SLOT_QUEUED;
  ticket->next = HZ6_RP_EXTERNAL_HEAD(allocator)[front_index][class_id];
  HZ6_RP_EXTERNAL_HEAD(allocator)[front_index][class_id] =
      ticket_index;
  atomic_fetch_or_explicit(&HZ6_RP_EXTERNAL_NONEMPTY_MASK(allocator), bit,
                           memory_order_relaxed);
#if HZ6_REMOTE_PENDING_EXTERNAL_DUP_INDEX_L1
  if (!hz6_remote_pending_external_dup_index_insert(allocator, ticket_index)) {
    HZ6_RP_EXTERNAL_HEAD(allocator)[front_index][class_id] =
        ticket->next;
    if (HZ6_RP_EXTERNAL_HEAD(allocator)[front_index][class_id] ==
        HZ6_REMOTE_PENDING_INDEX_NONE &&
        hz6_remote_pending_key_bit(front_id, class_id, NULL, &bit)) {
      atomic_fetch_and_explicit(&HZ6_RP_EXTERNAL_NONEMPTY_MASK(allocator),
                                ~bit, memory_order_relaxed);
    }
    memset(ticket, 0, sizeof(*ticket));
    ticket->next = HZ6_RP_EXTERNAL_FREE_HEAD(allocator);
    HZ6_RP_EXTERNAL_FREE_HEAD(allocator) = ticket_index;
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_duplicate_index_stale);
    hz6_remote_pending_external_unlock(allocator);
    return 0;
  }
#endif
  descriptor->state = HZ6_STATE_REMOTE_PENDING;
  HZ6_REMOTE_PENDING_STAT_INC(allocator,
                              remote_pending_external_ticket_success);
  hz6_remote_pending_external_note_enqueue(allocator);
  hz6_remote_pending_external_unlock(allocator);
  return 1;
#else
  (void)allocator;
  (void)descriptor;
  (void)ptr;
  (void)generation;
  (void)front_id;
  (void)class_id;
  return 0;
#endif
}

int hz6_allocator_remote_pending_external_ticket_consume_one(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_INBOX_CORE_L1 && \
    HZ6_REMOTE_PENDING_EXTERNAL_TICKET_L1
  if (!hz6_remote_pending_storage_ready(allocator) ||
      class_id >= HZ6_FRONT_CACHE_CLASS_COUNT ||
      hz6_allocator_frontcache_count(allocator, class_id) >=
          hz6_allocator_frontcache_capacity(allocator, class_id)) {
    if (allocator && class_id < HZ6_FRONT_CACHE_CLASS_COUNT) {
      HZ6_REMOTE_PENDING_STAT_INC(
          allocator, remote_pending_external_ticket_frontcache_full);
    }
    return 0;
  }
  uint16_t front_index = 0;
  if (!hz6_remote_pending_front_ordinal(front_id, &front_index)) {
    return 0;
  }

  hz6_remote_pending_external_lock(allocator);
  uint32_t ticket_index =
      HZ6_RP_EXTERNAL_HEAD(allocator)[front_index][class_id];
  if (ticket_index == HZ6_REMOTE_PENDING_INDEX_NONE ||
      ticket_index >= HZ6_REMOTE_PENDING_EXTERNAL_TICKET_CAPACITY) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_consume_empty);
    hz6_remote_pending_external_unlock(allocator);
    return 0;
  }
  Hz6RemotePendingExternalTicket* ticket =
      &HZ6_RP_EXTERNAL_TICKETS(allocator)[ticket_index];
  Hz6RemotePendingExternalTicket proof = *ticket;
  HZ6_RP_EXTERNAL_HEAD(allocator)[front_index][class_id] =
      ticket->next;
  uint64_t bit = 0;
  if (HZ6_RP_EXTERNAL_HEAD(allocator)[front_index][class_id] ==
          HZ6_REMOTE_PENDING_INDEX_NONE &&
      hz6_remote_pending_key_bit(front_id, class_id, NULL, &bit)) {
    atomic_fetch_and_explicit(&HZ6_RP_EXTERNAL_NONEMPTY_MASK(allocator), ~bit,
                              memory_order_relaxed);
  }
  ticket->state = HZ6_REMOTE_PENDING_SLOT_CLAIMED;
  hz6_remote_pending_external_unlock(allocator);

  Hz6ObjectDescriptor* descriptor = proof.descriptor;
  int valid = descriptor && proof.ptr &&
              proof.front_id == front_id && proof.class_id == class_id &&
              descriptor->ptr == proof.ptr &&
              descriptor->generation == proof.generation &&
              descriptor->bytes == proof.bytes &&
              descriptor->class_id == class_id &&
              descriptor->state == HZ6_STATE_REMOTE_PENDING;
  if (!valid) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_state_mismatch);
  }
  if (valid && !hz6_owner_is_alive(&allocator->owner, proof.owner_token)) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_owner_mismatch);
    valid = 0;
  }
  if (valid && !hz6_allocator_descriptor_owner_equal_at(
                   allocator, descriptor, proof.owner_token,
                   HZ6_OWNER_EQUAL_SITE_REMOTE_PENDING)) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_owner_mismatch);
    valid = 0;
  }
#if HZ6_DESCRIPTOR_STORAGE_OWNER16_L1 || HZ6_DIAGNOSTIC_PROBES || \
    HZ6_OWNER_SOURCE_SIDE_META_DRYRUN || HZ6_OWNER_SOURCE_SIDE_META_L2
  if (valid) {
    Hz6Allocator* storage =
        hz6_allocator_descriptor_storage_owner(allocator, descriptor, NULL);
    if (!storage ||
        !hz6_owner_equal(storage->owner.token,
                         proof.descriptor_storage_owner_token)) {
      HZ6_REMOTE_PENDING_STAT_INC(
          allocator, remote_pending_external_ticket_storage_mismatch);
      valid = 0;
    }
  }
#else
  if (valid) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_storage_mismatch);
    valid = 0;
  }
#endif
  if (valid) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_maintenance_route_validate_external);
    Hz6RouteResult route =
        hz6_allocator_route_lookup_exact(allocator, proof.ptr);
    if (route.kind != HZ6_ROUTE_VALID || route.descriptor != descriptor ||
        route.generation != proof.generation || route.front_id != front_id ||
        route.class_id != class_id || route.route_allocator != allocator) {
      HZ6_REMOTE_PENDING_STAT_INC(
          allocator, remote_pending_external_ticket_route_mismatch);
      valid = 0;
    }
  }

  if (!valid) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_integrity_abort);
    abort();
  }

  hz6_remote_pending_external_lock(allocator);
  ticket = &HZ6_RP_EXTERNAL_TICKETS(allocator)[ticket_index];
  Hz6FrontCacheEntry front_entry = {0};
  front_entry.ptr = proof.ptr;
  front_entry.descriptor = descriptor;
#if HZ6_DESCRIPTORLESS_FRONTCACHE_L1
  front_entry.source_block = descriptor->source_block;
#endif
  front_entry.generation = proof.generation;
  hz6_frontcache_entry_set_bytes(&front_entry, descriptor->bytes);
  hz6_frontcache_entry_set_class_id(&front_entry, class_id);
  HZ6_REMOTE_PENDING_STAT_INC(
      allocator, remote_pending_maintenance_frontcache_push_attempt_external);
  if (!hz6_allocator_frontcache_push(allocator, class_id, front_entry)) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_frontcache_full);
    ticket->state = HZ6_REMOTE_PENDING_SLOT_QUEUED;
    ticket->next =
        HZ6_RP_EXTERNAL_HEAD(allocator)[front_index][class_id];
    HZ6_RP_EXTERNAL_HEAD(allocator)[front_index][class_id] =
        ticket_index;
    if (hz6_remote_pending_key_bit(front_id, class_id, NULL, &bit)) {
      atomic_fetch_or_explicit(&HZ6_RP_EXTERNAL_NONEMPTY_MASK(allocator),
                               bit, memory_order_relaxed);
    }
    hz6_remote_pending_external_unlock(allocator);
    return 0;
  }
  descriptor->state = HZ6_STATE_LOCAL_FREE;
  HZ6_REMOTE_PENDING_STAT_INC(
      allocator, remote_pending_maintenance_frontcache_push_success_external);
#if HZ6_REMOTE_PENDING_EXTERNAL_DUP_INDEX_L1
  if (!hz6_remote_pending_external_dup_index_remove(
          allocator, ticket_index, proof.descriptor, proof.generation)) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_external_ticket_duplicate_index_stale);
  }
#endif
  memset(ticket, 0, sizeof(*ticket));
  ticket->next = HZ6_RP_EXTERNAL_FREE_HEAD(allocator);
  HZ6_RP_EXTERNAL_FREE_HEAD(allocator) = ticket_index;
  HZ6_REMOTE_PENDING_STAT_INC(allocator,
                              remote_pending_external_ticket_consume);
  HZ6_REMOTE_PENDING_STAT_INC(
      allocator, remote_pending_maintenance_drained_external);
#if HZ6_DIAGNOSTIC_PROBES
  hz6_remote_pending_note_maintenance_drain_shape(
      allocator, front_id, class_id, 1);
#endif
  hz6_remote_pending_external_note_remove(allocator);
  hz6_remote_pending_external_unlock(allocator);
  return 1;
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
  return 0;
#endif
}

size_t hz6_allocator_remote_pending_maintenance_class_external_only(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id,
    size_t budget) {
#if HZ6_REMOTE_PENDING_INBOX_CORE_L1 && \
    HZ6_REMOTE_PENDING_EXTERNAL_TICKET_L1
  if (!allocator || class_id >= HZ6_FRONT_CACHE_CLASS_COUNT || budget == 0) {
    return 0;
  }
  HZ6_REMOTE_PENDING_STAT_INC(
      allocator, remote_pending_maintenance_external_only_call);
  int inline_gate_hit = hz6_allocator_remote_pending_key_maybe_nonempty_raw(
      allocator, front_id, class_id);
  int external_gate_hit =
      hz6_remote_pending_external_key_nonempty(allocator, front_id, class_id);
  if (inline_gate_hit) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_maintenance_inline_deferred);
  }
  if (!external_gate_hit) {
    if (!inline_gate_hit) {
      HZ6_REMOTE_PENDING_STAT_INC(allocator,
                                  remote_pending_maintenance_entry_gate_miss);
    }
    return 0;
  }
  HZ6_REMOTE_PENDING_STAT_INC(
      allocator, remote_pending_maintenance_external_gate_hit);
  HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_maintenance_check);
  HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_maintenance_armed);
  HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_batch_call);

  size_t drained = 0;
  int external_nonempty = 1;
  while (drained < budget && external_nonempty) {
    if (hz6_allocator_frontcache_count(allocator, class_id) >=
        hz6_allocator_frontcache_capacity(allocator, class_id)) {
      HZ6_REMOTE_PENDING_STAT_INC(
          allocator, remote_pending_maintenance_frontcache_full_stop);
      HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_frontcache_full);
      break;
    }
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_maintenance_external_attempt);
    if (hz6_allocator_remote_pending_external_ticket_consume_one(
            allocator, front_id, class_id)) {
      ++drained;
      HZ6_REMOTE_PENDING_STAT_INC(
          allocator, remote_pending_maintenance_external_success);
      external_nonempty = hz6_remote_pending_external_key_nonempty(
          allocator, front_id, class_id);
      continue;
    }
    HZ6_REMOTE_PENDING_STAT_INC(allocator,
                                remote_pending_maintenance_external_miss);
    external_nonempty = 0;
  }
  if (drained == 0) {
    HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_maintenance_noop);
  }
  HZ6_REMOTE_PENDING_STAT_ADD(allocator, remote_pending_batch_items, drained);
  return drained;
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
  (void)budget;
  return 0;
#endif
}

size_t hz6_allocator_remote_pending_maintenance_class(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id,
    size_t budget) {
#if HZ6_REMOTE_PENDING_INBOX_CORE_L1
  if (!allocator || class_id >= HZ6_FRONT_CACHE_CLASS_COUNT || budget == 0) {
    return 0;
  }
  int inline_gate_hit = hz6_allocator_remote_pending_key_maybe_nonempty_raw(
      allocator, front_id, class_id);
  int external_gate_hit =
      hz6_remote_pending_external_key_nonempty(allocator, front_id, class_id);
  if (!inline_gate_hit && !external_gate_hit) {
    HZ6_REMOTE_PENDING_STAT_INC(allocator,
                                remote_pending_maintenance_entry_gate_miss);
    return 0;
  }
  if (inline_gate_hit) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_maintenance_inline_gate_hit);
  }
  if (external_gate_hit) {
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_maintenance_external_gate_hit);
  }
  HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_maintenance_check);
  if (atomic_load_explicit(&HZ6_RP_CURRENT(allocator),
                           memory_order_relaxed) == 0 &&
      !external_gate_hit) {
    HZ6_REMOTE_PENDING_STAT_INC(allocator,
                                remote_pending_maintenance_key_race);
    return 0;
  }
  HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_maintenance_armed);
  HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_batch_call);
  size_t drained = 0;
  int external_nonempty = external_gate_hit;
  while (drained < budget) {
    if (hz6_allocator_frontcache_count(allocator, class_id) >=
        hz6_allocator_frontcache_capacity(allocator, class_id)) {
      HZ6_REMOTE_PENDING_STAT_INC(
          allocator, remote_pending_maintenance_frontcache_full_stop);
      HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_frontcache_full);
      break;
    }
    if (external_nonempty) {
      HZ6_REMOTE_PENDING_STAT_INC(
          allocator, remote_pending_maintenance_external_attempt);
      if (hz6_allocator_remote_pending_external_ticket_consume_one(
          allocator, front_id, class_id)) {
        ++drained;
        HZ6_REMOTE_PENDING_STAT_INC(
            allocator, remote_pending_maintenance_external_success);
        external_nonempty = hz6_remote_pending_external_key_nonempty(
            allocator, front_id, class_id);
        continue;
      }
      HZ6_REMOTE_PENDING_STAT_INC(allocator,
                                  remote_pending_maintenance_external_miss);
      external_nonempty = 0;
    }
    if (!hz6_remote_pending_inline_maintenance_allowed(front_id, class_id)) {
      HZ6_REMOTE_PENDING_STAT_INC(
          allocator, remote_pending_maintenance_inline_policy_skip);
      break;
    }
    Hz6RemotePendingInboxEntry entry = {0};
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_maintenance_inline_pop_attempt);
    if (!hz6_remote_pending_pop_key(allocator, front_id, class_id, &entry)) {
      HZ6_REMOTE_PENDING_STAT_INC(allocator,
                                  remote_pending_maintenance_inline_empty);
      break;
    }
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_maintenance_inline_pop_success);
    Hz6ObjectDescriptor* descriptor = entry.descriptor;
    int valid = descriptor && descriptor->ptr == entry.ptr &&
                descriptor->generation == entry.generation &&
                descriptor->bytes == entry.bytes &&
                descriptor->class_id == entry.class_id &&
                entry.front_id == front_id &&
                entry.class_id == class_id;
    if (valid && descriptor->state != HZ6_STATE_REMOTE_PENDING) {
      HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_state_mismatch);
      valid = 0;
    }
    if (valid && !hz6_allocator_descriptor_owner_equal_at(
                     allocator, descriptor, entry.owner_token,
                     HZ6_OWNER_EQUAL_SITE_REMOTE_PENDING)) {
      HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_owner_mismatch);
      valid = 0;
    }
#if !HZ6_REMOTE_PENDING_ROUTE_PIN_TRUST_L1 || HZ6_DIAGNOSTIC_PROBES
    if (valid) {
      HZ6_REMOTE_PENDING_STAT_INC(
          allocator, remote_pending_maintenance_route_validate_inline);
      Hz6RouteResult route =
          hz6_allocator_route_lookup_exact(allocator, entry.ptr);
      if (route.kind != HZ6_ROUTE_VALID || route.descriptor != descriptor ||
          route.generation != entry.generation || route.class_id != class_id ||
          route.front_id != entry.front_id ||
          route.route_allocator != allocator) {
        HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_route_mismatch);
        valid = 0;
      }
    }
#endif
    if (!valid) {
      if (descriptor && descriptor->generation != entry.generation) {
        HZ6_REMOTE_PENDING_STAT_INC(allocator,
                                    remote_pending_generation_mismatch);
      }
      continue;
    }

    Hz6FrontCacheEntry front_entry = {0};
    front_entry.ptr = entry.ptr;
    front_entry.descriptor = descriptor;
#if HZ6_DESCRIPTORLESS_FRONTCACHE_L1
    front_entry.source_block = descriptor->source_block;
#endif
    front_entry.generation = entry.generation;
    hz6_frontcache_entry_set_bytes(&front_entry, descriptor->bytes);
    hz6_frontcache_entry_set_class_id(&front_entry, class_id);
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_maintenance_frontcache_push_attempt_inline);
    if (!hz6_allocator_frontcache_push(allocator, class_id, front_entry)) {
      hz6_remote_pending_requeue_entry(allocator, &entry);
      HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_frontcache_full);
      break;
    }
    descriptor->state = HZ6_STATE_LOCAL_FREE;
    HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_frontcache_push);
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_maintenance_frontcache_push_success_inline);
    HZ6_REMOTE_PENDING_STAT_INC(
        allocator, remote_pending_maintenance_drained_inline);
#if HZ6_DIAGNOSTIC_PROBES
    hz6_remote_pending_note_maintenance_drain_shape(
        allocator, front_id, class_id, 0);
#endif
    ++drained;
  }
  if (drained == 0) {
    HZ6_REMOTE_PENDING_STAT_INC(allocator, remote_pending_maintenance_noop);
  }
  HZ6_REMOTE_PENDING_STAT_ADD(allocator, remote_pending_batch_items, drained);
  return drained;
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
  (void)budget;
  return 0;
#endif
}

Hz6RemotePendingReuseStatus hz6_allocator_remote_pending_try_reuse(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id,
    size_t requested_bytes,
    void** out_ptr,
    Hz6ObjectDescriptor** out_descriptor) {
#if HZ6_REMOTE_PENDING_INBOX_CORE_L1
  if (out_ptr) {
    *out_ptr = NULL;
  }
  if (out_descriptor) {
    *out_descriptor = NULL;
  }
  Hz6RemotePendingClaim claim;
  Hz6RemotePendingReuseStatus status = hz6_remote_pending_try_claim_exact_key(
      allocator, front_id, class_id, 1, &claim);
  if (status != HZ6_REMOTE_PENDING_REUSE_OK) {
    return status;
  }

  return hz6_remote_pending_finish_claim_reuse(
      allocator, front_id, class_id, requested_bytes, &claim, out_ptr,
      out_descriptor);
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
  (void)requested_bytes;
  if (out_ptr) {
    *out_ptr = NULL;
  }
  if (out_descriptor) {
    *out_descriptor = NULL;
  }
  return HZ6_REMOTE_PENDING_REUSE_EMPTY;
#endif
}

Hz6RemotePendingReuseStatus
hz6_allocator_remote_pending_try_reuse_known_nonempty(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id,
    size_t requested_bytes,
    void** out_ptr,
    Hz6ObjectDescriptor** out_descriptor) {
#if HZ6_REMOTE_PENDING_INBOX_CORE_L1
  if (out_ptr) {
    *out_ptr = NULL;
  }
  if (out_descriptor) {
    *out_descriptor = NULL;
  }
  Hz6RemotePendingClaim claim;
  Hz6RemotePendingReuseStatus status = hz6_remote_pending_try_claim_exact_key(
      allocator, front_id, class_id, 0, &claim);
  if (status != HZ6_REMOTE_PENDING_REUSE_OK) {
    return status;
  }

  return hz6_remote_pending_finish_claim_reuse(
      allocator, front_id, class_id, requested_bytes, &claim, out_ptr,
      out_descriptor);
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
  (void)requested_bytes;
  if (out_ptr) {
    *out_ptr = NULL;
  }
  if (out_descriptor) {
    *out_descriptor = NULL;
  }
  return HZ6_REMOTE_PENDING_REUSE_EMPTY;
#endif
}

int hz6_allocator_remote_pending_key_maybe_nonempty_raw(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_INBOX_CORE_L1
  if (!allocator) {
    return 0;
  }
  if (!hz6_remote_pending_storage_ready(allocator)) {
    return 0;
  }
  uint64_t bit = 0;
  if (!hz6_remote_pending_key_bit(front_id, class_id, NULL, &bit)) {
    return 0;
  }
  return (atomic_load_explicit(&HZ6_RP_NONEMPTY_MASK(allocator),
                               memory_order_relaxed) &
          bit) != 0;
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
  return 0;
#endif
}

int hz6_allocator_remote_pending_key_nonempty(Hz6Allocator* allocator,
                                              uint16_t front_id,
                                              uint16_t class_id) {
#if HZ6_REMOTE_PENDING_INBOX_CORE_L1
  if (!allocator) {
    return 0;
  }
  ++allocator->stats.remote_pending_key_nonempty_load;
  int hit = hz6_allocator_remote_pending_key_maybe_nonempty_raw(
                allocator, front_id, class_id) ||
            hz6_remote_pending_external_key_nonempty(allocator, front_id,
                                                     class_id);
  if (hit) {
    ++allocator->stats.remote_pending_key_nonempty_hit;
  }
  return hit;
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
  return 0;
#endif
}

void hz6_allocator_remote_pending_note_frontcache_miss(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_REUSE_DEMAND_AUDIT_L1 && \
    HZ6_REMOTE_PENDING_INBOX_CORE_L1
  if (hz6_allocator_remote_pending_key_nonempty(allocator, front_id,
                                                class_id)) {
    ++allocator->stats.pending_same_key_on_frontcache_miss;
  }
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
#endif
}

void hz6_allocator_remote_pending_note_front_dispatch(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_REUSE_DEMAND_AUDIT_L1 && \
    HZ6_REMOTE_PENDING_INBOX_CORE_L1
  if (hz6_allocator_remote_pending_key_nonempty(allocator, front_id,
                                                class_id)) {
    ++allocator->stats.pending_same_key_on_front_dispatch;
  }
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
#endif
}

void hz6_allocator_remote_pending_note_source_alloc(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_REUSE_DEMAND_AUDIT_L1 && \
    HZ6_REMOTE_PENDING_INBOX_CORE_L1
  if (hz6_allocator_remote_pending_key_nonempty(allocator, front_id,
                                                class_id)) {
    ++allocator->stats.pending_same_key_on_source_alloc;
    ++allocator->stats.source_alloc_with_matching_pending;
  }
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
#endif
}

void hz6_allocator_remote_pending_note_before_maintenance(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_REUSE_DEMAND_AUDIT_V2_L1 && \
    HZ6_REMOTE_PENDING_INBOX_CORE_L1
  if (hz6_allocator_remote_pending_key_nonempty(allocator, front_id,
                                                class_id)) {
    ++allocator->stats.pending_same_key_before_maintenance;
  }
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
#endif
}

void hz6_allocator_remote_pending_note_after_maintenance(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_REUSE_DEMAND_AUDIT_V2_L1 && \
    HZ6_REMOTE_PENDING_INBOX_CORE_L1
  if (hz6_allocator_remote_pending_key_nonempty(allocator, front_id,
                                                class_id)) {
    ++allocator->stats.pending_same_key_after_maintenance;
  }
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
#endif
}

void hz6_allocator_remote_pending_note_maintenance_reuse_success(
    Hz6Allocator* allocator,
    size_t drained) {
#if HZ6_REMOTE_PENDING_REUSE_DEMAND_AUDIT_V2_L1 && \
    HZ6_REMOTE_PENDING_INBOX_CORE_L1
  if (!allocator || drained == 0) {
    return;
  }
  ++allocator->stats.pending_maintenance_immediate_reuse_success;
  if (drained > 1u) {
    allocator->stats.pending_maintenance_batch_surplus += drained - 1u;
  }
#else
  (void)allocator;
  (void)drained;
#endif
}

void hz6_allocator_remote_pending_note_prefill_attempt(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_REUSE_DEMAND_AUDIT_V2_L1 && \
    HZ6_REMOTE_PENDING_INBOX_CORE_L1
  int nonempty =
      hz6_allocator_remote_pending_key_nonempty(allocator, front_id,
                                                class_id);
  ++allocator->stats.remote_pending_direct_source_boundary_attempt;
  if (nonempty) {
    ++allocator->stats.remote_pending_direct_source_boundary_gate_hit;
    ++allocator->stats.pending_same_key_on_prefill_attempt;
  }
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
#endif
}

void hz6_allocator_remote_pending_note_prefill_commit(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_REUSE_DEMAND_AUDIT_V2_L1 && \
    HZ6_REMOTE_PENDING_INBOX_CORE_L1
  int inline_hit = hz6_allocator_remote_pending_key_maybe_nonempty_raw(
      allocator, front_id, class_id);
  int external_hit =
      hz6_remote_pending_external_key_nonempty(allocator, front_id, class_id);
  ++allocator->stats.remote_pending_key_nonempty_load;
  if (inline_hit || external_hit) {
    ++allocator->stats.remote_pending_key_nonempty_hit;
    ++allocator->stats.prefill_commit_with_matching_pending;
    if (inline_hit) {
      ++allocator->stats.prefill_commit_with_inline_pending;
    }
    if (external_hit) {
      ++allocator->stats.prefill_commit_with_external_pending;
    }
  }
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
#endif
}

void hz6_allocator_remote_pending_note_source_block_commit(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_REUSE_DEMAND_AUDIT_V2_L1 && \
    HZ6_REMOTE_PENDING_INBOX_CORE_L1
  int inline_hit = hz6_allocator_remote_pending_key_maybe_nonempty_raw(
      allocator, front_id, class_id);
  int external_hit =
      hz6_remote_pending_external_key_nonempty(allocator, front_id, class_id);
  ++allocator->stats.remote_pending_key_nonempty_load;
  if (inline_hit || external_hit) {
    ++allocator->stats.remote_pending_key_nonempty_hit;
    ++allocator->stats.source_block_commit_with_matching_pending;
    if (inline_hit) {
      ++allocator->stats.source_block_commit_with_inline_pending;
    }
    if (external_hit) {
      ++allocator->stats.source_block_commit_with_external_pending;
    }
  }
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
#endif
}

void hz6_allocator_remote_pending_note_direct_source_attempt(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_REUSE_DEMAND_AUDIT_V2_L1 && \
    HZ6_REMOTE_PENDING_INBOX_CORE_L1
  int nonempty =
      hz6_allocator_remote_pending_key_nonempty(allocator, front_id,
                                                class_id);
  ++allocator->stats.remote_pending_direct_source_boundary_attempt;
  if (nonempty) {
    ++allocator->stats.remote_pending_direct_source_boundary_gate_hit;
    ++allocator->stats.direct_source_attempt_with_matching_pending;
  }
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
#endif
}

void hz6_allocator_remote_pending_note_direct_source_commit(
    Hz6Allocator* allocator,
    uint16_t front_id,
    uint16_t class_id) {
#if HZ6_REMOTE_PENDING_REUSE_DEMAND_AUDIT_V2_L1 && \
    HZ6_REMOTE_PENDING_INBOX_CORE_L1
  if (hz6_allocator_remote_pending_key_nonempty(allocator, front_id,
                                                class_id)) {
    ++allocator->stats.direct_source_commit_with_matching_pending;
  }
#else
  (void)allocator;
  (void)front_id;
  (void)class_id;
#endif
}
