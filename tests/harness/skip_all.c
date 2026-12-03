/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

#include "xt.h"

XT_REQUIRE(feature)
{
    return "no such feature";
}

XT_TEST(never_runs)
{
    xt_bail_out("a test ran");
}
