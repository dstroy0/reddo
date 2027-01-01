// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// music_files.c: the files of the music studio (music_files.h)
#include "music_files.h"

#include "../reddo2d/game_files.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "music_rules.h"

// the bits after the point of a number of statement_fixed, and the half of its one
#define FIXED_BITS 16u
#define FIXED_HALF 32768
// the bytes of a text at most, and its version
#define TEXT_MOST (16ULL << 20u)
#define TEXT_VERSION 1.0
// the words of the table of a path: the marks that part its folders, and the one that only some systems take
#define MUSIC_PATH_FOLDERS 0u
#define MUSIC_PATH_OTHER 1u

static const char *path_word(embed_u32 code)
{
    return music_words(MUSIC_WORDS_PATH)->words[code];
}

embed_u32 music_file_read(const char *path, embed_u64 most, int temporary, void **cell, embed_u64 *length)
{
    unsigned long long size = 0ULL;
    unsigned long long got = 0ULL;
    if (!EMBED_CALL(reddo2d_game_files.size, Reddo2dGameFilesCfg, .path = path, .bytes_out = &size) || (size > most))
    {
        return MUSIC_FILE_UNREAD;
    }
    *cell = temporary ? g_platform_guard->temporary_buf_alloc(size + 1ULL, g_game_owner)
                      : g_platform_guard->persistent_buf_alloc(size + 1ULL, g_game_owner);
    if (*cell == EMBED_NULL)
    {
        return MUSIC_FILE_NO_CELL;
    }
    *length = size;
    const int whole = EMBED_CALL(reddo2d_game_files.read, Reddo2dGameFilesCfg, .path = path, .out = *cell,
                                 .capacity = size, .bytes_out = &got) &&
                      (got == size);
    return whole ? MUSIC_FILE_READ : MUSIC_FILE_UNREAD;
}

// `length` bytes of the path `path` up to its last folder, the mark after it among them
static embed_u32 folder_length(const char *path)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = MUSIC_PATH_BYTES);
    const embed_word name = EMBED_CALL(cellul.span_not_last, CatenaFinitaCfg, .src = path, .cap = length,
                                       .other = path_word(MUSIC_PATH_FOLDERS));
    // a path is below MUSIC_PATH_BYTES
    return (embed_u32)(length - name);
}

int music_path_joined(char *out, const char *base, StatementWord one, StatementWord two)
{
    char text[MUSIC_PATH_BYTES];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    const embed_u32 folder = folder_length(base);
    int whole = mmgr_line_put_n(&line, base, folder) == folder;
    whole = whole && (mmgr_line_put_n(&line, one.text, one.length) == one.length);
    whole = whole && (mmgr_line_put_n(&line, two.text, two.length) == two.length);
    const embed_word length = mmgr_line_finish(&line);
    const char other = path_word(MUSIC_PATH_OTHER)[0];
    char *at = text + ((folder < length) ? folder : length);
    while (at != EMBED_NULL)
    {
        // the place is inside `text`, which this function owns
        at = (char *)EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = at, .cap = length - (embed_word)(at - text),
                                .byte = (embed_u8)other);
        if (at != EMBED_NULL)
        {
            *at = path_word(MUSIC_PATH_FOLDERS)[0];
        }
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out, .src = text, .bytes = length + 1u);
    return whole;
}

embed_i32 music_fixed_scaled(embed_i32 fixed, embed_i32 scale)
{
    // the scale is 1000 at most, and a number of a zone is far below the edge
    return (embed_i32)((((embed_i64)fixed * scale) + FIXED_HALF) >> FIXED_BITS);
}

int music_number(StatementWord word, embed_i32 low, embed_i32 high, embed_i32 scale, embed_i32 *value)
{
    double number = 0.0;
    embed_i32 fixed = 0;
    if ((statement_number(word, &number) != REDDO2D_READ) || (statement_fixed(number, &fixed) != REDDO2D_READ))
    {
        return 0;
    }
    *value = music_fixed_scaled(fixed, scale);
    return (*value >= low) && (*value <= high);
}

// the first statement of `text`, which is its head and its version
static embed_u32 head_read(const MusicText *text, const StatementWord *words, embed_u32 count)
{
    double version = 0.0;
    const int whole = (count == 2u) && statement_word_is(words[0], music_words(text->table)->words[text->head]) &&
                      (statement_number(words[1], &version) == REDDO2D_READ) && (version == TEXT_VERSION);
    return whole ? MUSIC_FILE_READ : MUSIC_FILE_LINE;
}

embed_u32 music_text_read(MusicText *text)
{
    void *cell = EMBED_NULL;
    embed_u64 length = 0ULL;
    text->line = 0u;
    embed_u32 answer = music_file_read(text->path, TEXT_MOST, 1, &cell, &length);
    int headed = 0;
    embed_u32 at = 0u;
    embed_u32 number = 0u;
    while ((answer == MUSIC_FILE_READ) && (at < length))
    {
        number += 1u;
        // the length is below TEXT_MOST
        const StatementLine each = statement_line((const char *)cell, (embed_u32)length, at);
        at = each.next;
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        text->line = number;
        if (statement_words_split(each.text, each.length, words, &count) != REDDO2D_READ)
        {
            answer = MUSIC_FILE_LINE;
        }
        else if ((count != 0u) && (words[0].text[0] != music_words(text->table)->words[text->note][0]))
        {
            answer = headed ? text->each(text->context, words, count) : head_read(text, words, count);
            headed = 1;
        }
    }
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, g_game_owner);
    }
    return ((answer == MUSIC_FILE_READ) && !headed) ? MUSIC_FILE_LINE : answer;
}
