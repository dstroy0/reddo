// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_words.c: the words of a `.game` from its ruleset (rulesets/game.rrs). The ruleset gives the words, and this file
// has the count of each table and what each key takes.
//
// The words last as long as the program and do not grow. Thus their cell is on the persistent tier. The first call
// reads them in a job of their ring, and each later call reads the mark that the job left
#include "base/job_ring/job_ring.h"
#include "game_internal.h"
#include "rules_words.h"
#include "world.h"

// what a key takes: the place of its value or of its text, its type, and the table of its words
typedef struct
{
    unsigned char place;
    unsigned char type;
    unsigned char words;
} GameKeyRow;

// The keys of an object. The sprite, the mask, the light, the caster layers, the rendering layers and the skin are
// texts. Each other key is a value of REDDO2D_OBJECT_*
static const GameKeyRow s_object_rows[] = {
    {0u, STATEMENT_TEXT, 0u},
    {1u, STATEMENT_TEXT, 0u},
    {2u, STATEMENT_TEXT, 0u},
    {3u, STATEMENT_TEXT, 0u},
    {4u, STATEMENT_TEXT, 0u},
    {5u, STATEMENT_TEXT, 0u},
    {REDDO2D_OBJECT_LIGHT_X, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_LIGHT_Y, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_SHADOW_CASTER, STATEMENT_WORD, GAME_WORDS_CASTER},
    {REDDO2D_OBJECT_CASTING_OPTION, STATEMENT_WORD, GAME_WORDS_CASTING},
    {REDDO2D_OBJECT_ALPHA_CUTOFF, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_TRIM_EDGE, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_COMPOSITE, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_DEPTH, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_VISIBLE, STATEMENT_TRUTH, 0u},
    {REDDO2D_OBJECT_ACTIVE, STATEMENT_TRUTH, 0u},
    {REDDO2D_OBJECT_SOLID, STATEMENT_TRUTH, 0u},
    {REDDO2D_OBJECT_PERSISTENT, STATEMENT_TRUTH, 0u},
    {REDDO2D_OBJECT_IMAGE_SPEED, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_IMAGE_XSCALE, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_IMAGE_YSCALE, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_IMAGE_ANGLE, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_IMAGE_ALPHA, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_HSPEED, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_VSPEED, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_GRAVITY, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_GRAVITY_DIRECTION, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_FRICTION, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_PUSHBOX, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_ROOT_MOTION, STATEMENT_TRUTH, 0u},
    {REDDO2D_OBJECT_RAGDOLL, STATEMENT_TRUTH, 0u},
    {REDDO2D_OBJECT_STRENGTH, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_DAMPING, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_FALLOFF, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_DENSITY, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_STATIC_FRICTION, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_DYNAMIC_FRICTION, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_RESTITUTION, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_SLACK, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_TONE, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_Z, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_THICKNESS, STATEMENT_NUMBER, 0u},
    {REDDO2D_OBJECT_MATERIAL, STATEMENT_WORD, GAME_WORDS_MATERIAL},
    {REDDO2D_OBJECT_IMAGE_BLEND, STATEMENT_DARK, 0u},
};
// the keys of an instance, each a value of REDDO2D_PLACEMENT_*, and then its name and its parent as texts
static const GameKeyRow s_instance_rows[] = {
    {REDDO2D_PLACEMENT_DEPTH, STATEMENT_NUMBER, 0u},
    {REDDO2D_PLACEMENT_VISIBLE, STATEMENT_TRUTH, 0u},
    {REDDO2D_PLACEMENT_IMAGE_SPEED, STATEMENT_NUMBER, 0u},
    {REDDO2D_PLACEMENT_IMAGE_XSCALE, STATEMENT_NUMBER, 0u},
    {REDDO2D_PLACEMENT_IMAGE_YSCALE, STATEMENT_NUMBER, 0u},
    {REDDO2D_PLACEMENT_IMAGE_ANGLE, STATEMENT_NUMBER, 0u},
    {REDDO2D_PLACEMENT_IMAGE_ALPHA, STATEMENT_NUMBER, 0u},
    {REDDO2D_PLACEMENT_ACTIVE, STATEMENT_TRUTH, 0u},
    {INSTANCE_TEXT_NAME, STATEMENT_TEXT, 0u},
    {INSTANCE_TEXT_PARENT, STATEMENT_TEXT, 0u},
};
// The keys of a light. The layers, the sprite, the cookie and the rendering layers are texts, and each other key is a
// value of REDDO2D_LIGHT_*. A key of a number takes a number or the name of a variable
static const GameKeyRow s_light_rows[] = {
    {REDDO2D_LIGHT_COLOR, STATEMENT_DARK, 0u},
    {REDDO2D_LIGHT_ALPHA, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_INTENSITY, STATEMENT_BOUND, 0u},
    {0u, STATEMENT_TEXT, 0u},
    {3u, STATEMENT_TEXT, 0u},
    {REDDO2D_LIGHT_BLEND_STYLE, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_ORDER, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_OVERLAP, STATEMENT_WORD, GAME_WORDS_OVERLAP},
    {REDDO2D_LIGHT_INNER_RADIUS, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_OUTER_RADIUS, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_INNER_ANGLE, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_OUTER_ANGLE, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_DIRECTION, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_FALLOFF, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_FALLOFF_STRENGTH, STATEMENT_BOUND, 0u},
    {1u, STATEMENT_TEXT, 0u},
    {2u, STATEMENT_TEXT, 0u},
    {REDDO2D_LIGHT_SHADOWS, STATEMENT_TRUTH, 0u},
    {REDDO2D_LIGHT_SHADOW_STRENGTH, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_SHADOW_SOFTNESS, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_SHADOW_FALLOFF, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_SHADOW_COLOR, STATEMENT_DARK, 0u},
    {REDDO2D_LIGHT_SHADOW_LENGTH, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_SHADOW_ANGLE, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_SHADOW_SIDE_SOFTNESS, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_SHADOW_BACK_SOFTNESS, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_SHADOW_ALPHA, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_VOLUME, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_VOLUME_SHADOW, STATEMENT_BOUND, 0u},
    {REDDO2D_LIGHT_VOLUME_COLOR, STATEMENT_DARK, 0u},
    {REDDO2D_LIGHT_NORMALS, STATEMENT_WORD, GAME_WORDS_NORMALS},
    {REDDO2D_LIGHT_NORMAL_DISTANCE, STATEMENT_BOUND, 0u},
};
// the keys of a tilemap. The rendering layers are a text, and each other key is a value of REDDO2D_TILEMAP_*
static const GameKeyRow s_tilemap_rows[] = {
    {REDDO2D_TILEMAP_ANIMATION_FRAME_RATE, STATEMENT_NUMBER, 0u},
    {REDDO2D_TILEMAP_TILE_ANCHOR_X, STATEMENT_NUMBER, 0u},
    {REDDO2D_TILEMAP_TILE_ANCHOR_Y, STATEMENT_NUMBER, 0u},
    {REDDO2D_TILEMAP_SORT_ORDER, STATEMENT_WORD, GAME_WORDS_SORT_ORDER},
    {REDDO2D_TILEMAP_MATERIAL, STATEMENT_WORD, GAME_WORDS_MATERIAL},
    {0u, STATEMENT_TEXT, 0u},
    {REDDO2D_TILEMAP_DETECT_CHUNK_CULLING_BOUNDS, STATEMENT_WORD, GAME_WORDS_CHUNK_BOUNDS},
    {REDDO2D_TILEMAP_CHUNK_CULLING_BOUNDS_X, STATEMENT_NUMBER, 0u},
    {REDDO2D_TILEMAP_CHUNK_CULLING_BOUNDS_Y, STATEMENT_NUMBER, 0u},
    {REDDO2D_TILEMAP_MODE, STATEMENT_WORD, GAME_WORDS_TILEMAP_MODE},
    {REDDO2D_TILEMAP_SORT_OFFSET_Y, STATEMENT_NUMBER, 0u},
};
// The keys of the look of the dialogs. The sprites are texts. The colors come first among the values, in the order of
// REDDO2D_DIALOG_COLOR_*, and then the sizes, in the order of REDDO2D_DIALOG_SIZE_*
static const GameKeyRow s_dialog_rows[] = {
    {REDDO2D_DIALOG_BACK, STATEMENT_TEXT, 0u},
    {REDDO2D_DIALOG_TILE, STATEMENT_TEXT, 0u},
    {REDDO2D_DIALOG_FRAME, STATEMENT_TEXT, 0u},
    {REDDO2D_DIALOG_CURSOR, STATEMENT_TEXT, 0u},
    {REDDO2D_DIALOG_PAUSE, STATEMENT_TEXT, 0u},
    {REDDO2D_DIALOG_COLOR_GROUND, STATEMENT_COLOR, 0u},
    {REDDO2D_DIALOG_COLOR_EDGE, STATEMENT_COLOR, 0u},
    {REDDO2D_DIALOG_COLOR_DIM, STATEMENT_COLOR, 0u},
    {REDDO2D_DIALOG_COLOR_CURSOR, STATEMENT_COLOR, 0u},
    {REDDO2D_DIALOG_COLOR_TEXT, STATEMENT_COLOR, 0u},
    {REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_LINES, STATEMENT_NUMBER, 0u},
    {REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_MARGIN, STATEMENT_NUMBER, 0u},
    {REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_PADDING, STATEMENT_NUMBER, 0u},
    {REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_FRAME, STATEMENT_NUMBER, 0u},
    {REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_CURSOR, STATEMENT_NUMBER, 0u},
    {REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_BACK, STATEMENT_NUMBER, 0u},
    {REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZE_ALPHA, STATEMENT_NUMBER, 0u},
};
// the keys of a blend style after its mode: a mask of one word, and a word alone
static const GameKeyRow s_style_rows[] = {
    {0u, STATEMENT_WORD, GAME_WORDS_CHANNEL},
    {0u, STATEMENT_TRUTH, 0u},
};
#define GAME_ROWS(rows_) ((unsigned int)(EMBED_SIZEOF(rows_) / EMBED_SIZEOF((rows_)[0])))
_Static_assert((GAME_ROWS(s_object_rows) <= STATEMENT_KEYS_MOST) && (GAME_ROWS(s_light_rows) <= STATEMENT_KEYS_MOST),
               "a table of keys holds STATEMENT_KEYS_MOST rows at most");
_Static_assert(GAME_ROWS(s_instance_rows) == REDDO2D_PLACEMENT_KEYS, "an instance has a row for each of its keys");

// the tables of keys, from GAME_WORDS_OBJECT to GAME_WORDS_STYLE
#define GAME_KEYS (GAME_WORDS_STYLE - GAME_WORDS_OBJECT + 1u)
static const GameKeyRow *const s_rows[GAME_KEYS] = {s_object_rows,  s_instance_rows, s_light_rows,
                                                    s_tilemap_rows, s_dialog_rows,   s_style_rows};

// the count of the words of each table
static const unsigned int s_counts[GAME_WORDS] = {
    [GAME_WORDS_STATEMENT] = GAME_STATEMENTS,
    [GAME_WORDS_KEPT] = 10u,
    [GAME_WORDS_OBJECT] = GAME_ROWS(s_object_rows),
    [GAME_WORDS_INSTANCE] = REDDO2D_PLACEMENT_KEYS,
    [GAME_WORDS_LIGHT] = GAME_ROWS(s_light_rows),
    [GAME_WORDS_TILEMAP] = GAME_ROWS(s_tilemap_rows),
    [GAME_WORDS_DIALOG] = GAME_ROWS(s_dialog_rows),
    [GAME_WORDS_STYLE] = GAME_ROWS(s_style_rows),
    [GAME_WORDS_PLACE] = 17u,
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

// What the ruleset gives the read: the keys of each statement and the rows of the verbs. The keys of a dialog have the
// bytes of a key of a rule
#define GAME_KEY_ROWS                                                                                                  \
    (GAME_ROWS(s_object_rows) + GAME_ROWS(s_instance_rows) + GAME_ROWS(s_light_rows) + GAME_ROWS(s_tilemap_rows) +     \
     GAME_ROWS(s_dialog_rows) + GAME_ROWS(s_style_rows))
typedef struct
{
    JobRing jobs;
    // 1 once the program has the ruleset
    embed_atomic_word filled;
    const StatementWords *words;
    StatementKey keys[GAME_KEY_ROWS];
    unsigned int first[GAME_KEYS];
    Reddo2dVerbRow verbs[GAME_VERBS];
    char dialog_keys[REDDO2D_DIALOG_KEYS][REDDO2D_CHAIN_BYTES];
} GameWordsCtx;
static GameWordsCtx s_words = {.jobs = JOB_RING_INIT(s_words.jobs)};

// the tables of a program with no ruleset
static const StatementWords s_no_words[GAME_WORDS];

// the keys, the verbs and the keys of a dialog from the words of the ruleset. The answer is 1, or 0 for a word too long
static int words_laid(void)
{
    unsigned int first = 0u;
    for (unsigned int table = 0u; table < GAME_KEYS; table += 1u)
    {
        const StatementWords *const words = &s_words.words[GAME_WORDS_OBJECT + table];
        s_words.first[table] = first;
        for (unsigned int at = 0u; (at < words->count) && ((first + at) < GAME_KEY_ROWS); at += 1u)
        {
            const GameKeyRow row = s_rows[table][at];
            s_words.keys[first + at] = (StatementKey){words->words[at], row.place, row.type, row.words};
        }
        first += words->count;
    }
    int whole = 1;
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
    s_words.words = (s_words.words != EMBED_NULL) ? s_words.words : rules_words_read("game", s_counts, GAME_WORDS);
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
    return game_words_ready() ? &s_words.words[table] : &s_no_words[table];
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

const StatementKey *game_keys(unsigned int table, unsigned int *count)
{
    *count = game_words(table)->count;
    return &s_words.keys[s_words.first[table - GAME_WORDS_OBJECT]];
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
    return game_keys(GAME_WORDS_OBJECT, count);
}

const StatementKey *game_instance_keys(unsigned int *count)
{
    return game_keys(GAME_WORDS_INSTANCE, count);
}

const StatementKey *game_light_keys(unsigned int *count)
{
    return game_keys(GAME_WORDS_LIGHT, count);
}

const StatementKey *game_tilemap_keys(unsigned int *count)
{
    return game_keys(GAME_WORDS_TILEMAP, count);
}

const StatementKey *game_dialog_look_keys(unsigned int *count)
{
    return game_keys(GAME_WORDS_DIALOG, count);
}
