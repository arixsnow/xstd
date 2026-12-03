/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

#include "xt.h"

XT_REQUIRE(nothing)
{
    return nullptr;
}

XT_TEST(one_assert)
{
    XT_ASSERT(1);
}

XT_TEST(two_asserts)
{
    int x = 2;

    XT_ASSERT(x > 1);
    XT_ASSERT(x < 3);
}
