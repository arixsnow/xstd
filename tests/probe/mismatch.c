/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

/* Wrong type, too few and too many arguments, out-of-range position. */
#include "fmt_check.h"

void mismatch(void);

void mismatch(void)
{
    int i = 0;
    probe_view_t v = {"abc", 3};

    PROBE_FMT("%d\n", v);
    PROBE_FMT("%d %d\n", i);
    PROBE_FMT("%d\n", i, i);
    PROBE_FMT("%3$d\n", i);
}

/* The diagnostics each compiler must report, and no others. */
// gcc: 18: warning: format '%d' expects argument of type 'int', but argument 2 has type 'const char *'
// gcc: 19: warning: format '%d' expects a matching 'int' argument
// gcc: 20: warning: too many arguments for format
// gcc: 21: warning: operand number out of range in format
// clang: 18: warning: format specifies type 'int' but the argument has type 'const char *'
// clang: 19: warning: more '%' conversions than data arguments
// clang: 20: warning: data argument not used by format string
// clang: 21: warning: data argument position '3' exceeds the number of data arguments (1)
