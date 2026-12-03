/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

#ifndef XSTD_UNUSED_H
#define XSTD_UNUSED_H

/* An unused parameter: -Wextra warns. */
static inline int unused_parameter(int x)
{
    return 0;
}

#endif /* XSTD_UNUSED_H */
