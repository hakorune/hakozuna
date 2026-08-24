void h8_medium_domain_shadow_register_medium(H8MediumRun* run) { (void)run; }
void h8_medium_domain_shadow_unregister_medium(H8MediumRun* run) { (void)run; }
void h8_medium_domain_shadow_register_page8k(void* base, const void* record) {
  (void)base;
  (void)record;
}
H8MediumDomainProbe h8_medium_domain_shadow_lookup(const void* ptr) {
  H8MediumDomainProbe probe = {H8_MEDIUM_DOMAIN_NONE, NULL};
  (void)ptr;
  return probe;
}
void h8_medium_domain_stable_compare(H8MediumDomainProbe probe,
                                     H8MediumRun* authority) {
  (void)probe;
  (void)authority;
}
bool h8_medium_domain_stable_turnover_test(size_t iterations) {
  (void)iterations;
  return false;
}
bool h8_medium_domain_stable_exact_compare(H8MediumDomainProbe probe,
                                           const void* ptr,
                                           bool authority_exact) {
  (void)probe;
  (void)ptr;
  (void)authority_exact;
  return false;
}
void h8_medium_domain_stable_slot_note(H8MediumRun* run, size_t slot,
                                       uint32_t committed_state) {
  (void)run;
  (void)slot;
  (void)committed_state;
}
void h8_medium_domain_stable_pending_note(H8MediumRun* run) { (void)run; }
void h8_medium_domain_stable_owner_note(H8MediumRun* run,
                                        uint64_t committed_owner_word) {
  (void)run;
  (void)committed_owner_word;
}
void h8_medium_domain_stable_owner_compare(H8MediumDomainProbe probe,
                                           uint64_t authority_owner_word,
                                           uint64_t current_owner_word) {
  (void)probe;
  (void)authority_owner_word;
  (void)current_owner_word;
}
bool h8_medium_domain_stable_lock(H8MediumRun* run) {
  (void)run;
  return false;
}
bool h8_medium_domain_stable_unlock(H8MediumRun* run) {
  (void)run;
  return false;
}
bool h8_medium_domain_stable_trylock(H8MediumRun* run, int* result_out) {
  (void)run;
  if (result_out) *result_out = -1;
  return false;
}
H8MediumDomainAcquireResult h8_medium_domain_stable_acquire_probe(
    H8MediumDomainProbe probe, const void* ptr, H8MediumRun** run_out) {
  (void)probe;
  (void)ptr;
  if (run_out) *run_out = NULL;
  return H8_MEDIUM_DOMAIN_ACQUIRE_FALLBACK;
}
void h8_medium_domain_stable_release_probe(H8MediumDomainProbe probe) {
  (void)probe;
}
H8MediumDomainAcquireResult h8_medium_domain_owner_witness_acquire(
    H8MediumDomainProbe probe, const void* ptr, uint64_t current_owner_word,
    H8MediumRun** run_out) {
  (void)probe;
  (void)ptr;
  (void)current_owner_word;
  if (run_out) *run_out = NULL;
  return H8_MEDIUM_DOMAIN_ACQUIRE_FALLBACK;
}
void h8_medium_domain_shadow_compare(H8MediumDomainProbe probe,
                                     H8MediumDomainKind expected) {
  (void)probe;
  (void)expected;
}
H8MediumDomainShadowStats h8_medium_domain_shadow_stats(void) {
  H8MediumDomainShadowStats stats = {0};
  return stats;
}
