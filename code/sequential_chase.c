#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <x86intrin.h>

#ifndef DEFAULT_ACCESSES
#define DEFAULT_ACCESSES 10000000ULL
#endif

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

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <array_size_in_bytes> [accesses]\n", argv[0]);
        return 1;
    }

    unsigned long long array_bytes = strtoull(argv[1], NULL, 10);
    unsigned long long accesses = DEFAULT_ACCESSES;

    if (argc >= 3) {
        accesses = strtoull(argv[2], NULL, 10);
    }

    if (array_bytes == 0 || accesses == 0) {
        printf("Invalid input\n");
        return 1;
    }

    size_t n = array_bytes / sizeof(size_t);

    if (n < 2) {
        printf("Array size too small\n");
        return 1;
    }

    size_t *arr = malloc(n * sizeof(size_t));

    if (!arr) {
        printf("Allocation failed\n");
        return 1;
    }

    /*
        Sequential pointer chain:

        arr[0] = 1
        arr[1] = 2
        arr[2] = 3
        ...
        arr[n - 1] = 0

        So the access pattern becomes:

        0 -> 1 -> 2 -> 3 -> ... -> n-1 -> 0
    */
    for (size_t i = 0; i < n - 1; i++) {
        arr[i] = i + 1;
    }
    arr[n - 1] = 0;

    volatile size_t *v_arr = arr;
    volatile size_t idx = 0;

    // Warmup
    for (size_t i = 0; i < 100000; i++) {
        idx = v_arr[idx];
    }

    uint64_t start = rdtsc_start();

    for (unsigned long long i = 0; i < accesses; i++) {
        idx = v_arr[idx];
    }

    uint64_t end = rdtsc_end();

    double cycles_per_access = (double)(end - start) / (double)accesses;

    printf("array_bytes,n,accesses,cycles_per_access,final_idx\n");
    printf("%llu,%zu,%llu,%.2f,%zu\n",
           array_bytes,
           n,
           accesses,
           cycles_per_access,
           (size_t)idx);

    FILE *fp = fopen("sequential_results.csv", "a");

    if (fp) {
        fprintf(fp, "%llu,%zu,%llu,%.2f,%zu\n",
                array_bytes,
                n,
                accesses,
                cycles_per_access,
                (size_t)idx);
        fclose(fp);
    }

    free(arr);
    return 0;
}