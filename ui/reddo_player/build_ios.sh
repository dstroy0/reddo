#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# build_ios.sh: a game as an app of iOS and iPadOS, `build_ios.sh <target> <game>`. The target is an iOS triple, as
# arm64-apple-ios17.4, or arm64-apple-ios17.4-simulator for the simulator. It needs a Mac with Xcode.
#
# The app goes into build/cli/<target>/reddo_player.app. It holds the player, the pack of the game beside it and the
# Info.plist. For a device, build/cli/<target>/reddo_player.ipa holds the app too. The app has no signature, and a
# device installs it only after a person signs it
set -eu
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../.." && pwd)"
TARGET="$1"
GAME="$2"
OUT="$TOP/build/cli/$TARGET"
APP="$OUT/reddo_player.app"
HOST_OUT="$TOP/build/cli/$(uname -m)-apple-darwin"

case "$TARGET" in
    *apple-ios*-simulator) PLATFORM=iPhoneSimulator ;;
    *apple-ios*) PLATFORM=iPhoneOS ;;
    *) echo "  build failed: $TARGET is no target of iOS"; exit 1 ;;
esac
MINIMUM="${TARGET#*apple-ios}"
MINIMUM="${MINIMUM%-simulator}"

# reddo of this machine writes the pack
bash "$TOP/ui/reddo/build.sh"
bash "$HERE/build.sh" "$TARGET"
rm -rf "$APP" "$OUT/Payload" "$OUT/reddo_player.ipa"
mkdir -p "$APP"
cp "$OUT/reddo_player" "$APP/reddo_player"
"$HOST_OUT/reddo" package "$GAME" "$APP/reddo_player.pack"
sed -e "s/@PLATFORM@/$PLATFORM/" -e "s/@MINIMUM@/$MINIMUM/" "$HERE/Info.plist" > "$APP/Info.plist"
plutil -lint "$APP/Info.plist"
if [ "$PLATFORM" = iPhoneOS ]; then
    mkdir "$OUT/Payload"
    cp -R "$APP" "$OUT/Payload/"
    ( cd "$OUT" && zip -q -r reddo_player.ipa Payload )
    rm -rf "$OUT/Payload"
fi
echo "$APP"
