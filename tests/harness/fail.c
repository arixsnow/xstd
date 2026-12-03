/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

#include "xt.h"

static int reached;

XT_TEST(fails)
{
    XT_ASSERT(1 + 1 == 3);
    reached = 1;
}

/* The failed assertion ended the previous test. */
XT_TEST(after_failure)
{
    XT_ASSERT(reached == 0);
}
