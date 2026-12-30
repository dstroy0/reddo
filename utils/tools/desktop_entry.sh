#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# desktop_entry.sh: the entry of reddo for a Linux desktop, `desktop_entry.sh [--remove]`. The entry and its icon go into
# the folder of the person, XDG_DATA_HOME or ~/.local/share. It starts the reddo that build.sh made. The menu does not
# show the entry, as reddo starts with a file alone.
#
# A taskbar finds the icon of a window through the entry with the name of its program. A window of reddo has the name of
# its program, reddo. Without the entry, a taskbar such as that of a Raspberry Pi shows the icon of an unknown program.
set -eu
TOP="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
DATA="${XDG_DATA_HOME:-$HOME/.local/share}"
ENTRY="$DATA/applications/reddo.desktop"
ICON="$DATA/icons/hicolor/scalable/apps/reddo.svg"

if [ "${1:-}" = "--remove" ]; then
    rm -f "$ENTRY" "$ICON"
    exit 0
fi
PROGRAM="$TOP/build/cli/$(uname -m)-unknown-linux-gnu/reddo"
if [ ! -x "$PROGRAM" ]; then
    echo "desktop_entry.sh: there is no $PROGRAM. Run ui/reddo/build.sh first" >&2
    exit 1
fi
mkdir -p "$(dirname "$ENTRY")" "$(dirname "$ICON")"
cp "$TOP/docs/assets/favicon.svg" "$ICON"
printf "%s\n" "[Desktop Entry]" "Type=Application" "Name=reddo" "Comment=Skeletons and games in two dimensions" \
    "Exec=\"$PROGRAM\" %f" "Icon=$ICON" "StartupWMClass=reddo" "Terminal=false" "NoDisplay=true" "Categories=Graphics;2DGraphics;" >"$ENTRY"
echo "$ENTRY"
