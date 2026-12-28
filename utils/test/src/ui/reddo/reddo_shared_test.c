// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_shared_test.c: the check of the arguments of REDDO_ARGS in the words of a run
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/reddo_shared.h"
#include "../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

static char *s_words[REDDO_SHARED_WORDS];
static char s_bytes[REDDO_SHARED_BYTES];

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// the count of the words of `reddo export one two` with the arguments `text`
static int joined(const char *text)
{
    static char program[] = "reddo";
    static char name[] = "export";
    static char one[] = "one";
    static char two[] = "two";
    static char *const words[4] = {program, name, one, two};
    return reddo_shared_joined(
        &(ReddoSharedCfg){.text = text, .count = 4, .words = words, .words_out = s_words, .bytes_out = s_bytes});
}

// 1 where the word `at` of the last run is `other`
static int word_is(unsigned int at, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_words[at], .other = other, .cap = REDDO_SHARED_BYTES) != 0;
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    check_that((joined("") == 4) && word_is(0u, "reddo") && word_is(3u, "two"),
               "with no text the words of the run stay as they are");
    check_that((joined("  --set fps=12\t--clean ") == 7) && word_is(1u, "export") && word_is(2u, "--set") &&
                   word_is(3u, "fps=12") && word_is(4u, "--clean") && word_is(5u, "one") && word_is(6u, "two"),
               "the arguments go after the word of the command, and before the words of the run");
    check_that((joined("--project \"C:\\my art\\hero.skeleton\" --set name=\"a b\"c") == 8) &&
                   word_is(3u, "C:\\my art\\hero.skeleton") && word_is(5u, "name=a bc"),
               "a part in quotes keeps its blanks and its backslashes");
    check_that((joined("\"\"") == 5) && word_is(2u, ""), "two quotes with nothing in them are an empty argument");
    check_that(joined("--set \"fps=12") == 0, "a quote with no end is a refusal");
    static char s_many[(2u * REDDO_SHARED_WORDS) + 1u];
    for (unsigned int at = 0u; at < REDDO_SHARED_WORDS; at += 1u)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &s_many[2u * at], .src = "a ", .bytes = 2u);
    }
    check_that(joined(s_many) == 0, "more words than a run has room for are a refusal");
    return check_ended();
}
