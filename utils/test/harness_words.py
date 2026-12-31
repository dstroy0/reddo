# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py docs words: the manual has each word that a person can write in a file, and no section is too long.

The words come from the tables of the readers: those of a `.game` file, of a `.skeleton` file, and of the settings of an export. The
labels of the window come from the messages of reddo and from the texts in its code. A word or a label that no page has is a finding.

A section of more than SECTION_LINES lines is a finding too. It gets a page of its own, and its old place gets a link. `docs ste`
runs this check."""

import glob
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from utils.tools import findroot  # noqa: E402

ROOT = findroot.root()
SECTION_LINES = 100
READERS = ("game*.c", "skeleton*.c", "play*.c", "export_settings.c")
# words of the code that no file has: `keyed` is the name of a record of the ruleset
INNER = {"keyed"}
# the longest label that stands in the manual as it is. A longer one is a sentence of a message
LABEL_BYTES = 34


def pages():
    """Each page of the manual and the README, with its text."""
    for path in sorted(glob.glob(os.path.join(ROOT, "docs", "**", "*.md"), recursive=True)) + [os.path.join(ROOT, "README.md")]:
        with open(path, encoding="utf-8") as handle:
            yield os.path.relpath(path, ROOT).replace("\\", "/"), handle.read()


def words_missing(text):
    """The words of the readers that the manual does not have, with their file."""
    known = set(re.findall(r"[A-Za-z_][A-Za-z0-9_]*", text)) | INNER
    for pattern in READERS:
        for path in sorted(glob.glob(os.path.join(ROOT, "includes", "reddo", "reddo2d", pattern))):
            with open(path, encoding="utf-8") as handle:
                code = re.sub(r"//[^\n]*", "", handle.read())
            for word in sorted(set(re.findall(r'"([A-Za-z][A-Za-z0-9_]{2,})"', code)) - known):
                yield "%s: the word `%s` is on no page" % (os.path.basename(path), word)


def labels_missing(text):
    """The labels of the window that the manual does not have. A label with a value in it is no whole text."""
    flat = re.sub(r"\s+", " ", re.sub(r"[`*]", "", text)).lower()
    with open(os.path.join(ROOT, "ui", "reddo", "messages", "en.json"), encoding="utf-8") as handle:
        messages = json.load(handle)["messages"]
    for path in sorted(glob.glob(os.path.join(ROOT, "ui", "reddo", "**", "*.c"), recursive=True)):
        with open(path, encoding="utf-8") as handle:
            code = re.sub(r"//[^\n]*|_Static_assert\([^;]*;", "", handle.read())
        name = os.path.basename(path)
        messages.update(("%s %s" % (name, label), label) for label in re.findall(r'"([A-Z][A-Za-z0-9 \'/&-]{2,33})"', code))
    for name, label in sorted(messages.items()):
        plain = re.sub(r"\s+", " ", label.strip().rstrip(".:\u2026")).lower()
        # a message that tells why a thing did not go begins with a small letter
        reason = label[:1].islower()
        if 2 < len(plain) <= LABEL_BYTES and not reason and "{" not in plain and plain not in flat:
            yield "%s: the label `%s` is on no page" % (name, label)


def sections_long(name, text):
    """The sections of a page with more lines than SECTION_LINES. A page of its own can be one section."""
    title, start, fenced = "", 0, False
    lines = text.split("\n")
    count = sum(line.startswith("## ") for line in lines)
    for at, line in enumerate(lines + ["## "]):
        fenced = fenced != line.startswith("```")
        if (line.startswith("## ") and not fenced) or at == len(lines):
            if at - start > SECTION_LINES and count > 1:
                yield "%s: the section `%s` has %d lines, %d at most" % (name, title or "the head", at - start, SECTION_LINES)
            title, start = line[3:], at


def cmd_words(_=None):
    """Each finding, and 1 where there is one."""
    all_pages = list(pages())
    text = "\n".join(each for _, each in all_pages)
    findings = list(words_missing(text)) + list(labels_missing(text))
    for name, each in all_pages:
        findings += sections_long(name, each)
    for finding in findings:
        print("words: " + finding)
    print("words: %d findings in %d pages" % (len(findings), len(all_pages)))
    return 1 if findings else 0
