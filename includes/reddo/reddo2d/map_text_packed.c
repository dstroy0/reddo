// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_text_packed.c: the packed tiles of a file as its program wrote them. Two programs pack the same tiles to other
// bytes. Where a pack of reddo does not give those of the file, the map text keeps them under the rows of the tiles:
//
//     packed "<bytes>"
//
// A long text has more such lines, and each one goes on from the one before it. The bytes go out again while the rows
// are the tiles that are in them. After a change of the rows the export packs them
#include "map_text_internal.h"
#include "memoria_operor/memoria_operor.h"

// the blanks round a text of packed tiles, and the bytes of it in one line at most
#define PACKED_BLANKS " \t\r\n"
#define PACKED_LINE 32000u
_Static_assert(((2u * PACKED_LINE) + 64u) < REDDO2D_STATEMENT, "each statement must fit its line");

// the text `data` with no blank at an end
static StatementWord packed_bare(StatementWord data)
{
    const embed_word front =
        EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = data.text, .cap = data.length, .other = PACKED_BLANKS);
    // the span lies inside the text, whose length is an unsigned int
    StatementWord bare = {data.text + front, data.length - (unsigned int)front};
    while ((bare.length != 0u) && (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = bare.text + bare.length - 1u,
                                              .cap = 1u, .other = PACKED_BLANKS) == 1u))
    {
        bare.length -= 1u;
    }
    return bare;
}

unsigned int map_packed_lines_put(const MapPacked *packed, StatementWord data, const char *word, unsigned int blanks,
                                  VerbaLinea *out)
{
    const unsigned long long room = map_packed_bound(packed);
    const embed_word plain_room = (embed_word)data.length + 1u;
    // the base64 of the pack, and then the text of a JSON file with its escapes read
    char *const cell = (char *)g_platform_guard->temporary_buf_alloc((embed_word)room + plain_room, packed->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    unsigned long long length = 0ULL;
    const unsigned int answer = map_packed_put(packed, cell, room, &length);
    StatementWord own = data;
    if (map_escaped(data))
    {
        char *const plain = cell + room;
        const CfgJsonToken token = {.type = CFG_JSON_STRING, .start = 0u, .end = data.length};
        const int read = cfg_json_string(data.text, &token, plain, plain_room);
        // a text with its escapes read is no longer than before
        own = (StatementWord){
            plain, read ? (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = plain, .cap = plain_room) : 0u};
    }
    own = packed_bare(own);
    const int same = (answer == REDDO2D_READ) && (length == own.length) &&
                     (EMBED_CALL(memor.cmp, MemoriaCfg, .src = cell, .other = own.text, .bytes = own.length) == 0);
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && !same && (at < own.length); at += PACKED_LINE)
    {
        const unsigned int left = own.length - at;
        mmgr_line_put_columns(out, "", blanks);
        mmgr_line_put(out, word);
        mmgr_line_ch(out, ' ');
        map_quoted_put(out, (StatementWord){own.text + at, (left < PACKED_LINE) ? left : PACKED_LINE});
        mmgr_line_ch(out, '\n');
    }
    g_platform_guard->buf_release(cell, packed->owner);
    return answer;
}

// the bytes of the lines `lines` onto `out`
static void packed_lines_read(StatementWord lines, VerbaLinea *out)
{
    unsigned int at = 0u;
    while (at < lines.length)
    {
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        const StatementLine line = statement_line(lines.text, lines.length, at);
        const int is = (statement_words_split(line.text, line.length, words, &count) == REDDO2D_READ) && (count == 2u);
        map_unquoted_put(out, is ? words[1] : (StatementWord){"", 0u});
        at = line.next;
    }
}

unsigned int map_packed_lines_kept(const MapPacked *packed, StatementWord lines, VerbaLinea *out, int *kept)
{
    const embed_word tiles = (embed_word)packed->places * EMBED_SIZEOF(embed_u32);
    const embed_word room = (embed_word)lines.length + 1u;
    *kept = 0;
    if (lines.length == 0u)
    {
        return REDDO2D_READ;
    }
    embed_u32 *const cell = (embed_u32 *)g_platform_guard->temporary_buf_alloc(tiles + room, packed->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the bytes of a text lie after the tiles, and a char has no alignment
    char *const text = (char *)(void *)(cell + packed->places);
    VerbaLinea line = mmgr_line_over(text, room);
    packed_lines_read(lines, &line);
    const StatementWord own = {text, (unsigned int)mmgr_line_finish(&line)};
    // a text that does not read, or that has other tiles, is that of the rows before a change
    *kept = (map_gids_read(own, REDDO2D_MAP_BASE64, packed->compression, cell, packed->places, packed->owner) ==
             REDDO2D_READ) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = cell, .other = packed->gids, .bytes = tiles) == 0);
    (void)mmgr_line_put_n(out, own.text, *kept ? own.length : 0u);
    g_platform_guard->buf_release(cell, packed->owner);
    return REDDO2D_READ;
}
