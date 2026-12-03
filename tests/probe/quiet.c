/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

/*
 * Every row of the type table with a matching conversion, the GNU forms,
 * %p{...}, and 0 and 32 arguments.  No call may draw a diagnostic.  The
 * runner also checks that the object does not reference the checker.
 */
#include "fmt_check.h"

void quiet(void);

void quiet(void)
{
    char c = 'x';
    signed char sc = 0;
    unsigned char uc = 0;
    short s = 0;
    unsigned short us = 0;
    int i = 0;
    unsigned int u = 0;
    long l = 0;
    unsigned long ul = 0;
    long long ll = 0;
    unsigned long long ull = 0;
    bool b = false;
    enum {
        E0,
        E1
    } e = E1;
    float f = 0;
    double d = 0;
    long double ld = 0;
    char buf[4] = "abc";
    char *cp = buf;
    const char *ccp = buf;
    unsigned char bytes[4] = "abc";
    unsigned char *bp = bytes;
    static const unsigned char key[4] = {1, 2, 3, 4};
    void *vp = buf;
    const void *cvp = buf;
    probe_view_t v = {buf, 3};
    probe_str_t str = {buf, 3, 4};
    const probe_str_t *cstr = &str;
    probe_custom_t cu = {&i, 0};
    probe_shortest_t sh = {0, 1.5};
#ifdef __SIZEOF_INT128__
    xstd__i128_t i128 = 0;
    xstd__u128_t u128 = 0;
#endif
#ifdef __FLT16_MAX__
    xstd__f16_t f16 = 0;
#endif
#ifdef __SIZEOF_FLOAT128__
    xstd__float128_t float128 = 0;
#endif
#ifdef __FLT32_MAX__
    xstd__f32_t f32 = 0;
#endif
#ifdef __FLT64_MAX__
    xstd__f64_t f64 = 0;
#endif
#ifdef __FLT32X_MAX__
    xstd__f32x_t f32x = 0;
#endif
#ifdef __FLT64X_MAX__
    xstd__f64x_t f64x = 0;
#endif
#if defined(__FLT128_MAX__) && !defined(__SIZEOF_FLOAT128__)
    xstd__f128_t f128 = 0;
#endif

    PROBE_FMT("no arguments\n");
    PROBE_FMT("%c %hhd %hhu %hd %hu %d %u %ld %lu %lld %llu\n", c, sc, uc, s,
        us, i, u, l, ul, ll, ull);
    PROBE_FMT("%d %d %f %e %g %a %Lf %La\n", b, e, f, d, d, d, ld, ld);
    PROBE_FMT("%s %s %s %s %s %s\n", buf, cp, ccp, "lit", bp, key);
    PROBE_FMT("%p %p %p %p %p\n", vp, cvp, cp, bp, key);
    PROBE_FMT("%s %.*s %s %s\n", v, i, v, &str, cstr);
    PROBE_FMT("%p{q} %p{json} %p{hex} %p{hex}\n", v, cstr, bp, key);
    PROBE_FMT("%p{} %p{name:spec} %p{}\n", cu, cu, sh);
    PROBE_FMT("%m %'d %b %B %qd %jd %zu %td\n", i, u, u, ll, (long)0, (size_t)0,
        (ptrdiff_t)0);
    PROBE_FMT("%2$s %1$d\n", i, ccp);
#ifdef __SIZEOF_INT128__
    PROBE_FMT("%p{} %p{}\n", i128, u128);
#endif
#ifdef __FLT16_MAX__
    PROBE_FMT("%f\n", f16);
#endif
#ifdef __SIZEOF_FLOAT128__
    PROBE_FMT("%Lf\n", float128);
#endif
#ifdef __FLT32_MAX__
    PROBE_FMT("%f\n", f32);
#endif
#ifdef __FLT64_MAX__
    PROBE_FMT("%f\n", f64);
#endif
#ifdef __FLT32X_MAX__
    PROBE_FMT("%f\n", f32x);
#endif
#ifdef __FLT64X_MAX__
    PROBE_FMT("%Lf\n", f64x);
#endif
#if defined(__FLT128_MAX__) && !defined(__SIZEOF_FLOAT128__)
    PROBE_FMT("%Lf\n", f128);
#endif
    PROBE_FMT("%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d "
              "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
        i, i, i, i, i, i, i, i, i, i, i, i, i, i, i, i, i, i, i, i, i, i, i, i,
        i, i, i, i, i, i, i, i);
}
