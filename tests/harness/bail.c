/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

#include "xt.h"

XT_TEST(first)
{
    XT_ASSERT(1);
}

XT_TEST(bails_out)
{
    xt_bail_out("cannot go on");
}

XT_TEST(never_runs)
{
    XT_ASSERT(0);
}
