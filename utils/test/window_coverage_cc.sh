#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# window_coverage_cc.sh: the compiler of window_coverage.sh, which build.sh runs in the place of clang. A compile gets the
# counters of gcov. A link gets the object at WINDOW_COUNTERS, which writes the counts. The web player is a program of
# WebAssembly, and it takes neither.
if [[ " $* " == *wasm* ]]; then
    exec clang "$@"
fi
for word in "$@"; do
    if [[ "$word" == -c ]]; then
        exec clang "$@" -O1 -fno-lto --coverage -fprofile-update=atomic
    fi
done
exec clang "$@" "$WINDOW_COUNTERS"
