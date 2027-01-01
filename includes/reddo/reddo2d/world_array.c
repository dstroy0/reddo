// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// world_array.c: the arrays of a game as the world plays. One table has the items of them all. The numbers of the
// structs come first, and they never move. Then come the elements of each array, in the order of the arrays. An element
// is a number, or the pointer to the first number of its struct.
//
// An array that grows moves the elements of the arrays after it. Thus an array has no greatest count of its own, and
// the table alone has one
#include "memoria_operor/memoria_operor.h"
#include "world_internal.h"

void world_arrays_begun(Reddo2dWorld *world)
{
    const Reddo2dGame *const game = world->game;
    world->items = 0u;
    for (unsigned int at = 0u; at < game->count.structs; at += 1u)
    {
        world->items += game->arrays[game->structs[at].array].properties;
    }
    for (unsigned int at = 0u; at < game->count.arrays; at += 1u)
    {
        world->array[at] = (Reddo2dArrayRun){.first = world->items, .count = game->arrays[at].count};
        world->items += game->arrays[at].count;
    }
    // the read of the game holds the items at REDDO2D_ITEMS at most
    EMBED_CALL(memor.set, MemoriaCfg, .dst = world->item, .val = 0,
               .bytes = (embed_word)world->items * EMBED_SIZEOF(world->item[0]));
    for (unsigned int at = 0u; at < game->count.arrays; at += 1u)
    {
        const Reddo2dArray *const array = &game->arrays[at];
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &world->item[world->array[at].first],
                   .src = &game->elements[(array->properties == 0u) ? array->first : 0u],
                   .bytes = (array->properties == 0u) ? ((embed_word)array->count * EMBED_SIZEOF(world->item[0])) : 0u);
    }
    unsigned int first = 0u;
    for (unsigned int at = 0u; at < game->count.structs; at += 1u)
    {
        const Reddo2dStruct *const held = &game->structs[at];
        world->item[world->array[held->array].first + held->index] =
            (Reddo2dNumber){.whole = (embed_i64)first, .kind = REDDO2D_NUMBER_STRUCT};
        for (unsigned int field = held->first; field < (held->first + held->fields); field += 1u)
        {
            world->item[first + game->fields[field].property] = game->fields[field].value;
        }
        first += game->arrays[held->array].properties;
    }
}

unsigned int world_element_found(const Reddo2dWorld *world, const Reddo2dElement *element)
{
    // the read of the game ends each reference inside REDDO2D_ELEMENT_DEPTH
    unsigned int depth = 0u;
    while (element[depth].source == REDDO2D_SOURCE_ELEMENT)
    {
        depth += 1u;
    }
    unsigned int place = REDDO2D_NONE;
    for (unsigned int at = depth + 1u; at > 0u; at -= 1u)
    {
        const Reddo2dElement *const one = &element[at - 1u];
        const Reddo2dArrayRun *const run = &world->array[one->array];
        const Reddo2dNumber index = (one->source == REDDO2D_SOURCE_GLOBAL)    ? world->global[one->index]
                                    : (one->source == REDDO2D_SOURCE_ELEMENT) ? world->item[place]
                                    : (one->source == REDDO2D_SOURCE_LENGTH)
                                        ? reddo2d_number_whole((embed_i64)world->array[one->index].count)
                                        : reddo2d_number_whole((embed_i64)one->index);
        if ((index.kind != REDDO2D_NUMBER_WHOLE) || (index.whole < 0) || (index.whole >= (embed_i64)run->count))
        {
            return REDDO2D_NONE;
        }
        // the index is below the count of the array
        place = run->first + (unsigned int)index.whole;
        if (one->property != REDDO2D_NONE)
        {
            if (world->item[place].kind != REDDO2D_NUMBER_STRUCT)
            {
                return REDDO2D_NONE;
            }
            // a pointer is a place of the table
            place = (unsigned int)world->item[place].whole + one->property;
        }
    }
    return place;
}

// The elements of the arrays after `array` moved by `by` places up, or down where `by` is below 0. `end` is the place
// after the last element of `array`
static void array_moved(Reddo2dWorld *world, unsigned int array, unsigned int end, int by)
{
    const embed_word bytes = (embed_word)(world->items - end) * EMBED_SIZEOF(world->item[0]);
    Reddo2dNumber *const from = &world->item[end];
    if (by > 0)
    {
        EMBED_CALL(memor.move_up, MemoriaCfg, .dst = from + by, .src = from, .bytes = bytes);
    }
    else
    {
        EMBED_CALL(memor.move_down, MemoriaCfg, .dst = from + by, .src = from, .bytes = bytes);
    }
    for (unsigned int at = array + 1u; at < world->game->count.arrays; at += 1u)
    {
        // a move down goes no farther than the count of the elements that go
        world->array[at].first = (unsigned int)((int)world->array[at].first + by);
    }
    world->items = (unsigned int)((int)world->items + by);
}

int world_compared(const Reddo2dWorld *world, Reddo2dNumber one, Reddo2dNumber other)
{
    if ((one.kind != REDDO2D_NUMBER_TEXT) || (other.kind != REDDO2D_NUMBER_TEXT))
    {
        return reddo2d_number_compared(one, other);
    }
    // a place of a text is below the count of the texts
    const Reddo2dGame *const game = world->game;
    const Reddo2dText *const left = &game->texts[(unsigned int)one.whole];
    const Reddo2dText *const right = &game->texts[(unsigned int)other.whole];
    const unsigned int bytes = ((left->bytes < right->bytes) ? left->bytes : right->bytes) + 1u;
    // the 0 at the end of the shorter one is a byte of the compare, and a compare gives its sign alone
    return (int)EMBED_CALL(memor.cmp, MemoriaCfg, .src = &game->letters[left->first],
                           .other = &game->letters[right->first], .bytes = bytes);
}

int world_array_contains(const Reddo2dWorld *world, unsigned int array, Reddo2dNumber number)
{
    const Reddo2dArrayRun *const run = &world->array[array];
    for (unsigned int at = run->first; at < (run->first + run->count); at += 1u)
    {
        if (world_compared(world, world->item[at], number) == 0)
        {
            return 1;
        }
    }
    return 0;
}

void world_array_put(Reddo2dWorld *world, const Reddo2dAction *action, Reddo2dNumber number)
{
    Reddo2dArrayRun *const run = &world->array[action->object];
    const unsigned int end = run->first + run->count;
    if (action->verb == REDDO2D_VERB_PUSH)
    {
        if (world->items == REDDO2D_ITEMS)
        {
            world->refused += 1u;
            return;
        }
        array_moved(world, action->object, end, 1);
        world->item[end] = number;
        run->count += 1u;
        return;
    }
    // each element that stays goes down over those that go
    unsigned int kept = run->first;
    for (unsigned int at = run->first; at < end; at += 1u)
    {
        world->item[kept] = world->item[at];
        const int goes = (action->verb == REDDO2D_VERB_CLEAR) || (world_compared(world, world->item[at], number) == 0);
        kept += goes ? 0u : 1u;
    }
    if (kept != end)
    {
        // the count of the elements that go is below REDDO2D_ITEMS
        array_moved(world, action->object, end, -(int)(end - kept));
        run->count = kept - run->first;
    }
}
