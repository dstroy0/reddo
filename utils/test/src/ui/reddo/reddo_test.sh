#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# reddo_test.sh: the checks of the main program and of its editor, each *_test.c here. checks.sh builds them and runs
# them from build/reddo_test. The checks named after it run alone where any are
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REDDO_CHECKS_PROGRAM=reddo exec bash "$HERE/../../check/checks.sh" "$HERE" reddo_test "$@"
