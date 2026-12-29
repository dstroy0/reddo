# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py docs hotkeys: the page of the commands and their hotkeys, docs/reference/hotkeys.md.

The catalog ui/reddo/commands.json has each command and its keys. The command writes the page from the catalog and the
labels of ui/reddo/messages/en.json. The messages of reddo do not have the labels that each program shares. Such a
label is the command in words. `docs ste` compares the page with the catalog."""

import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from utils.tools import findroot  # noqa: E402

ROOT = findroot.root()
CATALOG = os.path.join(ROOT, "ui", "reddo", "commands.json")
MESSAGES = os.path.join(ROOT, "ui", "reddo", "messages", "en.json")
PAGE = os.path.join(ROOT, "docs", "reference", "hotkeys.md")
# the shared labels that are not the words of their commands
SHARED = {"menu.help.keys": "Keyboard Shortcuts", "menu.preferences.keys": "Keyboard Shortcuts"}

INTRO = """# Hotkeys and commands

Each command of reddo is here, with the keys that it has at the start. [Preferences](../window/preferences.md) gives a
command other keys. The last column has the name of the command for [another program](../window/door.md), and its
arguments.

A command of the menu Skeleton works on a skeleton. In animate mode, the keys of the playback go before the others.
"""


def labels_read():
    """The labels of the messages by their keys."""
    with open(MESSAGES, encoding="utf-8") as handle:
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


def page_text():
    """The text of the page: a table for each menu of the catalog that has a command."""
    labels = labels_read()
    with open(CATALOG, encoding="utf-8") as handle:
        menus = json.load(handle)["menus"]
    parts = [INTRO]
    for menu in menus:
        lines = list(rows(menu["items"], labels))
        if lines:
            title = labels.get(menu["title"], menu["title"].split(".")[-1].capitalize())
            parts.append("## %s\n\n| Command | Keys | Name |\n|---|---|---|\n%s\n" % (title, "\n".join(lines)))
    return "\n".join(parts)


def page_same():
    """0 where the page is that of the catalog, 1 where it is not."""
    if os.path.isfile(PAGE):
        with open(PAGE, encoding="utf-8") as handle:
            if handle.read() == page_text():
                return 0
    print("hotkeys: docs/reference/hotkeys.md differs from the catalog. Run harness.py docs hotkeys.")
    return 1


def cmd_hotkeys(_):
    """The page written from the catalog."""
    with open(PAGE, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(page_text())
    return 0
