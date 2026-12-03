# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

xt = static_library(
    'xt',
    'xt.c',
    c_args: ['-D_GNU_SOURCE'],
)
xt_dep = declare_dependency(
    link_with: xt,
    include_directories: include_directories('.'),
)

python = find_program('python3')

subdir('harness')

test(
    'compile_fail',
    python,
    args: [
        files('compile_fail/run.py'),
        cc.get_id(),
        meson.project_source_root() / 'include',
        files('compile_fail/self_test.c'),
        '--',
        cc.cmd_array(),
    ],
    protocol: 'tap',
    suite: 'compile_fail',
)

subdir('probe')
subdir('checks')
