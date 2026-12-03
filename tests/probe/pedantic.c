/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

/*
 * The check without __extension__.  The warnings show that -pedantic is in
 * effect, so quiet.c is quiet because of __extension__.
 */
#include "fmt_check.h"

#define BARE(...)                                                    \
    ({                                                               \
        if (0) {                                                     \
            xstd__fmt_check(XSTD__FMT_ARGS(XSTD__CHK, __VA_ARGS__)); \
        }                                                            \
        (void)0;                                                     \
    })

void pedantic(void);

void pedantic(void)
{
    int i = 0;

    BARE("%m %'d %b %qd\n", i, 0U, 0LL);
    BARE("%2$d %1$d\n", i, i);
}

/* The diagnostics each compiler must report, and no others. */
// gcc: 15: warning: ISO C forbids braced-groups within expressions
// gcc: 15: warning: ISO C forbids braced-groups within expressions
// gcc: 28: warning: ISO C does not support the '%m' gnu_printf format
// gcc: 28: warning: ISO C does not support the ''' printf flag
// gcc: 28: warning: ISO C does not support the 'q' gnu_printf length modifier
// gcc: 28: warning: ISO C17 does not support the '%b' gnu_printf format
// gcc: 29: warning: ISO C does not support %n$ operand number formats
// clang: 28: warning: use of GNU statement expression extension from macro expansion
// clang: 29: warning: use of GNU statement expression extension from macro expansion
