# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026, The xstd Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that
# can be found in the LICENSE file.

# Shorthands for the Meson and Ninja commands.  BUILD and CC select the build
# directory and the compiler:
#
#   make BUILD=build-clang CC=clang

BUILD ?= build
TIDY_BUILD ?= $(BUILD)-clang
MESON ?= meson
PODMAN ?= podman
ARCH ?=
IMAGE ?=
SETUP_ARGS ?=
TEST_ARGS ?=
JOB ?= all
CHECK_TOOLS = CC="$(CC)" MESON="$(MESON)" PODMAN="$(PODMAN)" tools/check_tools.sh
CI = PODMAN="$(PODMAN)" ARCH="$(ARCH)" IMAGE="$(IMAGE)" tools/ci/run.sh
C_FILES = src/*/*.c include/xstd/*.h tests/*.[ch] tests/harness/*.c \
	tests/probe/*.[ch] bench/*.[ch]
SH_FILES = tools/*.sh tools/ci/*.sh bench/*.sh

.PHONY: all build test bench install check check-style tidy format check-tools \
	ci clean distclean image image-clean shell help

all: build

$(BUILD)/build.ninja:
	$(CHECK_TOOLS) build
	CC="$(CC)" $(MESON) setup $(BUILD) $(SETUP_ARGS)

build: $(BUILD)/build.ninja
	$(MESON) compile -C $(BUILD)

test: $(BUILD)/build.ninja
	$(CHECK_TOOLS) test
	$(MESON) test -C $(BUILD) --print-errorlogs $(TEST_ARGS)

bench: $(BUILD)/build.ninja
	$(MESON) test -C $(BUILD) --benchmark --verbose

install: build
	$(MESON) install -C $(BUILD)

check:
	$(CHECK_TOOLS) lint
	tools/check/docs_lint.py
	mandoc -Tlint man/*.7
	groff -ww -z -man man/*.7

check-style:
	$(CHECK_TOOLS) format lint
	clang-format --dry-run --Werror $(C_FILES)
	$(MESON) format --check-only meson.options
	$(MESON) format -r --check-only
	shellcheck -s sh $(SH_FILES)

# clang-tidy reads the compile commands of a Clang build.
tidy:
	$(CHECK_TOOLS) tidy
	if [ ! -f $(TIDY_BUILD)/build.ninja ]; then \
		CC=clang $(MESON) setup $(TIDY_BUILD) $(SETUP_ARGS); \
	fi
	clang-tidy --quiet -p $(TIDY_BUILD) src/*/*.c tests/xt.c tests/harness/*.c \
		bench/*.c

format:
	$(CHECK_TOOLS) format
	clang-format -i $(C_FILES)
	$(MESON) format -i meson.options
	$(MESON) format -r -i

check-tools:
	$(CHECK_TOOLS) all

# JOB: all, style, test gcc, test clang, sanitize, or bench.  ARCH: x86_64 or
# aarch64, the image's architecture.
ci:
	$(CI) $(JOB)

clean:
	if [ -f $(BUILD)/build.ninja ]; then $(MESON) compile -C $(BUILD) --clean; fi

# Only directories that Meson set up are removed.
distclean:
	for d in */; do \
		if [ -d "$$d/meson-private" ]; then rm -rf "$$d"; fi; \
	done
	if [ -L compile_commands.json ]; then rm compile_commands.json; fi
	find . -name __pycache__ -type d -prune -exec rm -rf {} +

image:
	$(CHECK_TOOLS) image
	$(CI) image

image-clean:
	$(CI) image-clean

shell:
	$(CHECK_TOOLS) image
	$(CI) shell

help:
	@echo 'build        set up $(BUILD) if needed, after checking the tools, then compile'
	@echo 'test         run the tests'
	@echo 'bench        run the benchmarks'
	@echo 'install      install the build'
	@echo 'check        check the docs and the manual pages'
	@echo 'check-style  check the formatting of the C, Meson, and shell files'
	@echo 'tidy         run clang-tidy on a Clang build in $(TIDY_BUILD)'
	@echo 'format       format the C sources and the Meson files'
	@echo 'check-tools  check every tool and its version'
	@echo 'ci           run the CI job JOB (default all) in the CI image'
	@echo 'clean        remove the build outputs of $(BUILD)'
	@echo 'distclean    remove every build directory and the generated files'
	@echo 'image        build the CI image for ARCH (default: the host architecture)'
	@echo 'image-clean  remove the CI image'
	@echo 'shell        open a shell in the CI image'
