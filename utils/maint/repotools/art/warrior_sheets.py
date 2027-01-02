# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the character sheet of a warrior: warrior_sheets.py <name> <out.macro>

The page is that of the duelist: three views, five moods, a large weapon, two small things, and seven colors. The names are those
of SHEETS at the end of this file.
"""

import math
import os
import sys

import bolaman_dressed as bolaman
import crossbowman_dressed as crossbowman
import jaguar_dressed as jaguar
import legionary_dressed as legionary
import longbowman_dressed as longbowman
import paladin_dressed as paladin
import shortbowman_dressed as shortbowman
import viking_dressed as viking
import void_knight_dressed as void_knight
from duelist_figure import EDGE, HAIR, SKIN, SKIN_DARK, SKIN_LIGHT, blade, head_front, neck
from duelist_sheet import COLORS, GROUND, INK_NEW, PANEL, SMALL, eyes_on, mouth_on, prefixed
from hemomancer_sheet import INK, OLD, SHEETS as WIZARDS, dots, glyphs, rows, strokes_of, text_lines
from hero_parts import BRASS, IRON, LEATHER, arrow, bow
from macro_layers import curve, ellipse, layer, layers_of, line, moved, painted, recolored, ribbon, shaded, written
from viking_animation import drawn_sword

DARK_PANEL = "1a211f"
UP = -math.pi / 2


def drawn_letter(*picture):
    """A letter from a picture with one text for each row."""
    return {(x, y) for y, row in enumerate(picture) for x, dot in enumerate(row) if dot == "#"}, max(map(len, picture))


# the letters that the pages of the wizards do not have, in the same two shapes
TALL_LETTERS = {
    "B": drawn_letter("############...", "..####....###..", "..####....####.", "..####....####.", "..####....####.", "..####....###..", "..####...###...", "..##########...", "..####....####.",
                      "..####.....####", "..####.....####", "..####.....####", "..####.....####", "..####....####.", "############..."),
    "J": drawn_letter("....########", "......####..", "......####..", "......####..", "......####..", "......####..", "......####..", "......####..", "......####..", "......####..", "......####..",
                      "###...####..", "####..####..", "###...###...", ".#######...."),
    "K": drawn_letter("########..######.", "..####......##...", "..####.....##....", "..####....##.....", "..####...##......", "..####..###......", "..####.####......", "..##########.....", "..####..#####....",
                      "..####..#####....", "..####...#####...", "..####....####...", "..####....#####..", "..####.....####..", "########..#######"),
    "V": drawn_letter("########...#####", "..####.......#..", "..####.......#..", "...####.....#...", "...####.....#...", "...####.....#...", "....####...#....", "....####...#....", "....####...#....",
                      ".....####.#.....", ".....####.#.....", ".....####.#.....", "......####......", "......####......", ".......##......."),
}
SMALL_LETTERS = dict(SMALL, **{
    "U": drawn_letter("###.###", ".##..#.", ".##..#.", ".##..#.", ".##..#.", "..###.."), "V": drawn_letter("###.###", ".##..#.", ".##..#.", "..##.#.", "..###..", "...#..."),
    "W": drawn_letter("##.#.##", "##.#..#", "##.#..#", "##.#..#", ".#####.", ".##.#.."), "X": drawn_letter("###.##", ".##.#.", "..##..", "..##..", ".#.##.", "##.###"),
    "Y": drawn_letter("###.##", ".##.#.", "..###.", "..##..", "..##..", ".####."), "Q": drawn_letter(".###..", "##.##.", "##.##.", "##.##.", ".###..", "...###"),
})

SMALL_LETTERS.update({
    "0": drawn_letter(".##.", "#..#", "#..#", "#..#", "#..#", ".##."), "1": drawn_letter(".#.", "##.", ".#.", ".#.", ".#.", "###"), "2": drawn_letter(".##.", "#..#", "...#", "..#.", ".#..", "####"),
    "3": drawn_letter("###.", "...#", ".##.", "...#", "...#", "###."), "4": drawn_letter("..#.", ".##.", "#.#.", "####", "..#.", "..#."), "5": drawn_letter("####", "#...", "###.", "...#", "...#", "###."),
    "6": drawn_letter(".##.", "#...", "###.", "#..#", "#..#", ".##."), "7": drawn_letter("####", "...#", "..#.", "..#.", ".#..", ".#.."), "8": drawn_letter(".##.", "#..#", ".##.", "#..#", "#..#", ".##."),
    "9": drawn_letter(".##.", "#..#", "#..#", ".###", "...#", ".##."),
})


def label(word, middle, top):
    _, wide = text_lines(word, SMALL_LETTERS, 0, 0, 1)
    return ["new-layer label"] + painted(INK_NEW) + text_lines(word, SMALL_LETTERS, middle - wide // 2, top, 1)[0]


def title(words, color):
    """The title, in the letters of the titles of the wizards, with a line of the color of the warrior below it."""
    letters = dict(TALL_LETTERS)
    for page, word in (("7_stormcaller_sheet", "THESTORMCALLER"), ("9_hedge_wizard_sheet", "THEHEDGEWIZARD"), ("5_necromancer_sheet", "THENECROMANCER"), ("2_pyromancer_sheet", "THEPYROMANCER"),
                       ("3_druid_sheet", "THEDRUID")):
        lines = dict(layers_of(os.path.join(WIZARDS, page + ".macro")))["title"]
        first = next(at for at, each in enumerate(lines) if each.startswith("use-tool"))
        pixels = dots(strokes_of(lines, [each.split()[1] for each in lines[:first] if each.startswith("foreground-color")][-1]))
        found = glyphs(pixels, min(y for _, y in pixels))
        if len(found) != len(word):
            raise ValueError("the title of %s shows %d letters" % (page, len(found)))
        for letter, glyph in zip(word, found):
            letters.setdefault(letter, glyph)
    old = dict(OLD)["title"]
    bar, left, top = rows(strokes_of(old, "34244e")), 20, min(y for _, y in dots(strokes_of(old, INK)))
    new, wide = text_lines(words, letters, left, top, 2)
    return ["new-layer title"] + painted(INK_NEW) + new + painted(color, [(left, min(bar)), (left + wide, min(bar)), (left + wide, max(bar)), (left, max(bar))])


def box(name, left, top, right, bottom, color):
    """A panel with its frame. What comes after it shows only in the panel, up to the next deselect-all."""
    return ([('new-layer "%s"' if " " in name else "new-layer %s") % name] + painted(INK_NEW, [(left, top), (right, top), (right, bottom), (left, bottom)])
            + painted(color, [(left + 2, top + 2), (right - 2, top + 2), (right - 2, bottom - 2), (left + 2, bottom - 2)]) + ["select-box %d %d %d %d" % (left + 2, top + 2, right - left - 3, bottom - top - 3)])


def fitted(lines, left, top, right, bottom, most=1.7):
    """The lines of a thing at the largest size that goes into a box, in the middle of the box."""
    places = []
    for each in lines:
        if each.startswith("use-tool"):
            numbers = [float(word) for word in each.split()[1:]]
            places += zip(numbers[::2], numbers[1::2])
    low_x, high_x, low_y, high_y = (pick(place[at] for place in places) for at in (0, 1) for pick in (min, max))
    size = min(most, (right - left) / (high_x - low_x), (bottom - top) / (high_y - low_y))
    return moved(lines, lambda x, y: ((left + right) / 2 + size * (x - (low_x + high_x) / 2), (top + bottom) / 2 + size * (y - (low_y + high_y) / 2)))


PLACES = ((542, 300, 641, 479), (648, 300, 749, 381), (648, 398, 749, 479))


def things(large, first, second, places=PLACES):
    """The large weapon and the two small things. Each is its name and its lines, or its name and the three tones of a cloth."""
    out = []
    for (word, thing), place in zip((large, first, second), places):
        if place is None:
            continue
        left, top, right, bottom = place
        name = "panel " + word.lower()
        if isinstance(thing, tuple):
            dark, middle, bright = thing
            out += box(name, left, top, right, bottom, middle) + painted(bright, [(left, top), (left + 24, top), (left + 18, bottom), (left, bottom)], [(left + 28, top), (left + 31, top), (left + 25, bottom), (left + 22, bottom)])
            out += painted(dark, *[[(left + x, top), (left + x + wide, top), (left + x + wide - 7, bottom), (left + x - 7, bottom)] for x, wide in ((25, 3), (44, 5), (63, 4), (76, 4), (88, 20))])
        else:
            out += box(name, left, top, right, bottom, DARK_PANEL) + prefixed(fitted(thing, left + 9, top + 9, right - 9, bottom - 9), "thing")
        out += ["deselect-all"] + label(word, (left + right) // 2, bottom + 6)
    return out


def swatches(tones):
    out = ["new-layer colors"]
    for at, (word, *three) in enumerate(tones):
        left = 18 + 74 * at
        out += painted(INK_NEW, [(left, 432), (left + 69, 432), (left + 69, 475), (left, 475)])
        for place, tone in enumerate(three):
            start = left + 2 + 22 * place
            out += painted(tone, [(start, 434), (start + 21, 434), (start + 21, 473), (start, 473)])
        out += label(word, left + 35, 483)
    return out


def moods(words, head, cloth, size, chin=382):
    """The five panels of his head. `head` gives the lines of a mood, with the chin at (0, 0)."""
    out = []
    for at, (mood, word) in enumerate(zip(("calm", "angry", "shocked", "laughing", "casting"), words)):
        left = 18 + 104 * at
        middle = left + 50
        out += box("panel " + word.lower(), left, 300, left + 99, 407, PANEL)
        out += painted(cloth, curve([(middle - 48, 410), (middle - 40, 399), (middle - 24, 391), (middle, 388), (middle + 24, 391), (middle + 40, 399), (middle + 48, 410)], 4))
        out += prefixed(moved(head(mood), lambda x, y: (middle + size * x, chin + size * y)), word.lower()) + ["deselect-all"] + label(word, middle, 413)
    return out


# the heads. Each has the face of its mood, and what the warrior has on his head
def legionary_head(mood):
    return neck(0, 0) + legionary.scarf(0, 0) + head_front(0, 0) + eyes_on(mood, 0, 0) + mouth_on(mood, 0, 0) + legionary.helmet_front(0, 0)


def viking_head(mood):
    # the beard goes up to the guard of the helmet. The mouth is in the beard, and it is thus nearer to us than the beard
    cheeks = ["new-layer cheeks"] + painted(viking.BEARD, [(-9.5, -14), (4, -14), (4, -8.4), (-9.5, -7)]) + painted(viking.BEARD_DARK, [(4, -14), (9.5, -14), (9.5, -7), (4, -8.4)])
    return viking.fair(head_front(0, 0) + eyes_on(mood, 0, 0)) + viking.beard_front(0, 0) + cheeks + mouth_on(mood, 0, 1) + viking.helmet_front(0, 0)


def longbowman_head(mood):
    return neck(0, 0) + head_front(0, 0) + eyes_on(mood, 0, 0) + mouth_on(mood, 0, 0) + longbowman.hood(0, 0) + longbowman.helmet(0, 0)


def crossbowman_head(mood):
    return head_front(0, 0) + eyes_on(mood, 0, 0) + mouth_on(mood, 0, 0) + crossbowman.coif(0, 0) + crossbowman.kettle(0, -2 if mood == "shocked" else 0)


def shortbowman_head(mood):
    return shortbowman.skin(neck(0, 0) + head_front(0, 0) + eyes_on(mood, 0, 0)) + shortbowman.moustache(0, 0) + mouth_on(mood, 0, 0) + shortbowman.hat(0, -3 if mood == "shocked" else 0)


def bolaman_head(mood):
    return bolaman.skin(neck(0, 0) + head_front(0, 0) + eyes_on(mood, 0, 0)) + bolaman.beard(0, 0) + mouth_on(mood, 0, 0) + bolaman.hat(0, -3 if mood == "shocked" else 0)


def jaguar_head(mood):
    return jaguar.skin(neck(0, 0) + head_front(0, 0) + eyes_on(mood, 0, 0)) + jaguar.paint(0, 0) + mouth_on(mood, 0, 0) + jaguar.jaguar_front(0, 0)


def paladin_head(mood):
    """His helmet hides his face. The light in the openings for the eyes shows the mood, and he lowers his head to pray."""
    low = 4 if mood == "casting" else 0
    out = paladin.helmet(0, low) + ["new-layer eyes"]
    for side in (-1, 1):
        def at(*places):
            return [(side * x, y + low) for x, y in places]

        out += painted(paladin.GOLD, at((1.5, -22), (12.5, -22), (12.5, -14), (1.5, -14)))
        opening, light = {
            "calm": (at((2, -19.4), (11, -19.8), (11, -15.8), (2, -16.2)), at((4, -18.4), (9, -18.6), (9, -17.2), (4, -17.0))),
            "angry": (at((2, -17.6), (11.4, -22), (11, -15.4), (2, -15)), at((3.4, -16.8), (10, -19.8), (9.6, -16.6), (3.4, -16))),
            "shocked": (ellipse(side * 6.6, -18 + low, 4.9, 4.4, 16), ellipse(side * 6.6, -18 + low, 2.7, 2.6, 12)),
            "laughing": (at((2, -16), (4, -20), (9, -20), (11.4, -16), (9, -17.4), (4.4, -17.4)), at((4, -17.9), (5, -19.2), (8.4, -19.2), (9.6, -17.9))),
            "casting": (at((2, -17.6), (11, -17.4), (11, -16.2), (2, -16.4)), None),
        }[mood]
        out += painted("14161e", opening) + (painted(paladin.LIGHT if mood in ("angry", "shocked") else paladin.LIGHT_WARM, light) if light else [])
    return out


def void_knight_head(mood):
    """His helmet hides his face. The light of the void in the openings for the eyes shows the mood."""
    out = void_knight.helmet_front(0, 0) + ["new-layer eyes"]
    for side in (-1, 1):
        def at(*places):
            return [(side * x, y) for x, y in places]

        opening, light, core = {
            "calm": (at((2, -17), (14, -22), (13, -16), (3.5, -13)), at((4, -15.6), (11.5, -18.6), (10.6, -16.4), (4.6, -14.6)), at((5.5, -15.8), (9, -17.2))),
            "angry": (at((1.5, -15), (15, -26), (14, -15), (3.5, -11)), at((3, -14), (13.4, -22.6), (12, -15.4), (4.4, -12.4)), at((5, -14), (11.4, -19.6))),
            "shocked": (ellipse(side * 8, -18, 6.6, 6.2, 18), ellipse(side * 8, -18, 4.0, 3.8, 14), at((7, -18.6), (9, -18.6))),
            "laughing": (at((2, -14), (4.6, -21), (11, -22.4), (14.6, -16), (11, -18), (5, -16.6)), at((4, -16.2), (5.6, -19.6), (10.6, -20.6), (12.6, -17.6), (10.4, -18.9), (6, -17.8)), at((6, -18.9), (10, -19.8))),
            "casting": (at((1.5, -16), (15, -24), (14, -13), (3.5, -10)), at((2.6, -15.4), (14, -22.4), (13, -13.8), (4, -11)), at((5, -15), (9, -17.6), (12, -19), (11, -15.4), (6, -13.4))),
        }[mood]
        out += painted(void_knight.PLATE_DARK, at((1, -19), (16, -27), (16, -12), (3, -9))) + painted(void_knight.VOID, opening) + painted(void_knight.VOID_LIGHT, light)
        out += painted(void_knight.VOID_WHITE, core if len(core) > 2 else line(core))
    if mood in ("angry", "casting"):
        out += void_knight.light_round("light of the mood", [ellipse(-9, -17, 15, 11, 18), ellipse(9, -17, 15, 11, 18)], void_knight.VOID_MID, 110 if mood == "casting" else 70)
    return out


def sun_sign():
    return layer("sun", paladin.sun(0, 0, 16))


def long_bow():
    stave, string, _ = bow((0, 0), 0.0, 0.0, longbowman.LIMB, longbowman.YEW)
    return stave + string


def short_bow():
    stave, string, _ = bow((0, 0), 0.0, 0.0, shortbowman.LIMB, shortbowman.HORN, 0.95, 2.7)
    return stave + string


def hung_bolas():
    return bolaman.bolas((0, 0), [(-13, bolaman.CORD - 4, 5.6), (13, bolaman.CORD - 1, 5.6), (1, 34, 4.6)])


def atlatl_and_dart():
    """The dart is above the thrower, and the hook of the thrower thus shows."""
    return jaguar.atlatl((0, 0), 0.35)[0] + jaguar.dart((62, 2), math.pi + 0.35, 0.46 * jaguar.DART)


SKINS = ("SKIN", SKIN_DARK, SKIN, SKIN_LIGHT)
# Each warrior has his title with its color, and the functions of his front, his side and his back. The back is None where the front
# draws it too. Then come his head, its size, and the color of his shoulders. The last parts are the word for the fifth mood, the three
# things, and the seven colors
SHEETS = {
    "legionary": ("THE LEGIONARY", legionary.RED, legionary.standing, legionary.profile, None, legionary_head, 1.6, legionary.RED, "MARCHING",
                  (("PILUM", lambda: legionary.pilum(0, 0, UP, 0.4)), ("GLADIUS", lambda: blade("gladius", (0, 0), math.pi + 0.45, legionary.GLADIUS, False)), ("SCUTUM", lambda: legionary.scutum_face(0, 0))),
                  (("CLOTH", legionary.RED_DARK, legionary.RED, legionary.RED_LIGHT), ("IRON", legionary.IRON_DARK, legionary.IRON, legionary.IRON_LIGHT), ("BRASS", legionary.BRASS_DARK, legionary.BRASS, legionary.BRASS_LIGHT),
                   ("LEATHER", legionary.LEATHER_DARK, legionary.LEATHER, legionary.LEATHER_LIGHT), ("WOOD", legionary.WOOD_DARK, legionary.WOOD, legionary.WOOD_LIGHT), SKINS, ("PAINT", legionary.RED_DARK, legionary.RED, legionary.BRASS_LIGHT))),
    "viking": ("THE DANE", viking.BLUE, viking.standing, viking.profile, None, viking_head, 1.6, viking.MAIL, "RAIDING",
               (("AXE", lambda: viking.axe((0, 0), UP, -1)), ("SWORD", lambda: drawn_sword((0, 0), math.pi + 0.45)), ("SHIELD", lambda: viking.shield_face(0, 0))),
               (("CLOTH", viking.BLUE_DARK, viking.BLUE, viking.BLUE_LIGHT), ("MAIL", viking.MAIL_DARK, viking.MAIL, viking.MAIL_LIGHT), ("BEARD", viking.BEARD_DARK, viking.BEARD, viking.BEARD_LIGHT),
                ("HOSE", viking.CLOTH_DARK, viking.CLOTH, viking.CLOTH_LIGHT), ("LINEN", "8c7f66", viking.CREAM_DARK, viking.CREAM), ("SKIN", "a8735c", "e0ae90", "f8d6c0"), ("LEATHER", legionary.LEATHER_DARK, legionary.LEATHER, legionary.LEATHER_LIGHT))),
    "paladin": ("THE PALADIN", paladin.GOLD, paladin.standing, paladin.profile, None, paladin_head, 1.6, paladin.STEEL, "PRAYING",
                (("HAMMER", lambda: paladin.hammer((0, 0), UP)), ("SUN", sun_sign), ("CAPE", (paladin.BLUE_DARK, paladin.BLUE, paladin.BLUE_LIGHT))),
                (("STEEL", paladin.STEEL_DARK, paladin.STEEL, paladin.STEEL_LIGHT), ("GOLD", paladin.GOLD_DARK, paladin.GOLD, paladin.GOLD_LIGHT), ("TABARD", paladin.WHITE_DARK, paladin.WHITE, paladin.WHITE_LIGHT),
                 ("CAPE", paladin.BLUE_DARK, paladin.BLUE, paladin.BLUE_LIGHT), ("WOOD", paladin.WOOD_DARK, paladin.WOOD, paladin.WOOD_LIGHT), ("LIGHT", paladin.GOLD, paladin.LIGHT_WARM, paladin.LIGHT), ("SHINE", paladin.STEEL_DEEP, paladin.STEEL_DARK, paladin.STEEL_SHINE))),
    "void_knight": ("THE VOID KNIGHT", void_knight.VOID_MID, void_knight.front, void_knight.profile, void_knight.rear, void_knight_head, 1.35, void_knight.PLATE, "HUNTING",
                    (("SWORD", None), ("SKULL", lambda: void_knight.skull(0, 0, 2.2)), ("CAPE", (void_knight.CLOTH_DEEP, void_knight.CLOTH, void_knight.CLOTH_LIGHT))),
                    (("PLATE", void_knight.PLATE_DARK, void_knight.PLATE, void_knight.PLATE_LIGHT), ("SHINE", void_knight.PLATE, void_knight.PLATE_LIGHT, void_knight.PLATE_SHINE), ("VOID", void_knight.VOID, void_knight.VOID_DARK, void_knight.VOID_MID),
                     ("GLOW", void_knight.VOID_MID, void_knight.VOID_LIGHT, void_knight.VOID_WHITE), ("BONE", void_knight.BONE_DARK, void_knight.BONE, void_knight.BONE_LIGHT), ("CAPE", void_knight.CLOTH_DEEP, void_knight.CLOTH, void_knight.CLOTH_LIGHT),
                     ("GRIP", "1c0f12", "3a1c20", "5c2f30"))),
    "longbowman": ("THE LONGBOWMAN", longbowman.RED[1], longbowman.standing, longbowman.profile, None, longbowman_head, 1.6, longbowman.LINEN[1], "AIMING",
                   (("LONGBOW", long_bow), ("ARROW", lambda: arrow((0, 0), math.pi + 0.45, 0.62 * longbowman.ARROW, wide=1.4)), ("BUCKLER", lambda: longbowman.buckler(0, 0))),
                   (("LINEN",) + longbowman.LINEN, ("HOOD",) + longbowman.RED, ("HOSE",) + longbowman.HOSE, ("YEW",) + longbowman.YEW, ("STEEL",) + tuple(IRON), ("LEATHER",) + tuple(LEATHER), SKINS)),
    "crossbowman": ("THE CROSSBOWMAN", crossbowman.GOLD[1], crossbowman.standing, crossbowman.profile, None, crossbowman_head, 1.6, crossbowman.BLUE[1], "AIMING",
                    (("CROSSBOW", lambda: crossbowman.crossbow_down(0, 0)), ("WINDLASS", lambda: crossbowman.windlass(0, 0)), ("PAVISE", lambda: crossbowman.pavise(0, 0))),
                    (("CLOTH",) + crossbowman.BLUE, ("MAIL",) + crossbowman.MAIL, ("GOLD",) + crossbowman.GOLD, ("HOSE",) + crossbowman.HOSE, ("WOOD",) + crossbowman.WOOD, ("LEATHER",) + tuple(LEATHER), SKINS)),
    "shortbowman": ("THE SHORTBOWMAN", shortbowman.SASH[1], shortbowman.standing, shortbowman.profile, None, shortbowman_head, 1.6, shortbowman.TEAL[1], "AIMING",
                    (("BOW", short_bow), ("ARROW", lambda: arrow((0, 0), math.pi + 0.45, 0.72 * shortbowman.ARROW, shortbowman.FEATHER, wide=1.4)), ("QUIVER", lambda: shortbowman.quiver(0, 0))),
                    (("COAT",) + shortbowman.TEAL, ("GOLD",) + shortbowman.GOLD, ("SASH",) + shortbowman.SASH, ("FUR",) + shortbowman.FUR, ("HORN",) + shortbowman.HORN, ("LEATHER",) + tuple(LEATHER), ("SKIN",) + shortbowman.SKIN[:3])),
    "bolaman": ("THE BOLAMAN", bolaman.RED[1], bolaman.standing, bolaman.profile, None, bolaman_head, 1.6, bolaman.RED[1], "THROWING",
                (("BOLAS", hung_bolas), ("KNIFE", lambda: bolaman.facon((0, 0), math.pi + 0.45)), ("PONCHO", lambda: bolaman.poncho(0, 0))),
                (("PONCHO",) + bolaman.RED, ("SHIRT",) + bolaman.LINEN, ("WRAP",) + bolaman.DARK, ("BOOTS",) + bolaman.HIDE, ("SILVER",) + bolaman.SILVER, ("LEATHER",) + tuple(LEATHER), ("SKIN",) + bolaman.SKIN[:3])),
    "jaguar": ("THE JAGUAR WARRIOR", jaguar.PELT[1], jaguar.standing, jaguar.profile, None, jaguar_head, 1.45, jaguar.PELT[1], "HUNTING",
               (("CLUB", lambda: jaguar.macuahuitl((0, 0), UP)), ("ATLATL", atlatl_and_dart), ("SHIELD", lambda: jaguar.chimalli(0, 0))),
               (("PELT",) + jaguar.PELT, ("OBSIDIAN",) + jaguar.GLASS, ("BONE",) + jaguar.BONE, ("WOOD",) + jaguar.WOOD, ("GREEN",) + jaguar.GREEN, ("BLUE",) + jaguar.BLUE, ("SKIN",) + jaguar.SKIN[:3])),
}
# the knight is larger than the page. His views have another size and other places, and room for the sword
KNIGHT = 0.52
# the views of the knight on the page, with the yaw of each one and its place
KNIGHT_VIEWS = (("front", 0, 92), ("front left", 315, 283), ("side", 270, 541), ("back left", 225, 738), ("back", 180, 882), ("back right", 135, 1026), ("front right", 45, 1217))
# the page of the knight is this much wider, for its views and a large panel with the poses of the sword
WIDER = 624
WIDE_PLACES = (None, (542, 300, 954, 479), (961, 300, 1373, 479))


# the row of the sword is this high, and the panels under it go down by it
ROW = 272
# The views of the sword, each with its turn round its long line in degrees. The two from its ends have none
SWORD_VIEWS = (("FACE", 0), ("ANGLE", 45), ("EDGE", 90), ("TOP", None), ("BOTTOM", None))
# the places along the sword from the hand: its point, the start of the blade, the hand and the end of the handle
SWORD_POINT, SWORD_GUARD, SWORD_END = 346, 46, -70
MEASURE = "8a3b2e"


def sword_seen(word, turn):
    """The sword with the hand at (0, 0), and its point up. The top is the sword from its point, and the bottom from its handle."""
    if turn is None:
        return void_knight.sword_end(word == "BOTTOM")
    ways = ((0, -1), (math.cos(math.radians(turn)), 0), (math.sin(math.radians(turn)), 0))
    return void_knight.void_sword((0, 0), UP, seen=ways)


def measured(start, end, word, left=None, top=None):
    """A line of a measure with its two ends, and its length in pixels of the sheet."""
    (x, y), (to_x, to_y) = start, end
    flat = y == to_y
    ends = [[(px - (0 if flat else 3), py - (3 if flat else 0)), (px + (0 if flat else 3), py + (3 if flat else 0))] for px, py in (start, end)]
    out = painted(MEASURE, line([start, end]), *[line(each) for each in ends])
    words = (word + " %d" % round(math.hypot(to_x - x, to_y - y))).strip()
    _, wide = text_lines(words, SMALL_LETTERS, 0, 0, 1)
    left = (x + to_x) / 2 - wide / 2 if left is None else left - wide
    return out + text_lines(words, SMALL_LETTERS, round(left), round(top if top is not None else (y + to_y) / 2 - 3), 1)[0]


def sword_row():
    """The turnaround of the sword, as large as in his hand. One line goes through all of its views at each part of it."""
    hand, places = 486, (330, 560, 770, 1070, 1260)
    rows = {along: hand - KNIGHT * along for along in (SWORD_POINT, SWORD_GUARD, 0, SWORD_END)}
    out = ["new-layer lines of the sword"] + painted("b9ad90", *[line([(x, y), (x + 3, y)]) for y in rows.values() for x in range(112, 870, 8)])
    for (word, turn), place in zip(SWORD_VIEWS, places):
        middle = hand if turn is not None else (rows[SWORD_POINT] + rows[SWORD_END]) / 2
        out += prefixed(moved(sword_seen(word, turn), lambda x, y: (place + KNIGHT * x, middle + KNIGHT * y)), "sword " + word.lower()) + label(word, place, 558)
        # where the hand holds it. The sword turns round that place
        out += ["new-layer place of the hand"] + painted(MEASURE, line([(place - 5, middle), (place + 5, middle)]), line([(place, middle - 5), (place, middle + 5)]))
    out += ["new-layer measures"]
    out += measured((110, rows[SWORD_POINT]), (110, rows[SWORD_END]), "LENGTH", left=103)
    out += measured((210, rows[SWORD_POINT]), (210, rows[SWORD_GUARD]), "BLADE", left=203)
    out += measured((210, rows[SWORD_GUARD]), (210, rows[SWORD_END]), "HANDLE", left=203)
    wide = [KNIGHT * each for each in (max(aside for _, aside in void_knight.FRONT_EDGE), min(aside for _, aside in void_knight.BACK_EDGE))]
    deep = KNIGHT * void_knight.BLADE_DEEP
    out += measured((places[0] + wide[1], 534), (places[0] + wide[0], 534), "WIDTH", top=541)
    out += measured((places[2] - deep, 534), (places[2] + deep, 534), "DEPTH", top=541)
    for along, word in ((SWORD_POINT, "POINT"), (SWORD_GUARD, "GUARD"), (0, "HAND"), (SWORD_END, "END")):
        out += label(word, 900, round(rows[along]) - 3)
    return out


def sword_atlas(macro, atlas):
    """The same views as an atlas: the macro of its image, and the text with the box and the place of the hand of each."""
    size, high, hand = 0.585, 264, 218
    boxes = {"FACE": (92, high), "ANGLE": (92, high), "EDGE": (48, high), "TOP": (92, 32), "BOTTOM": (92, 32)}
    # the bottom is under the top in the image
    across = sum(boxes[word][0] for word in ("FACE", "ANGLE", "EDGE", "TOP"))
    left, lines = 0, ["; void_sword: drawn by rpx", "new-sprite %d %d" % (across, high), "contour"]
    words = ["void_sword.png", "size: %d, %d" % (across, high)]
    for word, turn in SWORD_VIEWS:
        wide, tall = boxes[word]
        top = tall if word == "BOTTOM" else 0
        left -= wide if word == "BOTTOM" else 0
        place, down = left + wide / 2, hand if turn is not None else tall / 2
        lines += prefixed(moved(sword_seen(word, turn), lambda x, y: (place + size * x, top + down + size * y)), word.lower())
        words += [word.lower(), "  bounds: %d, %d, %d, %d" % (left, top, wide, tall), "  pivot: %d, %d" % (wide // 2, down)]
        left += wide
    written(macro, lines)
    written(atlas, words)


# these two are as high as the title, and their views are a little smaller
SMALLER = {"legionary": 0.965, "jaguar": 0.895}


def views(name, front, side, back):
    page = dict(OLD)
    if back is None:
        size = SMALLER.get(name, 1.0)
        out = ["new-layer heights"] + moved(recolored(page["heights"], COLORS), lambda x, y: (x, GROUND + size * (y - GROUND))) + ["new-layer ground"] + recolored(page["ground"], COLORS)
        for place, word, lines in ((140, "front", front(0, 0)), (384, "side", side(0, 0)), (628, "back", front(0, 0, True))):
            out += prefixed(moved(lines, lambda x, y: (place + size * x, GROUND + size * y)), word)
        return out
    # the dashes are 8 apart, and the page is a whole number of them wider
    dashes = recolored(page["heights"], COLORS)
    out = ["new-layer heights"]
    for across in (0, 352, WIDER):
        out += moved(dashes, lambda x, y: (x + across, y))
    out += ["new-layer ground"]
    for word, yaw, place in KNIGHT_VIEWS:
        out += painted("a0977f", ellipse(place, GROUND + 1, 62 if yaw % 90 else 64, 7, 30)) + label(word.upper(), place, 286)
    straight = {0: front, 270: side, 180: back}
    for word, yaw, place in KNIGHT_VIEWS:
        lines = straight[yaw](0, 0) if yaw in straight else void_knight.aslant(0, 0, yaw)
        out += prefixed(moved(lines, lambda x, y: (place + KNIGHT * x, GROUND + KNIGHT * y)), word)
    return out


def lowered(lines):
    """The panels of a page under the row of the sword, with the boxes that they paint in."""
    out = []
    for each in moved(lines, lambda x, y: (x, y + ROW)):
        words = each.split()
        out.append("select-box %s %d %s %s" % (words[1], int(words[2]) + ROW, words[3], words[4]) if words[0] == "select-box" else each)
    return out


def sheet(name):
    words, color, front, side, back, head, size, cloth, fifth, three, tones = SHEETS[name]
    page = dict(OLD)
    out = ["; %s: drawn by rpx" % name] + [each for each in page[""] if not each.startswith(";")]
    paper, places = recolored(page["paper"], COLORS), PLACES
    if back is not None:
        out = [each.replace("new-sprite 768 512", "new-sprite %d %d" % (768 + WIDER, 512 + ROW)) for each in out]
        paper, places = moved(paper, lambda x, y: (x + WIDER if x > 384 else x, y + ROW if y > 256 else y)), WIDE_PLACES
    out += ["new-layer paper"] + paper + title(words, color) + views(name, front, side, back)
    below = moods(("CALM", "ANGRY", "SHOCKED", "LAUGHING", fifth), head, cloth, size)
    below += things(*[(word, thing() if callable(thing) else thing) for word, thing in three], places=places) + swatches(tones)
    if back is None:
        return out + below
    return out + sword_row() + lowered(below)


if __name__ == "__main__":
    if len(sys.argv) == 4 and sys.argv[1] == "void_sword":
        sword_atlas(sys.argv[2], sys.argv[3])
        sys.exit(0)
    if len(sys.argv) != 3 or sys.argv[1] not in SHEETS:
        sys.exit(__doc__ + "\n" + " ".join(SHEETS))
    written(sys.argv[2], sheet(sys.argv[1]))
