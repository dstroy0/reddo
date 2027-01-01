// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_usage_test.c: the check of the usage of reddo. It has the line of a file, and each word of the command line
// with what it takes and what it does
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/reddo_started.h"
#include "../../check/check.h"
#include "base/system_calls/query_calls.h"
#include "cellularum_laboro/cellularum_laboro.h"

// the bytes of the usage at most
#define CHECK_SAID 8192u

static char s_said[CHECK_SAID];
static VerbaLinea s_line;

void reddo_said(const ReddoCfg *args)
{
    mmgr_line_put(&s_line, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

static int said_has(const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_said, .cap = CHECK_SAID, .other = part,
                      .other_len = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = part, .cap = CHECK_SAID)) !=
           EMBED_FALSE;
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    s_line = mmgr_line_over(s_said, EMBED_SIZEOF(s_said));
    // the list of the words goes to the terminal, and the line of a file goes through the call above
    EMBED_CALL(query_errors_internal.terminal_sink, QueryErrorsCtx, .sink = &s_line);
    reddo_usage_said();
    EMBED_CALL(query_errors_internal.terminal_sink, QueryErrorsCtx, .sink = EMBED_NULL);
    check_that(mmgr_line_finish(&s_line) != 0u, "the usage is whole");
    check_that(said_has("reddo <skeleton|game> [--animate-mode] [--no-save-prompt]\n"), "the usage starts with the line of a file");
    check_that(said_has("reddo bake <skeleton|game> <folder>\n    ") && said_has("\nreddo export ") &&
                   said_has("\nreddo import ") && said_has("\nreddo pack ") && said_has("\nreddo package ") && said_has("\nreddo unpack "),
               "it has each word of the command line, with what it takes");
    check_that(said_has("Pack a folder of images into an atlas\n") && !said_has("reddo.help."),
               "each word has what it does, in the language of the catalog");
    return check_ended();
}
