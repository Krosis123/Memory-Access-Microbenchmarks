#include <Arduino.h>
#include <esp_timer.h>
#include <stdlib.h>

void shuffle(uint32_t* perm, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        perm[i] = i;
    }

    for (uint32_t k = n - 1; k > 0; k--) {
        uint32_t j = rand() % (k + 1);

        uint32_t temp = perm[k];
        perm[k] = perm[j];
        perm[j] = temp;
    }
}

void run_benchmark(uint32_t n, uint32_t accesses) {
    uint32_t* arr = (uint32_t*)malloc(n * sizeof(uint32_t));
    uint32_t* perm = (uint32_t*)malloc(n * sizeof(uint32_t));

    if (arr == nullptr || perm == nullptr) {
        Serial.print("Allocation failed for n = ");
        Serial.println(n);

        free(arr);
        free(perm);
        return;
    }

    shuffle(perm, n);

    for (uint32_t i = 0; i < n - 1; i++) {
        arr[perm[i]] = perm[i + 1];
    }

    arr[perm[n - 1]] = perm[0];

    volatile uint32_t idx = perm[0];

    for (uint32_t i = 0; i < 10000; i++) {
        idx = arr[idx];
    }

    int64_t start_us = esp_timer_get_time();

    for (uint32_t i = 0; i < accesses; i++) {
        idx = arr[idx];
    }

    int64_t end_us = esp_timer_get_time();

    int64_t elapsed_us = end_us - start_us;

    uint32_t cpu_mhz = ESP.getCpuFreqMHz();

    float estimated_total_cycles = (float)elapsed_us * (float)cpu_mhz;
    float cycles_per_access = estimated_total_cycles / (float)accesses;
    float ns_per_access = ((float)elapsed_us * 1000.0f) / (float)accesses;

    Serial.print(n * sizeof(uint32_t));   // array bytes
    Serial.print(",");
    Serial.print(n);                      // number of elements
    Serial.print(",");
    Serial.print(accesses);
    Serial.print(",");
    Serial.print(elapsed_us);
    Serial.print(",");
    Serial.print(cpu_mhz);
    Serial.print(",");
    Serial.print(cycles_per_access, 2);
    Serial.print(",");
    Serial.print(ns_per_access, 2);
    Serial.print(",");
    Serial.println((uint32_t)idx);        // final idx, prevents optimization

    free(arr);
    free(perm);
}

void setup() {
    Serial.begin(115200);
    delay(5000);

    Serial.println();
    Serial.println("READY");
    Serial.println("Type s and press Enter to start benchmark...");

    while (!Serial.available()) {
        delay(10);
    }

    while (Serial.available()) {
        Serial.read();
    }

    srand(1234);

    uint32_t accesses = 200000;

    Serial.println("array_bytes,n,accesses,elapsed_us,cpu_mhz,cycles_per_access,ns_per_access,final_idx");

    uint32_t sizes[] = {
        256,
        512,
        1000,
        2000,
        4000,
        8000,
        16000,
        32000,
        64000,
    };

    uint32_t count = sizeof(sizes) / sizeof(sizes[0]);

    for (uint32_t i = 0; i < count; i++) {
        run_benchmark(sizes[i], accesses);
        delay(500);
    }

    Serial.println("Benchmark complete");
}

void loop() {
}