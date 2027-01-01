// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_array.c: the arrays and the structs of a game, in the words of GameMaker. An `array` has numbers, or it has
// pointers to structs. The line of such a pointer array
// names the properties of its structs. A `struct` gives the numbers of one
// struct at its index.
//
// The walk reads each array, and it keeps the place of the line of each struct. Then one sort puts the arrays in the
// order of their names, and each line of a struct reads again. Thus a struct can come before its array in the file
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "text_mark.h"

// the bytes that no name of an array, of a property or of a global variable has
static const char s_not_name[] = ".[]";
// the front of a reference inside the brackets of an index, and the end of the count of an array
static const char s_global_front[] = "global.";
static const char s_length_end[] = ".length";
static const char s_digits[] = "0123456789";
// the digits of an index at most, which 32 bits hold
#define ARRAY_DIGITS 9u

unsigned int game_text_kept(Reddo2dGame *game, StatementWord word, unsigned int line, Reddo2dNumber *number)
{
    // the count of the game has room for each byte of its lines with a quote
    if ((game->count.texts == game->room.texts) ||
        ((word.length >= game->room.letters) || (game->count.letters > (game->room.letters - word.length - 1u))))
    {
        return REDDO2D_TABLE_FULL;
    }
    Reddo2dText *const text = &game->texts[game->count.texts];
    *text = (Reddo2dText){.first = game->count.letters, .line = line};
    text->bytes = reddo2d_text_plain(word, &game->letters[text->first]);
    *number = (Reddo2dNumber){.whole = (embed_i64)game->count.texts, .kind = REDDO2D_NUMBER_TEXT};
    game->count.letters += text->bytes + 1u;
    game->count.texts += 1u;
    return REDDO2D_READ;
}

unsigned int game_number_read(Reddo2dGame *game, StatementWord word, unsigned int line, Reddo2dNumber *number)
{
    // a word that is not the first of its line has a byte before it
    if (word.text[-1] == '"')
    {
        return game_text_kept(game, word, line, number);
    }
    double value = 0.0;
    unsigned int answer = statement_truth(word, &value);
    answer = (answer == REDDO2D_READ) ? answer : statement_number(word, &value);
    *number = reddo2d_number_of(value);
    return answer;
}

unsigned int game_plain_name_set(char *name, StatementWord word)
{
    const int plain = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text, .cap = word.length,
                                 .other = s_not_name) == word.length;
    return plain ? statement_name_set(name, word) : REDDO2D_UNKNOWN;
}

// The names of the properties `words` of the structs of `array`. Two of one name are a refusal
static unsigned int array_properties_read(Reddo2dGame *game, Reddo2dArray *array, const StatementWord *words,
                                          unsigned int count)
{
    unsigned int answer = (count != 0u) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
    array->first = game->count.properties;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < count); at += 1u)
    {
        Reddo2dProperty *const property = &game->properties[game->count.properties];
        answer = game_plain_name_set(property->name, words[at]);
        answer = ((answer == REDDO2D_READ) && (game_property_found(game, array, words[at]) != REDDO2D_NONE))
                     ? REDDO2D_TWICE
                     : answer;
        game->count.properties += 1u;
        array->properties += 1u;
    }
    return answer;
}

unsigned int game_array_read(GameRead *read, const StatementWord *words, unsigned int count)
{
    Reddo2dGame *const game = read->game;
    if (count < 2u)
    {
        return REDDO2D_WORD_COUNT;
    }
    if (game->count.arrays == game->room.arrays)
    {
        return REDDO2D_TABLE_FULL;
    }
    Reddo2dArray *const array = &game->arrays[game->count.arrays];
    *array = (Reddo2dArray){.line = read->line};
    game->count.arrays += 1u;
    unsigned int answer = game_plain_name_set(array->name, words[1]);
    if ((count > 2u) && statement_word_is(words[2], "struct"))
    {
        return (answer == REDDO2D_READ) ? array_properties_read(game, array, words + 3u, count - 3u) : answer;
    }
    array->first = game->count.elements;
    array->count = count - 2u;
    for (unsigned int at = 2u; (answer == REDDO2D_READ) && (at < count); at += 1u)
    {
        answer = game_number_read(game, words[at], read->line, &game->elements[game->count.elements]);
        game->count.elements += 1u;
    }
    return answer;
}

unsigned int game_struct_kept(GameRead *read, unsigned int count, unsigned int at)
{
    Reddo2dGame *const game = read->game;
    // the word, the array and the index come first, and then a property and its number each time
    if ((count < 3u) || ((count & 1u) == 0u))
    {
        return REDDO2D_WORD_COUNT;
    }
    if (game->count.structs == game->room.structs)
    {
        return REDDO2D_TABLE_FULL;
    }
    game->structs[game->count.structs] = (Reddo2dStruct){.line = read->line, .at = at};
    game->count.structs += 1u;
    return REDDO2D_READ;
}

unsigned int game_property_found(const Reddo2dGame *game, const Reddo2dArray *array, StatementWord word)
{
    for (unsigned int at = 0u; at < array->properties; at += 1u)
    {
        if (statement_word_is(word, game->properties[array->first + at].name))
        {
            return at;
        }
    }
    return REDDO2D_NONE;
}

// the order of two arrays by the bytes of their names
static int array_order(const void *left, const void *right)
{
    // a compare gives its sign alone, which an int holds
    return (int)EMBED_CALL(memor.cmp, MemoriaCfg, .src = ((const Reddo2dArray *)left)->name,
                           .other = ((const Reddo2dArray *)right)->name, .bytes = REDDO2D_CHAIN_BYTES);
}

// the order of two structs by their arrays and then by their indexes
static int struct_order(const void *left, const void *right)
{
    const Reddo2dStruct *const one = (const Reddo2dStruct *)left;
    const Reddo2dStruct *const other = (const Reddo2dStruct *)right;
    const int arrays = (one->array > other->array) - (one->array < other->array);
    return (arrays != 0) ? arrays : ((one->index > other->index) - (one->index < other->index));
}

unsigned int game_array_found(const Reddo2dGame *game, StatementWord word)
{
    char name[REDDO2D_CHAIN_BYTES];
    if (statement_name_set(name, word) != REDDO2D_READ)
    {
        return REDDO2D_NONE;
    }
    unsigned int low = 0u;
    unsigned int high = game->count.arrays;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        // a compare gives its sign alone, which an int holds
        const int order = (int)EMBED_CALL(memor.cmp, MemoriaCfg, .src = game->arrays[middle].name, .other = name,
                                          .bytes = REDDO2D_CHAIN_BYTES);
        if (order == 0)
        {
            return middle;
        }
        low = (order < 0) ? (middle + 1u) : low;
        high = (order < 0) ? high : middle;
    }
    return REDDO2D_NONE;
}

// The struct `held` from its line of the text again: its array, its index, and each of its numbers
static unsigned int struct_read(Reddo2dGame *game, const char *text, unsigned int length, Reddo2dStruct *held)
{
    const StatementLine line = statement_line(text, length, held->at);
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    // the walk read the line whole, and it splits as it split there
    (void)statement_words_split(line.text, line.length, words, &count);
    held->array = game_array_found(game, words[1]);
    if ((held->array == REDDO2D_NONE) || (game->arrays[held->array].properties == 0u))
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    Reddo2dArray *const array = &game->arrays[held->array];
    unsigned int answer = game_whole(words[2], 0.0, (double)(REDDO2D_ITEMS - 1u), &held->index);
    array->count = (held->index >= array->count) ? (held->index + 1u) : array->count;
    held->first = game->count.fields;
    for (unsigned int at = 3u; (answer == REDDO2D_READ) && (at < count); at += 2u)
    {
        Reddo2dField *const field = &game->fields[game->count.fields];
        field->property = game_property_found(game, array, words[at]);
        answer = (field->property != REDDO2D_NONE) ? game_number_read(game, words[at + 1u], held->line, &field->value)
                                                   : REDDO2D_NAME_UNKNOWN;
        game->count.fields += 1u;
        held->fields += 1u;
    }
    return answer;
}

// the later line of the two records of the lines `one` and `other`
static unsigned int later(unsigned int one, unsigned int other)
{
    return (one > other) ? one : other;
}

unsigned int game_arrays_resolved(Reddo2dGame *game, const char *text, unsigned int length, const CellOwner *owner,
                                  unsigned int *line_out)
{
    const unsigned int twice =
        statement_sorted(game->arrays, game->count.arrays, EMBED_SIZEOF(Reddo2dArray), array_order, owner);
    *line_out = 0u;
    if (twice != 0u)
    {
        *line_out = (twice != REDDO2D_NONE) ? later(game->arrays[twice - 1u].line, game->arrays[twice].line) : 0u;
        return (twice != REDDO2D_NONE) ? REDDO2D_TWICE : REDDO2D_NO_CELL;
    }
    for (unsigned int at = 0u; at < game->count.arrays; at += 1u)
    {
        const unsigned int global = game_global_found(game, game->arrays[at].name);
        if (global != REDDO2D_NONE)
        {
            *line_out = later(game->arrays[at].line, game->globals[global].line);
            return REDDO2D_TWICE;
        }
    }
    unsigned long long items = 0ULL;
    for (unsigned int at = 0u; at < game->count.structs; at += 1u)
    {
        Reddo2dStruct *const held = &game->structs[at];
        const unsigned int answer = struct_read(game, text, length, held);
        if (answer != REDDO2D_READ)
        {
            *line_out = held->line;
            return answer;
        }
        items += game->arrays[held->array].properties;
    }
    const unsigned int again =
        statement_sorted(game->structs, game->count.structs, EMBED_SIZEOF(Reddo2dStruct), struct_order, owner);
    if (again != 0u)
    {
        *line_out = (again != REDDO2D_NONE) ? later(game->structs[again - 1u].line, game->structs[again].line) : 0u;
        return (again != REDDO2D_NONE) ? REDDO2D_TWICE : REDDO2D_NO_CELL;
    }
    for (unsigned int at = 0u; at < game->count.arrays; at += 1u)
    {
        items += game->arrays[at].count;
        if (items > REDDO2D_ITEMS)
        {
            *line_out = game->arrays[at].line;
            return REDDO2D_TABLE_FULL;
        }
    }
    return REDDO2D_READ;
}

// the word of `word` from `from` up to `to`
static StatementWord part(StatementWord word, unsigned int from, unsigned int to)
{
    return (StatementWord){word.text + from, to - from};
}

// The reference `word` with no brackets, after its `global.`, into `source` and `place`. It is a global variable, or
// the count of an array
static unsigned int plain_read(const Reddo2dGame *game, StatementWord word, unsigned int *source, unsigned int *place)
{
    const unsigned int end = EMBED_SIZEOF(s_length_end) - 1u;
    if ((word.length > end) && statement_word_is(part(word, word.length - end, word.length), s_length_end))
    {
        *source = REDDO2D_SOURCE_LENGTH;
        *place = game_array_found(game, part(word, 0u, word.length - end));
        return (*place != REDDO2D_NONE) ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
    }
    char name[REDDO2D_CHAIN_BYTES];
    *source = REDDO2D_SOURCE_GLOBAL;
    *place = (statement_name_set(name, word) == REDDO2D_READ) ? game_global_found(game, name) : REDDO2D_NONE;
    return (*place != REDDO2D_NONE) ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
}

unsigned int game_reference_read(const Reddo2dGame *game, StatementWord word, unsigned int *source, unsigned int *place,
                                 Reddo2dElement *element)
{
    StatementWord rest = word;
    for (unsigned int depth = 0u; depth <= REDDO2D_ELEMENT_DEPTH; depth += 1u)
    {
        // a span lies inside the word
        const unsigned int open = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = rest.text,
                                                           .cap = rest.length, .other = "[");
        if (open == rest.length)
        {
            // an index with no brackets of its own is the end of the reference
            return (depth == 0u) ? plain_read(game, rest, source, place)
                                 : plain_read(game, rest, &element[depth - 1u].source, &element[depth - 1u].index);
        }
        if (depth == REDDO2D_ELEMENT_DEPTH)
        {
            break;
        }
        const char *const last =
            EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = rest.text, .cap = rest.length, .byte = ']');
        // the bracket, where found, lies inside the word
        const unsigned int close = (last != EMBED_NULL) ? (unsigned int)(last - rest.text) : 0u;
        const StatementWord tail = (close > open) ? part(rest, close + 1u, rest.length) : rest;
        Reddo2dElement *const one = &element[depth];
        *one = (Reddo2dElement){.array = game_array_found(game, part(rest, 0u, open)), .property = REDDO2D_NONE};
        if ((close <= open) || ((tail.length != 0u) && (tail.text[0] != '.')))
        {
            return REDDO2D_UNKNOWN;
        }
        if (one->array == REDDO2D_NONE)
        {
            return REDDO2D_NAME_UNKNOWN;
        }
        const Reddo2dArray *const array = &game->arrays[one->array];
        // a struct gives one of its properties, and a number has none
        if ((array->properties != 0u) != (tail.length != 0u))
        {
            return REDDO2D_UNKNOWN;
        }
        if (tail.length != 0u)
        {
            one->property = game_property_found(game, array, part(tail, 1u, tail.length));
            if (one->property == REDDO2D_NONE)
            {
                return REDDO2D_NAME_UNKNOWN;
            }
        }
        const StatementWord inside = part(rest, open + 1u, close);
        *source = REDDO2D_SOURCE_ELEMENT;
        *place = 0u;
        if ((inside.length != 0u) && (inside.length <= ARRAY_DIGITS) &&
            (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = inside.text, .cap = inside.length, .other = s_digits) ==
             inside.length))
        {
            one->source = REDDO2D_SOURCE_NUMBER;
            return game_whole(inside, 0.0, 999999999.0, &one->index);
        }
        const unsigned int front = EMBED_SIZEOF(s_global_front) - 1u;
        if ((inside.length <= front) || !statement_word_is(part(inside, 0u, front), s_global_front))
        {
            return REDDO2D_UNKNOWN;
        }
        one->source = REDDO2D_SOURCE_ELEMENT;
        rest = part(inside, front, inside.length);
    }
    return REDDO2D_RANGE;
}
