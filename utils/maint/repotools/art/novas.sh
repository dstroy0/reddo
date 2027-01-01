#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# Write each macro and each picture of the novas into a folder: novas.sh [folder] [name...]. The folder is examples/art/magic
# where the caller names none, and the names are all of them.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../.." && pwd)"
cd "$TOP"
OUT="${1:-examples/art/magic}"
shift || true
[ $# -gt 0 ] || set -- holy frost fire lightning blood death void arcane nature sand oil poison plague bone
TOOL=utils/maint/repotools/art
mkdir -p "$OUT"

one() {
    local name="$OUT/$1_nova"
    python -B "$TOOL/nova.py" "$1" "$name.macro"
    python -B "$TOOL/art_files.py" "$name.macro" "$name.gif" 3 14121f < /dev/null
    python -B "$TOOL/art_files.py" "$name.macro" "${name}_sheet.png" 9 < /dev/null
}

bad=0
while [ $# -gt 0 ]; do
    jobs=()
    for name in "${@:1:5}"; do one "$name" & jobs+=($!); done
    for job in "${jobs[@]}"; do wait "$job" || bad=1; done
    shift $(($# < 5 ? $# : 5))
done
exit "$bad"
