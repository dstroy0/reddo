#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# icon_test.sh: the program that writes the icon file of reddo, which are the files of this folder. checks.sh builds and runs them from
# build/icon_test. The checks named after it run alone where any are
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
exec bash "$HERE/../../../check/checks.sh" "$HERE" icon_test "$@"
