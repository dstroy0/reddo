#!/usr/bin/env python3
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""
harness.py - the one entry point for the test suites of reddo.

    `harness.py docs ste`                 every technical document checked against ASD-STE100 (harness_docs.py).
    `harness.py source ...`               the C sources read by the compiler and the linker's tools (harness_build.py).
    `harness.py push`                     main rebased onto origin/main, the source table joined, and pushed (harness_push.py).
    `harness.py reddo2d check | reddo | demo | full`  the checks of the sprite engine and of reddo, its demo, and each
                                          with the window's checks and builds (harness_reddo2d.py).
    `harness.py window ...`               the released window started, ended, pictured, measured (harness_window.py).

Every invocation is a line of build/harness/harness.log: when it began, the command line, its exit code, its
seconds and its output's file. The harness keeps its output whole under build/harness/log/.
"""

import argparse
import os
import sys
import time
import traceback

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from utils.tools import findroot  # noqa: E402

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import harness_build  # noqa: E402
import harness_docs  # noqa: E402
import harness_push  # noqa: E402
import harness_reddo2d  # noqa: E402
import harness_window  # noqa: E402

ROOT = findroot.root()


def _subcommands(parser):
    """{name: subparser} for a parser's one subparser group."""
    for action in parser._actions:
        if isinstance(action, argparse._SubParsersAction):
            return action.choices
    return {}


def cmd_help(a):
    """Every command's own help in one call, or one command's."""
    subs = _subcommands(build_parser())
    if a.command:
        if a.command not in subs:
            print("no such command: %s (try `harness.py help`)" % a.command, file=sys.stderr)
            return 2
        subs[a.command].print_help()
        for name, nested in sorted(_subcommands(subs[a.command]).items()):
            print("\n### harness.py %s %s" % (a.command, name))
            print(nested.format_help().strip())
        return 0
    print(__doc__.strip())
    for name in sorted(subs):
        print("\n" + "-" * 78)
        print("### harness.py %s" % name)
        print(subs[name].format_help().strip())
        for nested_name, nested in sorted(_subcommands(subs[name]).items()):
            print("\n  ### harness.py %s %s" % (name, nested_name))
            print(nested.format_help().strip())
    return 0


def build_parser():
    ap = argparse.ArgumentParser(
        prog="harness.py",
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    sub = ap.add_subparsers(dest="group", required=True)

    p = sub.add_parser("help", help="every command's help in one call, or one command's")
    p.add_argument("command", nargs="?")
    p.set_defaults(fn=cmd_help)

    for module in (harness_build, harness_docs, harness_push, harness_reddo2d, harness_window):
        module.register(sub)
    return ap


LOG = os.path.join(ROOT, "build", "harness", "harness.log")
LOG_DIR = os.path.join(ROOT, "build", "harness", "log")


class Teed:
    """A stream written to the console and to the invocation's log alike."""

    def __init__(self, console, retained):
        self.console = console
        self.retained = retained

    def write(self, text):
        self.console.write(text)
        self.retained.write(text)

    def flush(self):
        self.console.flush()
        self.retained.flush()


def main():
    """The command run, its output kept under build/harness/log, and the invocation a line of build/harness/harness.log.
    The line gives when it began, the command line, its exit code, its seconds and its output's file."""
    ap = build_parser()
    a, extra = ap.parse_known_args()
    if extra and not getattr(a, "takes_extra", False):
        ap.error("unrecognized arguments: %s" % " ".join(extra))
    a.extra = extra
    os.makedirs(LOG_DIR, exist_ok=True)
    began = time.time()
    stamp = time.strftime("%Y%m%d-%H%M%S", time.localtime(began))
    name = "_".join(word for word in (a.group, getattr(a, "command", None)) if word)
    path = os.path.join(LOG_DIR, "%s_%s.log" % (stamp, name))
    words = " ".join(sys.argv[1:])
    console_out, console_err = sys.stdout, sys.stderr
    # the console shows the escape of a character that its code page has not, and the run goes on
    console_out.reconfigure(errors="backslashreplace")
    code = 1
    with open(path, "w", encoding="utf-8", errors="replace") as retained:
        retained.write("$ harness.py %s\n" % words)
        sys.stdout, sys.stderr = Teed(console_out, retained), Teed(console_err, retained)
        try:
            code = a.fn(a) or 0
        except BaseException:
            traceback.print_exc()
            raise
        finally:
            sys.stdout, sys.stderr = console_out, console_err
            with open(LOG, "a", encoding="utf-8") as log:
                log.write("%s\t%s\t%d\t%.0f\t%s\n" % (time.strftime("%Y-%m-%dT%H:%M:%S", time.localtime(began)), words, code, time.time() - began, os.path.relpath(path, ROOT).replace("\\", "/")))
    return code


if __name__ == "__main__":
    sys.exit(main())
