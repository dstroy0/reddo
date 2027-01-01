// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_word.c: the words of a skeleton for the sources that write its statements and find them again. Each word
// comes from the ruleset (rulesets/skeleton.rrs), by the number of its record, of its key or of its list
#include "skeleton_word.h"
#include "cellularum_laboro/cellularum_laboro.h"

const char *skeleton_statement_word(unsigned int record)
{
    return skeleton_rules(record)->word;
}

void skeleton_statement_put(VerbaLinea *out, unsigned int record)
{
    mmgr_line_put(out, skeleton_statement_word(record));
    mmgr_line_ch(out, ' ');
}

int skeleton_begins(StatementLine line, unsigned int record)
{
    return statement_begins(line, skeleton_statement_word(record));
}

void skeleton_end_put(VerbaLinea *out)
{
    mmgr_line_put(out, skeleton_statement_word(SKELETON_RULES_END));
    mmgr_line_ch(out, '\n');
}

const StatementKey *skeleton_key(unsigned int record, unsigned int type, unsigned int place)
{
    const SkeletonRules *const ruled = skeleton_rules(record);
    for (unsigned int at = 0u; at < ruled->count; at += 1u)
    {
        const StatementKey *const key = &ruled->keys[at];
        // each type up to a word of a table is a value, and the values count their places together
        const int valued = (type <= STATEMENT_WORD) && (key->type <= STATEMENT_WORD);
        if ((valued || (key->type == type)) && (key->place == place))
        {
            return key;
        }
    }
    return EMBED_NULL;
}

const char *skeleton_key_word(unsigned int record, unsigned int type, unsigned int place)
{
    const StatementKey *const key = skeleton_key(record, type, place);
    return (key != EMBED_NULL) ? key->word : "";
}

int skeleton_key_is(StatementWord word, unsigned int record, unsigned int type, unsigned int place)
{
    // a key can have a second word, and thus the word finds its key and not the other way around
    const StatementRecord keys = {.keys = skeleton_rules(record)->keys, .keys_count = skeleton_rules(record)->count};
    const StatementKey *const key = statement_key_found(&keys, word);
    const int valued = (key != EMBED_NULL) && (type <= STATEMENT_WORD) && (key->type <= STATEMENT_WORD);
    return (key != EMBED_NULL) && (valued || (key->type == type)) && (key->place == place);
}

void skeleton_key_word_put(VerbaLinea *out, unsigned int record, unsigned int type, unsigned int place)
{
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, skeleton_key_word(record, type, place));
    mmgr_line_ch(out, ' ');
}

unsigned int skeleton_value_place(StatementWord word, unsigned int record)
{
    const StatementRecord keys = statement_record(SKELETON_RULED(record), EMBED_NULL, EMBED_NULL);
    const StatementKey *const key = statement_key_found(&keys, word);
    return ((key != EMBED_NULL) && (key->type <= STATEMENT_WORD)) ? key->place : REDDO2D_NONE;
}

unsigned int skeleton_skin_list(unsigned int row)
{
    const StatementKey *const keys = skeleton_rules(SKELETON_RULES_SKIN)->keys;
    unsigned int list = 0u;
    for (unsigned int at = 0u; at < row; at += 1u)
    {
        list += (keys[at].type == STATEMENT_LIST) ? 1u : 0u;
    }
    return (keys[row].type == STATEMENT_LIST) ? list : SKELETON_SKIN_VALUE;
}

unsigned int skeleton_skin_key(StatementWord word)
{
    const StatementRecord keys = statement_record(SKELETON_RULED(SKELETON_RULES_SKIN), EMBED_NULL, EMBED_NULL);
    const StatementKey *const key = statement_key_found(&keys, word);
    // a record has STATEMENT_KEYS_MOST keys at most
    return (key != EMBED_NULL) ? skeleton_skin_list((unsigned int)(key - keys.keys)) : REDDO2D_NONE;
}

const char *skeleton_skin_word(unsigned int list)
{
    const SkeletonRules *const ruled = skeleton_rules(SKELETON_RULES_SKIN);
    for (unsigned int row = 0u; row < ruled->count; row += 1u)
    {
        if (skeleton_skin_list(row) == list)
        {
            return ruled->keys[row].word;
        }
    }
    return "";
}

int skeleton_color_named(StatementWord word, unsigned int *color)
{
    const unsigned int place = skeleton_value_place(word, SKELETON_RULES_COLOR);
    if (place == REDDO2D_NONE)
    {
        return 0;
    }
    // the ruleset has the color as its 8 digits, whose last two are the alpha, and they fit an unsigned int
    const unsigned int digits = (unsigned int)skeleton_rules(SKELETON_RULES_COLOR)->defaults[place];
    *color = (digits >> 8u) | (digits << 24u);
    return 1;
}

const char *skeleton_list_word(unsigned int type, unsigned int list)
{
    const char *const word = skeleton_rules(SKELETON_RULES_REGION + type)->list[list];
    return (word != EMBED_NULL) ? word : "";
}

unsigned int skeleton_line_list(StatementLine line)
{
    return skeleton_list(REDDO2D_NONE, statement_line_word(line));
}

int skeleton_default_skin(const char *name)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = skeleton_word(SKELETON_WORD_DEFAULT),
                      .cap = REDDO2D_CHAIN_BYTES) != EMBED_FALSE;
}

void skeleton_attached_skin_put(VerbaLinea *out, const char *skin)
{
    if (!skeleton_default_skin(skin))
    {
        skeleton_attached_skin_named(out, skin);
    }
}

void skeleton_attached_skin_named(VerbaLinea *out, const char *skin)
{
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, skeleton_timeline_ruled(REDDO2D_TIMELINE_DEFORM)->name[SKELETON_ATTACHED_SKIN]);
    mmgr_line_ch(out, ' ');
    statement_name_put(out, skin);
}

void skeleton_attached_offset_put(VerbaLinea *out, unsigned int offset)
{
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, skeleton_timeline_ruled(REDDO2D_TIMELINE_DEFORM)->name[SKELETON_ATTACHED_OFFSET]);
    mmgr_line_ch(out, ' ');
    mmgr_line_decimal(out, offset, 1u);
}

const char *skeleton_code_word(unsigned int table, unsigned int code)
{
    const StatementWords *const words = &skeleton_words()[table];
    return (code < words->count) ? words->words[code] : "";
}

void skeleton_default_skin_put(VerbaLinea *out)
{
    skeleton_statement_put(out, SKELETON_RULES_SKIN);
    mmgr_line_put(out, skeleton_word(SKELETON_WORD_DEFAULT));
    mmgr_line_ch(out, '\n');
}

const char *skeleton_curve_word(unsigned int curve)
{
    return skeleton_code_word(SKELETON_WORDS_CURVE, curve);
}

void skeleton_curve_put(VerbaLinea *out, unsigned int curve)
{
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, skeleton_word(SKELETON_WORD_CURVE));
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, skeleton_curve_word(curve));
}
