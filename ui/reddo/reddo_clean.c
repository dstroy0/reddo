// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_clean.c: the word `clean` of reddo. `reddo clean <skeleton|pattern|folder>...` does Clean Up of each animation
// of each skeleton, and saves the skeleton, as the command line of Spine cleans a project (merge.h).
//
// A skeleton with no key to delete stays as it is, and its file gets no write. A skeleton that does not read is a
// refusal with its line, and the next one goes on
#include "../../includes/reddo/reddo2d/merge.h"
#include "reddo.h"
#include "reddo_pattern.h"
#include "reddo_started.h"

// the first word of the program that is a path
#define CLEAN_FIRST 2

// the count `keys` of the keys that went from the skeleton at `path` said
static void clean_said(const char *path, unsigned int keys)
{
    char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
    command_line_message_put(&(MessageCfg){.id = "reddo.cleaned",
                                           .out = &line,
                                           .names = (const char *const[]){"path"},
                                           .values = (const char *const[]){path},
                                           .count = 1u,
                                           .number_names = (const char *const[]){"keys"},
                                           .numbers = (const unsigned long long[]){keys},
                                           .number_count = 1u});
    mmgr_line_ch(&line, '\n');
    (void)mmgr_line_finish(&line);
    EMBED_CALL(reddo_said, ReddoCfg, .text = said);
}

// Clean Up of the skeleton at `path`. 1, or 0 with the reason said
static int clean_file(const char *path)
{
    char *into = EMBED_NULL;
    unsigned long long got = 0ULL;
    unsigned int line = 0u;
    unsigned int keys = 0u;
    unsigned int answer = EMBED_CALL(reddo_file_read, ReddoFileCfg, .path = path, .text_out = &into, .got_out = &got);
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    if (answer == REDDO2D_READ)
    {
        // the text is below REDDO2D_FILE_BYTES, as the read checks, and fits an unsigned int
        answer = EMBED_CALL(reddo2d_merge.cleaned, Reddo2dMergeCfg, .into = {into, (unsigned int)got},
                            .text_out = &text, .cleaned_out = &keys, .line_out = &line, .owner = g_reddo_owner);
    }
    if ((answer == REDDO2D_READ) && (keys != 0u))
    {
        const int written = platform_file_written(path, platform_text_bytes(&text), platform_text_size(&text));
        answer = written ? REDDO2D_READ : REDDO2D_UNWRITTEN;
    }
    platform_text_ended(&text);
    if (into != EMBED_NULL)
    {
        g_platform_guard->buf_release(into, g_reddo_owner);
    }
    if (answer != REDDO2D_READ)
    {
        return reddo_file_refused(path, line, answer);
    }
    clean_said(path, keys);
    return 1;
}

// Clean Up of each skeleton that `path` names. 1, or 0 where one of them does not go, or where the path names none
static int clean_path(const char *path)
{
    static const char *const s_ends[] = {".skeleton"};
    const ReddoPatternCfg named = {.path = path};
    if (!reddo_pattern_is(&named) && !platform_folder_is(path))
    {
        return clean_file(path);
    }
    ReddoPatternFiles files;
    const int listed = EMBED_CALL(reddo_pattern_listed, ReddoPatternCfg, .path = path, .ends_read = s_ends, .ends = 1u,
                                  .files_out = &files, .owner = g_reddo_owner);
    int whole = (listed && (files.count != 0u)) || reddo_file_refused(path, 0u, REDDO2D_UNREAD);
    for (unsigned int at = 0u; at < files.count; at += 1u)
    {
        char file[PATH_MAX_LEN];
        const int fits = reddo_pattern_path(&files, at, file);
        whole = (fits ? clean_file(file) : reddo_file_refused(path, 0u, REDDO2D_TEXT_LONG)) && whole;
    }
    if (files.names != EMBED_NULL)
    {
        g_platform_guard->buf_release(files.names, g_reddo_owner);
    }
    return whole;
}

int reddo_cleaned(const ReddoWordsCfg *args)
{
    int reads = args->count > CLEAN_FIRST;
    for (int at = CLEAN_FIRST; at < args->count; at += 1)
    {
        // the word has no option
        reads = reads && (args->words[at][0] != '-');
    }
    if (!reads)
    {
        reddo_message_said("reddo.clean-usage");
        return 2;
    }
    int whole = 1;
    for (int at = CLEAN_FIRST; at < args->count; at += 1)
    {
        whole = clean_path(args->words[at]) && whole;
    }
    return whole ? 0 : 1;
}
