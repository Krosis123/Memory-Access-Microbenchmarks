shuffle(perm, n);
for (size_t i = 0; i < n - 1; i++) {
    arr[perm[i]] = perm[i + 1];
}
arr[perm[n - 1]] = perm[0];

volatile size_t idx = perm[0];
for (uint64_t i = 0; i < accesses; i++) {
    idx = arr[idx];
}