// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_words.c: the words of the conversions between maps from their ruleset (map_words.h).
//
// The words last as long as the program and do not grow. Thus their cell is on the persistent tier. The first call
// reads them in a job of their ring, and each later call reads the mark that the job left
#include "map_words.h"
#include "base/job_ring/job_ring.h"
#include "reddo2d.h"
#include "rules_words.h"

// the count of the words of each table
static const unsigned int s_counts[MAP_WORDS_TABLES] = {
    [MAP_WORDS_WORD] = MAP_WORDS,
    [MAP_WORDS_TYPE] = 6u,
    [MAP_WORDS_EDITOR] = 6u,
    [MAP_WORDS_WHOLE] = 3u,
    [MAP_WORDS_LEVEL_COLOR] = 2u,
    [MAP_WORDS_TILE_MEMBERS] = 6u,
    [MAP_WORDS_ENTITY_MEMBERS] = 14u,
    [MAP_WORDS_THINGS] = 15u,
    [MAP_WORDS_ROOM] = 3u,
    [MAP_WORDS_INSTANCE] = 8u,
    [MAP_WORDS_ASSET] = 10u,
    [MAP_WORDS_ASSET_BARE] = 7u,
    [MAP_WORDS_LAYER_THINGS] = 5u,
    [MAP_WORDS_LAYER_TILES] = 8u,
    [MAP_WORDS_LAYER_IMAGE] = 9u,
    [MAP_WORDS_LAYER_BARE] = 7u,
    [MAP_WORDS_LAYER_GROUND] = 8u,
    [MAP_WORDS_LAYER_WHOLE] = 3u,
    [MAP_WORDS_BACK_ROOM] = 4u,
    [MAP_WORDS_BACK_FOLDER] = 2u,
    [MAP_WORDS_BACK_THING] = 14u,
    [MAP_WORDS_BACK_THINGS] = 4u,
    [MAP_WORDS_BACK_TILES] = 9u,
    [MAP_WORDS_BACK_IMAGE] = 7u,
    [MAP_WORDS_BACK_BARE] = 5u,
    [MAP_WORDS_KNOWN_MAP] = 12u,
    [MAP_WORDS_KNOWN_LAYER] = 12u,
    [MAP_WORDS_KNOWN_OBJECT] = 12u,
    [MAP_WORDS_PROPERTY] = 6u,
    [MAP_WORDS_SHAPE] = 3u,
    [MAP_WORDS_LINE] = 2u,
    [MAP_WORDS_ORIENTATION] = 4u,
    [MAP_WORDS_RENDER_ORDER] = 4u,
    [MAP_WORDS_COMPRESSION] = 3u,
    [MAP_WORDS_SHARE] = 3u,
    [MAP_WORDS_ROOT] = 3u,
    [MAP_WORDS_LAYER_KEYS] = 7u,
    [MAP_WORDS_ALIGN] = 9u,
};

typedef struct
{
    JobRing jobs;
    // 1 once the program has the ruleset
    embed_atomic_word filled;
    const StatementWords *words;
} MapWordsCtx;
static MapWordsCtx s_words = {.jobs = JOB_RING_INIT(s_words.jobs)};

static const StatementWords s_no_words;

// the ruleset read into its cell, once for the program
static void words_filled(void *context)
{
    static const char s_ruleset[] = "map_words";
    (void)context;
    if (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_words.filled) != 0u)
    {
        return;
    }
    s_words.words = rules_words_read(s_ruleset, s_counts, MAP_WORDS_TABLES, EMBED_NULL, 0u);
    if (s_words.words != EMBED_NULL)
    {
        EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &s_words.filled, .value = 1u);
    }
}

int map_words_ready(void)
{
    if (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_words.filled) == 0u)
    {
        job_ring_run(&s_words.jobs, words_filled, EMBED_NULL);
    }
    return EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_words.filled) != 0u;
}

const StatementWords *map_words(unsigned int table)
{
    return ((table < MAP_WORDS_TABLES) && map_words_ready()) ? &s_words.words[table] : &s_no_words;
}

const char *map_word_at(unsigned int code)
{
    const StatementWords *const words = map_words(MAP_WORDS_WORD);
    return (code < words->count) ? words->words[code] : "";
}

unsigned int map_words_code(unsigned int table, StatementWord word)
{
    unsigned int code = 0u;
    return (statement_code(word, map_words(table), &code) == REDDO2D_READ) ? code : REDDO2D_NONE;
}
