// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_shared.c: the arguments of the variable REDDO_ARGS put into the words of a run (reddo_shared.h). A path of
// Windows has backslashes, and thus a backslash is a plain byte here
#include "reddo_shared.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "verba_scribo/verba_linea.h"

#define SHARED_BLANKS " \t\r\n"
// a word ends at a blank, and a quote begins or ends a part that keeps its blanks
#define SHARED_STOPS " \t\r\n\""
// the words of the program and of its command, which stand before the shared ones
#define SHARED_FIRST 2

// The argument at `from`, `left` bytes at most, put on `line` with no quotes. The answer is its bytes in the text, or 0
// for a quote with no end
static embed_word shared_word_put(VerbaLinea *line, const char *from, embed_word left)
{
    embed_word at = 0u;
    int whole = 1;
    int goes = 1;
    while (whole && goes)
    {
        const embed_word plain =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = from + at, .cap = left - at, .other = SHARED_STOPS);
        (void)mmgr_line_put_n(line, from + at, plain);
        at += plain;
        goes = (at < left) && (from[at] == '"');
        if (goes)
        {
            const char *const begin = from + at + 1u;
            const char *const end =
                EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = begin, .cap = left - at - 1u, .byte = '"');
            whole = end != EMBED_NULL;
            // the end lies at or after the start of the part, inside the text
            const embed_word part = whole ? (embed_word)(end - begin) : 0u;
            (void)mmgr_line_put_n(line, begin, part);
            at += part + 2u;
        }
    }
    return whole ? at : 0u;
}

int reddo_shared_joined(const ReddoSharedCfg *args)
{
    const int first = (args->count < SHARED_FIRST) ? args->count : SHARED_FIRST;
    // the bound of the words is far inside an int
    const int room = (int)REDDO_SHARED_WORDS;
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->text, .cap = REDDO_SHARED_BYTES);
    // a longer text has its cap for its length
    if ((args->count > room) || (length >= REDDO_SHARED_BYTES))
    {
        return 0;
    }
    for (int at = 0; at < first; at += 1)
    {
        args->words_out[at] = args->words[at];
    }
    VerbaLinea line = mmgr_line_over(args->bytes_out, REDDO_SHARED_BYTES);
    int count = first;
    embed_word at = EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = args->text, .cap = length, .other = SHARED_BLANKS);
    while (at < length)
    {
        char *const word = args->bytes_out + line.at;
        const embed_word taken = shared_word_put(&line, args->text + at, length - at);
        mmgr_line_ch(&line, '\0');
        if ((taken == 0u) || (mmgr_line_finish(&line) == 0u) || ((count + (args->count - first)) >= room))
        {
            return 0;
        }
        args->words_out[count] = word;
        count += 1;
        at += taken;
        at += EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = args->text + at, .cap = length - at,
                         .other = SHARED_BLANKS);
    }
    for (int each = first; each < args->count; each += 1)
    {
        args->words_out[count] = args->words[each];
        count += 1;
    }
    return count;
}
