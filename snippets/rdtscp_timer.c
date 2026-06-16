static inline uint64_t rdtsc_start(void) {
    unsigned aux;
    _mm_mfence();
    _mm_lfence();
    uint64_t t = __rdtscp(&aux);
    _mm_lfence();
    return t;
}

static inline uint64_t rdtsc_end(void) {
    unsigned aux;
    _mm_lfence();
    uint64_t t = __rdtscp(&aux);
    _mm_lfence();
    _mm_mfence();
    return t;
}