/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

/*
 * The harness's own benchmarks: the cost of the loop alone, and a body of
 * exactly 16 instructions, which self_test.py checks.
 */
#include "xb.h"

XB_BENCH(empty)
{
    for (uint64_t i = 0; i < n; i++) {
        XB_CLOBBER();
    }
}

XB_BENCH(nop16)
{
    for (uint64_t i = 0; i < n; i++) {
        __asm__ volatile(".rept 16\n\tnop\n\t.endr");
    }
}
