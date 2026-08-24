  fprintf(stderr,
          "[HZ6_PRELOAD_PAGE_KIND_DETAIL] "
          "free_page_kind_selector_probe=%zu "
          "free_page_kind_selector_unknown=%zu "
          "free_page_kind_selector_toy=%zu "
          "free_page_kind_selector_midpage=%zu "
          "free_page_kind_selector_mixed=%zu "
          "free_page_kind_selector_toy_hit=%zu "
          "free_page_kind_selector_midpage_hit=%zu "
          "free_page_kind_selector_wrong_toy_page_mid_hit=%zu "
          "free_page_kind_selector_wrong_midpage_page_toy_hit=%zu\n",
          HZ6_PRELOAD_PHASE_LOAD_FIELD(free_page_kind_selector_probe),
          HZ6_PRELOAD_PHASE_LOAD_FIELD(free_page_kind_selector_unknown),
          HZ6_PRELOAD_PHASE_LOAD_FIELD(free_page_kind_selector_toy),
          HZ6_PRELOAD_PHASE_LOAD_FIELD(free_page_kind_selector_midpage),
          HZ6_PRELOAD_PHASE_LOAD_FIELD(free_page_kind_selector_mixed),
          HZ6_PRELOAD_PHASE_LOAD_FIELD(free_page_kind_selector_toy_hit),
          HZ6_PRELOAD_PHASE_LOAD_FIELD(free_page_kind_selector_midpage_hit),
          HZ6_PRELOAD_PHASE_LOAD_FIELD(
              free_page_kind_selector_wrong_toy_page_mid_hit),
          HZ6_PRELOAD_PHASE_LOAD_FIELD(
              free_page_kind_selector_wrong_midpage_page_toy_hit));

  fprintf(stderr, "[HZ6_PRELOAD_FRONTCACHE_CLASS_DETAIL]");
  for (size_t class_id = 0; class_id < HZ6_STATS_CLASS_COUNT; ++class_id) {
    fprintf(stderr,
            " c%zu_push=%zu c%zu_empty=%zu c%zu_max=%zu",
            class_id,
            frontcache_push_by_class[class_id],
            class_id,
            frontcache_pop_empty_by_class[class_id],
            class_id,
            frontcache_bin_max_by_class[class_id]);
  }
  fprintf(stderr, "\n");

  fprintf(stderr,
          "[HZ6_PRELOAD_DIRECT_PENDING_CLASS_DETAIL] "
          "inline_toy=%zu inline_midpage=%zu "
          "external_toy=%zu external_midpage=%zu",
          remote_pending_maintenance_drained_inline_toy,
          remote_pending_maintenance_drained_inline_midpage,
          remote_pending_maintenance_drained_external_toy,
          remote_pending_maintenance_drained_external_midpage);
  for (size_t class_id = 0; class_id < HZ6_STATS_CLASS_COUNT; ++class_id) {
    fprintf(stderr,
            " c%zu_claim=%zu c%zu_transfer=%zu"
            " c%zu_inline=%zu c%zu_external=%zu",
            class_id,
            remote_pending_direct_claim_success_by_class[class_id],
            class_id,
            remote_pending_direct_claim_success_transfer_by_class[class_id],
            class_id,
            remote_pending_maintenance_drained_inline_by_class[class_id],
            class_id,
            remote_pending_maintenance_drained_external_by_class[class_id]);
  }
  fprintf(stderr, "\n");

  fprintf(stderr,
          "[HZ6_PRELOAD_MIDPAGE_CLASS_DETAIL] "
          "midpage_8k_alloc_call=%zu midpage_32k_alloc_call=%zu "
          "midpage_8k_prefill_run_call=%zu "
          "midpage_32k_prefill_run_call=%zu "
          "midpage_8k_prefill_run_filled=%zu "
          "midpage_32k_prefill_run_filled=%zu "
          "midpage_8k_active_map_register=%zu "
          "midpage_32k_active_map_register=%zu "
          "midpage_8k_active_map_free_hit=%zu "
          "midpage_32k_active_map_free_hit=%zu "
          "midpage_8k_frontcache_push=%zu "
          "midpage_32k_frontcache_push=%zu "
          "midpage_8k_frontcache_pop_empty=%zu "
          "midpage_32k_frontcache_pop_empty=%zu "
          "midpage_direct_transfer_probe_attempt=%zu "
          "midpage_direct_transfer_probe_hit=%zu "
          "midpage_direct_transfer_probe_empty=%zu "
          "midpage_8k_direct_transfer_probe_attempt=%zu "
          "midpage_32k_direct_transfer_probe_attempt=%zu "
          "midpage_8k_preload_local_route_valid=%zu "
          "midpage_32k_preload_local_route_valid=%zu "
          "midpage_8k_source_run_slot_route_register=%zu "
          "midpage_32k_source_run_slot_route_register=%zu "
          "midpage_32k_cold_retire_attempt=%zu "
          "midpage_32k_cold_retire_scan_blocks=%zu "
          "midpage_32k_cold_retire_candidate_blocks=%zu "
          "midpage_32k_cold_retire_retired_blocks=%zu "
          "midpage_32k_cold_retire_retired_descriptors=%zu "
          "midpage_32k_cold_retire_retired_bytes=%zu "
          "midpage_32k_cold_retire_frontcache_remove_fail=%zu "
          "midpage_32k_cold_retire_blocked=%zu "
          "midpage_32k_cold_purge_attempt=%zu "
          "midpage_32k_cold_purge_scan_blocks=%zu "
          "midpage_32k_cold_purge_candidate_blocks=%zu "
          "midpage_32k_cold_purge_purged_blocks=%zu "
          "midpage_32k_cold_purge_purged_bytes=%zu "
          "midpage_32k_cold_purge_fail=%zu "
          "midpage_32k_cold_purge_blocked=%zu "
          "midpage_32k_cold_purge_recommit=%zu "
          "midpage_32k_cold_purge_recommit_fail=%zu\n",
          midpage_8k_alloc_call, midpage_32k_alloc_call,
          midpage_8k_prefill_run_call, midpage_32k_prefill_run_call,
          midpage_8k_prefill_run_filled, midpage_32k_prefill_run_filled,
          midpage_8k_active_map_register, midpage_32k_active_map_register,
          midpage_8k_active_map_free_hit, midpage_32k_active_map_free_hit,
          midpage_8k_frontcache_push, midpage_32k_frontcache_push,
          midpage_8k_frontcache_pop_empty, midpage_32k_frontcache_pop_empty,
          midpage_direct_transfer_probe_attempt,
          midpage_direct_transfer_probe_hit,
          midpage_direct_transfer_probe_empty,
          midpage_8k_direct_transfer_probe_attempt,
          midpage_32k_direct_transfer_probe_attempt,
          midpage_8k_preload_local_route_valid,
          midpage_32k_preload_local_route_valid,
          midpage_8k_source_run_slot_route_register,
          midpage_32k_source_run_slot_route_register,
          midpage_32k_cold_retire_attempt,
          midpage_32k_cold_retire_scan_blocks,
          midpage_32k_cold_retire_candidate_blocks,
          midpage_32k_cold_retire_retired_blocks,
          midpage_32k_cold_retire_retired_descriptors,
          midpage_32k_cold_retire_retired_bytes,
          midpage_32k_cold_retire_frontcache_remove_fail,
          midpage_32k_cold_retire_blocked,
          midpage_32k_cold_purge_attempt,
          midpage_32k_cold_purge_scan_blocks,
          midpage_32k_cold_purge_candidate_blocks,
          midpage_32k_cold_purge_purged_blocks,
          midpage_32k_cold_purge_purged_bytes,
          midpage_32k_cold_purge_fail,
          midpage_32k_cold_purge_blocked,
          midpage_32k_cold_purge_recommit,
          midpage_32k_cold_purge_recommit_fail);

  fprintf(stderr,
          "[HZ6_PRELOAD_RUNMETA_DETAIL] "
          "smallrun_route_attempt=%zu "
          "smallrun_range_hit=%zu "
          "smallrun_active_slot_hit=%zu "
          "smallrun_descriptor_match=%zu "
          "smallrun_generation_match=%zu "
          "smallrun_would_valid=%zu "
          "smallrun_would_invalid=%zu "
          "smallrun_exact_fallback_needed=%zu "
          "smallrun_false_positive=%zu "
          "source_block_route_range_index_lookup=%zu "
          "source_block_route_range_index_hit=%zu "
          "source_block_route_range_index_miss=%zu "
          "source_block_route_range_index_stale=%zu "
          "source_block_route_range_index_probe_total=%zu "
          "source_block_route_range_index_probe_max=%zu "
          "source_block_route_behavior_attempt=%zu "
          "source_block_route_behavior_valid=%zu "
          "source_block_route_behavior_fallback=%zu "
          "source_block_route_behavior_invalid_front=%zu "
          "source_block_route_behavior_invalid_descriptor=%zu\n",
          smallrun_route_attempt, smallrun_range_hit,
          smallrun_active_slot_hit, smallrun_descriptor_match,
          smallrun_generation_match, smallrun_would_valid,
          smallrun_would_invalid, smallrun_exact_fallback_needed,
          smallrun_false_positive, source_block_route_range_index_lookup,
          source_block_route_range_index_hit,
          source_block_route_range_index_miss,
          source_block_route_range_index_stale,
          source_block_route_range_index_probe_total,
          source_block_route_range_index_probe_max,
          source_block_route_behavior_attempt,
          source_block_route_behavior_valid,
          source_block_route_behavior_fallback,
          source_block_route_behavior_invalid_front,
          source_block_route_behavior_invalid_descriptor);
