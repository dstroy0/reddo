// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// main.c: the entry of reddo, its pool, and the text of a refusal. The words `bake <skeleton|game> <folder>` bake the
// sheets and open no window (reddo_bake.c), and `package` makes one file of a game (reddo_game_package.c). Each other
// word runs the program (reddo.c). An export, a pack and an unpack
// take the arguments of the variable REDDO_ARGS too (reddo_shared.c)
#include "console.h"
#include "program/command_line/saved_setting.h"
#include "reddo.h"
#include "reddo_settings.h"
#include "reddo_shared.h"

// The pool of reddo, the regions of the temporary tier among them. The editor keeps each page of the bake of its
// skeleton, and a large skeleton of Spine gives 1 GiB of pages. A bake after an edit makes its pages before the store
// gives back the last ones. Thus two bakes have to fit. The system gives a page only where reddo writes it
#define REDDO_POOL_BYTES (3ULL << 30u)

// the pool of reddo, which takes no size and no setting of another program
unsigned long long program_pool_bytes(int count, char **words)
{
    (void)count;
    (void)words;
    return REDDO_POOL_BYTES - (unsigned long long)MMGR_CARCER_REGION_AREA;
}

void reddo_said(const ReddoCfg *args)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->text, .cap = ERR_MSG_MAX_LEN);
    EMBED_CALL(query_errors_internal.terminal_write, QueryErrorsCtx, .errors = 0, .text = args->text, .length = length);
}

int reddo_refused(const ReddoCfg *args)
{
    const Reddo *const reddo = args->reddo;
    char text[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea said = mmgr_line_over(text, EMBED_SIZEOF(text));
    command_line_message_put(&(MessageCfg){
        .id = "reddo.refused",
        .out = &said,
        .names = (const char *const[]){"path", "reason"},
        .values = (const char *const[]){(reddo->relative != EMBED_NULL) ? reddo->relative : "", args->text},
        .count = 2u});
    mmgr_line_ch(&said, '\n');
    const embed_word length = mmgr_line_finish(&said);
    EMBED_CALL(reddo_said, ReddoCfg, .text = text);
    EMBED_CALL(reddo_console.put, ReddoConsoleCfg, .text = text, .length = length);
    args->reddo->owed = 1;
    return 1;
}

// The run `run` of the words `args` with the shared arguments among them. The answer is the exit of the program
static int main_shared(const ReddoWordsCfg *args, int (*run)(const ReddoWordsCfg *args))
{
    // a program has one run
    // the text has room for the longest variable, and the join refuses one that is too long
    static char s_text[QUERY_ENVIRONMENT_MAX_LEN];
    static char s_bytes[REDDO_SHARED_BYTES];
    static char *s_words[REDDO_SHARED_WORDS];
    if (!reddo_setting_read(REDDO_SHARED_NAME, s_text, EMBED_SIZEOF(s_text)))
    {
        return run(args);
    }
    const ReddoWordsCfg joined = {EMBED_CALL(reddo_shared_joined, ReddoSharedCfg, .text = s_text, .count = args->count,
                                             .words = args->words, .words_out = s_words, .bytes_out = s_bytes),
                                  s_words};
    if (joined.count == 0)
    {
        reddo_message_said("reddo.args-refused");
        return 2;
    }
    return run(&joined);
}

int program_main(int word_count, char **words)
{
    (void)pool_made(POOL_BYTES);
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    // each part that reads the commands says why they do not read
    (void)saved_setting_language(&(SavedSettingCfg){.err_msg = &why});
    const ReddoWordsCfg given = {word_count, words};
    // a word of the command line can come before the question for help
    for (int at = 1; (at < word_count) && (at < 3); at += 1)
    {
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[at], .other = "--help", .cap = EMBED_SIZEOF("--help")))
        {
            reddo_usage_said();
            return 0;
        }
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "bake", .cap = EMBED_SIZEOF("bake")))
    {
        return reddo_baked(&given);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "export", .cap = EMBED_SIZEOF("export")))
    {
        return main_shared(&given, reddo_exported);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "pack", .cap = EMBED_SIZEOF("pack")))
    {
        return main_shared(&given, reddo_packed);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "package", .cap = EMBED_SIZEOF("package")))
    {
        return reddo_game_packaged(&given);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "unpack", .cap = EMBED_SIZEOF("unpack")))
    {
        return main_shared(&given, reddo_unpacked);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "import", .cap = EMBED_SIZEOF("import")))
    {
        return reddo_imported(&given);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "clean", .cap = EMBED_SIZEOF("clean")))
    {
        return reddo_cleaned(&given);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "mix", .cap = EMBED_SIZEOF("mix")))
    {
        return reddo_mixed(&given);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "turn", .cap = EMBED_SIZEOF("turn")))
    {
        return reddo_turned(&given);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "rig", .cap = EMBED_SIZEOF("rig")))
    {
        return reddo_rigged(&given);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "measure", .cap = EMBED_SIZEOF("measure")))
    {
        return reddo_measured(&given);
    }
    return reddo_ran(&given);
}
