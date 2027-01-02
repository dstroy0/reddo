// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_carry.c: the properties of a map text that carry the words of a room of GameMaker (map_carry.h)
#include "map_carry.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// the bytes that a value in quotes has as an entity, each with its entity
#define CARRY_MARKS "\"&<>"
static const struct
{
    char byte;
    const char *entity;
    unsigned int length;
} s_entities[] = {{'"', "&quot;", 6u}, {'&', "&amp;", 5u}, {'<', "&lt;", 4u}, {'>', "&gt;", 4u}};
#define CARRY_ENTITIES (EMBED_SIZEOF(s_entities) / EMBED_SIZEOF(s_entities[0]))

StatementWord map_carry_kind(StatementWord word)
{
    // the span lies inside the word
    return (StatementWord){word.text, (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text,
                                                               .cap = word.length, .other = "_")};
}

int map_carry_listed(StatementWord word, unsigned int table)
{
    return map_words_code(table, word) != REDDO2D_NONE;
}

// the `length` bytes at `text` onto `out`, with an entity for each mark
static void carry_escaped_put(VerbaLinea *out, const char *text, unsigned int length)
{
    unsigned int at = 0u;
    while (at < length)
    {
        // the span lies inside the text
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text + at,
                                                            .cap = length - at, .other = CARRY_MARKS);
        (void)mmgr_line_put_n(out, text + at, plain);
        at += plain;
        for (unsigned int each = 0u; (at < length) && (each < CARRY_ENTITIES); each += 1u)
        {
            mmgr_line_put(out, (text[at] == s_entities[each].byte) ? s_entities[each].entity : "");
        }
        at += (at < length) ? 1u : 0u;
    }
}

// the start of the property of the key `key` and of the number `number`, 0 for none
static void carry_begun(VerbaLinea *out, unsigned int blanks, StatementWord key, unsigned int number)
{
    mmgr_line_put_columns(out, "", blanks);
    mmgr_line_put(out, map_word_at(MAP_WORD_PROPERTY));
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, map_word_at(MAP_WORD_NAME));
    mmgr_line_put(out, " \"");
    mmgr_line_put(out, map_word_at(MAP_WORD_CARRIED));
    carry_escaped_put(out, key.text, key.length);
    if (number != 0u)
    {
        mmgr_line_decimal(out, number, 4u);
    }
    mmgr_line_put(out, "\" ");
    mmgr_line_put(out, map_word_at(MAP_WORD_VALUE));
    mmgr_line_put(out, " \"");
}

// that property with the `length` bytes at `text`
static void carry_property_put(VerbaLinea *out, unsigned int blanks, StatementWord key, unsigned int number,
                               const char *text, unsigned int length)
{
    carry_begun(out, blanks, key, number);
    carry_escaped_put(out, text, length);
    map_carry_ended(out);
}

// the word of the code `key`
static StatementWord carry_word(unsigned int key)
{
    const char *const text = map_word_at(key);
    // a word of a ruleset is below REDDO2D_CHAIN_BYTES
    return (StatementWord){
        text, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO2D_CHAIN_BYTES)};
}

void map_carry_begun(VerbaLinea *out, unsigned int blanks, unsigned int key, unsigned int number)
{
    carry_begun(out, blanks, carry_word(key), number);
}

void map_carry_ended(VerbaLinea *out)
{
    mmgr_line_put(out, "\"\n");
}

void map_carry_word_put(VerbaLinea *out, unsigned int blanks, unsigned int key, StatementWord value)
{
    carry_property_put(out, blanks, carry_word(key), 0u, value.text, value.length);
}

void map_carry_number_put(VerbaLinea *out, unsigned int blanks, unsigned int key, double value)
{
    char digits[48];
    VerbaLinea line = mmgr_line_over(digits, EMBED_SIZEOF(digits));
    mmgr_line_general(&line, value, 17u, 0u, EMBED_FALSE);
    // the digits are below their 48 bytes
    carry_property_put(out, blanks, carry_word(key), 0u, digits, (unsigned int)mmgr_line_finish(&line));
}

// whether the line `line` begins a body
static int carry_body(StatementLine line)
{
    return (line.length > 1u) && (line.text[line.length - 1u] == ':') && (line.text[line.length - 2u] == ' ');
}

int map_carry_plain(StatementLine line)
{
    // the first word has no quotes, and the span lies inside the line
    const unsigned int first = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = line.text,
                                                        .cap = line.length, .other = " \t");
    const StatementLine rest = {line.text + first + 1u, (line.length > first) ? (line.length - first - 1u) : 0u, 0u,
                                0u};
    if (!statement_begins(rest, map_word_at(MAP_WORD_OBJECT)))
    {
        return 0;
    }
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    const int read = statement_words_split(line.text, line.length, words, &count) == REDDO2D_READ;
    count -= carry_body(line) ? 1u : 0u;
    // `object` as a key has a value, and then the count of the words is odd
    return read && ((count % 2u) == 0u);
}

unsigned int map_carry_put(const MapCarryCfg *args)
{
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    unsigned int properties = 0u;
    const char *const end = args->text + args->length;
    StatementLine line = statement_line(args->text, args->length, args->at);
    if (statement_words_split(line.text, line.length, words, &count) != REDDO2D_READ)
    {
        return 0u;
    }
    const int plain = map_carry_plain(line);
    if (plain)
    {
        // the words after the name of the record, with no mark of a body
        const unsigned int from = words[0].length + 1u;
        const unsigned int past = line.length - (carry_body(line) ? 2u : 0u);
        properties += 1u;
        if (args->out != EMBED_NULL)
        {
            carry_property_put(args->out, args->blanks, carry_word(MAP_WORD_LINE), 0u, line.text + from, past - from);
        }
    }
    const unsigned int things = plain ? MAP_WORDS_TABLES : args->things;
    for (unsigned int at = 1u; !plain && ((at + 1u) < count); at += 2u)
    {
        if (map_carry_listed(words[at], args->skip))
        {
            continue;
        }
        properties += 1u;
        if (args->out != EMBED_NULL)
        {
            // a word in quotes keeps them, as the quotes tell a text from a number
            const char *const from = statement_word_from(args->text, words[at + 1u]);
            const char *const past = statement_word_end(end, words[at + 1u]);
            // the word lies inside the text
            carry_property_put(args->out, args->blanks, words[at], 0u, from, (unsigned int)(past - from));
        }
    }
    unsigned int depth = carry_body(line) ? 1u : 0u;
    unsigned int passed = 0u;
    unsigned int body = 0u;
    while ((depth != 0u) && (line.next < args->length))
    {
        line = statement_line(args->text, args->length, line.next);
        const int closes = statement_begins(line, map_word_at(MAP_WORD_END)) && (line.length == 3u);
        const int opens = carry_body(line);
        // the first word of a line ends at a blank
        const StatementWord first = {line.text,
                                     (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = line.text,
                                                              .cap = line.length, .other = " \t")};
        const int thing = (passed == 0u) && (depth == 1u) && map_carry_listed(map_carry_kind(first), things);
        depth = depth + (opens ? 1u : 0u) - (closes ? 1u : 0u);
        // a thing with a body goes with its lines up to its end
        const int own = (line.length != 0u) && !thing && (passed == 0u) && (depth != 0u);
        body += own ? 1u : 0u;
        properties += own ? 1u : 0u;
        if (own && (args->out != EMBED_NULL))
        {
            carry_property_put(args->out, args->blanks, carry_word(MAP_WORD_BODY), body, line.text, line.length);
        }
        passed = (thing && opens) ? 1u : (((passed != 0u) && closes && (depth == 1u)) ? 0u : passed);
    }
    return properties;
}

void map_carry_escaped_put(VerbaLinea *out, StatementWord word)
{
    carry_escaped_put(out, word.text, word.length);
}

void map_carry_real_put(VerbaLinea *out, double number)
{
    char digits[48];
    VerbaLinea line = mmgr_line_over(digits, EMBED_SIZEOF(digits));
    mmgr_line_general(&line, number, 9u, 0u, EMBED_FALSE);
    const embed_word length = mmgr_line_finish(&line);
    const int whole =
        EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = digits, .cap = length, .other = ".eE") == length;
    mmgr_line_put(out, digits);
    mmgr_line_put(out, whole ? ".0" : "");
}

// The vector of the numbers `x` and `y` turned by `turn` degrees with the clock, as y goes down
static void picture_turned(double turn, double *x, double *y)
{
    // a quarter turn has a whole sine and cosine, and those of an angle in radians are only next to them
    static const double s_sines[4] = {0.0, 1.0, 0.0, -1.0};
    const double quarters = turn / 90.0;
    const int near = (quarters > -1e9) && (quarters < 1e9);
    const long long whole = near ? (long long)quarters : 0LL;
    const int exact = near && ((double)whole == quarters);
    // the two low bits of a number below 0 count back from a whole turn too
    const unsigned int quarter = (unsigned int)((unsigned long long)whole & 3ULL);
    const double cosine = exact ? s_sines[(quarter + 1u) & 3u] : arith_cos(turn * ARITH_PI / 180.0);
    const double sine = exact ? s_sines[quarter] : arith_sin(turn * ARITH_PI / 180.0);
    const double across = (*x * cosine) - (*y * sine);
    *y = (*x * sine) + (*y * cosine);
    *x = across;
}

// the corner at the bottom left of the sprite `sprite` with the two scales, from its origin
static void picture_corner(const MapSprite *sprite, double across, double down, double *x, double *y)
{
    *x = (across < 0.0) ? ((sprite->width - sprite->origin_x) * across) : (-sprite->origin_x * across);
    *y = (down < 0.0) ? (-sprite->origin_y * down) : ((sprite->height - sprite->origin_y) * down);
}

MapPicture map_picture_of(const MapSprite *sprite, const MapPlace *place)
{
    double x = 0.0;
    double y = 0.0;
    picture_corner(sprite, place->across, place->down, &x, &y);
    picture_turned(-place->turn, &x, &y);
    return (MapPicture){.x = place->x + x,
                        .y = place->y + y,
                        .width = sprite->width * ((place->across < 0.0) ? -place->across : place->across),
                        .height = sprite->height * ((place->down < 0.0) ? -place->down : place->down),
                        .turn = -place->turn,
                        .across = place->across < 0.0,
                        .down = place->down < 0.0};
}

MapPlace map_picture_back(const MapSprite *sprite, const MapPicture *picture)
{
    const double across = (sprite->width > 0.0) ? (picture->width / sprite->width) : 1.0;
    const double down = (sprite->height > 0.0) ? (picture->height / sprite->height) : 1.0;
    MapPlace place = {
        .across = picture->across ? -across : across, .down = picture->down ? -down : down, .turn = -picture->turn};
    double x = 0.0;
    double y = 0.0;
    picture_corner(sprite, place.across, place.down, &x, &y);
    picture_turned(picture->turn, &x, &y);
    place.x = picture->x - x;
    place.y = picture->y - y;
    return place;
}

int map_carry_key(StatementWord name, StatementWord *key)
{
    const StatementWord start = carry_word(MAP_WORD_CARRIED);
    const int is =
        (start.length != 0u) && (name.length > start.length) &&
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = name.text, .other = start.text, .bytes = start.length) == 0);
    *key = is ? (StatementWord){name.text + start.length, name.length - start.length} : (StatementWord){"", 0u};
    return is;
}

void map_carry_back(VerbaLinea *out, StatementWord value)
{
    unsigned int at = 0u;
    while (at < value.length)
    {
        // the span lies inside the word
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = value.text + at,
                                                            .cap = value.length - at, .other = "&");
        (void)mmgr_line_put_n(out, value.text + at, plain);
        at += plain;
        char byte = '&';
        unsigned int taken = 1u;
        for (unsigned int each = 0u; each < CARRY_ENTITIES; each += 1u)
        {
            const int is = ((value.length - at) >= s_entities[each].length) &&
                           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = value.text + at, .other = s_entities[each].entity,
                                       .bytes = s_entities[each].length) == 0);
            byte = is ? s_entities[each].byte : byte;
            taken = is ? s_entities[each].length : taken;
        }
        if (at < value.length)
        {
            mmgr_line_ch(out, byte);
            at += taken;
        }
    }
}
