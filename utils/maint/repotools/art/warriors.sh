#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# Write each macro and each picture of the warriors into a folder: warriors.sh [folder] [name...]. The folder is
# examples/art/warriors where the caller names none, and the names are all of them.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../.." && pwd)"
cd "$TOP"
OUT="${1:-examples/art/warriors}"
shift || true
[ $# -gt 0 ] || set -- duelist legionary viking paladin void_knight longbowman crossbowman shortbowman bolaman jaguar
TOOL=utils/maint/repotools/art
mkdir -p "$OUT"
RPX="$(ls build/cli/*/rpx build/cli/*/rpx.exe 2>/dev/null | head -1)"

for name in "$@"; do
    jobs=()
    if [ "$name" = duelist ]; then
        python -B "$TOOL/duelist_sheet.py" "$OUT/${name}_character.macro"
    else
        python -B "$TOOL/warrior_sheets.py" "$name" "$OUT/${name}_character.macro"
    fi
    "$RPX" --macro "$OUT/${name}_character.macro" --run save-copy-as "$OUT/${name}_character.png" 2 & jobs+=($!)
    python -B "$TOOL/${name}_animation.py" "$OUT/$name.macro"
    # the knight is large. His pictures have their own size, and each of his moves has a sheet of its own
    scale=2 ground=cdc7c0
    if [ "$name" = void_knight ]; then
        scale=1 ground=8f8c94
    else
        python -B "$TOOL/art_files.py" "$OUT/$name.macro" "$OUT/${name}_sheet.png" 8 & jobs+=($!)
    fi
    while read -r _ move from to; do
        python -B "$TOOL/art_files.py" "$OUT/$name.macro" "$OUT/${name}_$move.gif" "$scale" "$ground" "$from" "$to" < /dev/null & jobs+=($!)
        if [ "$name" = void_knight ]; then
            python -B "$TOOL/art_files.py" "$OUT/$name.macro" "$OUT/${name}_${move}_sheet.png" 6 "$from" "$to" < /dev/null & jobs+=($!)
        fi
    done < <(grep '^new-tag' "$OUT/$name.macro" | tr -d '\r')
    for job in "${jobs[@]}"; do wait "$job"; done
done
