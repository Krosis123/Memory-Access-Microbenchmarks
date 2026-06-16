#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <inttypes.h>
#include <x86intrin.h>

#ifndef DEFAULT_ACCESSES
#define DEFAULT_ACCESSES 10000000ULL
#endif

static uint64_t rng_state = 88172645463325252ULL;

static inline uint64_t fast_rand64(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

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

void shuffle(size_t *perm, size_t n) {
    for (size_t i = 0; i < n; i++) {
        perm[i] = i;
    }

    for (size_t k = n - 1; k > 0; k--) {
        size_t j = fast_rand64() % (k + 1);

        size_t temp = perm[k];
        perm[k] = perm[j];
        perm[j] = temp;
    }
}

void write_csv_header_if_needed(const char *filename) {
    FILE *check = fopen(filename, "r");

    if (check != NULL) {
        fclose(check);
        return;
    }

    FILE *fp = fopen(filename, "w");

    if (fp != NULL) {
        fprintf(fp, "mode,array_bytes,n,accesses,tsc_ticks_per_access,final_idx\n");
        fclose(fp);
    }
}

void run_random_pointer_benchmark(uint64_t array_bytes, uint64_t accesses) {
    size_t n = array_bytes / sizeof(size_t);

    if (n < 2) {
        printf("Array too small. Need at least %zu bytes.\n", 2 * sizeof(size_t));
        return;
    }

    size_t *arr = malloc(n * sizeof(size_t));
    size_t *perm = malloc(n * sizeof(size_t));

    if (arr == NULL || perm == NULL) {
        printf("Allocation failed for array_bytes = %" PRIu64 "\n", array_bytes);
        free(arr);
        free(perm);
        return;
    }

    shuffle(perm, n);

    for (size_t i = 0; i < n - 1; i++) {
        arr[perm[i]] = perm[i + 1];
    }

    arr[perm[n - 1]] = perm[0];

    volatile size_t idx = perm[0];

    for (uint64_t i = 0; i < 100000; i++) {
        idx = arr[idx];
    }

    uint64_t start = rdtsc_start();

    for (uint64_t i = 0; i < accesses; i++) {
        idx = arr[idx];
    }

    uint64_t end = rdtsc_end();

    double ticks_per_access = (double)(end - start) / (double)accesses;

    printf("%s,%" PRIu64 ",%zu,%" PRIu64 ",%.2f,%zu\n",
           "random_pointer",
           array_bytes,
           n,
           accesses,
           ticks_per_access,
           (size_t)idx);

    const char *filename = "results_random.csv";
    write_csv_header_if_needed(filename);

    FILE *fp = fopen(filename, "a");

    if (fp != NULL) {
        fprintf(fp, "%s,%" PRIu64 ",%zu,%" PRIu64 ",%.2f,%zu\n",
                "random_pointer",
                array_bytes,
                n,
                accesses,
                ticks_per_access,
                (size_t)idx);

        fclose(fp);
    }

    free(perm);
    free(arr);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("Usage: %s <array_bytes> [accesses]\n", argv[0]);
        printf("Example: %s 1048576 10000000\n", argv[0]);
        return 1;
    }

    uint64_t array_bytes = strtoull(argv[1], NULL, 10);

    uint64_t accesses = DEFAULT_ACCESSES;

    if (argc >= 3) {
        accesses = strtoull(argv[2], NULL, 10);
    }

    if (array_bytes == 0 || accesses == 0) {
        printf("Invalid input.\n");
        return 1;
    }

    run_random_pointer_benchmark(array_bytes, accesses);

    return 0;
}