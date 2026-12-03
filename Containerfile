# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

# CI's build environment.  To reproduce a CI run (make image, make shell):
#
#   podman build -t xstd-dev .
#   podman run --rm -it --userns=keep-id -v "$PWD":/src:z -w /src xstd-dev
FROM registry.fedoraproject.org/fedora:45

RUN dnf install -y --setopt=install_weak_deps=False \
        gcc libasan libubsan \
        clang compiler-rt clang-tools-extra \
        meson ninja-build pkgconf-pkg-config python3 \
        binutils make valgrind valgrind-devel mandoc groff-base \
        redhat-rpm-config ShellCheck \
    && dnf clean all
