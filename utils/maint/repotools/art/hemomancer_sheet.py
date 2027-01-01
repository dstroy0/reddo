# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the character sheet of the hemomancer: hemomancer_sheet.py <out.macro>

The page and the body are those of wizard 5. The letters of the new labels come from the labels of that page.
"""

import os
import sys

import hemomancer_arms as arms
import hemomancer_hands as hands
import hemomancer_parts as parts
import hemomancer_views as views
from hemomancer_portrait import ROOT, staff_shaft
from macro_layers import layers_of, moved, painted, recolored, shift, written

SHEETS = os.path.join(ROOT, "examples", "art", "character_sheets")
SOURCES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "wizard_sources")
OLD = layers_of(os.path.join(SOURCES, "5_necromancer_sheet.macro"))
CLOAKS = dict(layers_of(os.path.join(SOURCES, "2_pyromancer_sheet.macro")))
INK = "08060f"
COLORS = dict(parts.NEW_COLORS, **{
    "c6c5b6": "cdc7c0", "706f6b": "6d6663", "a09f95": "a39c96", "919087": "97908b",
    "43494b": "454954", "090815": "0c0b10", "281c3f": "1a1c23",
})
SWATCHES = {
    "1c1430": parts.CLOTH_DARK, "34244e": parts.CLOTH, "543c74": parts.CLOTH_LIGHT,
    "160f28": parts.BONE_DARK, "2a1c42": parts.BONE, "483264": "f6efdc",
    "0f0c18": parts.BLOOD_DARK, "2a2438": parts.BLOOD, "5a5274": parts.BLOOD_LIGHT,
    "8a6ab0": parts.RIM, "6aff8a": parts.BLOOD_LIGHT, "6aff7a": parts.BLOOD_WET,
}
NEW_LABELS = {"HAT": "TRIM", "HAIR": "BLOOD", "WOOD": "METAL"}
MOODS = ("calm", "angry", "shocked", "laughing", "casting")

# the parts of wizard 5 that the hemomancer does not have
GONE = ("beard", "moustache", "brows", "brow", "nose", "mouth", "jewel of the hood", "ear", "collar", "face", "hood",
        "head of the staff", "spell")




def from_back(x, y):
    """A place of the portrait in the view from the back, which is its mirror."""
    return 752 - x, y + 32


def in_panel(x, y):
    """A place of the portrait in the panel of the open hand."""
    return 695 + (x - 60) * 1.3, 351 + (y - 126) * 1.3


FRONT = shift(16, 32)


def old(name):
    """A layer of the page of wizard 5, in the colors of the hemomancer."""
    return ["new-layer " + name] + recolored(dict(OLD)[name], COLORS)


# The new parts that go in at the place of an old part. Each hand is in its sleeve, and the glass is in front of the collar
NEW = {
    "front: other sleeve": moved(arms.other_arm(hands.open_hand()), FRONT), "front: other hand": [],
    "front: spell": moved(parts.spell(), FRONT),
    "front: staff": [], "front: head of the staff": [], "front: hand": [],
    "front: sleeve": moved(arms.front_arm(hands.front_palm() + staff_shaft() + hands.front_fingers()), FRONT),
    "front: face": moved(parts.head() + parts.vessel() + parts.drips(), FRONT),
    "side: staff": hands.side_thumb() + moved(old("side: staff"), shift(14, 0)),
    "side: head of the staff": moved(parts.vessel(), lambda x, y: (528 - x, y + 32)),
    "side: sleeve": arms.side_arm(hands.side_hand()), "side: hand": [], "side: neck": [],
    "side: face": views.side_head() + views.side_collar(),
    "back: staff": moved(staff_shaft(), from_back), "back: head of the staff": moved(parts.vessel(), from_back),
    "back: other sleeve": moved(arms.other_arm(hands.open_hand()), from_back), "back: other hand": [],
    "back: spell": moved(parts.spell(), from_back),
    "back: sleeve": moved(arms.front_arm(hands.back_hand()), from_back), "back: hand": [],
    "spell: other sleeve": moved(arms.other_arm(hands.open_hand()), in_panel), "spell: other hand": [],
    "spell: spell": moved(parts.spell(), in_panel),
    "staff: head of the staff": moved(parts.vessel(), lambda x, y: (590 + (x - 186) * 1.56, 343 + (y - 28) * 1.56)),
}


def dots(lines):
    """The pixels of a text, from its strokes of one row each."""
    out = set()
    for each in lines:
        numbers = [int(word) for word in each.split()[1:]]
        xs, ys = numbers[::2], numbers[1::2]
        if min(ys) != max(ys):
            raise ValueError("a stroke of a text has more than one row: " + each)
        out |= {(x, ys[0]) for x in range(min(xs), max(xs) + 1)}
    return out


def glyphs(pixels, first_row):
    """The letters of a text, from left to right. The pixels of one letter touch, and two letters do not touch."""
    left, groups = set(pixels), []
    while left:
        group, near = set(), [left.pop()]
        while near:
            x, y = near.pop()
            group.add((x, y))
            for beside in [(x + across, y + down) for across in (-1, 0, 1) for down in (-1, 0, 1)]:
                if beside in left:
                    left.remove(beside)
                    near.append(beside)
        groups.append(group)
    out = []
    for group in sorted(groups, key=lambda each: min(x for x, _ in each)):
        first, last = min(x for x, _ in group), max(x for x, _ in group)
        out.append(({(x - first, y - first_row) for x, y in group}, last - first + 1))
    return out


def text_lines(word, letters, left, top, gap):
    """A word as strokes of one row each, and its width."""
    out, x = [], left
    for letter in word:
        if letter == " ":
            x += 3 * gap + 4
            continue
        pixels, wide = letters[letter]
        for row in sorted({y for _, y in pixels}):
            across = sorted(at for at, y in pixels if y == row)
            start = across[0]
            for at, here in enumerate(across):
                if at + 1 == len(across) or across[at + 1] != here + 1:
                    out.append("use-tool %d %d %d %d" % (x + start, top + row, x + here, top + row))
                    start = across[at + 1] if at + 1 < len(across) else None
        x += wide + gap
    return out, x - gap - left


def strokes_of(lines, color):
    """The strokes of one color."""
    out, now = [], None
    for each in lines:
        if each.startswith("foreground-color"):
            now = each.split()[1]
        elif each.startswith("use-tool") and now == color:
            out.append(each)
    return out


def rows(strokes):
    return [int(number) for each in strokes for number in each.split()[2::2]]


# the small letters touch. Each has its swatch label on the page of wizard 5, and its first and last column there
LETTERS = {"R": (1, 0, 5), "O": (1, 6, 10), "B": (1, 11, 16), "E": (1, 17, 22), "A": (2, 5, 10), "D": (5, 17, 22),
           "L": (6, 0, 4), "I": (6, 6, 9), "T": (6, 23, 28)}


def label_letters():
    """Each letter of the new labels, as its pixels and its width."""
    texts = {letter: (swatch_text(at), first, last) for letter, (at, first, last) in LETTERS.items()}
    calm = [each for each in strokes_of(dict(OLD)["panel calm"], INK) if len(set(each.split()[2::2])) == 1]
    texts["M"] = (calm, 17, 22)
    out = {}
    for letter, (strokes, first, last) in texts.items():
        pixels = dots(strokes)
        left, top = min(x for x, _ in pixels), min(y for _, y in pixels)
        out[letter] = ({(x - left - first, y - top) for x, y in pixels if first <= x - left <= last}, last - first + 1)
    return out


def swatch_text(at):
    """The strokes of the label under the swatch with this number, from the left."""
    left = 18 + 74 * at
    return [each for each in strokes_of(dict(OLD)["colors"], INK)
            if len(set(each.split()[2::2])) == 1 and left - 4 <= int(each.split()[1]) < left + 70]


def title():
    lines = dict(OLD)["title"]
    strokes = strokes_of(lines, INK)
    pixels = dots(strokes)
    top = min(y for _, y in pixels)
    found = glyphs(pixels, top)
    word = "THENECROMANCER"
    if len(found) != len(word):
        raise ValueError("the title shows %d letters" % len(found))
    letters = {}
    for letter, glyph in zip(word, found):
        letters.setdefault(letter, glyph)
    left = min(x for x, _ in pixels)
    new, wide = text_lines("THE HEMOMANCER", letters, left, top, 2)
    bar = strokes_of(lines, "34244e")
    bar_rows = rows(bar)
    return ["new-layer title"] + painted(INK_NEW) + new + \
        painted(parts.CLOTH, [(left, min(bar_rows)), (left + wide, min(bar_rows)), (left + wide, max(bar_rows)), (left, max(bar_rows))])


INK_NEW = parts.NEW_COLORS[INK]


def colors():
    """The swatches, with new labels for the colors that only the hemomancer has."""
    lines = dict(OLD)["colors"]
    letters = label_letters()
    gone, new = [], []
    for at, word in ((2, "HAT"), (3, "HAIR"), (5, "WOOD")):
        text = swatch_text(at)
        gone += text
        pixels = dots(text)
        left, right = min(x for x, _ in pixels), max(x for x, _ in pixels)
        label = NEW_LABELS[word]
        _, wide = text_lines(label, letters, 0, 0, 1)
        new += text_lines(label, letters, (left + right + 1 - wide) // 2, min(y for _, y in pixels), 1)[0]
    kept = [each for each in lines if each not in gone]
    return ["new-layer colors"] + recolored(kept, dict(COLORS, **SWATCHES)) + painted(INK_NEW) + new


def prefixed(lines, prefix):
    return ["new-layer %s %s" % (prefix, each[len("new-layer "):]) if each.startswith("new-layer ") else each for each in lines]


def sheet():
    out = ["; 10_hemomancer: drawn by rpx"]
    done = set()

    def once(key, lines):
        """New parts go in where the first of the old parts was."""
        if key in done:
            return []
        done.add(key)
        return lines

    for name, lines in OLD:
        view, _, part = name.partition(": ")
        if name == "":
            out += [each for each in lines if not each.startswith(";")]
        elif name == "title":
            out += title()
        elif name == "colors":
            out += colors()
        elif name == "heights":
            out += ["new-layer heights"] + moved(recolored(lines, COLORS), lambda x, y: (x, 79 if y == 68 else y))
        elif name in NEW:
            out += prefixed(NEW[name], view + ":")
        elif part == "cloak":
            out += ["new-layer " + name] + recolored(CLOAKS[name], COLORS, parts.FLAMES)
        elif part not in GONE:
            # the collar goes behind the mantle, and the lapels go over it
            if name == "front: mantle":
                out += prefixed(moved(parts.collar_back(), FRONT), "front:")
            out += ["new-layer " + name] + recolored(lines, COLORS)
            if name == "side: mantle":
                out += prefixed(views.side_neck(), "side:")
            if name == "front: mantle":
                out += prefixed(moved(parts.neck() + parts.lapels(), FRONT), "front:")
        elif part == "ear":
            if view in MOODS:
                out += once(view, panel(view))
        elif view == "back" and part == "collar":
            out += once("back", prefixed(moved(views.back_head() + views.back_collar(), from_back), "back:"))
        # a closed panel ends its selection after its last part
        if "deselect-all" in lines and (part in GONE or name in NEW):
            out += ["deselect-all"]
    return out


def panel(mood):
    left = 68 + 104 * MOODS.index(mood)

    def place(x, y):
        return left + (x - 124) * 1.35, 359 + (y - 69) * 1.35

    return prefixed(moved(parts.collar_back() + parts.neck() + parts.lapels() + parts.head(mood), place), mood + ":")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], sheet())
