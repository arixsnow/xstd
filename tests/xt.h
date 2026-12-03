/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

#ifndef XT_H
#define XT_H

/*
 * Test harness.  XT_TEST defines a test.  xt.c supplies main(), which runs the
 * tests in source order and writes TAP version 14 to stdout.  The exit status
 * is 1 if a test failed or the run bailed out, 0 otherwise.
 */

#include <unistd.h>

struct xt_test {
    const char *name;
    const char *file;
    int line;
    void (*run)(void);
    const char *(*require)(void);
};

/*
 * Entries live in section xt_test, between the linker's __start_xt_test and
 * __stop_xt_test.  alignas keeps them packed, and retain keeps them under
 * --gc-sections.  Sanitizers add no redzones to a section named like a C
 * identifier.
 */
#define XT__ENTRY(id, ...)                                                     \
    [[gnu::section("xt_test"), gnu::used,                                      \
        gnu::retain]] alignas(sizeof(void *)) static const struct xt_test id = \
        {.file = __FILE__, .line = __LINE__, __VA_ARGS__}

#define XT_TEST(fn)                                               \
    static void xt__test_##fn(void);                              \
    XT__ENTRY(xt__entry_##fn, .name = #fn, .run = xt__test_##fn); \
    static void xt__test_##fn(void)

/*
 * Program-wide precondition.  The body returns nullptr, or the reason the tests
 * cannot run.  The program then skips them all with "1..0 # SKIP <reason>".
 */
#define XT_REQUIRE(fn)                                                   \
    static const char *xt__require_##fn(void);                           \
    XT__ENTRY(xt__entry_##fn, .name = #fn, .require = xt__require_##fn); \
    static const char *xt__require_##fn(void)

/* The macros below end the test by returning from the enclosing function. */

/* Fail and end the test unless expr is true. */
#define XT_ASSERT(expr)                                           \
    do {                                                          \
        if (!(expr)) {                                            \
            xt__fail(__FILE__, __LINE__, "XT_ASSERT(" #expr ")"); \
            return;                                               \
        }                                                         \
    } while (0)

/* End the test as skipped. */
#define XT_SKIP(reason)   \
    do {                  \
        xt__skip(reason); \
        return;           \
    } while (0)

/*
 * Run the statements in a forked child, and fail and end the test unless the
 * child is killed by signal sig.  The child dumps no core.  Its stderr is
 * kept for xt_death_stderr(), and its stdout goes to the parent's stderr.
 */
#define XT_ASSERT_DIES(sig, ...)                                      \
    do {                                                              \
        if (xt__death_fork(sig)) {                                    \
            __VA_ARGS__;                                              \
            _exit(0);                                                 \
        }                                                             \
        if (!xt__death_wait(__FILE__, __LINE__, #__VA_ARGS__, sig)) { \
            return;                                                   \
        }                                                             \
    } while (0)

/* Expect the running test to fail.  A failure is reported as TODO. */
void xt_todo(const char *reason);

/* Stderr of the last XT_ASSERT_DIES child, null-terminated. */
const char *xt_death_stderr(void);

/* Report "Bail out!" and exit, when the remaining tests cannot run. */
[[noreturn]] void xt_bail_out(const char *reason);

void xt__fail(const char *file, int line, const char *what);
void xt__skip(const char *reason);
bool xt__death_fork(int sig);
bool xt__death_wait(const char *file, int line, const char *what, int sig);

#endif /* XT_H */
