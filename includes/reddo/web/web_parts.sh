# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
# web_parts.sh: sourced by program_parts.sh, with TOP and CC set. It builds the web player, which the export of HTML
# puts into each page. The parts go into build/web/parts, and each program of reddo bundles that folder:
# - page.part is the page with its script, player.html of this folder.
# - module.part is the engine as a module of WebAssembly.
#
# The module needs a clang with the target wasm32, and wasm-ld. The clang of Xcode has no such target, and thus the module
# can have a compiler other than CC. Where the machine has none, the folder has no module.
# The export of HTML of that program is then a refusal with its reason (export_html.c)
WEB_FOLDER="$TOP/includes/reddo/web"
WEB_OUT="$TOP/build/web"
WEB_PARTS="$WEB_OUT/parts"
WEB_TARGET="wasm32-unknown-unknown"
# The word has 64 bits, as a pool of a word of 32 bits holds 8 MiB at most. The room of a ring then counts
# words of 32 bits. The pool of a page is smaller than that of a program, as the memory of a module is 4 GiB at most
WEB_REGION_WORDS=(-DEMBED_WORD_BITS=64 -DMMGR_RING_WORDS=128u -DMMGR_CARCER_REGIONS=1u -DMMGR_CARCER_REGION_BYTES=4194304u -DMMGR_CARCER_LARGE_REGION_BYTES=134217728u)

# the compiler of WebAssembly into WEB_CC, empty for none: CC, or else the first clang on PATH with the target
web_compiler_found() {
    local compiler
    WEB_CC=""
    while IFS= read -r compiler; do
        if "$compiler" --print-targets 2> /dev/null | grep -q wasm32; then
            WEB_CC="$compiler"
            return
        fi
    done < <(printf "%s\n" "$CC"; type -aP clang)
}

# the linker of WebAssembly into WEB_LINKER, on PATH or beside the compiler, empty for none
web_linker_found() {
    WEB_LINKER="$(command -v wasm-ld 2> /dev/null || true)"
    [ -n "$WEB_LINKER" ] || WEB_LINKER="$("$WEB_CC" -print-prog-name=wasm-ld 2> /dev/null || true)"
    [ -x "$WEB_LINKER" ] || WEB_LINKER="$(command -v "$WEB_LINKER" 2> /dev/null || true)"
}

# The ruleset of a skeleton as a table of one file, into the source $1. The module reads no other ruleset. The catalogs
# of the messages of includes/reddo follow it, in the order of their tags. The source keeps its time where the files are
# the same
web_rulesets_written() {
    local catalog count=0 rows=""
    {
        printf '#include "program/bundle/bundled_file.h"\n#include "reddo/reddo2d/rules.h"\n'
        printf '#include "text/messages/messages.h"\n'
        printf 'static const unsigned char s_skeleton[] = {\n'
        od -An -v -tx1 "$TOP/includes/reddo/reddo2d/rulesets/skeleton.rrs" | sed 's/\([0-9a-f][0-9a-f]\)/0x\1,/g'
        printf '};\nstatic const BundledFile s_rulesets[] = {{"skeleton", s_skeleton, sizeof(s_skeleton)}};\n'
        printf 'const BundledFile *bundled_rulesets(void)\n{\n    return s_rulesets;\n}\n'
        printf 'unsigned int bundled_rulesets_count(void)\n{\n    return 1u;\n}\n'
        for catalog in "$TOP"/includes/reddo/messages/*.json; do
            printf 'static const unsigned char s_catalog_%s[] = {\n' "$count"
            od -An -v -tx1 "$catalog" | sed 's/\([0-9a-f][0-9a-f]\)/0x\1,/g'
            printf '};\n'
            rows+="{\"$(basename "$catalog" .json)\", s_catalog_$count, sizeof(s_catalog_$count)}, "
            count=$((count + 1))
        done
        printf 'static const MessagesBundled s_messages[] = {%s};\n' "${rows%, }"
        printf 'const MessagesBundled *bundled_messages(void)\n{\n    return s_messages;\n}\n'
        printf 'unsigned int bundled_messages_count(void)\n{\n    return %su;\n}\n' "$count"
    } > "$1.now"
    cmp -s "$1.now" "$1" || cp "$1.now" "$1"
}

# The module linked from the engine, MMgr and the body of the system. The link takes the calls of web_player.c and
# what they reach alone
web_module_built() {
    local source newer="" object
    local program_words=("${WORDS[@]}") module="$WEB_OUT/module.wasm"
    local sources=("$WEB_FOLDER/web_files.c" "$WEB_FOLDER/web_platform.c" "$WEB_FOLDER/web_player.c"
        "$TOP/deps/export/includes/platform/platform_pool.c" "$TOP/deps/export/includes/platform/platform_carcer.c"
        "$WEB_OUT/rulesets.c")
    web_rulesets_written "$WEB_OUT/rulesets.c"
    # The list of the fonts of the system is no part of a page. platform_carcer.c holds the cellblock of MMgr whole
    while IFS= read -r source; do
        sources+=("$source")
    done < <(find "$TOP/includes/reddo/reddo2d" "$TOP/includes/reddo/physics" "$TOP/includes/reddo/audio" "$MMGR/src" \
                  "$TOP/deps/window/includes/graphics" "$TOP/deps/export/includes/graphics" \
                  "$TOP/deps/export/includes/base/arith" "$TOP/deps/export/includes/base/exact_types" \
                  "$TOP/deps/export/includes/base/ingest" "$TOP/deps/export/includes/text/messages" \
                  "$TOP/deps/export/includes/text/utf8" "$TOP/deps/export/includes/formats/cfg_json" \
                  "$TOP/deps/export/includes/codecs" "$TOP/deps/export/includes/formats/png" "$TOP/deps/export/includes/formats/jpeg" \
                  "$TOP/deps/export/includes/formats/webp" "$TOP/deps/export/includes/formats/vp8" \
                  "$TOP/deps/export/includes/formats/mp3" "$TOP/deps/export/includes/formats/ogg" \
                  -name '*.c' -not -name '*_audio.c' -not -name 'font_families.c' \
                  -not -name 'locus_carcerum.c' | sort)
    WORDS=("$WEB_CC" "--target=$WEB_TARGET" -std=c11 -O3 -msimd128 -mbulk-memory -ffreestanding -ffunction-sections
        -fdata-sections -c "$PINS_WORD" "${REDDO_FOLDER_WORDS[@]}" "${MMGR_LIBRARY_WORDS[@]}" "${WEB_REGION_WORDS[@]}"
        "${REDDO_WINDOW_WORDS[@]}")
    compile_objects "$WEB_OUT/objects" "${sources[@]}"
    source=$?
    WORDS=("${program_words[@]}")
    [ "$source" = 0 ] || return 1
    for object in "${OBJECTS[@]}" "${BASH_SOURCE[0]}"; do
        [ ! "$object" -nt "$module" ] || newer=1
    done
    [ -n "$newer" ] || return 0
    listed_into "$WEB_OUT/module.objects" "${OBJECTS[@]}"
    ( cd "$TOP" && "$WEB_LINKER" --no-entry --gc-sections --strip-all --stack-first -z stack-size=4194304 -O2 \
        -o "${module#"$TOP/"}" "@${WEB_OUT#"$TOP/"}/module.objects" )
}

# the parts of the web player into WEB_PARTS
web_parts_built() {
    mkdir -p "$WEB_PARTS"
    cmp -s "$WEB_FOLDER/player.html" "$WEB_PARTS/page.part" || cp "$WEB_FOLDER/player.html" "$WEB_PARTS/page.part"
    web_compiler_found
    [ -z "$WEB_CC" ] || web_linker_found
    if [ -z "$WEB_CC" ] || [ -z "$WEB_LINKER" ]; then
        echo "  the compiler has no WebAssembly, and this build exports no HTML"
        rm -f "$WEB_PARTS/module.part"
        return 0
    fi
    web_module_built || { echo "  build failed: the web player did not build"; return 1; }
    cmp -s "$WEB_OUT/module.wasm" "$WEB_PARTS/module.part" || cp "$WEB_OUT/module.wasm" "$WEB_PARTS/module.part"
}
