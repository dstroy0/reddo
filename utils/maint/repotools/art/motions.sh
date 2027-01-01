#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# Write the library of motions, the characters that take its motions, and the GIFs of both: motions.sh [folder]. The folder is
# examples/art/motions where the caller names none. This needs reddo (ui/reddo/build.sh) and ffmpeg.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../.." && pwd)"
cd "$TOP"
OUT="${1:-examples/art/motions}"
RIG=utils/maint/repotools/art/motion_rig.py
REDDO="$(ls "$TOP"/build/cli/*/reddo "$TOP"/build/cli/*/reddo.exe 2>/dev/null | head -1)"
[ -n "$REDDO" ] || { echo "reddo is not there: run ui/reddo/build.sh"; exit 1; }
mkdir -p "$OUT/fire_aura"
TRAVEL="hop pushed thrown rolled dashed walked floats circles"

# the images of the aura, from the sheets with 9 frames in a row
for side in behind front; do
    ffmpeg -nostdin -v error -y -i "examples/art/magic_auras/fire_aura_$side.png" -vf "untile=9x3,format=rgba" -frames:v 24 "$OUT/fire_aura/fire_aura_${side}_%02d.png"
done
# one picture of the duelist, with the middle of his body in its middle
ffmpeg -nostdin -v error -y -i examples/art/warriors/duelist_sheet.png -vf "crop=300:214:100:86,pad=400:214:0:0:color=black@0" -frames:v 1 "$OUT/duelist.png"

cd "$OUT"
python -B "$TOP/$RIG" library stick.skeleton
python -B "$TOP/$RIG" mixes stick.skeleton stick_mixes.skeleton

# a person with clothes takes each motion, and the aura
python -B "$TOP/$RIG" person person.skeleton
"$REDDO" import stick.skeleton --merge person.skeleton
python -B "$TOP/$RIG" effect person.skeleton person_aura.skeleton fire_aura fire_aura 24 1.68
python -B "$TOP/$RIG" mixes person_aura.skeleton person_mixes.skeleton
rm person_aura.skeleton

# one picture takes the motions of the way through the room
python -B "$TOP/$RIG" picture duelist.skeleton ./duelist.png 262 140
picks=()
for name in $TRAVEL; do picks+=(--animation "$name"); done
"$REDDO" import stick.skeleton --merge duelist.skeleton "${picks[@]}"

mkdir -p gifs
for name in stick_mixes person_mixes duelist; do
    rm -rf "gifs/$name" "gifs/${name%_mixes}"
    mkdir -p "gifs/$name"
    "$REDDO" export "$name.skeleton" "gifs/$name" motions.export.json
done
# the motions on their own are the same for each character, and thus the person has the GIFs of its mixes alone
find gifs/person_mixes -name '*.gif' ! -name 'mix_*' -delete
mv gifs/person_mixes gifs/person
mv gifs/stick_mixes gifs/stick
