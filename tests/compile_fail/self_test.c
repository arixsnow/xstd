/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

/* The runner's own case. */
_Static_assert(0, "compile-fail self-test");

/* The first diagnostic each compiler must report. */
// gcc: 9: error: static assertion failed: "compile-fail self-test"
// clang: 9: error: static assertion failed: compile-fail self-test
