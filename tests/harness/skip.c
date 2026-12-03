/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

#include "xt.h"

XT_TEST(skipped)
{
    XT_SKIP("needs a # and a \\");
}

XT_TEST(runs)
{
    XT_ASSERT(1);
}
