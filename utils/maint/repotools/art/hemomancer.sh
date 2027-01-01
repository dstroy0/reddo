#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# Write each macro and each picture of the hemomancer into a folder: hemomancer.sh [folder]. The folder is examples/art
# where the caller names none. The group pictures are not in it (group_picture.py).
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../.." && pwd)"
cd "$TOP"
OUT="${1:-examples/art}"
TOOL=utils/maint/repotools/art
mkdir -p "$OUT"/{wizards,staffs,wizards_with_staffs,character_sheets,wizard_animations,familiars,magic,beams} build/art
RPX="$(ls build/cli/*/rpx build/cli/*/rpx.exe 2>/dev/null | head -1)"

files() { python -B "$TOOL/art_files.py" "$@"; }

portrait() {
    python -B "$TOOL/hemomancer_portrait.py" "$OUT/wizards/10_hemomancer.macro"
    "$RPX" --macro "$OUT/wizards/10_hemomancer.macro" --run save-copy-as "$OUT/wizards/10_hemomancer.png" 4
}

staffs() {
    python -B "$TOOL/hemomancer_staff.py" staff "$OUT/staffs/10_vessel.macro"
    files "$OUT/staffs/10_vessel.macro" "$OUT/staffs/10_vessel.gif" 4 221d33
    python -B "$TOOL/hemomancer_staff.py" wizard "$OUT/wizards_with_staffs/10_hemomancer.macro"
    files "$OUT/wizards_with_staffs/10_hemomancer.macro" "$OUT/wizards_with_staffs/10_hemomancer.gif" 4 221d33
}

page() {
    python -B "$TOOL/hemomancer_sheet.py" "$OUT/character_sheets/10_hemomancer_sheet.macro"
    "$RPX" --macro "$OUT/character_sheets/10_hemomancer_sheet.macro" \
        --run save-copy-as "$OUT/character_sheets/10_hemomancer_sheet.png" 2
}

motion() {
    local name="$OUT/wizard_animations/10_hemomancer" jobs=()
    python -B "$TOOL/hemomancer_animation.py" "$name.macro"
    files "$name.macro" "${name}_idle.gif" 3 2a2d36 1 12 & jobs+=($!)
    files "$name.macro" "${name}_cast.gif" 3 2a2d36 13 32 & jobs+=($!)
    files "$name.macro" "${name}_walk.gif" 3 2a2d36 33 44 & jobs+=($!)
    files "$name.macro" "${name}_sheet.png" 11 & jobs+=($!)
    for job in "${jobs[@]}"; do wait "$job"; done
}

effect() {  # the name with its folder, the scale, the background, the columns, then the script with its words
    local name="$OUT/$1" scale="$2" color="$3" columns="$4"
    shift 4
    python -B "$TOOL/$1" "${@:2}" "$name.macro"
    files "$name.macro" "$name.gif" "$scale" "$color"
    files "$name.macro" "${name}_sheet.png" "$columns"
}

all=()
portrait & all+=($!)
staffs & all+=($!)
page & all+=($!)
motion & all+=($!)
effect familiars/hemomancer_bat 3 3a3e50 12 hemomancer_bat.py bat & all+=($!)
effect familiars/hemomancer_bat_shot 4 3a3e50 6 hemomancer_bat.py shot & all+=($!)
effect magic/blood_burst 4 14121f 6 blood_burst.py & all+=($!)
effect beams/blood_drain 4 14121f 4 blood_drain.py & all+=($!)
bad=0
for job in "${all[@]}"; do wait "$job" || bad=1; done
exit "$bad"
