# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of an effect of magic: magic.py <name> <out.macro>

The names are those of EFFECTS below, and those of magic_elements.py, which are the same kinds in other elements. Each is a kind of its own: one falls, one is a wall, one holds, one is the weather.
"""

import sys

import magic_hold as hold
import magic_more as more
import magic_strike as strike
from macro_layers import written
from magic_elements import ELEMENTS
from magic_parts import SIDE

# each effect with its frames, and the time of a frame in milliseconds
EFFECTS = {
    "meteor": (strike.meteor, 36, 55), "stone_spikes": (strike.stone_spikes, 34, 55), "spirit_blades": (strike.spirit_blades, 44, 55), "tidal_wave": (strike.tidal_wave, 36, 60),
    "ice_wall": (hold.ice_wall, 38, 60), "arcane_ward": (hold.arcane_ward, 42, 60), "grave_hands": (hold.grave_hands, 42, 60), "void_chains": (hold.void_chains, 42, 55),
    "storm_cloud": (hold.storm_cloud, 44, 60), "time_stop": (hold.time_stop, 46, 60),
    "tornado": (more.tornado, 40, 50), "curse": (more.curse, 50, 60), "summoning": (more.summoning, 52, 60), "healing_lotus": (more.healing_lotus, 46, 60),
    "dragon_breath": (more.dragon_breath, 44, 55), "rune_trap": (more.rune_trap, 46, 50), "blink": (more.blink, 36, 50),
}


def macro(name):
    kind, different = ELEMENTS.get(name, (name, {}))
    draw, count, time = EFFECTS[kind]
    out, there = ["; %s: drawn by rpx" % name, "new-sprite %d %d" % (SIDE, SIDE), "contour"], []
    for frame in range(count):
        out += (["new-empty-frame"] if frame else []) + ["frame-duration %d" % time]
        lines = draw(frame / (count - 1), frame, **different)
        names = [each[6:] for each in lines if each.startswith("layer ")]
        if frame and names != there:
            raise ValueError("the layers of frame %d of %s are not those of its first frame" % (frame, name))
        for each in lines:
            if each.startswith("layer "):
                each = ("select-layer " if frame else "new-layer ") + '"%s"' % each[6:]
            out.append(each)
        there = names
    return out


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] not in {**EFFECTS, **ELEMENTS}:
        sys.exit(__doc__ + "\n" + " ".join({**EFFECTS, **ELEMENTS}))
    written(sys.argv[2], macro(sys.argv[1]))
