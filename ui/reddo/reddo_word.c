// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_word.c: the last word of a text field, which Ctrl with Backspace takes out as in Spine 4.3. The walk goes from
// the start of the text to each word in turn, and it keeps the place of the last one
#include "reddo_word.h"
#include "cellularum_laboro/cellularum_laboro.h"

// the bytes between two words: the blanks, and the marks of a path, of a name and of a number
static const char s_between[] = " \t/\\.,:;()+-*=";

unsigned int reddo_word_erased(const char *text, unsigned int length)
{
    unsigned int word = 0u;
    unsigned int at = 0u;
    while (at < length)
    {
        // each run lies inside the text, whose length fits an unsigned int
        const unsigned int start = at + (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = text + at,
                                                                 .cap = length - at, .other = s_between);
        word = (start < length) ? start : word;
        at = start;
        at += (start < length) ? (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text + start,
                                                          .cap = length - start, .other = s_between)
                               : 0u;
    }
    return word;
}
