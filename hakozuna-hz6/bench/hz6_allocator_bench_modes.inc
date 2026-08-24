static int run_remote(Hz6ProfileId profile, uint64_t iters, size_t size) {
  Hz6Allocator allocator;
  hz6_allocator_init_with_profile(&allocator, profile);
  if (!bench_set_owner_slot(&allocator, 0)) {
    fprintf(stderr, "owner slot setup failed\n");
    hz6_allocator_destroy(&allocator);
    return 4;
  }

  uint64_t ops = 0;
  double start = now_sec();
  for (uint64_t i = 0; i < iters; ++i) {
    void* ptr = hz6_malloc(&allocator, size);
    if (!ptr) {
      fprintf(stderr, "remote malloc failed iter=%llu size=%zu\n",
              (unsigned long long)i, size);
      hz6_allocator_destroy(&allocator);
      return 5;
    }
    touch_payload(ptr, size);
    if (!bench_set_owner_slot(&allocator, 1)) {
      fprintf(stderr, "remote owner slot switch failed\n");
      hz6_allocator_destroy(&allocator);
      return 6;
    }
    if (!hz6_free_remote(&allocator, ptr)) {
      fprintf(stderr, "remote free failed iter=%llu size=%zu\n",
              (unsigned long long)i, size);
      hz6_allocator_destroy(&allocator);
      return 7;
    }
    if (!bench_set_owner_slot(&allocator, 0)) {
      fprintf(stderr, "remote owner restore failed\n");
      hz6_allocator_destroy(&allocator);
      return 8;
    }
    ops += 2u;
  }
  double elapsed = now_sec() - start;
  printf("allocator=hz6 profile=%s mode=%s iters=%llu size=%zu ops=%llu "
         "time=%.6f ops/s=%.3f reuse_hits=0\n",
         profile_name(profile), mode_name(HZ6_BENCH_REMOTE),
         (unsigned long long)iters, size, (unsigned long long)ops, elapsed,
         (double)ops / elapsed);
  print_stats(&allocator);
  hz6_allocator_destroy(&allocator);
  return 0;
}

static int run_reuse(Hz6ProfileId profile, uint64_t iters, size_t size) {
  Hz6Allocator allocator;
  hz6_allocator_init_with_profile(&allocator, profile);
  if (!bench_set_owner_slot(&allocator, 0)) {
    fprintf(stderr, "owner slot setup failed\n");
    hz6_allocator_destroy(&allocator);
    return 4;
  }

  uint64_t ops = 0;
  uint64_t reuse_hits = 0;
  double start = now_sec();
  for (uint64_t i = 0; i < iters; ++i) {
    void* first = hz6_malloc(&allocator, size);
    if (!first) {
      fprintf(stderr, "reuse malloc failed iter=%llu size=%zu\n",
              (unsigned long long)i, size);
      hz6_allocator_destroy(&allocator);
      return 5;
    }
    touch_payload(first, size);
    if (!bench_set_owner_slot(&allocator, 1)) {
      fprintf(stderr, "reuse owner slot switch failed\n");
      hz6_allocator_destroy(&allocator);
      return 6;
    }
    if (!hz6_free_remote(&allocator, first)) {
      fprintf(stderr, "reuse remote free failed iter=%llu size=%zu\n",
              (unsigned long long)i, size);
      hz6_allocator_destroy(&allocator);
      return 7;
    }
    if (!bench_set_owner_slot(&allocator, 0)) {
      fprintf(stderr, "reuse owner restore failed\n");
      hz6_allocator_destroy(&allocator);
      return 8;
    }
    void* second = hz6_malloc(&allocator, size);
    if (!second) {
      fprintf(stderr, "reuse second malloc failed iter=%llu size=%zu\n",
              (unsigned long long)i, size);
      hz6_allocator_destroy(&allocator);
      return 9;
    }
    if (second == first) {
      ++reuse_hits;
    }
    touch_payload(second, size);
    hz6_free(&allocator, second);
    ops += 4u;
  }
  double elapsed = now_sec() - start;
  printf("allocator=hz6 profile=%s mode=%s iters=%llu size=%zu ops=%llu "
         "time=%.6f ops/s=%.3f reuse_hits=%llu\n",
         profile_name(profile), mode_name(HZ6_BENCH_REUSE),
         (unsigned long long)iters, size, (unsigned long long)ops, elapsed,
         (double)ops / elapsed, (unsigned long long)reuse_hits);
  print_stats(&allocator);
  hz6_allocator_destroy(&allocator);
  return 0;
}

static int run_phase_reuse(Hz6ProfileId profile,
                           uint64_t iters,
                           size_t size) {
  Hz6Allocator origin;
  Hz6Allocator foreign;
  void** first = NULL;
  void** second = NULL;
  uint64_t ops = 0;
  uint64_t reuse_hits = 0;
  uint64_t first_count = 0;
  uint64_t second_count = 0;
  int first_remote_freed = 0;
  int rc = 0;

  hz6_allocator_init_with_profile(&origin, profile);
  hz6_allocator_init_with_profile(&foreign, profile);
  if (!bench_set_owner_slot(&origin, 0) ||
      !bench_set_owner_slot(&foreign, 1)) {
    fprintf(stderr, "owner slot setup failed\n");
    hz6_allocator_destroy(&foreign);
    hz6_allocator_destroy(&origin);
    return 4;
  }

  first = (void**)calloc((size_t)iters, sizeof(first[0]));
  second = (void**)calloc((size_t)iters, sizeof(second[0]));
  if (!first || !second) {
    fprintf(stderr, "phase-reuse pointer table allocation failed\n");
    rc = 5;
    goto done;
  }

  double start = now_sec();
  for (uint64_t i = 0; i < iters; ++i) {
    first[i] = hz6_malloc(&origin, size);
    if (!first[i]) {
      fprintf(stderr, "phase-reuse phase-a malloc failed iter=%llu size=%zu\n",
              (unsigned long long)i, size);
      rc = 6;
      goto done;
    }
    touch_payload(first[i], size);
    ++first_count;
    ++ops;
  }

  for (uint64_t i = 0; i < iters; ++i) {
    hz6_free(&foreign, first[i]);
    ++ops;
  }
  first_remote_freed = 1;

  for (uint64_t i = 0; i < iters; ++i) {
    second[i] = hz6_malloc(&origin, size);
    if (!second[i]) {
      fprintf(stderr, "phase-reuse phase-c malloc failed iter=%llu size=%zu\n",
              (unsigned long long)i, size);
      rc = 10;
      goto done;
    }
    touch_payload(second[i], size);
    ++second_count;
    ++ops;
  }
  double elapsed = now_sec() - start;
  reuse_hits = count_reused_ptrs(first, second, iters);
  for (uint64_t i = 0; i < iters; ++i) {
    hz6_free(&origin, second[i]);
    ++ops;
  }

  printf("allocator=hz6 profile=%s mode=%s iters=%llu size=%zu ops=%llu "
         "time=%.6f ops/s=%.3f reuse_hits=%llu\n",
         profile_name(profile), mode_name(HZ6_BENCH_PHASE_REUSE),
         (unsigned long long)iters, size, (unsigned long long)ops, elapsed,
         (double)ops / elapsed, (unsigned long long)reuse_hits);
  printf("[HZ6_PHASE_REUSE_STATS] owner=origin\n");
  print_stats(&origin);
  printf("[HZ6_PHASE_REUSE_STATS] owner=foreign\n");
  print_stats(&foreign);

done:
  if (rc != 0) {
    for (uint64_t i = 0; i < second_count; ++i) {
      hz6_free(&origin, second[i]);
    }
    if (!first_remote_freed) {
      for (uint64_t i = 0; i < first_count; ++i) {
        hz6_free(&origin, first[i]);
      }
    }
  }
  free(second);
  free(first);
  hz6_allocator_destroy(&foreign);
  hz6_allocator_destroy(&origin);
  return rc;
}

static void usage(const char* argv0) {
  fprintf(stderr,
          "usage: %s [mode] [profile] [iters] [size]\n"
          "  mode: local | remote | reuse | phase-reuse\n"
          "  profile: strict | speed | rss | remote\n"
          "  iters: iteration count\n"
          "  size: allocation size in bytes\n",
          argv0);
}

int main(int argc, char** argv) {
  Hz6BenchMode mode = HZ6_BENCH_LOCAL;
  Hz6ProfileId profile = HZ6_PROFILE_STRICT;
  uint64_t iters = 1000000u;
  size_t size = 65536u;

  if (argc > 1 && !parse_mode(argv[1], &mode)) {
    usage(argv[0]);
    return 2;
  }
  if (argc > 2 && !parse_profile(argv[2], &profile)) {
    usage(argv[0]);
    return 2;
  }
  if (argc > 3) {
    iters = strtoull(argv[3], NULL, 10);
  }
  if (argc > 4) {
    size = (size_t)strtoull(argv[4], NULL, 10);
  }
  if (iters == 0 || size == 0) {
    usage(argv[0]);
    return 2;
  }

  switch (mode) {
    case HZ6_BENCH_LOCAL:
      return run_local(profile, iters, size);
    case HZ6_BENCH_REMOTE:
      return run_remote(profile, iters, size);
    case HZ6_BENCH_REUSE:
      return run_reuse(profile, iters, size);
    case HZ6_BENCH_PHASE_REUSE:
      return run_phase_reuse(profile, iters, size);
    default:
      usage(argv[0]);
      return 2;
  }
}
