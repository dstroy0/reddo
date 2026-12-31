# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py docs hotkeys: the pages of the commands and their hotkeys. They are docs/reference/hotkeys.md for reddo and
docs/reference/pixel_commands.md for the pixel studio.

A menu with more than PAGE_ROWS commands has a page of its own, such as hotkeys_skeleton.md, and the first page links to it.

The catalog commands.json of a program has each command and its keys. The command writes a page from the catalog and the
labels of the messages/en.json beside it. The messages of a program do not have the labels that each program shares.
Such a label is the command in words. `docs ste` compares each page with its catalog."""

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from utils.tools import findroot  # noqa: E402

ROOT = findroot.root()
# the shared labels that are not the words of their commands
SHARED = {"menu.help.keys": "Keyboard Shortcuts", "menu.preferences.keys": "Keyboard Shortcuts"}

INTRO = """# Hotkeys and commands

Each command of reddo is here, with the keys that it has at the start. [Preferences](../window/preferences.md) gives a
command other keys. The last column has the name of the command for [another program](../window/door.md), and its
arguments.

A command of the menu Skeleton works on a skeleton. In animate mode, the keys of the playback go before the others.
"""

INTRO_PIXEL = """# Commands of the pixel studio

Each command of [the pixel studio](../pixel/index.md) is here, with its keys. The last column has the name of the command
for the command line and for a macro, and its arguments. An argument in square brackets can stay away.
"""

# each page, with the folder of its program and its first lines
PAGES = (("hotkeys.md", "reddo", INTRO), ("pixel_commands.md", "reddo_pixel", INTRO_PIXEL))


# the commands of a menu at most that stand on the page of all of them
PAGE_ROWS = 90


def page_path(name):
    """The path of the page `name`."""
    return os.path.join(ROOT, "docs", "reference", name)


def labels_read(program):
    """The labels of the messages of `program` by their keys."""
    with open(os.path.join(ROOT, "ui", program, "messages", "en.json"), encoding="utf-8") as handle:
        return {**SHARED, **json.load(handle)["messages"]}


def cell(text):
    """The text as a cell of a table: a bar parts no cell there."""
    return text.replace("|", "\\|")


def code(text):
    """The text as code in a cell, or nothing for an empty text. A bar between two words becomes `or`."""
    return "`%s`" % text.replace("|", " or ") if text else ""


def named(item, labels):
    """The label of an item, or its command in words where the messages have none."""
    words = item.get("command", item["label"].split(".")[-1]).replace("reddo-", "").replace("-", " ")
    return labels.get(item["label"], words.title())


def rows(items, labels, before=""):
    """The rows of the items of a menu. An item of a menu in the menu has the name of that menu before its own."""
    for item in items:
        if not isinstance(item, dict) or "label" not in item:
            continue
        name = before + named(item, labels)
        if "items" in item:
            yield from rows(item["items"], labels, name + " > ")
            continue
        keys = " or ".join("`%s`" % item[key] for key in ("keys", "also") if item.get(key))
        yield "| %s | %s | %s |" % (cell(name), keys, code((item["command"] + " " + item.get("args", "")).strip()))


def pages_of(name, program, intro):
    """The pages of `program`, each with its name and its text: a table for each menu of its catalog that has a command."""
    labels = labels_read(program)
    with open(os.path.join(ROOT, "ui", program, "commands.json"), encoding="utf-8") as handle:
        menus = json.load(handle)["menus"]
    parts, more = [intro], []
    for menu in menus:
        lines = list(rows(menu["items"], labels))
        if lines:
            title = labels.get(menu["title"], menu["title"].split(".")[-1].capitalize())
            table = "| Command | Keys | Name |\n|---|---|---|\n%s\n" % "\n".join(lines)
            if len(lines) <= PAGE_ROWS:
                parts.append("## %s\n\n%s" % (title, table))
                continue
            other = name.replace(".md", "_%s.md" % title.lower().replace(" ", "_"))
            parts.append("## %s\n\nThis menu has %d commands. [Commands of the menu %s](%s) has them.\n" % (title, len(lines), title, other))
            head = "# Commands of the menu %s\n\nThis page goes on from [the other menus](%s), and its columns are the same.\n" % (title, name)
            more.append((other, head + "\n" + table))
    return [(name, "\n".join(parts))] + more


def page_same():
    """0 where each page is that of its catalog, 1 where one is not."""
    code_out = 0
    for name, text in (page for program in PAGES for page in pages_of(*program)):
        same = False
        if os.path.isfile(page_path(name)):
            with open(page_path(name), encoding="utf-8") as handle:
                same = handle.read() == text
        if not same:
            print("hotkeys: docs/reference/%s differs from the catalog. Run harness.py docs hotkeys." % name)
            code_out = 1
    return code_out


def cmd_hotkeys(_):
    """The pages written from the catalogs."""
    for name, text in (page for program in PAGES for page in pages_of(*program)):
        with open(page_path(name), "w", encoding="utf-8", newline="\n") as handle:
            handle.write(text)
    return 0
