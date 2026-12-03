/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

/* A real call, so nm must find the checker in this object. */
#include "fmt_check.h"

void called(void);

void called(void)
{
    xstd__fmt_check("%d\n", 1);
}
