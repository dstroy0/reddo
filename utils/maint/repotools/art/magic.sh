#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# Write each macro and each picture of the effects of magic.py: magic.sh [folder] [name...]. The kinds go into the folder, which is
# examples/art/magic where the caller names none. Their elements go into the folder beside it, whose name ends in _elements.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../.." && pwd)"
cd "$TOP"
OUT="${1:-examples/art/magic}"
shift || true
TOOL=utils/maint/repotools/art
KINDS="meteor stone_spikes spirit_blades tidal_wave ice_wall arcane_ward grave_hands void_chains storm_cloud time_stop tornado curse summoning healing_lotus dragon_breath rune_trap blink"
# shellcheck disable=SC2046,SC2086
[ $# -gt 0 ] || set -- $KINDS $(python -B -c "import sys; sys.path.insert(0, '$TOOL'); import magic_elements; print(*magic_elements.ELEMENTS)" | tr -d '\r')
mkdir -p "$OUT" "${OUT}_elements"

one() {
    local to="${OUT}_elements" scale=2
    case " $KINDS " in *" $1 "*) to="$OUT" scale=3 ;; esac
    python -B "$TOOL/magic.py" "$1" "$to/$1.macro"
    python -B "$TOOL/art_files.py" "$to/$1.macro" "$to/$1.gif" "$scale" 14121f < /dev/null
    python -B "$TOOL/art_files.py" "$to/$1.macro" "$to/$1_sheet.png" 9 < /dev/null
}

bad=0
while [ $# -gt 0 ]; do
    jobs=()
    for name in "${@:1:5}"; do one "$name" & jobs+=($!); done
    for job in "${jobs[@]}"; do wait "$job" || bad=1; done
    shift $(($# < 5 ? $# : 5))
done
exit "$bad"
