for (size_t i = 0; i < n - 1; i++) {
    arr[i] = i + 1;
}
arr[n - 1] = 0;

volatile size_t idx = 0;
for (unsigned long long i = 0; i < accesses; i++) {
    idx = arr[idx];
}