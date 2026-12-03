/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

#include "xt.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

XT_TEST(aborts)
{
    XT_ASSERT_DIES(SIGABRT, fputs("report\n", stderr); abort());
    XT_ASSERT(strcmp(xt_death_stderr(), "report\n") == 0);
}

/* The child's stdout must not reach the TAP stream. */
XT_TEST(stdout_kept_out)
{
    XT_ASSERT_DIES(SIGABRT, puts("not TAP"); abort());
    XT_ASSERT(xt_death_stderr()[0] == '\0');
}

/* More than a pipe holds.  The child never blocks, and the rest is cut. */
XT_TEST(long_stderr)
{
    XT_ASSERT_DIES(
        SIGABRT, for (int i = 0; i < 4096; i++) {
            fputs("0123456789abcdef0123456789abcdef\n", stderr);
        } abort());
    XT_ASSERT(strlen(xt_death_stderr()) == 16383);
}

XT_TEST(exits)
{
    xt_todo("negative control");
    XT_ASSERT_DIES(SIGABRT, fputs("line 1\nline 2\n", stderr));
}

XT_TEST(wrong_signal)
{
    xt_todo("negative control");
    XT_ASSERT_DIES(SIGABRT, if (raise(SIGTERM) != 0) { _exit(2); });
}

/* A failed assertion in the child ends the child, not the death test. */
XT_TEST(returns)
{
    xt_todo("negative control");
    XT_ASSERT_DIES(SIGABRT, XT_ASSERT(0));
}
