# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of an effect of magic: magic.py <name> <out.macro>

The names are those of EFFECTS below, and those of magic_elements.py, which are the same kinds in other elements. Each is a kind of its own: one falls, one is a wall, one holds, one is the weather.

The states of a person are in magic_status.py, and the blows and the missiles are in magic_attack.py.

The auras, the rifts and the dashes are in magic_travel.py. The marks of blows, the explosions and the zones are in magic_impact.py.
"""

import sys

import magic_attack as attack
import magic_hold as hold
import magic_impact as impact
import magic_more as more
import magic_status as status
import magic_strike as strike
import magic_travel as travel
from macro_layers import written
from magic_attack import MISSILES, SLASHES
from magic_elements import ELEMENTS
from magic_impact import BLOWS, EXPLOSIONS, ZONES
from magic_parts import SIDE
from magic_status import STATES
from magic_travel import AURAS, DASHES, RIFTS

# each effect with its frames, and the time of a frame in milliseconds
EFFECTS = {
    "meteor": (strike.meteor, 36, 55), "stone_spikes": (strike.stone_spikes, 34, 55), "spirit_blades": (strike.spirit_blades, 44, 55), "tidal_wave": (strike.tidal_wave, 36, 60),
    "ice_wall": (hold.ice_wall, 38, 60), "arcane_ward": (hold.arcane_ward, 42, 60), "grave_hands": (hold.grave_hands, 42, 60), "void_chains": (hold.void_chains, 42, 55),
    "storm_cloud": (hold.storm_cloud, 44, 60), "time_stop": (hold.time_stop, 46, 60),
    "tornado": (more.tornado, 40, 50), "curse": (more.curse, 50, 60), "summoning": (more.summoning, 52, 60), "healing_lotus": (more.healing_lotus, 46, 60),
    "dragon_breath": (more.dragon_breath, 44, 55), "rune_trap": (more.rune_trap, 46, 50), "blink": (more.blink, 50, 33),
}


def found(name):
    """The function of an effect, its frames, the time of a frame, the size of the picture, whether it is a loop, and its words."""
    if name in STATES:
        return STATES[name], 24, 70, (status.WIDE, status.HIGH), True, {}
    if name in SLASHES:
        kind = SLASHES[name]["kind"]
        return attack.slash, {"cross": 20, "three": 28}.get(kind, 14), 40, (attack.SLASH, attack.SLASH), False, SLASHES[name]
    if name in MISSILES:
        return attack.missile, 34, 45, (attack.LONG, attack.LOW), False, MISSILES[name]
    if name in AURAS:
        return travel.aura, 24, 70, (status.WIDE, status.HIGH), True, AURAS[name]
    if name in RIFTS:
        return travel.rifts, 72, 45, (travel.RIFT_WIDE, travel.RIFT_HIGH), False, RIFTS[name]
    if name in DASHES:
        return travel.dash, 56, 36, (travel.DASH_WIDE, travel.DASH_HIGH), False, DASHES[name]
    if name in BLOWS:
        return impact.blow, 14, 36, (impact.BLOW, impact.BLOW), False, BLOWS[name]
    if name in EXPLOSIONS:
        return impact.explosion, 70, 45, (impact.BLAST_WIDE, impact.BLAST_HIGH), False, EXPLOSIONS[name]
    if name in ZONES:
        return impact.zone, 32, 70, (impact.ZONE_WIDE, impact.ZONE_HIGH), True, ZONES[name]
    kind, different = ELEMENTS.get(name, (name, {}))
    return (*EFFECTS[kind], (SIDE, SIDE), False, different)


def macro(name):
    draw, count, time, size, loops, different = found(name)
    out, there = ["; %s: drawn by rpx" % name, "new-sprite %d %d" % size, "contour"], []
    for frame in range(count):
        out += (["new-empty-frame"] if frame else []) + ["frame-duration %d" % time]
        lines = draw(frame / (count if loops else count - 1), frame, **different)
        names = [each[6:] for each in lines if each.startswith("layer ")]
        if frame and names != there:
            raise ValueError("the layers of frame %d of %s are not those of its first frame" % (frame, name))
        for each in lines:
            if each.startswith("layer "):
                each = ("select-layer " if frame else "new-layer ") + '"%s"' % each[6:]
            out.append(each)
        there = names
    # the color with no shape is for other persons, and the picture of the stick figure does not show it
    return out + ['select-layer "body color"', "toggle-visibility"] if "body color" in there else out


if __name__ == "__main__":
    ALL = {**EFFECTS, **ELEMENTS, **STATES, **SLASHES, **MISSILES, **AURAS, **RIFTS, **DASHES, **BLOWS, **EXPLOSIONS, **ZONES}
    if len(sys.argv) != 3 or sys.argv[1] not in ALL:
        sys.exit(__doc__ + "\n" + " ".join(ALL))
    written(sys.argv[2], macro(sys.argv[1]))
