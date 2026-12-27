/* SPDX-License-Identifier: MIT */
#ifndef VELLO_RATTLE_H
#define VELLO_RATTLE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Preconditions for convolve_{x,y}_{base,opt}:
 * - Non-NULL, non-aliasing `src` and `dst`, non-NULL `kernel`.
 * - 1 <= width <= 4096, 1 <= height <= 4096, radius <= 128, kernel_len <= 256.
 * - src_len >= width * height, dst_len >= width * height.
 * - mode: 0=None, 1=Duplicate, 2=Wrap, 3=Mirror.
 * Returns 0 on success, -1 on precondition failure.
 */
int32_t vello_rattle_convolve_x_base(
    const float *src_ptr, size_t src_len,
    float *dst_ptr, size_t dst_len,
    size_t width, size_t height,
    const float *kernel_ptr, size_t kernel_len,
    size_t radius, uint32_t mode);

int32_t vello_rattle_convolve_x_opt(
    const float *src_ptr, size_t src_len,
    float *dst_ptr, size_t dst_len,
    size_t width, size_t height,
    const float *kernel_ptr, size_t kernel_len,
    size_t radius, uint32_t mode);

int32_t vello_rattle_convolve_y_base(
    const float *src_ptr, size_t src_len,
    float *dst_ptr, size_t dst_len,
    size_t width, size_t height,
    const float *kernel_ptr, size_t kernel_len,
    size_t radius, uint32_t mode);

int32_t vello_rattle_convolve_y_opt(
    const float *src_ptr, size_t src_len,
    float *dst_ptr, size_t dst_len,
    size_t width, size_t height,
    const float *kernel_ptr, size_t kernel_len,
    size_t radius, uint32_t mode);

/*
 * Preconditions for vello_rattle_convolve_rgba2_f32x8:
 * - klen <= 256, klen <= kernel_len, dst_len >= 8, base + klen * 8 <= src_len.
 * Returns 0 on success, -1 on precondition failure.
 */
int32_t vello_rattle_convolve_rgba2_f32x8(
    const float *src_ptr, size_t src_len,
    float *dst_ptr, size_t dst_len,
    const float *kernel_ptr, size_t kernel_len,
    size_t base, size_t klen);

#ifdef __cplusplus
}
#endif

#endif /* VELLO_RATTLE_H */
