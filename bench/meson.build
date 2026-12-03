# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

callgrind = cc.has_header('valgrind/callgrind.h')

xb = static_library(
    'xb',
    'xb.c',
    c_args: ['-D_GNU_SOURCE', '-DXB_CALLGRIND=@0@'.format(callgrind ? 1 : 0)],
)
xb_dep = declare_dependency(
    link_with: xb,
    include_directories: include_directories('.'),
)

bench_self = executable(
    'bench_self',
    'self.c',
    dependencies: xb_dep,
)
benchmark('self', bench_self, suite: 'bench')

# Valgrind cannot run a program built with a sanitizer.
if not callgrind
    no_callgrind = ['--no-callgrind', 'built without valgrind/callgrind.h']
elif get_option('b_sanitize') != 'none'
    no_callgrind = ['--no-callgrind', 'a sanitizer build']
else
    no_callgrind = []
endif
test(
    'xb_self_test',
    python,
    args: [
        files('self_test.py'),
        bench_self,
        files('callgrind.py'),
        no_callgrind,
    ],
    protocol: 'tap',
    suite: 'bench',
)
