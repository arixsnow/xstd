#!/bin/sh
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

# Build CI's image and run CI's jobs in it.
#
# Usage: run.sh image|image-clean|shell
#        run.sh style|sanitize|bench|all
#        run.sh test [gcc|clang]
#        run.sh perf BASE-DIR
#
# ARCH (x86_64 or aarch64) selects the image's architecture, by default the
# host's.  Another architecture runs under emulation, which run.sh checks
# first, and only the test jobs run.  perf prints a Markdown table of the
# instructions per call in BASE-DIR's tree and in this one.  Trees are mounted
# read-only.  CI_IMAGE_LOADED: use the image loaded from CI's cache.  Exit
# status: 1 if a job or podman failed, 2 on a usage or setup error.

set -u

PODMAN=${PODMAN:-podman}
ARCH=${ARCH:-}
IMAGE=${IMAGE:-localhost/xstd-dev${ARCH:+-$ARCH}}
BUILD_LIMIT=1800
HERE=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
TOP=$(CDPATH='' cd -- "$HERE/../.." && pwd)
BASE=$(awk '$1 == "FROM" { print $2; exit }' "$TOP/Containerfile")
PLATFORM=
EMULATED=
STATUS=0

usage()
{
    echo "usage: $0 image|image-clean|shell" >&2
    echo "       $0 style|sanitize|bench|all" >&2
    echo "       $0 test [gcc|clang]" >&2
    echo "       $0 perf BASE-DIR" >&2
    exit 2
}

if [ "$(uname -s)" != Linux ]; then
    echo "run.sh: xstd builds on Linux only" >&2
    exit 2
fi
if ! command -v "$PODMAN" >/dev/null 2>&1; then
    echo "run.sh: $PODMAN is required" >&2
    exit 2
fi

case $ARCH in
    '') ;;
    x86_64)
        PLATFORM=linux/amd64 PACKAGE=qemu-user-static-x86 ;;
    aarch64)
        PLATFORM=linux/arm64 PACKAGE=qemu-user-static-aarch64 ;;
    *)
        echo "run.sh: ARCH is x86_64 or aarch64, not $ARCH" >&2
        exit 2 ;;
esac
if [ -n "$ARCH" ] && [ "$ARCH" != "$(uname -m)" ]; then
    EMULATED=1
fi

# Under emulation, check that a container can run ARCH's programs.
emulation()
{
    [ -n "$EMULATED" ] || return 0
    probe=$IMAGE
    "$PODMAN" image exists "$IMAGE" || probe=$BASE
    machine=$("$PODMAN" run --rm --platform "$PLATFORM" "$probe" uname -m)
    rc=$?
    if [ "$rc" -eq 125 ]; then
        echo "run.sh: cannot run a container from $probe" >&2
        exit 1
    elif [ "$rc" -ne 0 ]; then
        echo "run.sh: containers here cannot run $ARCH programs" >&2
        echo "run.sh: that needs a static qemu-user registered with" \
            "binfmt_misc's F flag (on Fedora, $PACKAGE)" >&2
        exit 2
    elif [ "$machine" != "$ARCH" ]; then
        echo "run.sh: $probe runs $machine programs, not $ARCH" >&2
        exit 2
    fi
}

image()
{
    if ! timeout --foreground -k 30 "$BUILD_LIMIT" \
            "$PODMAN" build -q --pull=newer \
            ${PLATFORM:+--platform} ${PLATFORM:+"$PLATFORM"} -t "$IMAGE" \
            -f "$TOP/Containerfile" "$TOP" >/dev/null; then
        echo "run.sh: cannot build the image" >&2
        exit 1
    fi
}

need_image()
{
    emulation
    if [ -z "${CI_IMAGE_LOADED:-}" ] || ! "$PODMAN" image exists "$IMAGE"; then
        image
    fi
}

native_only()
{
    if [ -n "$EMULATED" ]; then
        echo "run.sh: only test runs under emulation, not $1 (ARCH=$ARCH)" >&2
        exit 2
    fi
}

# Seconds a job may run.
job_limit()
{
    case $1 in
        style) echo 1200 ;;
        bench) echo 1800 ;;
        *) echo 2400 ;;
    esac
}

# job MOUNT JOB [ARG...]: MOUNT is a second tree, HOST:CONTAINER, or empty.
job()
{
    mount=$1
    shift
    echo "=== $*${ARCH:+ ($ARCH)}" >&2
    limit=$(job_limit "$1")
    unconfined=
    if [ "$1" = sanitize ]; then
        # LeakSanitizer needs ptrace, which the default seccomp profile refuses.
        unconfined=1
    fi
    start=$(date +%s)
    "$PODMAN" run --rm --timeout "$limit" --security-opt label=disable \
        ${PLATFORM:+--platform} ${PLATFORM:+"$PLATFORM"} \
        ${EMULATED:+-e} ${EMULATED:+CI_EMULATED=1} \
        ${unconfined:+--security-opt=seccomp=unconfined} \
        -v "$TOP:/src:ro" ${mount:+-v} ${mount:+"$mount:ro"} \
        "$IMAGE" sh /src/tools/ci/inside.sh "$@"
    rc=$?
    # podman's status does not tell a time-out from its own errors.
    if [ "$rc" -ne 0 ] && [ $(($(date +%s) - start)) -ge "$limit" ]; then
        echo "run.sh: $* ran past its limit of $limit seconds" >&2
    elif [ "$rc" -ne 0 ]; then
        echo "run.sh: $* failed with status $rc" >&2
    fi
    if [ "$rc" -ne 0 ]; then
        STATUS=1
    fi
}

case ${1:-} in
    image)
        [ $# -eq 1 ] || usage
        emulation
        image ;;
    image-clean)
        [ $# -eq 1 ] || usage
        "$PODMAN" rmi "$IMAGE" || STATUS=1 ;;
    shell)
        [ $# -eq 1 ] || usage
        if ! "$PODMAN" image exists "$IMAGE"; then
            echo "run.sh: no image $IMAGE (make image builds it)" >&2
            exit 1
        fi
        emulation
        exec "$PODMAN" run --rm -it --userns=keep-id \
            ${PLATFORM:+--platform} ${PLATFORM:+"$PLATFORM"} \
            -v "$TOP:/src:z" -w /src "$IMAGE" ;;
    style | sanitize | bench)
        [ $# -eq 1 ] || usage
        native_only "$1"
        need_image
        job "" "$1" ;;
    test)
        cc=${2:-gcc}
        case $cc in
            gcc | clang) ;;
            *) usage ;;
        esac
        need_image
        job "" test "$cc" ;;
    perf)
        if [ $# -ne 2 ] || [ ! -d "$2" ]; then
            usage
        fi
        native_only perf
        base=$(CDPATH='' cd -- "$2" && pwd)
        need_image
        job "$base:/base" perf ;;
    all)
        [ $# -eq 1 ] || usage
        need_image
        if [ -z "$EMULATED" ]; then
            job "" style
        fi
        job "" test gcc
        job "" test clang
        if [ -z "$EMULATED" ]; then
            job "" sanitize
            job "" bench
        fi ;;
    *) usage ;;
esac

exit "$STATUS"
