/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

/* %n with each pointer type the table accepts (int * fails in pointer.c). */
#include "fmt_check.h"

void percent_n(void);

void percent_n(void)
{
    char buf[4] = "abc";
    unsigned char bytes[4] = "abc";
    void *vp = buf;
    probe_view_t v = {buf, 3};

    PROBE_FMT("%n\n", vp);
    PROBE_FMT("%n\n", v);
    PROBE_FMT("%hhn\n", bytes);
}

/* The diagnostics each compiler must report, and no others. */
// gcc: 20: warning: format '%n' expects argument of type 'int *', but argument 2 has type 'void *'
// gcc: 20: warning: writing through null pointer (argument 2)
// gcc: 21: warning: format '%n' expects argument of type 'int *', but argument 2 has type 'const char *'
// gcc: 21: warning: writing into constant object (argument 2)
// gcc: 21: warning: writing through null pointer (argument 2)
// gcc: 22: warning: writing into constant object (argument 2)
// gcc: 22: warning: writing through null pointer (argument 2)
// clang: 20: warning: format specifies type 'int *' but the argument has type 'void *'
// clang: 21: warning: format specifies type 'int *' but the argument has type 'const char *'
// clang: 22: warning: format specifies type 'signed char *' but the argument has type 'const unsigned char *'
