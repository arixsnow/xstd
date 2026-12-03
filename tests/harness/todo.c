/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

#include "xt.h"

XT_TEST(expected_failure)
{
    xt_todo("known bug #12");
    XT_ASSERT(0);
}

XT_TEST(unexpected_pass)
{
    xt_todo("fixed");
    XT_ASSERT(1);
}
