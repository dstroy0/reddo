# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Put the arms and the hands of the hemomancer on another wizard.

    wizard_arms.py portrait|moves|page <in.macro> <out.macro>
    wizard_arms.py staffs <in.macro> <portrait.macro> <out.macro>

The wizards have one body, and thus one pair of arms is right for all of them. The colors come from the sleeves and the hands
of the wizard. The staff and the light in the open hand come nearer to the body, because the arms are shorter.
A wizard that has these arms is not a source: the script refuses such a macro.
"""

import sys

import hemomancer_arms as arms
import hemomancer_hands as hands
import hemomancer_parts as parts
from macro_layers import frames_of, layers_of, moved, recolored, shift

SPELLS = ("spell", "potion", "sparks", "light of the spell")
ON_STAFF = ("head of the staff", "light of the staff", "ring", "drips", "flare")


def colors_of(lines):
    return [line.split()[1] for line in lines if line.startswith("foreground-color ")]


def light(color):
    return sum(int(color[at:at + 2], 16) for at in (0, 2, 4))


def palette(layers):
    """The colors of the hemomancer, each with the color of this wizard. `layers` are the front layers by name."""
    # the first color of a layer is that of the layer before it
    cloth, front_cloth, skin = (colors_of(layers[name])[1:] for name in ("other sleeve", "sleeve", "other hand"))
    edge = next(line.split()[1] for line in layers["sleeve"] if line.startswith("outline "))
    tones = sorted(set(skin), key=light)
    trim = cloth[-1]
    dark = "%02x%02x%02x" % tuple(int(int(trim[at:at + 2], 16) * 0.66) for at in (0, 2, 4))
    return {parts.CLOTH_DARK: cloth[0], parts.CLOTH: cloth[2], parts.CLOTH_LIGHT: cloth[1], parts.CLOTH_DEEP: cloth[-2], parts.RIM: front_cloth[1], parts.BONE: trim,
            parts.BONE_DARK: dark, parts.EDGE: edge, parts.SKIN_DEEP: tones[0], parts.SKIN_DARK: tones[1], parts.SKIN: tones[-2], parts.SKIN_LIGHT: tones[-1], hands.NAIL: tones[-1]}


def colored(layers):
    """The layers, each with the color that it starts with. A layer with no color of its own has that of the layer before."""
    out, color = [], None
    for name, lines in layers:
        out.append((name, ["foreground-color " + color] + lines if color and name else lines))
        color = ([color] + colors_of(lines))[-1]
    return out


def split(lines):
    """Lines with their layers, as (name, lines)."""
    out = []
    for each in lines:
        if each.startswith("new-layer "):
            out.append((each[len("new-layer "):], []))
        else:
            out[-1][1].append(each)
    return out


def points(lines):
    """The places of the first large shape of a layer."""
    for line in lines:
        words = line.split()
        if words and words[0] == "use-tool" and len(words) > 12:
            return list(zip(map(float, words[1::2]), map(float, words[2::2])))
    raise ValueError("a layer has no shape")


def middle(lines):
    """The middle of the first shape of a layer."""
    place = points(lines)
    return tuple((min(each[at] for each in place) + max(each[at] for each in place)) / 2 for at in (0, 1))


def staff_top(lines):
    return min(points(lines), key=lambda place: place[1])


def front(layers, tones, down, body=0, hand=0, grip=(0, 0), across=0):
    """The layers of the front view.

    `down` is how far this picture is below a portrait, and `across` how far it is to the right. `body` and `hand` are how far
    the shoulders and the open hand are below their first place. `grip` is the move of the staff.
    """
    by_name, out = dict(layers), []
    for name, lines in layers:
        if name in ("other hand", "hand", "staff"):
            continue
        if name == "other sleeve":
            arm = arms.other_arm(moved(hands.open_hand(), shift(0, hand)), body, hand)
            out += split(recolored(moved(arm, shift(across, down)), tones))
        elif name == "sleeve":
            sleeve = arms.front_arm(["new-layer held"], body, grip[1])
            at = sleeve.index("new-layer held")
            out += split(recolored(moved(sleeve[:at], shift(across, down)) + moved(hands.front_palm(), shift(across + grip[0], down + grip[1])), tones))
            out.append(("staff", moved(by_name["staff"], shift(-14, 0))))
            out += split(recolored(moved(hands.front_fingers(), shift(across + grip[0], down + grip[1])) + moved(sleeve[at + 1:], shift(across, down)), tones))
        elif name in ON_STAFF:
            out.append((name, moved(lines, shift(-14, 0))))
        elif name in SPELLS:
            out.append((name, moved(lines, shift(12, 3))))
        else:
            out.append((name, lines))
    return out


def side(layers, tones, place, grip, body, nearer=7):
    """The layers of the side view. `place` is the move of the sheet to this picture, `grip` that of the hand, and `body` that
    of the shoulder. The staff is in the near hand, and thus in front of the robe. `nearer` is how far it comes to the body."""
    by_name, out = dict(layers), []
    held = [name for name in ("staff", "head of the staff") if name in by_name]
    for name, lines in layers:
        if name in held or name == "hand":
            continue
        if name == "sleeve":
            out += split(recolored(moved(hands.side_thumb(), shift(*grip)), tones))
            out += [(each, moved(by_name[each], shift(nearer, 0))) for each in held]
            shoulder = arms.SIDE_SHOULDER[0] + place, arms.SIDE_SHOULDER[1] + body
            arm = arms.side_arm(moved(hands.side_hand(), shift(*grip)), shoulder, (arms.SIDE_WRIST[0] + grip[0], arms.SIDE_WRIST[1] + grip[1]))
            out += split(recolored(arm, tones))
        elif name in ON_STAFF or name == "sparks":
            out.append((name, moved(lines, shift(nearer, 0))))
        else:
            out.append((name, lines))
    return out


def portrait(path):
    layers = colored(layers_of(path))
    low = 14 if "hedge_wizard" in path else 0
    out = []
    for name, lines in front(layers, palette(dict(layers)), low):
        out += (["new-layer " + name] if name else []) + lines
    return out


def moves(path):
    frames = [colored(frame) for frame in frames_of(path)]
    low = 14 if "hedge_wizard" in path else 0

    def view(frame, which):
        return [(name[len(which) + 1:], lines) for name, lines in frame if name.startswith(which + " ")]

    tones, firsts, there = palette(dict(view(frames[0], "front"))), {}, set()
    out = ["; %s: drawn by rpx" % path.replace("\\", "/").split("/")[-1][:-6], "new-sprite 256 304", "contour"]
    for number, frame in enumerate(frames):
        out += ["new-empty-frame"] if number else []
        out += [each for _, lines in frame for each in lines if each.startswith("frame-duration")]
        which = "front" if view(frame, "front") else "side"
        layers = view(frame, which)
        by_name = dict(layers)
        first = firsts.setdefault(which, by_name)
        body = round(middle(by_name["mantle"])[1] - middle(first["mantle"])[1])
        top, first_top = staff_top(by_name["staff"]), staff_top(first["staff"])
        if which == "front":
            hand = round(middle(by_name["other hand"])[1] - middle(first["other hand"])[1])
            drawn = front(layers, tones, 48 + low, body, hand, (round(top[0] - first_top[0]), round(top[1] - first_top[1])))
        else:
            # the hand is on the staff, at the height of the hand that it replaces
            across, high = middle(by_name["hand"])
            staff = points(by_name["staff"])
            near = [place[0] for place in staff if abs(place[1] - high) < 26] or [place[0] for place in staff]
            drawn = side(layers, tones, -254, (round((min(near) + max(near)) / 2 + 7 - 342), round(high) - 171), 17 + low + body)
        for name, lines in drawn:
            full = '"%s %s"' % (which, name)
            out += [("select-layer " if full in there else "new-layer ") + full] + [each for each in lines if not each.startswith("frame-duration")]
            there.add(full)
    with open(path, encoding="utf-8") as file:
        return out + [line.strip() for line in file if line.startswith("new-tag")]


def staffs(path, portrait_path):
    """A wizard with a staff that turns. The wizard is flat, the staff goes over them frame by frame, and the fingers go
    over the staff.

    The colors of the sleeves come from the portrait.
    """
    layers, low = colored(layers_of(path)), 14 if "hedge_wizard" in path else 0
    tones = palette(dict(colored(layers_of(portrait_path))))
    sleeve = arms.front_arm(["new-layer held"])
    at = sleeve.index("new-layer held")
    below = recolored(moved(sleeve[:at] + hands.front_palm() + sleeve[at + 1:], shift(0, low)), tones)
    fingers = recolored(moved(hands.front_fingers(), shift(0, low)), tones)
    out = []
    with open(path, encoding="utf-8") as file:
        whole = file.read().splitlines()
    # the frames and the strokes of the staff come after the last layer of the wizard
    tail = moved(whole[whole.index("new-frame"):], shift(-14, 0))
    for name, lines in layers:
        if name == "other sleeve":
            out += recolored(moved(arms.other_arm(hands.open_hand()), shift(0, low)), tones)
        elif name == "mantle":
            out += below + ["new-layer mantle"] + lines
        elif name == "hand":
            out += fingers
        elif name == "staff":
            # the strokes of the staff come with the frames at the end
            out += ["new-layer staff"] if "new-layer staff" not in out else []
        elif name == "other hand":
            continue
        elif name in ON_STAFF or name in SPELLS:
            out += ["new-layer " + name] + moved(lines, shift(-14, 0) if name in ON_STAFF else shift(12, 3))
        else:
            out += (["new-layer " + name] if name else []) + lines
    return out + tail


def page(path):
    """The character sheet: the three views, and the panel of the open hand."""
    layers, low = colored(layers_of(path)), 14 if "hedge_wizard" in path else 0
    views = {which: [(name[len(which) + 2:], lines) for name, lines in layers if name.startswith(which + ": ")] for which in ("front", "side", "back", "spell", "potion")}
    tones = palette(dict(views["front"]))

    def from_back(x, y):
        return 752 - x, y + 32 + low

    def in_panel(x, y):
        return 695 + (x - 60) * 1.3, 351 + (y - 126) * 1.3

    def back():
        out = []
        for name, lines in views["back"]:
            if name == "other sleeve":
                out += split(recolored(moved(arms.other_arm(hands.open_hand()), from_back), tones))
            elif name == "sleeve":
                out += split(recolored(moved(arms.front_arm(hands.back_hand()), from_back), tones))
            elif name in ("staff",) + ON_STAFF:
                out.append((name, moved(lines, shift(14, 0))))
            elif name in SPELLS:
                out.append((name, moved(lines, shift(-12, 3))))
            elif name not in ("hand", "other hand"):
                out.append((name, lines))
        return out

    def panel():
        out = []
        for name, lines in views["spell"] or views["potion"]:
            if name == "other sleeve":
                out += split(recolored(moved(arms.other_arm(hands.open_hand()), in_panel), tones))
            elif name != "other hand":
                out.append((name, lines))
        return out

    drawn = {"front": front(views["front"], tones, 32 + low, across=16), "side": side(views["side"], tones, 0, (0, low), low, 14), "back": back(), "spell": panel(), "potion": panel()}
    out, done = [], set()
    for name, lines in layers:
        which = name.split(": ")[0] if ": " in name else None
        if which not in drawn:
            out += (["new-layer " + name] if name else []) + lines
        elif which not in done:
            done.add(which)
            for part, strokes in drawn[which]:
                out += ["new-layer %s: %s" % (which, part)] + strokes
    return out


if __name__ == "__main__":
    kinds = {"portrait": portrait, "moves": moves, "page": page, "staffs": staffs}
    if len(sys.argv) < 4 or sys.argv[1] not in kinds or len(sys.argv) != (5 if sys.argv[1] == "staffs" else 4):
        sys.exit(__doc__)
    with open(sys.argv[2], encoding="utf-8") as source:
        if "inside of the other sleeve" in source.read():
            sys.exit("this wizard has the new arms: " + sys.argv[2])
    drawn_lines = kinds[sys.argv[1]](*sys.argv[2:-1])
    with open(sys.argv[-1], "w", encoding="utf-8", newline="\n") as macro:
        macro.write("\n".join(drawn_lines) + "\n")
