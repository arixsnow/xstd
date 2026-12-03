/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

/*
 * fmt's compile-time format check, alone, for the compiler probe.  The
 * probe_ types stand in for the view, string and box types.
 */
#ifndef PROBE_FMT_CHECK_H
#define PROBE_FMT_CHECK_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    const char *ptr;
    size_t len;
} probe_view_t;

typedef struct {
    const char *ptr;
    size_t len;
    size_t cap;
} probe_str_t;

typedef struct {
    const void *value;
    const void *fn;
} probe_custom_t;

typedef struct {
    unsigned char subkind;
    double value;
} probe_shortest_t;

/* Never defined.  The compiler checks each call, then drops it. */
extern void xstd__fmt_check(const char *fmt, ...)
    __attribute__((__format__(__printf__, 1, 2)));

/*
 * Extended types, under __extension__ for -pedantic.  A type the target lacks
 * is a dummy struct that no argument has.
 */
#ifdef __SIZEOF_INT128__
__extension__ typedef __int128 xstd__i128_t;
__extension__ typedef unsigned __int128 xstd__u128_t;
#else
typedef struct {
    char unused;
} xstd__i128_t;
typedef struct {
    char unused;
} xstd__u128_t;
#endif

#ifdef __FLT16_MAX__
__extension__ typedef _Float16 xstd__f16_t;
#else
typedef struct {
    char unused;
} xstd__f16_t;
#endif

#ifdef __SIZEOF_FLOAT128__
__extension__ typedef __float128 xstd__float128_t;
#else
typedef struct {
    char unused;
} xstd__float128_t;
#endif

#ifdef __FLT32_MAX__
__extension__ typedef _Float32 xstd__f32_t;
#else
typedef struct {
    char unused;
} xstd__f32_t;
#endif

#ifdef __FLT64_MAX__
__extension__ typedef _Float64 xstd__f64_t;
#else
typedef struct {
    char unused;
} xstd__f64_t;
#endif

#ifdef __FLT32X_MAX__
__extension__ typedef _Float32x xstd__f32x_t;
#else
typedef struct {
    char unused;
} xstd__f32x_t;
#endif

#ifdef __FLT64X_MAX__
__extension__ typedef _Float64x xstd__f64x_t;
#else
typedef struct {
    char unused;
} xstd__f64x_t;
#endif

/* Where __float128 exists, _Float128 is the same type. */
#if defined(__FLT128_MAX__) && !defined(__SIZEOF_FLOAT128__)
__extension__ typedef _Float128 xstd__f128_t;
#else
typedef struct {
    char unused;
} xstd__f128_t;
#endif

/*
 * Maps an argument to a zero of the type -Wformat must see.  With no default,
 * any other type, such as int *, is a compile error.
 */
#define XSTD__CHK(x)                                     \
    _Generic((x),                                        \
        char: (char)0,                                   \
        signed char: (signed char)0,                     \
        unsigned char: (unsigned char)0,                 \
        short: (short)0,                                 \
        unsigned short: (unsigned short)0,               \
        int: 0,                                          \
        unsigned int: 0U,                                \
        long: 0L,                                        \
        unsigned long: 0UL,                              \
        long long: 0LL,                                  \
        unsigned long long: 0ULL,                        \
        xstd__i128_t: (void *)0,                         \
        xstd__u128_t: (void *)0,                         \
        bool: 0,                                         \
        float: 0.0,                                      \
        double: 0.0,                                     \
        long double: 0.0L,                               \
        xstd__f16_t: 0.0,                                \
        xstd__float128_t: 0.0L,                          \
        xstd__f32_t: 0.0,                                \
        xstd__f64_t: 0.0,                                \
        xstd__f32x_t: 0.0,                               \
        xstd__f64x_t: 0.0L,                              \
        xstd__f128_t: 0.0L,                              \
        char *: (const char *)0,                         \
        const char *: (const char *)0,                   \
        probe_view_t: (const char *)0,                   \
        probe_str_t *: (const char *)0,                  \
        const probe_str_t *: (const char *)0,            \
        unsigned char *: (const unsigned char *)0,       \
        const unsigned char *: (const unsigned char *)0, \
        void *: (void *)0,                               \
        const void *: (void *)0,                         \
        probe_custom_t: (void *)0,                       \
        probe_shortest_t: (void *)0)

#define XSTD__CAT(a, b)  XSTD__CAT_(a, b)
#define XSTD__CAT_(a, b) a##b

/*
 * The format is counted too and _ is appended, so no "..." receives an empty
 * list, which -pedantic rejects before C23.
 */
#define XSTD__NARG(...)                                                        \
    XSTD__NARG_(__VA_ARGS__, 32, 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21,   \
        20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, \
        0, _)
#define XSTD__HAS_ARGS(...)                                                  \
    XSTD__NARG_(__VA_ARGS__, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, \
        N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, 0, _)
#define XSTD__NARG_(f, _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, \
    _14, _15, _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, \
    _29, _30, _31, _32, n, ...)                                                \
    n

#define XSTD__MAP_1(m, a)       m(a)
#define XSTD__MAP_2(m, a, ...)  m(a), XSTD__MAP_1(m, __VA_ARGS__)
#define XSTD__MAP_3(m, a, ...)  m(a), XSTD__MAP_2(m, __VA_ARGS__)
#define XSTD__MAP_4(m, a, ...)  m(a), XSTD__MAP_3(m, __VA_ARGS__)
#define XSTD__MAP_5(m, a, ...)  m(a), XSTD__MAP_4(m, __VA_ARGS__)
#define XSTD__MAP_6(m, a, ...)  m(a), XSTD__MAP_5(m, __VA_ARGS__)
#define XSTD__MAP_7(m, a, ...)  m(a), XSTD__MAP_6(m, __VA_ARGS__)
#define XSTD__MAP_8(m, a, ...)  m(a), XSTD__MAP_7(m, __VA_ARGS__)
#define XSTD__MAP_9(m, a, ...)  m(a), XSTD__MAP_8(m, __VA_ARGS__)
#define XSTD__MAP_10(m, a, ...) m(a), XSTD__MAP_9(m, __VA_ARGS__)
#define XSTD__MAP_11(m, a, ...) m(a), XSTD__MAP_10(m, __VA_ARGS__)
#define XSTD__MAP_12(m, a, ...) m(a), XSTD__MAP_11(m, __VA_ARGS__)
#define XSTD__MAP_13(m, a, ...) m(a), XSTD__MAP_12(m, __VA_ARGS__)
#define XSTD__MAP_14(m, a, ...) m(a), XSTD__MAP_13(m, __VA_ARGS__)
#define XSTD__MAP_15(m, a, ...) m(a), XSTD__MAP_14(m, __VA_ARGS__)
#define XSTD__MAP_16(m, a, ...) m(a), XSTD__MAP_15(m, __VA_ARGS__)
#define XSTD__MAP_17(m, a, ...) m(a), XSTD__MAP_16(m, __VA_ARGS__)
#define XSTD__MAP_18(m, a, ...) m(a), XSTD__MAP_17(m, __VA_ARGS__)
#define XSTD__MAP_19(m, a, ...) m(a), XSTD__MAP_18(m, __VA_ARGS__)
#define XSTD__MAP_20(m, a, ...) m(a), XSTD__MAP_19(m, __VA_ARGS__)
#define XSTD__MAP_21(m, a, ...) m(a), XSTD__MAP_20(m, __VA_ARGS__)
#define XSTD__MAP_22(m, a, ...) m(a), XSTD__MAP_21(m, __VA_ARGS__)
#define XSTD__MAP_23(m, a, ...) m(a), XSTD__MAP_22(m, __VA_ARGS__)
#define XSTD__MAP_24(m, a, ...) m(a), XSTD__MAP_23(m, __VA_ARGS__)
#define XSTD__MAP_25(m, a, ...) m(a), XSTD__MAP_24(m, __VA_ARGS__)
#define XSTD__MAP_26(m, a, ...) m(a), XSTD__MAP_25(m, __VA_ARGS__)
#define XSTD__MAP_27(m, a, ...) m(a), XSTD__MAP_26(m, __VA_ARGS__)
#define XSTD__MAP_28(m, a, ...) m(a), XSTD__MAP_27(m, __VA_ARGS__)
#define XSTD__MAP_29(m, a, ...) m(a), XSTD__MAP_28(m, __VA_ARGS__)
#define XSTD__MAP_30(m, a, ...) m(a), XSTD__MAP_29(m, __VA_ARGS__)
#define XSTD__MAP_31(m, a, ...) m(a), XSTD__MAP_30(m, __VA_ARGS__)
#define XSTD__MAP_32(m, a, ...) m(a), XSTD__MAP_31(m, __VA_ARGS__)

/* The format, then each argument through m. */
#define XSTD__FMT_ARGS(m, ...) \
    XSTD__CAT(XSTD__FMT_ARGS_, \
        XSTD__HAS_ARGS(__VA_ARGS__))(XSTD__NARG(__VA_ARGS__), m, __VA_ARGS__)
#define XSTD__FMT_ARGS_0(n, m, f) f
#define XSTD__FMT_ARGS_N(n, m, f, ...) \
    f, XSTD__CAT(XSTD__MAP_, n)(m, __VA_ARGS__)

/* Stands in for a formatting macro, which makes the real call after it. */
#define PROBE_FMT(...)                                               \
    __extension__({                                                  \
        if (0) {                                                     \
            xstd__fmt_check(XSTD__FMT_ARGS(XSTD__CHK, __VA_ARGS__)); \
        }                                                            \
        (void)0;                                                     \
    })

#endif /* PROBE_FMT_CHECK_H */
