/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

/* A pointer type outside the table is a compile error. */
#include "fmt_check.h"

void pointer(int *ip);

void pointer(int *ip)
{
    PROBE_FMT("%p\n", ip);
}

/* The diagnostics each compiler must report, and no others. */
// gcc: fmt_check.h:121: error: '_Generic' selector of type 'int *' is not compatible with any association
// clang: 15: error: controlling expression type 'int *' not compatible with any generic association type
