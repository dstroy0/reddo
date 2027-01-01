#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# Write each macro and each picture of the duelist into a folder: duelist.sh [folder]. The folder is examples/art/warriors
# where the caller names none.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../.." && pwd)"
cd "$TOP"
OUT="${1:-examples/art/warriors}"
TOOL=utils/maint/repotools/art
mkdir -p "$OUT"
RPX="$(ls build/cli/*/rpx build/cli/*/rpx.exe 2>/dev/null | head -1)"

python -B "$TOOL/duelist_sheet.py" "$OUT/duelist_character.macro"
python -B "$TOOL/duelist_animation.py" "$OUT/duelist.macro"
jobs=()
"$RPX" --macro "$OUT/duelist_character.macro" --run save-copy-as "$OUT/duelist_character.png" 2 & jobs+=($!)
python -B "$TOOL/art_files.py" "$OUT/duelist.macro" "$OUT/duelist_sheet.png" 8 & jobs+=($!)
while read -r _ name from to; do
    python -B "$TOOL/art_files.py" "$OUT/duelist.macro" "$OUT/duelist_$name.gif" 2 cdc7c0 "$from" "$to" < /dev/null & jobs+=($!)
done < <(grep '^new-tag' "$OUT/duelist.macro")
for job in "${jobs[@]}"; do wait "$job"; done
