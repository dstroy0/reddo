// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_statement.c: a statement of a map text from an object of another program (map_convert_internal.h). The
// record of the statement in tiled.rrs gives the keys, their order, their kinds and their defaults. Each value comes
// from the member of that key in the object, or from the conversion
#include "map_carry.h"
#include "map_convert_internal.h"
#include "map_text.h"
#include "map_text_internal.h"

unsigned int convert_words_begun(Convert *convert)
{
    // a program that does not have the words can convert nothing
    return map_words_ready()
               ? map_text_rules(REDDO2D_MAP_TEXT_TILED, EMBED_NULL, &convert->map, &convert->cell, convert->args->owner)
               : REDDO2D_UNKNOWN;
}

void convert_words_ended(Convert *convert)
{
    if (convert->cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(convert->cell, convert->args->owner);
        convert->cell = EMBED_NULL;
    }
}

unsigned int convert_type(StatementWord type)
{
    const unsigned int code = map_words_code(MAP_WORDS_TYPE, type);
    return (code != REDDO2D_NONE) ? code : CONVERT_TYPE_STRING;
}

ConvertGiven convert_counted(unsigned int key, double number)
{
    return (ConvertGiven){.key = key, .kind = CONVERT_NUMBER, .number = number};
}

ConvertGiven convert_coded(unsigned int key, unsigned int code)
{
    return (ConvertGiven){.key = key, .kind = CONVERT_CODE, .code = code};
}

ConvertGiven convert_texted(unsigned int key, unsigned int kind, StatementWord text)
{
    return (ConvertGiven){.key = key, .kind = kind, .text = text};
}

ConvertGiven convert_worded(unsigned int key, unsigned int code)
{
    return convert_texted(key, CONVERT_PLAIN, convert_word(map_word_at(code)));
}

ConvertGiven convert_long(unsigned int key, double number)
{
    return (ConvertGiven){.key = key, .kind = CONVERT_LONG, .number = number};
}

ConvertGiven convert_away(unsigned int key)
{
    return (ConvertGiven){.key = key, .kind = CONVERT_AWAY};
}

// the value `given` of the row `row`
static void statement_given_put(const Convert *convert, const Reddo2dRule *row, const ConvertGiven *given)
{
    switch (given->kind)
    {
    case CONVERT_NUMBER:
        convert_number_put(convert, row->key, given->number);
        break;
    case CONVERT_LONG:
        // the way back takes the place of a thing from these digits
        mmgr_line_ch(convert->out, ' ');
        mmgr_line_put(convert->out, row->key);
        mmgr_line_ch(convert->out, ' ');
        mmgr_line_general(convert->out, given->number, 15u, 0u, EMBED_FALSE);
        break;
    case CONVERT_TEXT:
        convert_text_put(convert, row->key, given->text);
        break;
    case CONVERT_SHOWN:
        mmgr_line_ch(convert->out, ' ');
        mmgr_line_put(convert->out, row->key);
        mmgr_line_put(convert->out, " \"");
        map_carry_json_shown(convert->out, given->text);
        mmgr_line_ch(convert->out, '"');
        break;
    case CONVERT_PLAIN:
    case CONVERT_CODE:
        if ((given->kind == CONVERT_PLAIN) || (given->code < convert->map.words[row->table].count))
        {
            const StatementWord word = (given->kind == CONVERT_PLAIN)
                                           ? given->text
                                           : convert_word(convert->map.words[row->table].words[given->code]);
            mmgr_line_ch(convert->out, ' ');
            mmgr_line_put(convert->out, row->key);
            mmgr_line_ch(convert->out, ' ');
            (void)mmgr_line_put_n(convert->out, word.text, word.length);
        }
        break;
    default:
        break;
    }
}

// the member of the object at `at` with the key of the row `row`, and nothing for none and for the default of the row
static void statement_member_put(const Convert *convert, const Reddo2dRule *row, unsigned int at)
{
    const StatementWord text = convert_key_text(convert, at, row->key);
    if (text.length == 0u)
    {
        return;
    }
    if (row->kind == REDDO2D_RULE_TRUTH)
    {
        const int truth = json_word_is(text, statement_truth_word(1));
        if ((row->defaulted == 0u) || (truth != (row->fallback != 0.0)))
        {
            convert_number_put(convert, row->key, truth ? 1.0 : 0.0);
        }
        return;
    }
    if (row->kind == REDDO2D_RULE_NUMBER)
    {
        const double number = convert_key_number(convert, at, row->key, 0u, row->fallback);
        if ((row->defaulted == 0u) || (number != row->fallback))
        {
            convert_number_put(convert, row->key, number);
        }
        return;
    }
    if ((row->defaulted == 0u) || !json_word_is(text, row->fallback_word))
    {
        convert_text_put(convert, row->key, text);
    }
}

void convert_statement_put(const Convert *convert, unsigned int depth, unsigned int statement, unsigned int at,
                           const ConvertGiven *given, unsigned int count)
{
    const Reddo2dRuleRecord *const record = json_record_named(&convert->map, map_word_at(statement));
    for (unsigned int each = 0u; each < depth; each += 1u)
    {
        mmgr_line_put(convert->out, "  ");
    }
    mmgr_line_put(convert->out, map_word_at(statement));
    for (unsigned int each = 0u; (record != EMBED_NULL) && (each < record->rules); each += 1u)
    {
        const Reddo2dRule *const row = &convert->map.rules[record->first_rule + each];
        const ConvertGiven *own = EMBED_NULL;
        for (unsigned int which = 0u; which < count; which += 1u)
        {
            own = json_word_is(convert_word(row->key), map_word_at(given[which].key)) ? &given[which] : own;
        }
        if (own != EMBED_NULL)
        {
            statement_given_put(convert, row, own);
        }
        else if (at != REDDO2D_NONE)
        {
            statement_member_put(convert, row, at);
        }
    }
}

void convert_body_put(const Convert *convert)
{
    mmgr_line_put(convert->out, " :\n");
}

void convert_end_put(const Convert *convert, unsigned int depth)
{
    for (unsigned int each = 0u; each < depth; each += 1u)
    {
        mmgr_line_put(convert->out, "  ");
    }
    mmgr_line_put(convert->out, map_word_at(MAP_WORD_END));
    mmgr_line_ch(convert->out, '\n');
}

void convert_image_put(const Convert *convert, unsigned int depth, StatementWord source, double width, double height)
{
    const ConvertGiven given[] = {convert_texted(MAP_WORD_SOURCE, CONVERT_TEXT, source),
                                  convert_counted(MAP_WORD_WIDTH, width), convert_counted(MAP_WORD_HEIGHT, height)};
    const unsigned int count = ((width != 0.0) || (height != 0.0)) ? 3u : 1u;
    convert_statement_put(convert, depth, MAP_WORD_IMAGE, REDDO2D_NONE, given, count);
    mmgr_line_ch(convert->out, '\n');
}

void convert_data_begun(const Convert *convert)
{
    const ConvertGiven given = convert_worded(MAP_WORD_ENCODING, MAP_WORD_CSV);
    convert_statement_put(convert, 2u, MAP_WORD_DATA, REDDO2D_NONE, &given, 1u);
    convert_body_put(convert);
}

void convert_properties_begun(const Convert *convert, unsigned int depth)
{
    convert_statement_put(convert, depth, MAP_WORD_PROPERTIES, REDDO2D_NONE, EMBED_NULL, 0u);
    convert_body_put(convert);
}

void convert_property_put(const Convert *convert, unsigned int depth, unsigned int name, unsigned int type,
                          ConvertGiven value)
{
    const ConvertGiven given[] = {convert_worded(MAP_WORD_NAME, name), convert_coded(MAP_WORD_TYPE, type), value};
    convert_statement_put(convert, depth, MAP_WORD_PROPERTY, REDDO2D_NONE, given, 3u);
    mmgr_line_ch(convert->out, '\n');
}
