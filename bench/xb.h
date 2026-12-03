/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

#ifndef XB_H
#define XB_H

/*
 * Benchmark harness.  XB_BENCH defines a benchmark, a function whose body
 * runs its work n times.  xb.c supplies main().  See bench/README.md.
 */

#include <stdint.h>

struct xb_bench {
    const char *name;
    const char *file;
    int line;
    void (*run)(uint64_t n);
};

/* Entries live in section xb_bench, laid out as tests/xt.h lays out tests. */
#define XB__ENTRY(id, ...)                                                 \
    [[gnu::section("xb_bench"), gnu::used,                                 \
        gnu::retain]] alignas(sizeof(void *)) static const struct xb_bench \
        id = {.file = __FILE__, .line = __LINE__, __VA_ARGS__}

#define XB_BENCH(fn)                                               \
    static void xb__bench_##fn(uint64_t n);                        \
    XB__ENTRY(xb__entry_##fn, .name = #fn, .run = xb__bench_##fn); \
    static void xb__bench_##fn(uint64_t n)

/* The compiler must compute value, and may not drop or hoist the work. */
#define XB_KEEP(value) __asm__ volatile("" : : "r,m"(value) : "memory")

/* The compiler must assume that memory changed here. */
#define XB_CLOBBER() __asm__ volatile("" : : : "memory")

#endif /* XB_H */
