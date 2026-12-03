# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

xstd_sources = files(
    'base/base.c',
    'fmt/fmt.c',
    'hash/hash.c',
    'mem/mem.c',
    'str/str.c',
)

# One SONAME per 0.x minor release: libxstd.so.0.<minor>.
version_parts = meson.project_version().split('.')
xstd_soversion = version_parts[0] + '.' + version_parts[1]

# Meson has no keyword for a version script.
export_list = meson.current_source_dir() / 'libxstd.sym'

libxstd = library(
    'xstd',
    xstd_sources,
    include_directories: xstd_include,
    c_args: [
        '-D_GNU_SOURCE',
        '-fno-semantic-interposition',
        # Cancellation unwinds through xstd.
        '-fexceptions',
    ],
    gnu_symbol_visibility: 'hidden',
    link_args: [
        '-Wl,--version-script,' + export_list,
        '-Wl,-z,now',
        '-Wl,-z,nodelete',
    ],
    link_depends: 'libxstd.sym',
    version: meson.project_version(),
    soversion: xstd_soversion,
    install: true,
)
