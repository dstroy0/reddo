// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// spine_write_order.c: the order that an export gives the names of an animation and of a skin. Spine puts the records
// of an animation in the order of their names. A file with another order has lines of `order` in the skeleton, and the
// names there come first. The attachments of a skin have the order of their lines in the text
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "spine_write_internal.h"

// the order of two names of the lines `order`: by the word of their line, then by the name
static int order_name_order(const void *left, const void *right)
{
    const SpineOrderName *const one = (const SpineOrderName *)left;
    const SpineOrderName *const other = (const SpineOrderName *)right;
    const StatementWord words[2][2] = {{one->kind, one->name}, {other->kind, other->name}};
    int order = 0;
    for (unsigned int at = 0u; (order == 0) && (at < 2u); at += 1u)
    {
        const StatementWord mine = words[0][at];
        const StatementWord theirs = words[1][at];
        const unsigned int least = (mine.length < theirs.length) ? mine.length : theirs.length;
        const embed_iword bytes =
            EMBED_CALL(memor.cmp, MemoriaCfg, .src = mine.text, .other = theirs.text, .bytes = least);
        order = (bytes != 0) ? ((bytes < 0) ? -1 : 1)
                             : ((mine.length < theirs.length) ? -1 : ((mine.length > theirs.length) ? 1 : 0));
    }
    return order;
}

unsigned int spine_order_laid(const SpineWrite *write, const Reddo2dAnimation *animation, SpineOrder *order)
{
    order->names = EMBED_NULL;
    order->count = 0u;
    if (animation->order_length == 0u)
    {
        return REDDO2D_READ;
    }
    // a name takes two bytes of its line at least
    const embed_word room = ((embed_word)animation->order_length / 2u) + 1u;
    order->names =
        (SpineOrderName *)g_platform_guard->temporary_buf_alloc(room * EMBED_SIZEOF(SpineOrderName), write->owner);
    if (order->names == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    const char *const text = write->skeleton->strings + animation->order;
    for (unsigned int at = 0u; at < animation->order_length;)
    {
        const StatementLine line = statement_line(text, animation->order_length, at);
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        // the read of the skeleton split the same line
        const int split = statement_words_split(line.text, line.length, words, &count) == REDDO2D_READ;
        for (unsigned int word = 2u; split && (word < count); word += 1u)
        {
            order->names[order->count] = (SpineOrderName){.kind = words[1], .name = words[word], .place = order->count};
            order->count += 1u;
        }
        at = line.next;
    }
    return (statement_sorted(order->names, order->count, EMBED_SIZEOF(SpineOrderName), order_name_order,
                             write->owner) == REDDO2D_NONE)
               ? REDDO2D_NO_CELL
               : REDDO2D_READ;
}

void spine_order_ended(const SpineWrite *write, SpineOrder *order)
{
    if (order->names != EMBED_NULL)
    {
        g_platform_guard->buf_release(order->names, write->owner);
        order->names = EMBED_NULL;
    }
}

unsigned int spine_order_place(const SpineOrder *order, const char *kind, const char *name)
{
    const SpineOrderName sought = {.kind = {.text = kind, .length = spine_write_length(kind)},
                                   .name = {.text = name, .length = spine_write_length(name)}};
    unsigned int low = 0u;
    unsigned int high = order->count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int side = order_name_order(&order->names[middle], &sought);
        if (side == 0)
        {
            return order->names[middle].place;
        }
        low = (side < 0) ? (middle + 1u) : low;
        high = (side < 0) ? high : middle;
    }
    return REDDO2D_NONE;
}

// the order of two attachments: by skin, by the first line of their `slot` in that skin, and by their lines
static int order_line_order(const void *left, const void *right)
{
    const SpineOrderLine *const one = (const SpineOrderLine *)left;
    const SpineOrderLine *const other = (const SpineOrderLine *)right;
    const unsigned int own[3] = {one->skin, one->first, one->line};
    const unsigned int others[3] = {other->skin, other->first, other->line};
    int order = 0;
    for (unsigned int at = 0u; (order == 0) && (at < 3u); at += 1u)
    {
        order = (own[at] < others[at]) ? -1 : ((own[at] > others[at]) ? 1 : 0);
    }
    return order;
}

SpineOrderLine *spine_order_attachments(const SpineWrite *write)
{
    const Reddo2dSkeleton *const skeleton = write->skeleton;
    const unsigned int count = skeleton->count.attachments;
    // the attachments are REDDO2D_ATTACHMENTS at most, and thus their bytes fit a size
    SpineOrderLine *const lines = (SpineOrderLine *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)count * EMBED_SIZEOF(SpineOrderLine)) + 8u, write->owner);
    if (lines == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    for (unsigned int at = 0u; at < count;)
    {
        // the attachments of one `slot` in one skin lie together in the table
        const Reddo2dAttachment *const run = &skeleton->attachments[at];
        unsigned int end = at;
        unsigned int first = run->line;
        for (; (end < count) && (skeleton->attachments[end].skin == run->skin) &&
               (skeleton->attachments[end].slot == run->slot);
             end += 1u)
        {
            first = (skeleton->attachments[end].line < first) ? skeleton->attachments[end].line : first;
        }
        for (; at < end; at += 1u)
        {
            const Reddo2dAttachment *const own = &skeleton->attachments[at];
            lines[at] = (SpineOrderLine){.skin = own->skin, .first = first, .line = own->line, .place = at};
        }
    }
    if (statement_sorted(lines, count, EMBED_SIZEOF(SpineOrderLine), order_line_order, write->owner) == REDDO2D_NONE)
    {
        g_platform_guard->buf_release(lines, write->owner);
        return EMBED_NULL;
    }
    return lines;
}
