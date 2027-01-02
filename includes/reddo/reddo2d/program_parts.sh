# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# program_parts.sh: sourced by the build of each program of reddo, with TOP and CC set. It holds what the programs share.
# That is the body of the system for the window, the pads and the sound, with the libraries that it links. Then come the
# library of includes, and the link.
#
# A program calls reddo_target first, then reddo_library, then reddo_bundled, and reddo_linked last. The library goes into
# build/cli/<target>/library/library.a, and the programs of reddo share it. An owner of a program comes after the owners of
# includes, and thus each object of the library serves each program (platform_places.h).
source "$TOP/deps/export/includes/program/build_parts/library.sh"
source "$TOP/deps/window/includes/window/window_sources.sh"
source "$TOP/deps/export/includes/program/build_parts/lto_words.sh"
source "$TOP/deps/export/includes/program/build_parts/compile_objects.sh"
source "$TOP/includes/reddo/web/web_parts.sh"
# the rulesets of reddo2d, the web player, and the palettes and the templates of the pixel studio, which each program of
# reddo bundles
LIBRARY_FILES=(--files rulesets .rrs "$TOP/includes/reddo/reddo2d/rulesets" --files web_parts .part "$WEB_PARTS"
    --files palettes .hex "$TOP/includes/reddo/pixel/palettes" --files pixel_parts .part "$TOP/includes/reddo/pixel/parts"
    --files music_layouts .json "$TOP/ui/reddo_music/layouts")
source "$TOP/includes/reddo/reddo2d/pool_words.sh"
JOBS="${JOBS:-$(nproc 2> /dev/null || echo 4)}"

# The part of the window block that a program of reddo adds to those of the toolkit. A source that reads the block sees
# the same parts in the library and in the program
REDDO_WINDOW_WORDS=('-DBLOCK_PARTS_OWN(part_)=part_(DIALOG,1u)')
# a header of export or of window has its path under the includes of its repository
REDDO_FOLDER_WORDS=(-I "$TOP/includes" -I "$TOP/deps/export/includes" -I "$TOP/deps/window/includes")

# The commits of the folders under deps, as a word that no source reads. A new pin changes the words of a compile, and
# thus every object of the old one goes
pins_word() {
    local folder pins=""
    for folder in export window mmgr embedded_types; do
        pins="$pins$(git -C "$TOP/deps/$folder" rev-parse --short=12 HEAD 2> /dev/null)_"
    done
    PINS_WORD="-DREDDO_PINS=$pins"
}

# every source that a program of reddo links, into LIBRARY_SOURCES
library_sources_found() {
    local source
    export_sources_found
    window_sources_found
    LIBRARY_SOURCES=("${EXPORT_SOURCES[@]}" "${WINDOW_SOURCES[@]}")
    while IFS= read -r source; do
        LIBRARY_SOURCES+=("$source")
    done < <(find "$TOP/includes/reddo/physics" "$TOP/includes/reddo/audio" "$TOP/includes/reddo/reddo2d" \
                  "$TOP/includes/reddo/pixel" "$TOP/includes/reddo/music" "$TOP/includes/reddo/window" \
                  -name '*.c' -not -name '*_audio.c' | sort)
}

# This machine as HOST, the target $1 or this machine as TARGET, and the folder of its programs as OUT. Then come the
# sources of the body of the system as BODY_SOURCES, and the libraries that they link as LIBRARIES. Last come the end of
# the name of a program as SUFFIX, and the words of a compile as WORDS
reddo_target() {
    local audio="$TOP/includes/reddo/audio"
    local target_words=()
    case "$(uname -s)" in
        MINGW*|MSYS*|CYGWIN*)
            HOST="x86_64-pc-windows-msvc"; SUFFIX=".exe"
            window_body_of "$HOST"
            BODY_SOURCES=("${WINDOW_BODY[@]}" "$audio/windows_audio.c")
            LIBRARIES=(-lkernel32 -lws2_32 -lsynchronization -lsecur32 -lcrypt32 -lshell32 -ladvapi32 -luser32 -lole32 -luuid -lwinmm "${WINDOW_LIBRARIES[@]}") ;;
        Darwin)
            HOST="$(uname -m)-apple-darwin"; SUFFIX=""
            window_body_of "$HOST"
            BODY_SOURCES=("${WINDOW_BODY[@]}" "$audio/macos_audio.c")
            LIBRARIES=("${WINDOW_LIBRARIES[@]}" -framework CoreServices -framework Security
                       -framework AudioToolbox -framework CoreAudio -framework CoreMIDI) ;;
        *)
            HOST="$(uname -m)-unknown-linux-gnu"; SUFFIX=""
            if ldd --version 2>&1 | grep -qi musl; then
                HOST="$(uname -m)-alpine-linux-musl"
            fi
            window_body_of "$HOST"
            BODY_SOURCES=("${WINDOW_BODY[@]}" "$audio/linux_audio.c")
            LIBRARIES=(-nostdlib -static) ;;
    esac
    TARGET="${1:-$HOST}"
    # A Mac builds for iOS too, with the SDK of Xcode for the device or for the simulator. clang, CMake and the linker
    # read SDKROOT
    case "$TARGET" in
        *apple-ios*)
            local sdk=iphoneos
            case "$TARGET" in *-simulator) sdk=iphonesimulator ;; *) ;; esac
            SDKROOT="$(xcrun --sdk "$sdk" --show-sdk-path)"
            export SDKROOT
            window_body_of "$TARGET"
            BODY_SOURCES=("${WINDOW_BODY[@]}" "$audio/ios_audio.c")
            LIBRARIES=("${WINDOW_LIBRARIES[@]}" -framework Security -framework AudioToolbox -framework CoreMIDI) ;;
        *) ;;
    esac
    OUT="$TOP/build/cli/$TARGET"
    # A program of Linux links no C library, and thus no math call sets errno. Its window speaks X11 first. A
    # compositor of Wayland puts its own cursor over the window in a drag, and the pointer of reddo has to stay
    case "$TARGET" in *linux*) target_words=(-fno-math-errno -DLINUX_SYSTEM_X11_FIRST=1) ;; *) ;; esac
    vector_words_of "$TARGET"
    atomic_words_of "$TARGET"
    pins_word
    # A replay gives the same digest on each system. AArch64 always has a multiply and add in one step, and the compiler
    # makes one of a*b+c there. It rounds once, where x86-64 rounds twice, and thus no compile makes one
    WORDS=("$CC" "--target=$TARGET" -std=c11 -O2 -g -c -ffp-contract=off "$PINS_WORD" "${REDDO_FOLDER_WORDS[@]}" "${MMGR_LIBRARY_WORDS[@]}" "${REDDO_LIBRARY_REGION_WORDS[@]}"
           "${REDDO_WINDOW_WORDS[@]}" "${LTO_WORDS[@]}" ${VECTOR_WORDS[@]+"${VECTOR_WORDS[@]}"}
           ${ATOMIC_WORDS[@]+"${ATOMIC_WORDS[@]}"} ${target_words[@]+"${target_words[@]}"})
    mkdir -p "$OUT/library"
}

# The library of includes with MMgr for the target, and the bundler of what the code of includes reads from a program.
# Then comes the web player, which the bundler puts into a program. A program of Windows links no C runtime: ENTRY_WORDS
# hold its entry and the calls of memory that the compiler emits. The checks link the C runtime and take no ENTRY_WORDS
reddo_library() {
    # A Mac runs no program of iOS, and thus the bundler is that of its own library. Its build is a shell of its own,
    # which keeps the words of iOS as they are
    case "$TARGET" in
        *apple-ios*)
            ( unset SDKROOT; reddo_target ""; reddo_library ) || return 1 ;;
        *) ;;
    esac
    library_sources_found
    compile_objects "$OUT/library/objects" "${LIBRARY_SOURCES[@]}" || return 1
    mmgr_built "$TARGET"
    archived "$OUT/library/library.a" "${OBJECTS[@]}" "${MMGR_OBJECTS[@]}" ||
        { echo "  build failed: the library of reddo was not archived"; return 1; }
    case "$TARGET" in
        *apple-ios*)
            BUNDLER="$TOP/build/cli/$HOST/library/$(bin_named library_bundle)"
            ENTRY_WORDS=()
            return 0 ;;
        *) ;;
    esac
    # any other program of reddo builds on the machine that runs it, and so its bundler runs here
    BUNDLER="$OUT/library/$(bin_named library_bundle)$SUFFIX"
    ENTRY_WORDS=()
    case "$TARGET" in
        *windows*)
            windows_runtime_built "$OUT/library" ||
                { echo "  build failed: the entry of Windows did not compile"; return 1; }
            ENTRY_WORDS=(-nostdlib -Xlinker -NODEFAULTLIB "${WINDOWS_RUNTIME_OBJECTS[@]}") ;;
        *) ;;
    esac
    bundler_linked "$BUNDLER" "$OUT/library/library.a" "$EXPORT_TOP/includes/program/bundle/library_bundle.c" ||
        { echo "  build failed: the bundler of reddo did not link"; return 1; }
    web_parts_built
}

# What the program $1 gives the code of includes, into the C file BUNDLED: the catalog $2 of its commands, the notes $3 of
# its release, and the messages of each folder after them. The messages of includes/reddo go into each program
reddo_bundled() {
    local name="$1"
    shift
    BUNDLED="$OUT/${name}_bundled.c"
    library_bundled "$BUNDLER" "$BUNDLED" "$@" "$TOP/includes/reddo/messages" ||
        { echo "  build failed: the bundler did not write ${name}_bundled.c"; return 1; }
}

# The program $1 linked into OUT from the sources after $2, the body of the system and its pool, ahead of the library. $2
# is the header of its own owners, or empty for none. On Windows the program holds the icon of reddo, which the shell
# shows for its file and in the taskbar
reddo_linked() {
    local name="$1" owners="$2"
    shift 2
    local library_words=("${WORDS[@]}") link=(${LINK_WORDS[@]+"${LINK_WORDS[@]}"}) libraries=("${LIBRARIES[@]}")
    local word defined
    [ -n "$owners" ] && WORDS+=(-include "$owners")
    # the regions of reddo take the place of those of the library, in the pool and in the cellblock of MMgr alone
    for word in "${REDDO_REGION_WORDS[@]}"; do
        defined="${word%%=*}"
        WORDS+=("-U${defined#-D}" "$word")
    done
    compile_objects "$OUT/${name}_objects" "$@" "${BODY_SOURCES[@]}" "${REDDO_POOL_SOURCES[@]}" || return 1
    WORDS=("${library_words[@]}")
    case "$TARGET" in
        *windows*)
            ( cd "$TOP/includes/reddo/icon" && llvm-rc -no-preprocess -fo "$OUT/$name.res" reddo.rc ) ||
                { echo "  build failed: the resources of $name did not compile"; return 1; }
            libraries+=("$OUT/$name.res") ;;
        *) ;;
    esac
    listed_into "$OUT/$name.objects" "${OBJECTS[@]}"
    ( cd "$TOP" && "$CC" "--target=$TARGET" -g ${link[@]+"${link[@]}"} \
        ${ENTRY_WORDS[@]+"${ENTRY_WORDS[@]}"} -o "${OUT#"$TOP/"}/$name$SUFFIX" \
        "@${OUT#"$TOP/"}/$name.objects" "${OUT#"$TOP/"}/library/library.a" "${libraries[@]}" ) || return 1
    echo "$OUT/$name$SUFFIX"
}
