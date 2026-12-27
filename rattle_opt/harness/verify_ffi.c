/* SPDX-License-Identifier: MIT */
#include "../include/vello_rattle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t rng_state = 0x9e3779b97f4a7c15ULL;
static float next_f32(void) {
    uint64_t x = rng_state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rng_state = x;
    return (float)((int32_t)((x * 2685821657736338717ULL) >> 40) % 256);
}

static uint32_t f32_bits(float v) {
    uint32_t b;
    memcpy(&b, &v, sizeof(b));
    return b;
}

static int check_pair(size_t w, size_t h, size_t radius, size_t klen, uint32_t mode) {
    size_t n = w * h;
    float *src = malloc(n * sizeof(float));
    float *d_base = calloc(n, sizeof(float));
    float *d_opt = calloc(n, sizeof(float));
    float *k = malloc(klen * sizeof(float));
    for (size_t i = 0; i < n; i++) src[i] = next_f32();
    for (size_t j = 0; j < klen; j++) k[j] = 1.0f / (float)klen;

    int rc = 0;
    rc |= vello_rattle_convolve_x_base(src, n, d_base, n, w, h, k, klen, radius, mode);
    rc |= vello_rattle_convolve_x_opt(src, n, d_opt, n, w, h, k, klen, radius, mode);
    if (rc != 0) {
        fprintf(stderr, "FAIL rc x w=%zu h=%zu r=%zu k=%zu m=%u\n", w, h, radius, klen, mode);
        return 1;
    }
    for (size_t i = 0; i < n; i++) {
        if (f32_bits(d_base[i]) != f32_bits(d_opt[i])) {
            fprintf(stderr, "FAIL x mismatch i=%zu w=%zu h=%zu r=%zu k=%zu m=%u\n", i, w, h, radius, klen, mode);
            return 1;
        }
    }

    memset(d_base, 0, n * sizeof(float));
    memset(d_opt, 0, n * sizeof(float));
    rc |= vello_rattle_convolve_y_base(src, n, d_base, n, w, h, k, klen, radius, mode);
    rc |= vello_rattle_convolve_y_opt(src, n, d_opt, n, w, h, k, klen, radius, mode);
    if (rc != 0) {
        fprintf(stderr, "FAIL rc y w=%zu h=%zu r=%zu k=%zu m=%u\n", w, h, radius, klen, mode);
        return 1;
    }
    for (size_t i = 0; i < n; i++) {
        if (f32_bits(d_base[i]) != f32_bits(d_opt[i])) {
            fprintf(stderr, "FAIL y mismatch i=%zu w=%zu h=%zu r=%zu k=%zu m=%u\n", i, w, h, radius, klen, mode);
            return 1;
        }
    }

    free(src);
    free(d_base);
    free(d_opt);
    free(k);
    return 0;
}

int main(void) {
    const size_t sizes[][2] = {
        {1, 1}, {2, 3}, {5, 4}, {7, 11}, {12, 12}, {13, 13}, {32, 24}, {64, 48}
    };
    const size_t radii[] = {0, 1, 2, 4, 6};
    int tests = 0;
    for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
        for (size_t ri = 0; ri < sizeof(radii) / sizeof(radii[0]); ri++) {
            size_t r = radii[ri];
            size_t klen = 2 * r + 1;
            for (uint32_t m = 0; m < 4; m++) {
                if (check_pair(sizes[s][0], sizes[s][1], r, klen, m)) return 1;
                tests++;
            }
        }
    }
    /* Non-standard radius/klen combinations */
    if (check_pair(9, 9, 2, 3, 2)) return 1;
    if (check_pair(9, 9, 1, 4, 3)) return 1;
    tests += 2;

    /* Check 8-lane SIMD RGBA2 kernel against scalar loop */
    float s8[8 * 13];
    float k13[13];
    float d8[8] = {0};
    for (size_t i = 0; i < 8 * 13; i++) s8[i] = next_f32();
    for (size_t j = 0; j < 13; j++) k13[j] = 1.0f / 13.0f;
    if (vello_rattle_convolve_rgba2_f32x8(s8, 8 * 13, d8, 8, k13, 13, 0, 13) != 0) {
        fprintf(stderr, "FAIL rgba2_f32x8 rc\n");
        return 1;
    }
    for (size_t l = 0; l < 8; l++) {
        float acc = 0.0f;
        for (size_t j = 0; j < 13; j++) acc += s8[j * 8 + l] * k13[j];
        if (f32_bits(acc) != f32_bits(d8[l])) {
            fprintf(stderr, "FAIL rgba2_f32x8 lane %zu\n", l);
            return 1;
        }
    }
    tests++;

    printf("OK: %d FFI parity checks passed (0-bit diff)\n", tests);
    return 0;
}
