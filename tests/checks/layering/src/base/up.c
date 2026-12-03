/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

/* A lower layer's source that includes and calls a higher layer. */
#include <xstd/base.h>
#include <xstd/str.h>

int xstd_base_thing(void);

int xstd_base_thing(void)
{
    return xstd_mem_thing();
}
