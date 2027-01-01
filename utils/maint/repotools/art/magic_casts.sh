#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# Write the macro, the GIF and the sheets of each fighter with magic: magic_casts.sh [folder] [name...]. The wizards are in
# magic_casts.py, the warriors in magic_warriors.py, and the knight of the void in magic_knight.py. The folder is examples/art/magic_casts where the caller names none, and the names
# are all of them.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../.." && pwd)"
cd "$TOP"
OUT="${1:-examples/art/magic_casts}"
shift || true
WARRIORS="duelist legionary viking paladin longbowman crossbowman shortbowman bolaman jaguar"
# shellcheck disable=SC2086
[ $# -gt 0 ] || set -- archmage pyromancer druid frost necromancer sand_vizier stormcaller cosmic_seer hedge_wizard hemomancer $WARRIORS void_knight
TOOL=utils/maint/repotools/art
mkdir -p "$OUT"

one() {
    if [ "$1" = void_knight ]; then
        # he is large, and his picture has its own size and a light ground
        python -B "$TOOL/magic_knight.py" "$OUT/$1.macro"
        python -B "$TOOL/art_files.py" "$OUT/$1.macro" "$OUT/$1.gif" 1 8f8c94 < /dev/null & gif=$!
        python -B "$TOOL/art_files.py" "$OUT/$1.macro" "$OUT/$1_sheet.png" 6 < /dev/null
        wait "$gif"
        python -B "$TOOL/art_files.py" parts "$OUT/$1.macro" "$OUT/$1" 6 < /dev/null
        return
    fi
    local from=magic_casts.py
    case " $WARRIORS " in *" $1 "*) from=magic_warriors.py ;; esac
    python -B "$TOOL/$from" "$1" "$OUT/$1.macro"
    python -B "$TOOL/art_files.py" "$OUT/$1.macro" "$OUT/$1.gif" 2 2a2d36 < /dev/null
    python -B "$TOOL/art_files.py" "$OUT/$1.macro" "$OUT/$1_sheet.png" 9 < /dev/null
    python -B "$TOOL/art_files.py" parts "$OUT/$1.macro" "$OUT/$1" 9 < /dev/null
}

bad=0
while [ $# -gt 0 ]; do
    jobs=()
    for name in "${@:1:3}"; do one "$name" & jobs+=($!); done
    for job in "${jobs[@]}"; do wait "$job" || bad=1; done
    shift $(($# < 3 ? $# : 3))
done
exit "$bad"
