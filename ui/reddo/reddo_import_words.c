// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_import_words.c: the word `import` of reddo, which opens no window. `reddo import <file>...` imports each JSON
// or binary of Spine, and each PSD, as the menu Assets does (reddo_import_file.c). A file can be a path with wildcards,
// or a folder, which gives its JSON and its binary files (reddo_pattern.h). A file of Tiled or of Aseprite
// imports as a text (reddo_asset_text.c).
//
// `--merge <skeleton>` puts the animations of the files into that skeleton in place of an import (merge.h). A file can
// then be a skeleton of reddo too. Each `--animation <name>` picks one animation, and with none each of them goes. An
// animation whose name is there stays out, and `--replace` puts the new one in its place.
//
// `--onto <bone>` takes the file as a thing with one bone, as a sword (merge_onto.c). It goes on that bone of the
// skeleton with its images and its animations.
//
// `--rtp <folder>` gives a run-time package of RPG Maker, for the images that a project takes from it
// (reddo_asset_package.c).
//
// The skeleton changes only where its new text reads. A file that does not go does not stop the next one
#include "../../includes/reddo/reddo2d/answer.h"
#include "../../includes/reddo/reddo2d/merge.h"
#include "../../includes/reddo/reddo2d/psd_import.h"
#include "reddo.h"
#include "reddo_pattern.h"
#include "reddo_started.h"

// the files, and the animations that a run names, at most
#define REDDO_IMPORT_FILES 256u
#define REDDO_IMPORT_NAMES 64u
// the words of the program and of its command
#define REDDO_IMPORT_FIRST 2

// The words of a run. First come its files with their count, and the skeleton of a merge, EMBED_NULL for an import.
// Then come the animations that it names, and whether they replace. Last are the settings of a PSD
typedef struct
{
    const char *files[REDDO_IMPORT_FILES];
    unsigned int files_count;
    const char *merge;
    const char *limb;
    const char *onto;
    const char *names[REDDO_IMPORT_NAMES];
    unsigned int names_count;
    int replaces;
    Reddo2dPsdSettings settings;
} ReddoImportRun;

// the ends of the names of the files that a folder gives, those of Spine first
static const char *const s_ends[] = {".json", ".skel", ".skeleton"};
#define REDDO_IMPORT_SPINE 2u

// a run of reddo imports one time
static ReddoImportRun s_run;
static Reddo s_alone;

static int import_word_is(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = PATH_MAX_LEN) != 0;
}

// the words of `args` into `run`. 1, or 0 where they are those of no import
static int import_run_read(const ReddoWordsCfg *args, ReddoImportRun *run)
{
    EMBED_CALL(reddo2d_psd_import.begun, Reddo2dPsdImportCfg, .settings = &run->settings);
    int at = REDDO_IMPORT_FIRST;
    while (at < args->count)
    {
        const char *const word = args->words[at];
        const char *const value = ((at + 1) < args->count) ? args->words[at + 1] : EMBED_NULL;
        const int merges = import_word_is(word, "--merge");
        const int names = import_word_is(word, "--animation");
        const int limb = import_word_is(word, "--limb");
        const int onto = import_word_is(word, "--onto");
        if (import_word_is(word, "--rtp"))
        {
            if (value == EMBED_NULL)
            {
                return 0;
            }
            reddo_asset_package_set(value);
            at += 2;
        }
        else if (merges || names || limb || onto)
        {
            if ((value == EMBED_NULL) || (names && (run->names_count >= REDDO_IMPORT_NAMES)))
            {
                return 0;
            }
            run->merge = merges ? value : run->merge;
            run->limb = limb ? value : run->limb;
            run->onto = onto ? value : run->onto;
            run->names[run->names_count % REDDO_IMPORT_NAMES] =
                names ? value : run->names[run->names_count % REDDO_IMPORT_NAMES];
            run->names_count += names ? 1u : 0u;
            at += 2;
        }
        else if (import_word_is(word, "--replace"))
        {
            run->replaces = 1;
            at += 1;
        }
        else if (word[0] == '-')
        {
            const unsigned int taken = reddo_import_option(word, value, &run->settings);
            // an option of the open skeleton has no use here
            if ((taken == 0u) || (taken > 2u) || (run->settings.into != 0u))
            {
                return 0;
            }
            at += (int)taken;
        }
        else
        {
            if (run->files_count >= REDDO_IMPORT_FILES)
            {
                return 0;
            }
            run->files[run->files_count] = word;
            run->files_count += 1u;
            at += 1;
        }
    }
    const int picks =
        (run->names_count != 0u) || run->replaces || (run->limb != EMBED_NULL) || (run->onto != EMBED_NULL);
    return (run->files_count != 0u) && ((run->merge != EMBED_NULL) || !picks);
}

int reddo_file_refused(const char *path, unsigned int line, unsigned int answer)
{
    char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea refusal = mmgr_line_over(said, EMBED_SIZEOF(said));
    mmgr_line_put(&refusal, path);
    if (line != 0u)
    {
        mmgr_line_ch(&refusal, ':');
        mmgr_line_decimal(&refusal, line, 1u);
    }
    mmgr_line_put(&refusal, ": ");
    mmgr_line_put(&refusal, EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = answer));
    mmgr_line_ch(&refusal, '\n');
    (void)mmgr_line_finish(&refusal);
    EMBED_CALL(reddo_said, ReddoCfg, .text = said);
    return 0;
}

// the counts of the merge of the file at `path` said
static void import_merged_said(const char *path, const Reddo2dMergeCounts *counts)
{
    char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
    command_line_message_put(&(MessageCfg){
        .id = (counts->carried != 0u) ? "reddo.import-carried" : "reddo.import-merged",
        .out = &line,
        .names = (const char *const[]){"path"},
        .values = (const char *const[]){path},
        .count = 1u,
        .number_names = (const char *const[]){"added", "replaced", "kept", "lost"},
        .numbers = (const unsigned long long[]){counts->added, counts->replaced, counts->kept, counts->lost},
        .number_count = 4u});
    mmgr_line_ch(&line, '\n');
    (void)mmgr_line_finish(&line);
    EMBED_CALL(reddo_said, ReddoCfg, .text = said);
}

// The animations of the text `from`, that of the file at `path`, merged into the skeleton of the run. 1, or 0 with the
// reason said
static int import_text_merged(const char *path, Reddo2dMergeText from)
{
    char *into = EMBED_NULL;
    unsigned long long got = 0ULL;
    unsigned int answer =
        EMBED_CALL(reddo_file_read, ReddoFileCfg, .path = s_run.merge, .text_out = &into, .got_out = &got);
    unsigned int refused = REDDO2D_MERGE_INTO;
    unsigned int line = 0u;
    Reddo2dMergeCounts counts = {0u, 0u, 0u, 0u, 0u};
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    if (answer == REDDO2D_READ)
    {
        // the text is below REDDO2D_FILE_BYTES, as the read checks, and fits an unsigned int
        answer = EMBED_CALL(reddo2d_merge.animations, Reddo2dMergeCfg, .into = {into, (unsigned int)got}, .from = from,
                            .names_read = s_run.names, .names = s_run.names_count, .limb = s_run.limb,
                            .onto = s_run.onto, .replaces = s_run.replaces, .text_out = &text, .counts_out = &counts,
                            .refused_out = &refused, .line_out = &line, .owner = g_reddo_owner);
    }
    const int changes = (counts.added != 0u) || (counts.replaced != 0u);
    if ((answer == REDDO2D_READ) && changes)
    {
        const char *const bytes = platform_text_bytes(&text);
        const int written =
            (bytes != EMBED_NULL) && platform_file_written(s_run.merge, bytes, platform_text_size(&text));
        answer = written ? REDDO2D_READ : ((bytes != EMBED_NULL) ? REDDO2D_UNWRITTEN : REDDO2D_NO_CELL);
    }
    platform_text_ended(&text);
    if (into != EMBED_NULL)
    {
        g_platform_guard->buf_release(into, g_reddo_owner);
    }
    if (answer != REDDO2D_READ)
    {
        return reddo_file_refused((refused == REDDO2D_MERGE_FROM) ? path : s_run.merge, line, answer);
    }
    import_merged_said(path, &counts);
    return 1;
}

// The animations of the file at `path` merged. A skeleton of reddo gives its own text, and a file of Spine the text of
// its import. 1, or 0 with the reason said
static int import_file_merged(const char *path)
{
    if (reddo_path_ends(path, ".skeleton"))
    {
        char *text = EMBED_NULL;
        unsigned long long got = 0ULL;
        const unsigned int answer =
            EMBED_CALL(reddo_file_read, ReddoFileCfg, .path = path, .text_out = &text, .got_out = &got);
        // the text is below REDDO2D_FILE_BYTES, as the read checks, and fits an unsigned int
        const int merged = (answer == REDDO2D_READ)
                               ? import_text_merged(path, (Reddo2dMergeText){text, (unsigned int)got})
                               : reddo_file_refused(path, 0u, answer);
        if (text != EMBED_NULL)
        {
            g_platform_guard->buf_release(text, g_reddo_owner);
        }
        return merged;
    }
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    int merged = 0;
    if (reddo_import_text(&s_alone, path, &text))
    {
        const char *const bytes = platform_text_bytes(&text);
        // the text is under REDDO2D_FILE_BYTES, its bound, and fits an unsigned int
        merged = (bytes != EMBED_NULL)
                     ? import_text_merged(path, (Reddo2dMergeText){bytes, (unsigned int)platform_text_size(&text)})
                     : reddo_file_refused(path, 0u, REDDO2D_NO_CELL);
    }
    platform_text_ended(&text);
    return merged;
}

// the file at `path` merged, or imported with the settings of the run where it is a PSD
static int import_file_taken(const char *path)
{
    if (s_run.merge != EMBED_NULL)
    {
        return import_file_merged(path);
    }
    const int framed = reddo_frames_is(path) && !reddo_asset_sprite_is(path);
    if (reddo_asset_is(path))
    {
        // a file of Aseprite gives its text and the atlas for a game
        const int texted = reddo_asset_imported(path);
        return (!framed || reddo_frames_imported(path)) && texted;
    }
    if (framed)
    {
        return reddo_frames_imported(path);
    }
    const int layered = reddo_path_ends(path, ".psd") || reddo_path_ends(path, ".psb");
    return reddo_import_alone(&s_alone, path, layered ? &s_run.settings : EMBED_NULL);
}

// Each file that the path `path` names taken in the order of the names. 1, or 0 where one of them does not go, or where
// the path names none
static int import_files_taken(const char *path)
{
    const ReddoPatternCfg named = {.path = path};
    const int wild = reddo_pattern_is(&named);
    if (!wild && !platform_folder_is(path))
    {
        return import_file_taken(path);
    }
    ReddoPatternFiles files;
    // a pattern names its files itself, and a folder gives the files of Spine, and for a merge those of reddo too
    const unsigned int ends = REDDO_IMPORT_SPINE + ((s_run.merge != EMBED_NULL) ? 1u : 0u);
    const int listed = EMBED_CALL(reddo_pattern_listed, ReddoPatternCfg, .path = path, .ends_read = s_ends,
                                  .ends = wild ? 0u : ends, .files_out = &files, .owner = g_reddo_owner);
    int whole = listed && (files.count != 0u);
    if (!whole)
    {
        (void)reddo_file_refused(path, 0u, REDDO2D_UNREAD);
    }
    for (unsigned int at = 0u; at < files.count; at += 1u)
    {
        char file[PATH_MAX_LEN];
        const int fits = reddo_pattern_path(&files, at, file);
        // a merge does not take the skeleton into itself
        const int own = fits && (s_run.merge != EMBED_NULL) && import_word_is(file, s_run.merge);
        whole = (own || (fits ? import_file_taken(file) : reddo_file_refused(path, 0u, REDDO2D_TEXT_LONG))) && whole;
    }
    if (files.names != EMBED_NULL)
    {
        g_platform_guard->buf_release(files.names, g_reddo_owner);
    }
    return whole;
}

int reddo_imported(const ReddoWordsCfg *args)
{
    s_run = (ReddoImportRun){0};
    if (!import_run_read(args, &s_run))
    {
        reddo_message_said("reddo.import-usage");
        return 2;
    }
    // a path is from the folder at hand
    s_alone.root[0] = '.';
    s_alone.root[1] = '\0';
    s_alone.relative = "import";
    int whole = 1;
    for (unsigned int at = 0u; at < s_run.files_count; at += 1u)
    {
        whole = import_files_taken(s_run.files[at]) && whole;
    }
    return whole ? 0 : 1;
}
