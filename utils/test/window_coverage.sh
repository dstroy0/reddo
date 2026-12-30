#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# window_coverage.sh: the lines of window that reddo runs, `window_coverage.sh REPORT`, for the scan of window. The report
# is in the format of SonarQube, with each path from the top of window. It is for Linux alone.
#
# The script builds reddo with the counters of gcov, and the build takes the place of the one in build/cli. The window
# test then drives it on X and on Wayland. A fault of the test leaves the report whole, as the workflow of reddo stops
# for it.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../.." && pwd)"
REPORT="$(realpath -m "${1:?the path of the report}")"
OUT="$TOP/build/window_coverage"

mkdir -p "$OUT" "$(dirname "$REPORT")"
# a program of Linux has no C library, and linux_gcov.c writes its counts. That file itself has no counter
clang "--target=$(uname -m)-unknown-linux-gnu" -std=c11 -O1 -g -mno-outline-atomics -c -I "$TOP/deps/export/includes" \
    -I "$TOP/deps/embedded_types/include" "$TOP/deps/export/utils/test/support/linux_gcov.c" -o "$OUT/linux_gcov.o" || exit 1
find "$TOP/build/cli" -name "*.gcda" -delete 2>/dev/null
CC="$HERE/window_coverage_cc.sh" WINDOW_COUNTERS="$OUT/linux_gcov.o" bash "$TOP/ui/reddo/build.sh" || exit 1
cd "$TOP" || exit 1
python3 utils/test/harness.py window test --closes
python3 utils/test/harness.py window test --closes --wayland
# gcovr writes each path from its root, and the root is thus window
python3 -m gcovr --root deps/window --gcov-executable "llvm-cov gcov" --filter "deps/window/includes/" \
    --gcov-suspicious-hits-threshold=0 --merge-mode-functions=merge-use-line-min -j "$(nproc)" \
    --sonarqube "$REPORT" --print-summary build/cli
