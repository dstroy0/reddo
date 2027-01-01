# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The kinds of magic in other elements. ELEMENTS has for each name the kind that it comes from, and what is different in it.

The five tones of an element go from its dark to its light.
"""

FIRE = ("5a1208", "b8300c", "f0701a", "ffb838", "fff2b0")
ICE = ("1c3c78", "3672b8", "6cb0e8", "aee0fa", "f4fdff")
POISON = ("1e3408", "4a7a10", "86b81c", "c8f03c", "fbffd0")
HOLY = ("7a5410", "d89a26", "ffd65c", "fff0ac", "ffffff")
VOID = ("0c0518", "2a1058", "5a21b0", "a05cff", "f0e2ff")
BLOOD = ("2c0408", "6e0a14", "a81420", "d8303a", "ffb0a8")
NATURE = ("123214", "2f6a30", "57a83c", "a4dc58", "f0ffc4")
ARCANE = ("2a0e4e", "6a2ab0", "a050e8", "d898ff", "fff2ff")
STORM = ("182050", "3a52c8", "6a8cff", "a8c8ff", "ffffff")
WATER = ("0c2450", "1f5aa8", "3a92dc", "84ccf4", "eafaff")
SAND = ("5a3c1c", "93683a", "c89858", "ecc888", "fff0c8")
DEATH = ("0a1c12", "174a2c", "3c9a50", "86f08c", "e6f6d2")
BONE = ("3a3428", "8a8064", "cabf9a", "f2ebd0", "fffdf2")
STONE = ("231f24", "47424c", "716a78", "a39cac", "d8d2de")


def four(tones):
    """A dark tone, and the three tones above it: for a thing that is not a light."""
    return tones[0], tones[1], tones[2], tones[3]


def wave(tones):
    """The six tones of a wave, whose foam is the lightest."""
    return tones[0], tones[1], tones[2], tones[3], tones[4], "ffffff"


def storm(tones, dark=("14141c", "262632")):
    """The five tones of a cloud, which are near to gray."""
    def mixed(tone, other, share):
        return "".join("%02x" % int(int(tone[at:at + 2], 16) * share + int(other[at:at + 2], 16) * (1 - share)) for at in (0, 2, 4))

    return dark[0], mixed(tones[1], dark[1], 0.35), mixed(tones[1], "4c4c58", 0.45), mixed(tones[2], "7c7c88", 0.45), mixed(tones[3], "b4b4c0", 0.45)


def flare(tones):
    return tones[1], tones[2], tones[3], tones[4]


# the hide of a demon and the scales of a dragon
PALE = ("101c30", "24466e", "4078a8", "78b4d8", "c0e8f8")
NIGHT = ("0a0812", "1d1932", "342c56", "58489a", "9a80e0")
SICK = ("161c08", "38481a", "5e7428", "8ea23c", "c8d86c")

ELEMENTS = {
    # from the sky
    "ice_meteor": ("meteor", dict(hot=ICE, rock_tones=four(ICE), smokes=("3a5a80", "7a9cc0", "c0dcf0"))),
    "poison_meteor": ("meteor", dict(hot=POISON, rock_tones=("1a2410", "37481c", "5c742c", "8ea44c"), smokes=("24300e", "46601c", "70902c"))),
    "void_meteor": ("meteor", dict(hot=VOID, rock_tones=("08050f", "1c1430", "342654", "5c4690"), smokes=("120a20", "2a1a48", "463070"))),
    "holy_meteor": ("meteor", dict(hot=HOLY, rock_tones=("6a4c14", "b08428", "e8bc50", "fff0ac"), smokes=("6a5a38", "a89468", "e0d0a0"))),
    "arcane_meteor": ("meteor", dict(hot=ARCANE, rock_tones=("1c0c34", "42206c", "7040a8", "a878dc"), smokes=("2a1840", "4c3070", "7850a4"))),
    # out of the ground
    "ice_spikes": ("stone_spikes", dict(earth=("183468", "3672b8", "6cb0e8", "aee0fa", "f4fdff"), glow="aee0fa", cloud=("5c88b0", "9cc4e0", "e0f4ff"))),
    "magma_spikes": ("stone_spikes", dict(earth=("180c0c", "33201e", "523230", "f0701a", "ffd060"), glow="ffb838", cloud=("3a2420", "8a3a1c", "e0701c"))),
    "bone_spikes": ("stone_spikes", dict(earth=("3a3428", "9a8f6e", "d0c5a0", "f2ebd0", "fffdf2"), glow="86f08c", cloud=("4a4434", "8a8064", "cabf9a"))),
    "crystal_spikes": ("stone_spikes", dict(earth=("2a0e4e", "6a2ab0", "a050e8", "d898ff", "fff2ff"), glow="d898ff", cloud=("4c3070", "8a5cc0", "d0a8f4"))),
    "blood_spikes": ("stone_spikes", dict(earth=("2c0408", "6e0a14", "a81420", "d8303a", "ffb0a8"), glow="d8303a", cloud=("4a0a10", "8a141c", "c83038"))),
    # blades that fly
    "ice_lances": ("spirit_blades", dict(light=ICE, shape="lance")),
    "fire_blades": ("spirit_blades", dict(light=FIRE)),
    "void_blades": ("spirit_blades", dict(light=("0c0518", "3a1a80", "6a30c8", "b080ff", "f0e2ff"))),
    "blood_lances": ("spirit_blades", dict(light=BLOOD, shape="lance")),
    "storm_blades": ("spirit_blades", dict(light=STORM)),
    # waves
    "lava_wave": ("tidal_wave", dict(sea=("3a0c08", "8a1c0a", "d8480e", "ff9a24", "ffe07a", "fffbe0"), edge="1c0604")),
    "blood_wave": ("tidal_wave", dict(sea=("2c0408", "640a14", "98141e", "cc2c34", "f08078", "ffd8d0"), edge="180204")),
    "acid_wave": ("tidal_wave", dict(sea=("1e3408", "42700e", "78a818", "b8e030", "e8ff88", "ffffe0"), edge="101c04")),
    "sand_wave": ("tidal_wave", dict(sea=("4c3218", "84592e", "b88648", "dcb474", "f4dca8", "fff6dc"), edge="2a1a0c")),
    "void_wave": ("tidal_wave", dict(sea=("0a0416", "241048", "47208c", "7c44d8", "c098ff", "f4eaff"), edge="05020c")),
    # walls
    "fire_wall": ("ice_wall", dict(ice=FIRE, edge="2c0804", kind="flame")),
    "thorn_wall": ("ice_wall", dict(ice=("16280e", "2c5420", "4c8034", "8cb85c", "e0f0a8"), edge="0c180a", kind="thorn")),
    "stone_wall": ("ice_wall", dict(ice=STONE, edge="141218")),
    "bone_wall": ("ice_wall", dict(ice=BONE, edge="1c1810", kind="bone")),
    "holy_wall": ("ice_wall", dict(ice=HOLY, edge="4a3008")),
    # wards
    "holy_ward": ("arcane_ward", dict(glow=HOLY, sides=4, shot_tones=("2a1058", "7c44d8", "f0e2ff"))),
    "frost_ward": ("arcane_ward", dict(glow=ICE)),
    "fire_ward": ("arcane_ward", dict(glow=FIRE, sides=3, shot_tones=("2a78c8", "aee0fa", "ffffff"))),
    "nature_ward": ("arcane_ward", dict(glow=NATURE, sides=5)),
    "void_ward": ("arcane_ward", dict(glow=("0c0518", "24104c", "4a1c94", "9050f0", "f0e2ff"), sides=8, shot_tones=("d89a26", "ffd65c", "ffffff"))),
    # hands
    "shadow_hands": ("grave_hands", dict(grave=("05020c", "1c0c38", "4a1c94", "9050f0", "e0c8ff"), bones=("05040a", "141022", "241c3c", "5c40a0"))),
    "fire_hands": ("grave_hands", dict(grave=("2c0804", "8a200a", "e0601a", "ffb838", "fff2b0"), bones=("1c0c0a", "5a2014", "a8401c", "ffb040"))),
    "blood_hands": ("grave_hands", dict(grave=("2c0408", "5c0a12", "a01420", "e04048", "ffb0a8"), bones=("1c0406", "640c16", "a01c26", "e0585c"))),
    "frost_hands": ("grave_hands", dict(grave=("0c2040", "24508c", "5090d0", "a0dcfa", "f4fdff"), bones=("14305c", "4c84c0", "8cc4ec", "e8f8ff"))),
    "root_hands": ("grave_hands", dict(grave=("142008", "345018", "6c9c34", "b4e060", "f0ffc4"), bones=("20140a", "54381e", "80582e", "a8c058"))),
    # chains
    "holy_chains": ("void_chains", dict(chain=("4a3008", "a06c18", "e0a830", "ffe080", "ffffff"), body_tone="3a2a10")),
    "fire_chains": ("void_chains", dict(chain=("2c0804", "8a200a", "e0581a", "ffb040", "fff2b0"), body_tone="2c100a")),
    "frost_chains": ("void_chains", dict(chain=("142c58", "2c64a8", "5ca0e0", "a8dcfa", "f8feff"), body_tone="10203c")),
    "blood_chains": ("void_chains", dict(chain=("240306", "640a14", "a41a24", "e04a50", "ffc0b8"), body_tone="24080c")),
    "vine_chains": ("void_chains", dict(chain=("10200c", "28481c", "427c30", "8cc050", "e4f8a0"), kind="vine", body_tone="14240e")),
    # weather
    "poison_rain": ("storm_cloud", dict(storm=storm(POISON), bolt_tones=(POISON[1], POISON[3], POISON[4]), flare=flare(POISON), wet=(POISON[2], POISON[3]))),
    "fire_rain": ("storm_cloud", dict(storm=storm(FIRE), bolt_tones=(FIRE[1], FIRE[2], FIRE[4]), flare=flare(FIRE), wet=(FIRE[2], FIRE[3]), falls="fire", strikes_with="ball")),
    "blizzard": ("storm_cloud", dict(storm=("1c2840", "3c5478", "6c8cb4", "a8c8e4", "e8f6ff"), bolt_tones=(ICE[1], ICE[3], ICE[4]), flare=("3c5478", "6c8cb4", "a8c8e4", "e8f6ff"), wet=("dcf0ff", "aee0fa"), falls="snow", strikes_with="icicle")),
    "blood_rain": ("storm_cloud", dict(storm=storm(BLOOD), bolt_tones=(BLOOD[1], BLOOD[3], BLOOD[4]), flare=flare(BLOOD), wet=(BLOOD[3], BLOOD[3]))),
    "holy_rain": ("storm_cloud", dict(storm=("6a5a48", "a8987c", "d8ccb0", "f4ecd8", "ffffff"), bolt_tones=(HOLY[1], HOLY[2], HOLY[4]), flare=("d8ccb0", "ffe8a8", "fff6d8", "ffffff"), wet=("fff6dc", "ffd65c"), falls="feather")),
    # time
    "blood_clock": ("time_stop", dict(clock_tones=("24040a", "6e0a14", "b02028", "f06a60", "ffe0d8"), still_tones=("1c1c20", "4c4c54", "8c8c98", "d8d8e4"), faces=("180608", "141418"))),
    "frost_clock": ("time_stop", dict(clock_tones=("142c58", "2c64a8", "64a8e4", "b0e0fa", "f8feff"), still_tones=("3a5c80", "84acd0", "c4e4f8", "ffffff"), faces=("0c1830", "1c3454"))),
    "void_clock": ("time_stop", dict(clock_tones=("0c0518", "3a1a80", "7038d8", "b890ff", "f8f0ff"), still_tones=("3a0c20", "8a1c4c", "e04888", "ffc0dc"), faces=("08040f", "1c0814"))),
    # tornadoes
    "fire_tornado": ("tornado", dict(wind=FIRE, dust=("3a1008", "a8340c", "ff9a24"), bits="ember")),
    "water_tornado": ("tornado", dict(wind=WATER, dust=("123c74", "3a92dc", "b0e4fc"), bits="drop")),
    "sand_tornado": ("tornado", dict(wind=SAND, dust=("5a3c1c", "a87c48", "e0bc80"))),
    "leaf_tornado": ("tornado", dict(wind=NATURE, dust=("3a2c18", "6c8c34", "c8e060"), bits="leaf")),
    "void_tornado": ("tornado", dict(wind=("0c0518", "241048", "5024a8", "9c64f8", "f0e2ff"), dust=("120824", "3c2070", "8450d8"))),
    # marks
    "blood_curse": ("curse", dict(tones=("1c0206", "5c0a12", "a81420", "f04a50", "ffd0c8"), flame=("a81420", "f04a50", "ffd0c8"))),
    "plague_curse": ("curse", dict(tones=("101c06", "344c10", "74a01c", "c0ec40", "fbffd0"), flame=("4a7a10", "a8dc28", "fbffd0"))),
    "frost_curse": ("curse", dict(tones=("0c1c3c", "24508c", "5c9cd8", "a8dcfa", "f8feff"), flame=("3672b8", "aee0fa", "ffffff"))),
    "fire_curse": ("curse", dict(tones=("200804", "7a1c0a", "d8480e", "ffa030", "fff0a8"), flame=("d8480e", "ffb030", "fff2b0"))),
    # calls
    "frost_summoning": ("summoning", dict(tones=("0c1c3c", "1c4478", "3c84c8", "84c8f4", "e8faff"), hide=PALE)),
    "void_summoning": ("summoning", dict(tones=("0c0518", "2a1058", "5a21b0", "a05cff", "f0e2ff"), hide=NIGHT)),
    "plague_summoning": ("summoning", dict(tones=("101c06", "304c0c", "64901a", "b0e030", "f8ffc0"), hide=SICK)),
    # flowers that heal
    "holy_lotus": ("healing_lotus", dict(life=("5a4010", "b88420", "f0c048", "ffe898", "ffffff"), petal=("a08858", "e8dcc0", "fbf4e4", "ffffff"))),
    "water_lotus": ("healing_lotus", dict(life=("0c3050", "1c70a8", "4cb0e0", "a0e4f8", "f4feff"), petal=("2c4c98", "6c94e0", "a8c8fa", "e8f4ff"))),
    "moon_lotus": ("healing_lotus", dict(life=("281848", "5c3ca0", "9878e0", "d4c0ff", "fbf6ff"), petal=("3c2468", "7c58c0", "b898ec", "ecdcff"))),
    # dragons
    "frost_breath": ("dragon_breath", dict(hot=ICE, scales=("0c1c34", "24508c", "4c88c4", "9cd0f0"))),
    "poison_breath": ("dragon_breath", dict(hot=POISON, scales=("101c08", "2c4818", "4c7828", "90b448"))),
    "void_breath": ("dragon_breath", dict(hot=("1c0c3c", "4a1c94", "8040e0", "c090ff", "fbf4ff"), scales=("08060f", "1c1830", "342c54", "6c5ca8"))),
    "storm_breath": ("dragon_breath", dict(hot=STORM, scales=("1a1c24", "3c4454", "687488", "b0bccc"))),
    "holy_breath": ("dragon_breath", dict(hot=HOLY, scales=("5a4010", "b08430", "e8c068", "fff0b8"))),
    # traps
    "frost_trap": ("rune_trap", dict(tones=ICE)),
    "poison_trap": ("rune_trap", dict(tones=POISON)),
    "void_trap": ("rune_trap", dict(tones=("0c0518", "3a1a80", "7038d8", "b890ff", "f8f0ff"))),
    "blood_trap": ("rune_trap", dict(tones=BLOOD)),
    # jumps
    "fire_blink": ("blink", dict(tones=FIRE)),
    "void_blink": ("blink", dict(tones=("0c0518", "3a1a80", "7038d8", "b890ff", "f8f0ff"))),
    "holy_blink": ("blink", dict(tones=HOLY)),
    "leaf_blink": ("blink", dict(tones=NATURE)),
}
