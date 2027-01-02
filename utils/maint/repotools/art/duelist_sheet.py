# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the character sheet of the duelist: duelist_sheet.py <out.macro>

The page is that of the wizards. The letters of the new labels come from the labels and the titles of their pages.
"""

import math
import os
import sys

import duelist_dressed as dressed
from duelist_figure import (DIRK, HAIR, HAIR_LIGHT, RAPIER, SKIN, SKIN_DARK, SKIN_LIGHT, STEEL, STEEL_DARK, STEEL_LIGHT, blade, head_front, knuckle_bow, neck)
from hemomancer_sheet import INK, LETTERS, OLD, SHEETS, dots, glyphs, rows, strokes_of, swatch_text, text_lines
from macro_layers import ellipse, layers_of, line, moved, painted, recolored, written

INK_NEW, PAPER, PANEL = "17161c", "dcd3ba", "4b5a53"
COLORS = {"c6c5b6": PAPER, "706f6b": "6f6652", "a09f95": "aba188", "919087": "a0977f", "08060f": INK_NEW, "43494b": PANEL, "090815": "1a211f",
          "34244e": dressed.WINE, "543c74": dressed.WINE_LIGHT, "1c1430": dressed.WINE_DARK, "281c3f": "521828"}
GROUND = 273
MOODS = ("calm", "angry", "shocked", "laughing", "casting")
# the three tones of each color, from the left, with its label
SWATCHES = (("CLOTH", dressed.GREEN_DARK, dressed.GREEN, dressed.GREEN_LIGHT), ("GOLD", dressed.GOLD_DARK, dressed.GOLD, dressed.GOLD_LIGHT),
            ("CLOAK", dressed.WINE_DARK, dressed.WINE, dressed.WINE_LIGHT), ("HAT", dressed.BLACK_DARK, dressed.BLACK, dressed.BLACK_LIGHT),
            ("BOOTS", dressed.LEATHER_DARK, dressed.LEATHER, dressed.LEATHER_LIGHT), ("SKIN", SKIN_DARK, SKIN, SKIN_LIGHT),
            ("METAL", STEEL_DARK, STEEL, STEEL_LIGHT))


def one_row(lines):
    return [each for each in strokes_of(lines, INK) if len(set(each.split()[2::2])) == 1]


def cut(strokes, first, last):
    """The pixels of a label from one column to another, and their width."""
    pixels = dots(strokes)
    left, top = min(x for x, _ in pixels), min(y for _, y in pixels)
    return {(x - left - first, y - top) for x, y in pixels if first <= x - left <= last}, last - first + 1


def small_letters():
    pages = dict(OLD)
    out = {letter: cut(swatch_text(at), first, last) for letter, (at, first, last) in LETTERS.items()}
    out["M"] = cut(one_row(pages["panel calm"]), 17, 22)
    for letter, panel, first, last in (("C", "cloak", 0, 5), ("K", "cloak", 23, 28), ("H", "laughing", 23, 29), ("N", "laughing", 35, 41), ("G", "laughing", 42, 46),
                                       ("S", "staff", 0, 4), ("F", "staff", 23, 28), ("P", "spell", 5, 10)):
        out[letter] = cut(one_row(pages["panel " + panel]), first, last)
    return out


SMALL = small_letters()


def label(word, middle, top):
    _, wide = text_lines(word, SMALL, 0, 0, 1)
    return painted(INK_NEW) + text_lines(word, SMALL, middle - wide // 2, top, 1)[0]


def title():
    letters = {}
    for page, word in (("3_druid_sheet", "THEDRUID"), ("7_stormcaller_sheet", "THESTORMCALLER")):
        lines = dict(layers_of(os.path.join(SHEETS, page + ".macro")))["title"]
        # the color of the letters is the last one before the first stroke
        first = next(at for at, each in enumerate(lines) if each.startswith("use-tool"))
        color = [each.split()[1] for each in lines[:first] if each.startswith("foreground-color")][-1]
        pixels = dots(strokes_of(lines, color))
        found = glyphs(pixels, min(y for _, y in pixels))
        if len(found) != len(word):
            raise ValueError("the title of %s shows %d letters" % (page, len(found)))
        for letter, glyph in zip(word, found):
            letters.setdefault(letter, glyph)
    old = dict(OLD)["title"]
    bar = rows(strokes_of(old, "34244e"))
    left, top = 20, min(y for _, y in dots(strokes_of(old, INK)))
    new, wide = text_lines("THE DUELIST", letters, left, top, 2)
    return ["new-layer title"] + painted(INK_NEW) + new + painted(dressed.GREEN, [(left, min(bar)), (left + wide, min(bar)), (left + wide, max(bar)), (left, max(bar))])


def without_label(name):
    """A panel of the page with no label, in the new colors. The labels are below each frame."""
    lines, foot = dict(OLD)[name], {"panel casting": 410, "panel staff": 482, "panel spell": 384}[name]
    return ["new-layer " + name] + recolored([each for each in lines if not (each.startswith("use-tool") and min(int(word) for word in each.split()[2::2]) >= foot
                                                                            and len(set(each.split()[2::2])) == 1)], COLORS)


def eyes_on(mood, x, chin):
    """The brows and the eyes of a mood, over the calm face. The calm mouth goes away."""
    if mood == "calm":
        return []
    clean = painted(SKIN, [(x - 9, chin - 21), (x - 2, chin - 21), (x - 2, chin - 15), (x - 9, chin - 15)], [(x + 2, chin - 21), (x + 7, chin - 21), (x + 7, chin - 15), (x + 2, chin - 15)])
    clean += painted(SKIN_DARK, [(x + 8, chin - 21), (x + 9, chin - 21), (x + 9, chin - 15), (x + 8, chin - 15)]) + painted(SKIN, line([(x - 4, chin - 5), (x + 4, chin - 5)]))
    brow = {"angry": ((2, -18), (8, -21)), "shocked": ((2, -22), (8, -22)), "laughing": ((2, -20), (8, -21)), "casting": ((2, -19), (8, -20))}[mood]
    for side in (-1, 1):
        lift = -2 if mood == "casting" and side == 1 else 0
        clean += painted(HAIR, line([(x + side * brow[0][0], chin + brow[0][1] + lift), (x + side * brow[1][0], chin + brow[1][1] + lift)]))
        if mood == "laughing":
            clean += painted("3a2422", line([(x + 3 * side, chin - 16), (x + 5 * side, chin - 18), (x + 7 * side, chin - 16)]))
            continue
        high = 2.4 if mood == "shocked" else 0.6
        clean += painted("f4ece4", ellipse(x + 5 * side, chin - 17, 2.4, high, 12)) + painted("241a1c", [(x + 5 * side - (2 if mood == "casting" else 0), chin - 17)], [(x + 5 * side - (1 if mood == "casting" else 0), chin - 17)])
    return clean


def mouth_on(mood, x, chin):
    if mood == "calm":
        return []
    if mood == "angry":
        return painted("4a1c1c", [(x - 4, chin - 5), (x + 4, chin - 5), (x + 3, chin - 3), (x - 3, chin - 3)]) + painted("f4ece4", line([(x - 3, chin - 5), (x + 3, chin - 5)]))
    if mood == "shocked":
        return painted("4a1c1c", ellipse(x, chin - 4, 2.2, 2, 12))
    if mood == "laughing":
        return painted("4a1c1c", [(x - 5, chin - 6), (x + 5, chin - 6), (x + 3, chin - 2), (x - 3, chin - 2)]) + painted("f4ece4", line([(x - 4, chin - 6), (x + 4, chin - 6)]))
    return painted("7c3f38", line([(x - 3, chin - 4), (x + 2, chin - 5), (x + 5, chin - 7)]))


def mood_panel(at, mood):
    """His head in its panel, at a larger size."""
    middle, chin = 68 + 104 * at, 382

    def place(x, y):
        return middle + x * 1.75, chin + y * 1.75

    lines = neck(0, 0) + dressed.ruff(0, 0) + head_front(0, 0) + eyes_on(mood, 0, 0) + mouth_on(mood, 0, 0)
    if mood != "laughing":
        lines += painted(HAIR, line([(-5, -7), (-2, -8), (2, -8), (5, -7)]), line([(-7, -9), (-5, -7)]), line([(5, -7), (7, -9)]))
    lines += painted(HAIR, [(-2.5, -2), (2.5, -2), (1.5, 1), (0, 3), (-1.5, 1)]) + painted(HAIR_LIGHT, line([(-1, -1), (-1, 1)]))
    return prefixed(moved(lines + dressed.hat(0, -4 if mood == "shocked" else -1, 0), place), mood)


def prefixed(lines, prefix):
    """The lines with the view before the name of each layer. The studio takes a name with blanks in quotes."""
    return ['new-layer "%s: %s"' % (prefix, each[len("new-layer "):].strip('"')) if each.startswith("new-layer ") else each for each in lines]


def blades():
    """The rapier and the dirk, each in its panel."""
    out = without_label("panel staff")
    up = -math.pi / 2
    sword = blade("rapier", (0, 0), up, RAPIER, True) + knuckle_bow((0, 0), up)
    out += prefixed(moved(sword, lambda x, y: (592 + x * 1.2, 458 + y * 1.2)), "weapon") + ["deselect-all"] + label("RAPIER", 592, 485)
    out += without_label("panel spell")
    knife = blade("dirk", (0, 0), math.pi + 0.45, DIRK, False)
    return out + prefixed(moved(knife, lambda x, y: (728 + x * 1.4, 358 + y * 1.4)), "weapon") + ["deselect-all"] + label("DIRK", 699, 387)


def swatches():
    out = ["new-layer colors"]
    for at, (word, *tones) in enumerate(SWATCHES):
        left = 18 + 74 * at
        out += painted(INK_NEW, [(left, 432), (left + 69, 432), (left + 69, 475), (left, 475)])
        for place, tone in enumerate(tones):
            start = left + 2 + 22 * place
            out += painted(tone, [(start, 434), (start + 21, 434), (start + 21, 473), (start, 473)])
        out += label(word, left + 35, 483)
    return out


def sheet():
    page = dict(OLD)
    out = ["; duelist: drawn by rpx"] + [each for each in page[""] if not each.startswith(";")]
    for name in ("paper", "heights", "ground"):
        out += ["new-layer " + name] + recolored(page[name], COLORS)
    out += title()
    out += prefixed(dressed.standing(140, GROUND), "front") + prefixed(dressed.profile(384, GROUND), "side") + prefixed(dressed.standing(628, GROUND, True), "back")
    shoulders = dict(COLORS, **{"1c1430": dressed.GREEN})
    for at, mood in enumerate(MOODS):
        if mood == "casting":
            lines = without_label("panel casting")
            out += [each.replace(dressed.WINE_DARK, dressed.GREEN) for each in lines]
        else:
            out += ['new-layer "panel %s"' % mood] + recolored(page["panel " + mood], shoulders)
        out += mood_panel(at, mood) + ["deselect-all"]
    out += label("FENCING", 484, 413) + blades()
    return out + ['new-layer "panel cloak"'] + recolored(page["panel cloak"], COLORS) + swatches()


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], sheet())
