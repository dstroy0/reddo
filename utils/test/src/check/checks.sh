#!/usr/bin/env bash
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# checks.sh: the checks of a folder of reddo, built and run, `checks.sh FOLDER RUN [name...]`. Each *_test.c of FOLDER is
# a program of its own, and it runs from build/RUN, one at a time. The checks named after RUN run alone where any are.
#
# The script builds the library that the programs of reddo share (program_parts.sh). The modules of window and of reddo
# compile again for the checks, as they read the clock that a check gives (test_clock.h). REDDO_CHECKS_PROGRAM names a
# program under ui/. Each check then links the sources of that program too, but not its main.c. The compiler is CC
# where the caller sets it, else clang.
#
# REDDO_SANITIZE=coverage builds the checks with the counters of gcov (harness.py reddo2d coverage). REDDO_SANITIZE=speed
# keeps the -O2 of the programs, for a check that measures time.
#
# REDDO_SANITIZE=undefined or REDDO_SANITIZE=address builds the checks and the code of reddo with that sanitizer of clang.
# Their objects and their programs then have folders of their own. The output of the check has the place of each fault in
# the source. After a fault of undefined behavior the check goes on. A program of Linux links no C library, and thus its
# checks stop at the first fault with no text
set -u
# the checks are guests of the machine: they run niced, below the work of the host
if [ -z "${REDDO_GUEST:-}" ]; then
    REDDO_GUEST=1 exec nice -n 9 bash "$0" "$@"
fi
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="$(cd "$HERE/../../../.." && pwd)"
CHECKS="$(cd "$1" && pwd)" || exit 1
RUN="$TOP/build/$2"
shift 2
CC="${CC:-clang}"
PROGRAM="${REDDO_CHECKS_PROGRAM:-}"
SANITIZE="${REDDO_SANITIZE:-}"
case "$SANITIZE" in
    "") ;;
    undefined | address | coverage | speed) RUN="${RUN}_$SANITIZE" ;;
    *) echo "  REDDO_SANITIZE is undefined, address, coverage or speed"; echo "test exit 1"; exit 1 ;;
esac
source "$TOP/includes/reddo/reddo2d/program_parts.sh"

reddo_target ""
reddo_library || { echo "test exit 1"; exit 1; }
# the catalog and the messages of the main program, which the code of includes reads in each check
reddo_bundled checks "$TOP/ui/reddo/commands.json" "$TOP/ui/release_notes.md" "$TOP/ui/reddo/messages" ||
    { echo "test exit 1"; exit 1; }
mkdir -p "$RUN"
# Each check saves its state in a new folder of its own. No check reads or writes the state of the reader, and no check
# reads what another saved
export REDDO_HOME="$RUN/home"
# the files of the open windows go there too, and imp finds no window of a check
export TABVLA_HOME="$REDDO_HOME"
# each git that a check starts signs no commit, whatever the reader's own git sets
export GIT_CONFIG_COUNT=2 GIT_CONFIG_KEY_0=commit.gpgsign GIT_CONFIG_VALUE_0=false
export GIT_CONFIG_KEY_1=core.autocrlf GIT_CONFIG_VALUE_1=false

TESTS=()
for named in "$@"; do
    if [ -f "$CHECKS/$named.c" ]; then
        TESTS+=("$CHECKS/$named.c")
    else
        TESTS+=("$CHECKS/${named}_test.c")
    fi
done
[ "${#TESTS[@]}" -gt 0 ] || TESTS=("$CHECKS"/*_test.c)

# what every check links ahead of the library: the modules that read the clock, the body of the system and the checks
SHARED=("${WINDOW_SOURCES[@]}" "${BODY_SOURCES[@]}" "$HERE/check.c" "$HERE/test_clock.c")
while IFS= read -r source; do
    SHARED+=("$source")
done < <(find "$TOP/includes/reddo" -name '*.c' -not -name '*_audio.c' -not -path '*/web/*' | sort)
PROGRAM_SOURCES=()
if [ -n "$PROGRAM" ]; then
    while IFS= read -r source; do
        [ "$source" = "$TOP/ui/$PROGRAM/main.c" ] || PROGRAM_SOURCES+=("$source")
    done < <(find "$TOP/ui/$PROGRAM" -name '*.c' | sort)
fi

# the words of the library, with -O1 for its -O2, the clock of the checks, and the owners of the main program
CHECK_WORDS=()
for word in "${WORDS[@]}"; do
    [ "$word" = -O2 ] && [ "$SANITIZE" != speed ] && word=-O1
    CHECK_WORDS+=("$word")
done
OBJECT_FOLDER="$TOP/build/check_objects"
SANITIZE_LINK=()
[ "$SANITIZE" != speed ] || OBJECT_FOLDER="${OBJECT_FOLDER}_speed"
if [ -n "$SANITIZE" ] && [ "$SANITIZE" != speed ]; then
    OBJECT_FOLDER="${OBJECT_FOLDER}_$SANITIZE"
    if [ "$SANITIZE" = coverage ]; then
        CHECK_WORDS+=(--coverage)
    else
        CHECK_WORDS+=("-fsanitize=$SANITIZE" -fno-omit-frame-pointer)
    fi
    case "$TARGET" in
        *linux*)
            # with no C library, the counts of a program of Linux go to their files through linux_gcov.c of export
            if [ "$SANITIZE" = coverage ]; then
                compile_objects "$OBJECT_FOLDER/counters" "$TOP/deps/export/utils/test/support/linux_gcov.c" ||
                    { echo "test exit 1"; exit 1; }
                SANITIZE_LINK=("${OBJECTS[@]}")
                CHECK_WORDS+=(-fprofile-update=atomic)
            else
                CHECK_WORDS+=("-fsanitize-trap=$SANITIZE")
            fi ;;
        # The linker of Windows finds the runtime of Visual Studio first, which another compiler made. Thus the runtime
        # of clang goes by its whole path. It reads the names of a fault through dbghelp
        *windows*)
            RUNTIMES="$(cygpath -m "$("$CC" -print-resource-dir)")/lib/windows"
            case "$SANITIZE" in
                coverage) SANITIZE_LINK=("$RUNTIMES/clang_rt.profile-x86_64.lib") ;;
                undefined) SANITIZE_LINK=("$RUNTIMES/clang_rt.ubsan_standalone-x86_64.lib" -ldbghelp) ;;
                *)
                    # the sanitizer puts room round each local, and the frames of a check then need a larger stack
                    SANITIZE_LINK=("$RUNTIMES/clang_rt.asan_dynamic-x86_64.lib" -ldbghelp -Wl,/stack:67108864
                        "-Wl,/wholearchive:$RUNTIMES/clang_rt.asan_static_runtime_thunk-x86_64.lib")
                    # the program finds the library of the runtime on PATH
                    PATH="$(cygpath -u "$RUNTIMES"):$PATH" ;;
            esac ;;
        *) [ "$SANITIZE" = coverage ] && SANITIZE_LINK=(--coverage) || SANITIZE_LINK=("-fsanitize=$SANITIZE") ;;
    esac
fi
CHECK_WORDS+=(-Dclock_milliseconds=test_clock_milliseconds -include "$TOP/ui/reddo/reddo_owners.h")
WORDS=("${CHECK_WORDS[@]}")
# a source of one check that does not compile stops that check alone
compile_objects "$OBJECT_FOLDER/modules" "${SHARED[@]}" ${PROGRAM_SOURCES[@]+"${PROGRAM_SOURCES[@]}"} "$BUNDLED" "${TESTS[@]}" || true
for source in "${SHARED[@]}" "$BUNDLED"; do
    object_of "$OBJECT_FOLDER/modules" "$source"
    [ ! -f "$OBJECT.failed" ] || { echo "test exit 1"; exit 1; }
done
# the pool of the programs of reddo takes the place of that of the library
WORDS=("${CHECK_WORDS[@]}")
for word in "${REDDO_REGION_WORDS[@]}"; do
    defined="${word%%=*}"
    WORDS+=("-U${defined#-D}" "$word")
done
compile_objects "$OBJECT_FOLDER/pool" "${REDDO_POOL_SOURCES[@]}" || { echo "test exit 1"; exit 1; }
POOL_OBJECTS=("${OBJECTS[@]}")

# the whole path of the source `$2` that the check `$1` includes, empty where it includes none of that name
included_path() {
    local relative
    relative="$(sed -nE "s|^#include \"([^\"]*/${2//./\\.})\"\$|\1|p" "$1" | head -1)"
    [ -z "$relative" ] || realpath -m "${1%/*}/$relative"
}

# Each check linked from its object, the shared objects and those of the program. A check that includes a source reads
# its static state, and the object of that source stays out. A check that does not build leaves its log and a mark
link_one() {
    local test="$1" name="$2" source object newer="" OBJECT
    local built="$RUN/$name$SUFFIX" objects=("${POOL_OBJECTS[@]}")
    local included
    included=" $(sed -nE 's|^#include "[^"]*/([A-Za-z0-9_]+\.c)"$|\1|p' "$test" | tr '\n' ' ')"
    : > "$RUN/$name.log"
    for source in "$test" "$BUNDLED" "${SHARED[@]}" ${PROGRAM_SOURCES[@]+"${PROGRAM_SOURCES[@]}"}; do
        case "$included" in
            *" ${source##*/} "*) [ "$(realpath -m "$source")" != "$(included_path "$test" "${source##*/}")" ] || continue ;;
            *) ;;
        esac
        object_of "$OBJECT_FOLDER/modules" "$source"
        if [ -f "$OBJECT.failed" ]; then
            cat "$OBJECT.log" >> "$RUN/$name.log"
            : > "$RUN/$name.failed"
        fi
        objects+=("$OBJECT")
    done
    [ ! -f "$RUN/$name.failed" ] || return 0
    if [ -f "$built" ] && [ "$(cat "$RUN/$name.taken" 2> /dev/null)" = "$(printf '%s\n' "${objects[@]}")" ]; then
        for object in "${objects[@]}" "$OUT/library/library.a" "${BASH_SOURCE[0]}"; do
            [ ! "$object" -nt "$built" ] || newer=1
        done
        [ -n "$newer" ] || return 0
    fi
    rm -f "$built"
    listed_into "$RUN/$name.objects" "${objects[@]}"
    ( cd "$TOP" && "$CC" "--target=$TARGET" -g ${LINK_WORDS[@]+"${LINK_WORDS[@]}"} \
        ${SANITIZE_LINK[@]+"${SANITIZE_LINK[@]}"} -o "${built#"$TOP/"}" "@${RUN#"$TOP/"}/$name.objects" \
        "${OUT#"$TOP/"}/library/library.a" "${LIBRARIES[@]}" ) > "$RUN/$name.log" 2>&1 || : > "$RUN/$name.failed"
    printf '%s\n' "${objects[@]}" > "$RUN/$name.taken"
}
# a link optimizes the whole program on all processors itself, and thus few links run at once
LINKS=$(( JOBS / 4 ))
[ "$LINKS" -ge 2 ] || LINKS=2
RUNNING=()
for test in "${TESTS[@]}"; do
    name="$(basename "$test" .c)"
    rm -f "$RUN/$name.failed"
    if [ "${#RUNNING[@]}" -ge "$LINKS" ]; then
        wait "${RUNNING[0]}"
        RUNNING=(${RUNNING[@]+"${RUNNING[@]:1}"})
    fi
    link_one "$test" "$name" &
    RUNNING+=("$!")
done
wait

# the checks run one at a time, in their order, as a check can open a window of its own. The script exits with 1
# where one of them fails
FAILED=0
for test in "${TESTS[@]}"; do
    name="$(basename "$test" .c)"
    echo "== $name"
    if [ -f "$RUN/$name.failed" ]; then
        echo "  build failed: $name did not compile"
        tail -20 "$RUN/$name.log"
        echo "test exit 1"
        FAILED=1
        continue
    fi
    rm -rf "$REDDO_HOME"
    mkdir -p "$REDDO_HOME"
    ( cd "$RUN" && "./$name$SUFFIX" )
    EXIT=$?
    echo "test exit $EXIT"
    [ "$EXIT" -eq 0 ] || FAILED=1
done
exit "$FAILED"
