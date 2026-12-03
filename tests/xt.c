/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2026, The xstd Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that
 * can be found in the LICENSE file.
 */

#include "xt.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

/* Weak, so that a program without entries links and bails out. */
[[gnu::weak]] extern const struct xt_test __start_xt_test[];
[[gnu::weak]] extern const struct xt_test __stop_xt_test[];

static constexpr size_t REASON_SIZE = 256;
static constexpr size_t DEATH_STDERR_SIZE = 16384;
static constexpr size_t DEATH_SPILL_SIZE = 512;
/* Exit status of a death-test child whose setup failed. */
static constexpr int DEATH_SETUP_FAILED = 127;

static struct test_state {
    bool failed;
    bool skipped;
    const char *skip_reason;
    const char *todo_reason;
} cur;

static struct death_state {
    bool in_child;
    pid_t pid;
    int fd;
    char err[DEATH_STDERR_SIZE];
} death;

static const char *base_name(const char *path)
{
    const char *slash;

    slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

static void put_signal(int sig)
{
    const char *abbrev;

    abbrev = sigabbrev_np(sig);
    if (abbrev) {
        printf("SIG%s", abbrev);
    } else {
        printf("signal %d", sig);
    }
}

/* TAP: '#' and '\' are escaped in a reason.  A newline would end the line. */
static void put_reason(const char *s)
{
    for (; *s; s++) {
        if (*s == '#' || *s == '\\') {
            fputc('\\', stdout);
        }
        fputc(*s == '\n' ? ' ' : *s, stdout);
    }
}

/* Print text as comment lines, so that it cannot be read as TAP. */
static void put_comment_lines(const char *text)
{
    const char *nl;

    while (*text) {
        nl = strchrnul(text, '\n');
        printf("#   %.*s\n", (int)(nl - text), text);
        text = *nl ? nl + 1 : nl;
    }
}

void xt__fail(const char *file, int line, const char *what)
{
    cur.failed = true;
    printf("# %s:%d: %s failed\n", base_name(file), line, what);
}

void xt__skip(const char *reason)
{
    cur.skipped = true;
    cur.skip_reason = reason;
}

void xt_todo(const char *reason)
{
    cur.todo_reason = reason;
}

void xt_bail_out(const char *reason)
{
    fputs("Bail out! ", stdout);
    for (; *reason; reason++) {
        fputc(*reason == '\n' ? ' ' : *reason, stdout);
    }
    fputc('\n', stdout);
    exit(EXIT_FAILURE);
}

/* Bail out after a failed call, with the error that errno names. */
[[noreturn]] static void bail_errno(const char *call)
{
    char reason[REASON_SIZE];

    if (snprintf(reason, sizeof(reason), "%s: %m", call) < 0) {
        xt_bail_out(call);
    }
    xt_bail_out(reason);
}

/* fd is the write end of the child's stderr pipe. */
static void death_child_init(int sig, int fd)
{
    sigset_t set;

    death.in_child = true;
    /*
     * A nondumpable process writes no core file and starts no core_pattern
     * handler.
     */
    if (sigemptyset(&set) == -1
        || sigaddset(&set, sig) == -1
        || prctl(PR_SET_DUMPABLE, 0, 0, 0, 0) == -1
        || dup2(STDERR_FILENO, STDOUT_FILENO) == -1
        || dup2(fd, STDERR_FILENO) == -1
        || signal(sig, SIG_DFL) == SIG_ERR
        || sigprocmask(SIG_UNBLOCK, &set, nullptr) == -1) {
        _exit(DEATH_SETUP_FAILED);
    }
}

bool xt__death_fork(int sig)
{
    int fds[2];

    /* The child must not write out a copy of the parent's buffers. */
    if (fflush(nullptr) == EOF) {
        bail_errno("fflush");
    }
    if (pipe2(fds, O_CLOEXEC) == -1) {
        bail_errno("pipe2");
    }
    death.pid = fork();
    switch (death.pid) {
        case -1:
            bail_errno("fork");
        case 0:
            death_child_init(sig, fds[1]);
            return true;
        default:
            if (close(fds[1]) == -1) {
                bail_errno("close");
            }
            death.fd = fds[0];
            return false;
    }
}

static void read_death_stderr(void)
{
    size_t len = 0;
    char spill[DEATH_SPILL_SIZE];
    bool full;
    ssize_t n;

    while (true) {
        full = len == sizeof(death.err) - 1;
        n = full ? read(death.fd, spill, sizeof(spill))
                 : read(death.fd, death.err + len, sizeof(death.err) - 1 - len);
        if (n == 0) {
            break;
        }
        if (n == -1) {
            if (errno == EINTR) {
                continue;
            }
            bail_errno("read");
        }
        if (!full) {
            len += (size_t)n;
        }
    }
    death.err[len] = '\0';
    if (close(death.fd) == -1) {
        bail_errno("close");
    }
}

bool xt__death_wait(const char *file, int line, const char *what, int sig)
{
    int status;

    read_death_stderr();
    while (waitpid(death.pid, &status, 0) == -1) {
        if (errno != EINTR) {
            bail_errno("waitpid");
        }
    }
    if (WIFSIGNALED(status) && WTERMSIG(status) == sig) {
        return true;
    }

    cur.failed = true;
    printf("# %s:%d: XT_ASSERT_DIES(", base_name(file), line);
    put_signal(sig);
    printf(", %s) failed: ", what);
    if (WIFSIGNALED(status)) {
        fputs("killed by ", stdout);
        put_signal(WTERMSIG(status));
        fputc('\n', stdout);
    } else {
        printf("exited with status %d\n", WEXITSTATUS(status));
    }
    put_comment_lines(death.err);
    return false;
}

const char *xt_death_stderr(void)
{
    return death.err;
}

static int by_position(const void *a, const void *b)
{
    const struct xt_test *x = *(const struct xt_test *const *)a;
    const struct xt_test *y = *(const struct xt_test *const *)b;
    int c;

    c = strcmp(x->file, y->file);
    return c ? c : (x->line > y->line) - (x->line < y->line);
}

/* errno is 0 when the failure was an earlier write. */
static int finish(int status)
{
    errno = 0;
    if (fflush(stdout) != EOF && !ferror(stdout)) {
        return status;
    }
    if (errno != 0) {
        fprintf(stderr, "%s: cannot write to standard output: %m\n",
            program_invocation_short_name);
    } else {
        fprintf(stderr, "%s: cannot write to standard output\n",
            program_invocation_short_name);
    }
    return EXIT_FAILURE;
}

int main(void)
{
    /* The bounds are separate objects, so count from their addresses. */
    size_t count = ((uintptr_t)__stop_xt_test - (uintptr_t)__start_xt_test)
        / sizeof(struct xt_test);
    const struct xt_test **entries;
    const struct xt_test *t;
    const char *why;
    size_t ntests = 0;
    int status = EXIT_SUCCESS;

    /* Each TAP line reaches the reader before a crash can lose it. */
    if (setvbuf(stdout, nullptr, _IOLBF, 0) != 0) {
        xt_bail_out("setvbuf failed");
    }
    fputs("TAP version 14\n", stdout);
    if (count == 0) {
        xt_bail_out("no tests registered");
    }
    entries = (const struct xt_test **)malloc(count * sizeof(*entries));
    if (!entries) {
        xt_bail_out("out of memory");
    }
    for (size_t i = 0; i < count; i++) {
        entries[i] = &__start_xt_test[i];
    }
    qsort((void *)entries, count, sizeof(*entries), by_position);

    for (size_t i = 0; i < count; i++) {
        why = entries[i]->require ? entries[i]->require() : nullptr;
        if (why) {
            fputs("1..0 # SKIP ", stdout);
            put_reason(why);
            fputc('\n', stdout);
            free((void *)entries);
            return finish(EXIT_SUCCESS);
        }
        if (entries[i]->run) {
            ntests++;
        }
    }

    printf("1..%zu\n", ntests);
    for (size_t i = 0, n = 0; i < count; i++) {
        t = entries[i];
        if (!t->run) {
            continue;
        }
        cur = (struct test_state){};
        t->run();
        /* A death-test child that returns from the test exits here. */
        if (death.in_child) {
            _exit(0);
        }
        printf("%s %zu - %s", cur.failed ? "not ok" : "ok", ++n, t->name);
        if (cur.todo_reason) {
            fputs(" # TODO ", stdout);
            put_reason(cur.todo_reason);
        } else if (cur.skipped && !cur.failed) {
            fputs(" # SKIP ", stdout);
            put_reason(cur.skip_reason);
        } else if (cur.failed) {
            status = EXIT_FAILURE;
        }
        fputc('\n', stdout);
    }
    free((void *)entries);
    return finish(status);
}
