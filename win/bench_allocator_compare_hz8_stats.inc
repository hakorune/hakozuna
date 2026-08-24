#if defined(HZ_BENCH_USE_HZ8) && \
    defined(H8_ADAPTIVE_TRANSFER_SHADOW_L0)
    h8_adaptive_shadow_dump();
#endif
#if defined(HZ_BENCH_USE_HZ8) && defined(H8_RECLAIM_ADAPTER_SHADOW_L0)
    h8_reclaim_shadow_dump();
#endif
#if defined(HZ_BENCH_USE_HZ8) && \
    defined(H8_MAGAZINE_TAIL_RECLAIM_SHADOW_L0)
    h8_magazine_tail_shadow_dump();
#endif
#if defined(HZ_BENCH_USE_HZ8) && \
    defined(H8_SMALL_REUSE_VISIBILITY_SHADOW_L0)
    h8_small_reuse_visibility_dump();
#endif
#if defined(HZ_BENCH_USE_HZ8) && defined(H8_SMALL_AVAILABLE_INDEX_DIAG)
    h8_small_available_index_dump();
#endif
#if defined(HZ_BENCH_USE_HZ8) && \
    defined(H8_SMALL_PARTIAL_TRANSITION_DEPOT_DIAG)
    h8_small_partial_depot_dump();
#endif
#if defined(HZ_BENCH_USE_HZ8) && defined(H8_PAGE8K_REMOTE_DIAGNOSTIC)
    {
        H8Page8KRemoteStats s = h8_page8k_remote_stats();
        printf("[H8_PAGE8K_DISPATCH] alloc_attempt=%llu alloc_served=%llu "
               "free_attempt=%llu free_owner_present=%llu free_owned=%llu "
               "free_success=%llu free_miss=%llu owner_create=%llu "
               "page_cap_reject=%llu\n",
               (unsigned long long)s.dispatch_alloc_attempt,
               (unsigned long long)s.dispatch_alloc_served,
               (unsigned long long)s.dispatch_free_attempt,
               (unsigned long long)s.dispatch_free_owner_present,
               (unsigned long long)s.dispatch_free_owned,
               (unsigned long long)s.dispatch_free_success,
               (unsigned long long)s.dispatch_free_miss,
               (unsigned long long)s.owner_create,
               (unsigned long long)s.page_cap_reject);
    }
#endif
#if defined(HZ_BENCH_USE_HZ8) && defined(H8_MEDIUM_PAGE_SUBSTRATE_SHADOW_L0)
    {
        H8MediumPageShadowStats s = h8_medium_page_shadow_stats();
        printf("\n[H8_MEDIUM_PAGE_SHADOW] lookup=%llu hit=%llu miss=%llu "
               "run_mismatch=%llu exact_valid=%llu exact_invalid=%llu "
               "state_match=%llu state_mismatch=%llu geometry_match=%llu "
               "geometry_mismatch=%llu\n",
               (unsigned long long)s.lookup, (unsigned long long)s.hit,
               (unsigned long long)s.miss, (unsigned long long)s.run_mismatch,
               (unsigned long long)s.exact_valid,
               (unsigned long long)s.exact_invalid,
               (unsigned long long)s.state_match,
               (unsigned long long)s.state_mismatch,
               (unsigned long long)s.geometry_match,
               (unsigned long long)s.geometry_mismatch);
    }
#endif
#if defined(HZ_BENCH_USE_HZ8) && \
    (defined(H8_UNIFIED_MEDIUM_DOMAIN_SHADOW_L0) || \
     defined(H8_UNIFIED_MEDIUM_DOMAIN_STABLE_RECORD_L0) || \
     defined(H8_UNIFIED_MEDIUM_DOMAIN_OWNER_WITNESS_DIAG))
    {
        H8MediumDomainShadowStats s = h8_medium_domain_shadow_stats();
        printf("[H8_MEDIUM_DOMAIN] lookup=%llu medium_hit=%llu "
               "page8k_hit=%llu miss=%llu kind_match=%llu "
               "kind_mismatch=%llu register_conflict=%llu "
               "medium_register=%llu medium_unregister=%llu "
               "page8k_register=%llu high_addr=%llu stable_alloc=%llu "
               "stable_fallback=%llu stable_live=%llu stable_closing=%llu "
               "stable_tombstone=%llu stable_backend_mismatch=%llu "
               "stable_geometry_mismatch=%llu stable_unregister_missing=%llu "
               "stable_turnover_pass=%llu stable_turnover_fail=%llu "
               "stable_reuse_detected=%llu stable_exact_valid=%llu "
               "stable_exact_invalid=%llu stable_exact_tombstone=%llu "
               "stable_exact_mismatch=%llu stable_slot_init=%llu "
               "stable_slot_sync=%llu stable_slot_mismatch=%llu "
               "stable_slot_bound=%llu stable_slot_final=%llu "
               "stable_slot_after_closing=%llu "
               "stable_slot_without_record=%llu stable_pending_init=%llu "
               "stable_pending_sync=%llu stable_pending_final=%llu "
               "stable_pending_mismatch=%llu "
               "stable_pending_after_closing=%llu "
               "stable_pending_without_record=%llu stable_lock=%llu "
               "stable_lock_fallback=%llu stable_unlock_mismatch=%llu "
               "stable_unregister_lock=%llu "
               "owner_witness_attempt=%llu owner_witness_valid=%llu "
               "owner_witness_invalid=%llu owner_witness_fallback=%llu "
               "stable_current_bytes=%llu stable_peak_bytes=%llu\n",
               (unsigned long long)s.lookup,
               (unsigned long long)s.medium_hit,
               (unsigned long long)s.page8k_hit,
               (unsigned long long)s.miss,
               (unsigned long long)s.kind_match,
               (unsigned long long)s.kind_mismatch,
               (unsigned long long)s.register_conflict,
               (unsigned long long)s.medium_register,
               (unsigned long long)s.medium_unregister,
               (unsigned long long)s.page8k_register,
               (unsigned long long)s.high_address_fallback,
               (unsigned long long)s.stable_record_alloc,
               (unsigned long long)s.stable_record_pool_fallback,
               (unsigned long long)s.stable_live_lookup,
               (unsigned long long)s.stable_closing_lookup,
               (unsigned long long)s.stable_tombstone_lookup,
               (unsigned long long)s.stable_backend_mismatch,
               (unsigned long long)s.stable_geometry_mismatch,
               (unsigned long long)s.stable_unregister_missing,
               (unsigned long long)s.stable_turnover_pass,
               (unsigned long long)s.stable_turnover_fail,
               (unsigned long long)s.stable_record_reuse_detected,
               (unsigned long long)s.stable_exact_valid,
               (unsigned long long)s.stable_exact_invalid,
               (unsigned long long)s.stable_exact_tombstone,
               (unsigned long long)s.stable_exact_mismatch,
               (unsigned long long)s.stable_slot_init,
               (unsigned long long)s.stable_slot_sync,
               (unsigned long long)s.stable_slot_mismatch,
               (unsigned long long)s.stable_slot_bound_fallback,
               (unsigned long long)s.stable_slot_final_sync,
               (unsigned long long)s.stable_slot_sync_after_closing,
               (unsigned long long)s.stable_slot_note_without_record,
               (unsigned long long)s.stable_pending_init,
               (unsigned long long)s.stable_pending_sync,
               (unsigned long long)s.stable_pending_final_sync,
               (unsigned long long)s.stable_pending_mismatch,
               (unsigned long long)s.stable_pending_sync_after_closing,
               (unsigned long long)s.stable_pending_note_without_record,
               (unsigned long long)s.stable_lock_acquire,
               (unsigned long long)s.stable_lock_fallback,
               (unsigned long long)s.stable_unlock_mismatch,
               (unsigned long long)s.stable_unregister_lock,
               (unsigned long long)s.owner_witness_attempt,
               (unsigned long long)s.owner_witness_valid,
               (unsigned long long)s.owner_witness_invalid,
               (unsigned long long)s.owner_witness_fallback,
               (unsigned long long)s.stable_pool_current_bytes,
               (unsigned long long)s.stable_pool_peak_bytes);
    }
#endif
#if defined(HZ_BENCH_USE_HZ8) && defined(H8_SPEED_ATTRIBUTION_L0)
    {
        H8DebugStats s = h8_debug_stats();
        printf("[H8_SPEED_ATTR] active_hit=%zu active_miss=%zu "
               "freelist=%zu bump=%zu slow_collect=%zu span_commit=%zu "
               "mag_pop=%zu mag_hit=%zu mag_reject=%zu mag_push=%zu "
               "mag_full_preserve=%zu "
               "find_scan=%zu find_steps=%zu find_usable=%zu find_full=%zu "
               "pending_collect=%zu medium_route=%zu medium_route_steps=%zu "
               "medium_collect_calls=%zu medium_collect_runs=%zu\n",
               s.local_active_hit, s.local_active_miss,
               s.local_freelist_pop, s.local_bump_alloc,
               s.local_slow_collect, s.local_span_commit,
               s.reusable_mag_pop_attempt, s.reusable_mag_pop_hit,
               s.reusable_mag_pop_reject, s.reusable_mag_push,
               s.reusable_mag_full_preserve,
               s.local_find_scan, s.local_find_scan_span,
               s.local_find_scan_span_usable, s.local_find_scan_span_full,
               s.pending_collect_call_count, s.medium_route_lookup_count,
               s.medium_route_lookup_step_count,
               s.medium_remote_collect_call_count,
               s.medium_remote_collect_run_count);
        printf("[H8_MAG_CLASS]");
        for (size_t i = 0; i < H8_DEBUG_SMALL_CLASS_CAP; ++i) {
            printf(" c%zu_empty=%zu c%zu_low=%zu", i,
                   s.reusable_mag_empty_pop_by_class[i], i,
                   s.reusable_mag_depth_low_water_by_class[i]);
        }
        printf("\n");
    }
#endif
#if defined(HZ_BENCH_USE_HZ8) && defined(H8_MEDIUM_BOUNDARY_DIAG)
    {
        H8DebugStats s = h8_debug_stats();
        printf("[H8_MEDIUM_BOUNDARY] "
               "malloc=[%zu,%zu,%zu,%zu] "
               "active=[%zu,%zu,%zu,%zu] "
               "owner=[%zu,%zu,%zu,%zu] "
               "global=[%zu,%zu,%zu,%zu] "
               "create=[%zu,%zu,%zu,%zu] "
               "local_free=[%zu,%zu,%zu,%zu] "
               "active_miss=[%zu,%zu,%zu,%zu]\n",
               s.medium_malloc_class_8k, s.medium_malloc_class_16k,
               s.medium_malloc_class_32k, s.medium_malloc_class_64k,
               s.medium_run_reuse_active_class_8k,
               s.medium_run_reuse_active_class_16k,
               s.medium_run_reuse_active_class_32k,
               s.medium_run_reuse_active_class_64k,
               s.medium_run_reuse_owner_class_8k,
               s.medium_run_reuse_owner_class_16k,
               s.medium_run_reuse_owner_class_32k,
               s.medium_run_reuse_owner_class_64k,
               s.medium_run_reuse_global_class_8k,
               s.medium_run_reuse_global_class_16k,
               s.medium_run_reuse_global_class_32k,
               s.medium_run_reuse_global_class_64k,
               s.medium_run_create_class_8k,
               s.medium_run_create_class_16k,
               s.medium_run_create_class_32k,
               s.medium_run_create_class_64k,
               s.medium_local_free_class_8k,
               s.medium_local_free_class_16k,
               s.medium_local_free_class_32k,
               s.medium_local_free_class_64k,
               s.medium_active_miss_class_8k,
               s.medium_active_miss_class_16k,
               s.medium_active_miss_class_32k,
               s.medium_active_miss_class_64k);
        printf("[H8_MEDIUM_BOUNDARY_SCAN] "
               "owner_scan=%zu owner_steps=%zu global_scan=%zu "
               "global_steps=%zu free_lookup=%zu route_lookup=%zu "
               "route_steps=%zu owner_hit=%zu "
               "owner_pos=[%zu,%zu,%zu,%zu,%zu] "
               "active_switch=[%zu,%zu,%zu,%zu] "
               "miss_create=%zu miss_detached=%zu\n",
               s.medium_owner_scan_count, s.medium_owner_scan_step_count,
               s.medium_global_scan_count, s.medium_global_scan_step_count,
               s.medium_free_lookup_count, s.medium_route_lookup_count,
               s.medium_route_lookup_step_count,
               s.medium_active_miss_owner_list_hit,
               s.medium_active_miss_owner_list_pos1,
               s.medium_active_miss_owner_list_pos2,
               s.medium_active_miss_owner_list_pos3,
               s.medium_active_miss_owner_list_pos4,
               s.medium_active_miss_owner_list_pos5p,
               s.medium_active_switch_class_8k,
               s.medium_active_switch_class_16k,
               s.medium_active_switch_class_32k,
               s.medium_active_switch_class_64k,
               s.medium_active_miss_create,
               s.medium_active_miss_detached_reuse);
        printf("[H8_MEDIUM_TRANSITION_INVENTORY] "
               "add=%zu remove=%zu attempt=%zu hit=%zu unusable=%zu "
               "owner_without_available=%zu duplicate=%zu owner_mismatch=%zu "
               "class_mismatch=%zu indexed_full=%zu indexed_detached=%zu "
               "indexed_nonactive=%zu active_indexed=%zu exit_nonempty=%zu "
               "reuse=%zu\n",
               s.medium_available_add, s.medium_available_remove,
               s.medium_available_head_attempt, s.medium_available_head_hit,
               s.medium_available_head_unusable,
               s.medium_available_owner_list_hit_without_available,
               s.medium_available_duplicate_membership,
               s.medium_available_owner_mismatch,
               s.medium_available_class_mismatch,
               s.medium_available_indexed_full,
               s.medium_available_indexed_detached,
               s.medium_available_indexed_nonactive,
               s.medium_available_active_indexed,
               s.medium_available_exit_nonempty,
               s.medium_available_hit_reuse);
    }
#endif
    fflush(stdout);
    free(args);
    return 0;
}
