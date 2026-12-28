#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# web_test.sh: the checks of the web player. It builds the module of the player (web_parts.sh), and node runs
# web_player_test.mjs against it. The checks do not run on a machine with no node, or with no WebAssembly in its compiler
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../../../.." && pwd)"
CC="${CC:-clang}"
source "$TOP/includes/reddo/reddo2d/program_parts.sh"

reddo_target ""
web_parts_built || { echo "test exit 1"; exit 1; }
if [ ! -f "$WEB_PARTS/module.part" ] || ! command -v node > /dev/null 2>&1; then
    echo "  the web player has no checks on this machine: it needs WebAssembly in the compiler, and node"
    echo "test exit 0"
    exit 0
fi
( cd "$TOP" && node "${HERE#"$TOP/"}/web_player_test.mjs" "${WEB_PARTS#"$TOP/"}/module.part" . )
answer=$?
echo "test exit $answer"
exit "$answer"
