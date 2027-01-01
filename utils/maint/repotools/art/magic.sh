#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# Write each macro and each picture of the effects of magic.py: magic.sh [folder] [name...]. The kinds go into the folder, which is
# examples/art/magic where the caller names none. Their elements go into the folder beside it, whose name ends in _elements. The states of a person go into _states, and the blows
# and the missiles into _blows.
#
# The auras go into _auras, and the rifts and the dashes into _travel. The marks
# of blows go into _hits, the explosions into _explosions, and the zones into _zones. An effect with a person also has the sheets _behind, _player, _color and _front.
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../.." && pwd)"
cd "$TOP"
OUT="${1:-examples/art/magic}"
shift || true
TOOL=utils/maint/repotools/art
KINDS="meteor stone_spikes spirit_blades tidal_wave ice_wall arcane_ward grave_hands void_chains storm_cloud time_stop tornado curse summoning healing_lotus dragon_breath rune_trap blink"
STATES="burning frozen poisoned stunned asleep bleeding healed stronger weaker hasted slowed shocked shielded silenced charmed petrified unseen marked doomed"
BLOWS="slash rising_slash round_slash cross_slash three_slashes fire_slash ice_slash storm_slash blood_slash void_slash holy_slash poison_slash leaf_slash water_slash arcane_missile fire_missile ice_missile storm_missile death_missile void_missile holy_missile leaf_missile stone_missile blood_missile water_missile wind_missile bone_missile poison_missile"
AURAS="fire_aura ice_aura storm_aura holy_aura void_aura nature_aura blood_aura water_aura"
TRAVEL="arcane_rift fire_rift ice_rift void_rift nature_rift holy_rift wind_dash fire_dash ice_dash storm_dash void_dash"
HITS="cut_hit stab_hit blunt_hit strong_hit fire_hit ice_hit storm_hit holy_hit void_hit poison_hit blood_hit leaf_hit water_hit arcane_hit"
BLASTS="fire_explosion ice_explosion storm_explosion holy_explosion void_explosion poison_explosion"
ZONES="lava_zone ice_zone swamp_zone holy_zone storm_zone thorn_zone sand_zone void_zone"
# shellcheck disable=SC2046,SC2086
[ $# -gt 0 ] || set -- $KINDS $(python -B -c "import sys; sys.path.insert(0, '$TOOL'); import magic_elements; print(*magic_elements.ELEMENTS)" | tr -d '\r') $STATES $BLOWS $AURAS $TRAVEL $HITS $BLASTS $ZONES
mkdir -p "$OUT" "${OUT}_elements" "${OUT}_states" "${OUT}_blows" "${OUT}_auras" "${OUT}_travel" "${OUT}_hits" "${OUT}_explosions" "${OUT}_zones"

one() {
    local to="${OUT}_elements" scale=2
    case " $KINDS " in *" $1 "*) to="$OUT" scale=3 ;; esac
    case " $STATES " in *" $1 "*) to="${OUT}_states" scale=3 ;; esac
    case " $BLOWS " in *" $1 "*) to="${OUT}_blows" ;; esac
    case " $AURAS " in *" $1 "*) to="${OUT}_auras" scale=3 ;; esac
    case " $TRAVEL " in *" $1 "*) to="${OUT}_travel" ;; esac
    case " $HITS " in *" $1 "*) to="${OUT}_hits" ;; esac
    case " $BLASTS " in *" $1 "*) to="${OUT}_explosions" ;; esac
    case " $ZONES " in *" $1 "*) to="${OUT}_zones" ;; esac
    python -B "$TOOL/magic.py" "$1" "$to/$1.macro"
    python -B "$TOOL/art_files.py" "$to/$1.macro" "$to/$1.gif" "$scale" 14121f < /dev/null
    python -B "$TOOL/art_files.py" "$to/$1.macro" "$to/$1_sheet.png" 9 < /dev/null
    if grep -q '^new-layer "player"$' "$to/$1.macro"; then python -B "$TOOL/art_files.py" parts "$to/$1.macro" "$to/$1" 9 < /dev/null; fi
}

bad=0
while [ $# -gt 0 ]; do
    jobs=()
    for name in "${@:1:5}"; do one "$name" & jobs+=($!); done
    for job in "${jobs[@]}"; do wait "$job" || bad=1; done
    shift $(($# < 5 ? $# : 5))
done
exit "$bad"
