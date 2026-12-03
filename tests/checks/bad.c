/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

/* Negative control of the checks on libxstd.so and libxstd.a. */
#include <dlfcn.h>
#include <math.h>
#include <stdlib.h>

int bad_export(void);
double bad_cos(double x);
int bad_dladdr(const void *p);
extern thread_local char bad_tls[256];

int bad_export(void)
{
    return 0;
}

double bad_cos(double x)
{
    return cos(x);
}

int bad_dladdr(const void *p)
{
    Dl_info info;

    return dladdr(p, &info);
}

thread_local char bad_tls[256];

static volatile int bad_exited;

/* Not empty, since compilers drop the registration of an empty handler. */
static void bad_exit(void)
{
    bad_exited = 1;
}

[[gnu::constructor]] static void bad_init(void)
{
    if (atexit(bad_exit) != 0) {
        abort();
    }
}
