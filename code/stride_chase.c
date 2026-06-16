#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <x86intrin.h>
#include <windows.h>

int main(int argc, char **argv) {
    if (argc != 4) {
        printf("Usage: %s <array_bytes> <stride_bytes> <accesses>\n", argv[0]);
        return 1;
    }

    size_t array_bytes = strtoull(argv[1], NULL, 10);
    size_t stride_bytes = strtoull(argv[2], NULL, 10);
    size_t accesses = strtoull(argv[3], NULL, 10);

    SYSTEM_INFO si;
    GetSystemInfo(&si);
    size_t page_size = si.dwPageSize;

    size_t n = array_bytes / sizeof(uint64_t);
    size_t stride = stride_bytes / sizeof(uint64_t);

    if (n == 0 || stride == 0) {
        printf("Array or stride too small\n");
        return 1;
    }

    uint64_t *arr = malloc(n * sizeof(uint64_t));
    if (!arr) {
        printf("malloc failed\n");
        return 1;
    }

    for (size_t i = 0; i < n; i++) {
        arr[i] = i;
    }

    volatile uint64_t sum = 0;
    size_t idx = 0;

    // warmup
    for (size_t i = 0; i < 100000; i++) {
        sum += arr[idx];
        idx += stride;
        if (idx >= n) idx = 0;
    }

    unsigned aux;
    uint64_t start = __rdtscp(&aux);

    for (size_t i = 0; i < accesses; i++) {
        sum += arr[idx];
        idx += stride;
        if (idx >= n) idx = 0;
    }

    uint64_t end = __rdtscp(&aux);

    double cycles_per_access = (double)(end - start) / accesses;

    printf("array_bytes,stride_bytes,page_size,accesses,cycles_per_access,sum\n");
    printf("%zu,%zu,%zu,%zu,%.2f,%llu\n",
           array_bytes,
           stride_bytes,
           page_size,
           accesses,
           cycles_per_access,
           (unsigned long long)sum);

    FILE *fp = fopen("stride_results.csv", "a");
    if (fp) {
        fprintf(fp, "%zu,%zu,%zu,%zu,%.2f\n",
                array_bytes,
                stride_bytes,
                page_size,
                accesses,
                cycles_per_access);
        fclose(fp);
    }

    free(arr);
    return 0;
}