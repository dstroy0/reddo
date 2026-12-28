// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_word_test.c: the check of the last word that Ctrl with Backspace takes out of a text field
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/reddo_word.h"
#include "../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

static unsigned int erased(const char *text)
{
    // a text of the check is a few bytes
    return reddo_word_erased(text,
                             (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = PATH_MAX_LEN));
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    check_that(erased("front arm") == 6u, "the last word goes, and the blank before it stays");
    check_that(erased("front arm  ") == 6u, "the blanks after the last word go with it");
    check_that(erased("arm/left/hand") == 9u, "a link of a path is a word");
    check_that(erased("arm/left/") == 4u, "and the slash after it goes with it");
    check_that((erased("arm") == 0u) && (erased("") == 0u) && (erased("  ") == 0u),
               "a field with one word or none gets empty");
    // a letter of two bytes is a part of its word
    check_that(erased("a b\xc3\xa9") == 2u, "a word has each byte of its letters");
    return check_ended();
}
