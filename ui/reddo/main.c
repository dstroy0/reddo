// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// main.c: the entry of reddo, its pool, and the text of a refusal. The words `bake <skeleton|game> <folder>` bake the
// sheets and open no window (reddo_bake.c). Each other word runs the program (reddo.c)
#include "console.h"
#include "reddo.h"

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

int program_main(int word_count, char **words)
{
    (void)pool_made(POOL_BYTES);
    const ReddoWordsCfg given = {word_count, words};
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "bake", .cap = EMBED_SIZEOF("bake")))
    {
        return reddo_baked(&given);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "export", .cap = EMBED_SIZEOF("export")))
    {
        return reddo_exported(&given);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "pack", .cap = EMBED_SIZEOF("pack")))
    {
        return reddo_packed(&given);
    }
    if ((word_count >= 2) &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[1], .other = "unpack", .cap = EMBED_SIZEOF("unpack")))
    {
        return reddo_unpacked(&given);
    }
    return reddo_ran(&given);
}
