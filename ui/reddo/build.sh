#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# build.sh: reddo, `build.sh [target]`, into build/cli/<target>/ under its name in bin_names.tsv. It links its own
# sources with the library of includes that the programs of reddo share (program_parts.sh). The compiler is CC where the
# caller sets it, else clang.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../.." && pwd)"
CC="${CC:-clang}"
source "$TOP/includes/reddo/reddo2d/program_parts.sh"

reddo_target "${1:-}"
reddo_library || exit 1
NAME="$(bin_named reddo)"
# the catalog of the commands of reddo, and the messages of includes joined with those of reddo
reddo_bundled "$NAME" "$HERE/commands.json" "$TOP/ui/release_notes.md" "$HERE/messages" || exit 1
# reddo on Windows embeds its own manifest of long paths. Without it, Windows refuses a path of more than MAX_PATH units,
# and the path of the file can be PATH_MAX_LEN bytes
case "$TARGET" in
    *windows*) LIBRARIES+=(-Xlinker /MANIFEST:EMBED -Xlinker "/MANIFESTINPUT:$(cygpath -m "$HERE/long_paths.manifest")") ;;
    *) ;;
esac
SOURCES=("$BUNDLED")
while IFS= read -r source; do
    SOURCES+=("$source")
done < <(find "$HERE" -name '*.c' | sort)
reddo_linked "$NAME" "$HERE/reddo_owners.h" "${SOURCES[@]}" || exit 1
