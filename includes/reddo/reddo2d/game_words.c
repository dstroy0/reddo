// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_words.c: the words of a `.game` from its ruleset (rulesets/game.rrs). The ruleset gives the words, the keys, the
// defaults and the limits. This file has the count of each table, and the values that the code has room for.
//
// The words last as long as the program and do not grow. Thus their cell is on the persistent tier. The first call
// reads them in a job of their ring, and each later call reads the mark that the job left
#include "base/job_ring/job_ring.h"
#include "game_internal.h"
#include "rules_words.h"
#include "world.h"

// The values and the texts that the code has room for in each statement with keys. A ruleset must have as many
typedef struct
{
    unsigned int values;
    unsigned int texts;
} GameRoom;
static const GameRoom s_rooms[GAME_STATEMENTS] = {
    [GAME_STATEMENT_OBJECT] = {REDDO2D_OBJECT_VALUES, GAME_OBJECT_TEXTS},
    [GAME_STATEMENT_INSTANCE] = {REDDO2D_PLACEMENT_VALUES, INSTANCE_TEXT_PARENT + 1u},
    // the last value of a light comes from its read, with no key
    [GAME_STATEMENT_LIGHT] = {REDDO2D_LIGHT_VALUES - 1u, GAME_LIGHT_TEXTS},
    [GAME_STATEMENT_TILEMAP] = {REDDO2D_TILEMAP_VALUES, 1u},
    [GAME_STATEMENT_DIALOG] = {REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZES, REDDO2D_DIALOG_SPRITES},
    [GAME_STATEMENT_BLEND_STYLE] = {GAME_STYLE_INVERTED + 1u, 0u}};

// the count of the words of each table
static const unsigned int s_counts[GAME_WORDS_TABLES] = {
    [GAME_WORDS_KEPT] = 10u,
    [GAME_WORDS_CASTER] = REDDO2D_CASTER_SPRITE_SKIN + 1u,
    [GAME_WORDS_CASTING] = REDDO2D_CASTING_NONE + 1u,
    [GAME_WORDS_MATERIAL] = REDDO2D_MATERIAL_UNLIT + 1u,
    [GAME_WORDS_CROP] = REDDO2D_CROP_STRETCH_FILL + 1u,
    [GAME_WORDS_SNAPPING] = REDDO2D_SNAPPING_UPSCALE + 1u,
    [GAME_WORDS_FILTER] = REDDO2D_FILTER_POINT + 1u,
    [GAME_WORDS_LIGHT_KIND] = REDDO2D_LIGHT_KINDS,
    [GAME_WORDS_LAYER] = REDDO2D_ROOM_LAYERS,
    [GAME_WORDS_OVERLAP] = REDDO2D_OVERLAP_ALPHA_BLEND + 1u,
    [GAME_WORDS_NORMALS] = REDDO2D_NORMALS_ACCURATE + 1u,
    [GAME_WORDS_STYLE_MODE] = 3u,
    [GAME_WORDS_CHANNEL] = REDDO2D_CHANNEL_ALPHA,
    [GAME_WORDS_SORT_ORDER] = REDDO2D_SORT_TOP_RIGHT + 1u,
    [GAME_WORDS_CHUNK_BOUNDS] = REDDO2D_CHUNK_CULLING_MANUAL + 1u,
    [GAME_WORDS_TILEMAP_MODE] = REDDO2D_TILEMAP_INDIVIDUAL + 1u,
    [GAME_WORDS_VERB] = GAME_VERBS,
    [GAME_WORDS_VARIABLE] = REDDO2D_VARIABLE_SOLID + 1u,
    [GAME_WORDS_EVENT] = REDDO2D_EVENT_INTERACT + 1u,
    [GAME_WORDS_STATE] = 3u,
    [GAME_WORDS_EASE] = REDDO2D_EASE_IN_OUT + 1u,
    [GAME_WORDS_ORIGIN] = REDDO2D_ORIGIN_SPRITE + 1u,
    [GAME_WORDS_BLEND] = 4u,
    [GAME_WORDS_WEATHER] = REDDO2D_WEATHER_SNOW + 1u,
    [GAME_WORDS_WAY] = REDDO2D_WAY_EITHER_90 + 1u,
    [GAME_WORDS_FLOW] = REDDO2D_FLOW_PLUGIN,
    [GAME_WORDS_WINDOW_PLACE] = 3u,
    [GAME_WORDS_WINDOW_SIDE] = 3u,
    [GAME_WORDS_WINDOW_BACK] = 3u,
    [GAME_WORDS_TARGET] = GAME_TARGETS,
    [GAME_WORDS_FRONT] = GAME_TARGETS,
    [GAME_WORDS_END] = 1u,
    [GAME_WORDS_OPTION] = GAME_OPTIONS,
    [GAME_WORDS_DIALOG_KEY] = REDDO2D_DIALOG_KEYS,
    [GAME_WORDS_FACING] = REDDO2D_FACINGS,
    [GAME_WORDS_TILE_FLAG] = REDDO2D_FACINGS + 1u,
    [GAME_WORDS_UNIT] = REDDO2D_UNIT_PERCENT + 1u,
};

// What the ruleset gives the read: the statements and the rows of the verbs. The keys of a dialog have the bytes of a
// key of a rule
typedef struct
{
    JobRing jobs;
    // 1 once the program has the ruleset
    embed_atomic_word filled;
    const StatementWords *words;
    RulesRecord records[GAME_STATEMENTS];
    const char *statement_words[GAME_STATEMENTS];
    StatementWords statements;
    Reddo2dVerbRow verbs[GAME_VERBS];
    char dialog_keys[REDDO2D_DIALOG_KEYS][REDDO2D_CHAIN_BYTES];
} GameWordsCtx;
static GameWordsCtx s_words = {.jobs = JOB_RING_INIT(s_words.jobs)};

// the tables of a program with no ruleset
static const StatementWords s_no_words[GAME_WORDS];
static const double s_no_defaults[STATEMENT_KEYS_MOST];
static const RulesRecord s_no_record = {.word = "", .defaults = s_no_defaults};

// whether the values and the texts of the keys of `record` are as many as those of `room`
static int record_fits(const RulesRecord *record, GameRoom room)
{
    unsigned int values = 0u;
    unsigned int texts = 0u;
    for (unsigned int at = 0u; at < record->count; at += 1u)
    {
        const unsigned int end = record->keys[at].place + 1u;
        const int text = record->keys[at].type == STATEMENT_TEXT;
        texts = (text && (end > texts)) ? end : texts;
        values = (!text && (end > values)) ? end : values;
    }
    return (values == room.values) && (texts == room.texts);
}

// the keys, the verbs and the keys of a dialog from the words of the ruleset. The answer is 1, or 0 for a word too long
static int words_laid(void)
{
    int whole = 1;
    for (unsigned int at = 0u; whole && (at < GAME_STATEMENTS); at += 1u)
    {
        whole = record_fits(&s_words.records[at], s_rooms[at]);
        s_words.statement_words[at] = s_words.records[at].word;
    }
    s_words.statements = (StatementWords){s_words.statement_words, GAME_STATEMENTS};
    for (unsigned int at = 0u; whole && (at < GAME_VERBS); at += 1u)
    {
        const char *const verb = s_words.words[GAME_WORDS_VERB].words[at];
        whole = statement_name_set(s_words.verbs[at].verb, game_word(verb)) == REDDO2D_READ;
        s_words.verbs[at].code = game_verb_code(at);
    }
    for (unsigned int at = 0u; whole && (at < REDDO2D_DIALOG_KEYS); at += 1u)
    {
        const char *const key = s_words.words[GAME_WORDS_DIALOG_KEY].words[at];
        whole = statement_name_set(s_words.dialog_keys[at], game_word(key)) == REDDO2D_READ;
    }
    return whole &&
           EMBED_CALL(reddo2d_chain.verbs_sorted, Reddo2dChainCfg, .verbs = s_words.verbs, .verbs_count = GAME_VERBS);
}

// the ruleset read into its cell, and its words laid, once for the program
static void words_filled(void *context)
{
    (void)context;
    if (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_words.filled) != 0u)
    {
        return;
    }
    // the tables last as long as the program, and one read of them is enough
    s_words.words = (s_words.words != EMBED_NULL)
                        ? s_words.words
                        : rules_words_read("game", s_counts, GAME_WORDS_TABLES, s_words.records, GAME_STATEMENTS);
    if ((s_words.words != EMBED_NULL) && words_laid())
    {
        EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &s_words.filled, .value = 1u);
    }
}

int game_words_ready(void)
{
    if (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_words.filled) == 0u)
    {
        job_ring_run(&s_words.jobs, words_filled, EMBED_NULL);
    }
    return EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_words.filled) != 0u;
}

const StatementWords *game_words(unsigned int table)
{
    if (!game_words_ready())
    {
        return &s_no_words[table];
    }
    return (table == GAME_WORDS_STATEMENT) ? &s_words.statements : &s_words.words[table];
}

const char *game_word_at(unsigned int table, unsigned int code)
{
    const StatementWords *const words = game_words(table);
    return (code < words->count) ? words->words[code] : "";
}

int game_word_is(StatementWord word, unsigned int table, unsigned int code)
{
    const StatementWords *const words = game_words(table);
    return (code < words->count) && statement_word_is(word, words->words[code]);
}

const RulesRecord *game_record(unsigned int statement)
{
    return game_words_ready() ? &s_words.records[statement] : &s_no_record;
}

const StatementKey *game_keys(unsigned int statement, unsigned int *count)
{
    const RulesRecord *const record = game_record(statement);
    *count = record->count;
    return record->keys;
}

const Reddo2dVerbRow *game_verbs(void)
{
    (void)game_words_ready();
    return s_words.verbs;
}

const char *game_dialog_key(unsigned int key)
{
    (void)game_words_ready();
    return s_words.dialog_keys[key];
}

const StatementWords *game_statements(void)
{
    return game_words(GAME_WORDS_STATEMENT);
}

const StatementWords *game_casters(void)
{
    return game_words(GAME_WORDS_CASTER);
}

const StatementKey *game_object_keys(unsigned int *count)
{
    return game_keys(GAME_STATEMENT_OBJECT, count);
}

const StatementKey *game_instance_keys(unsigned int *count)
{
    return game_keys(GAME_STATEMENT_INSTANCE, count);
}

const StatementKey *game_light_keys(unsigned int *count)
{
    return game_keys(GAME_STATEMENT_LIGHT, count);
}

const StatementKey *game_tilemap_keys(unsigned int *count)
{
    return game_keys(GAME_STATEMENT_TILEMAP, count);
}

const StatementKey *game_dialog_look_keys(unsigned int *count)
{
    return game_keys(GAME_STATEMENT_DIALOG, count);
}
