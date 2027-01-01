// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// canvas_note.c: the notes of the module (canvas.h). A note takes a free partial for each one that its tone needs.
// Where too few are free, the part with the lowest priority loses its oldest notes. The part 10 has the highest
// priority, and then the parts 1 to 9 and 11 to 16 in their order. A part keeps as many partials as its reserve has
#include "canvas.h"

// the parts from the lowest priority to the highest
static const embed_u8 s_lowest_first[CANVAS_PARTS] = {15u, 14u, 13u, 12u, 11u, 10u, 8u, 7u,
                                                      6u,  5u,  4u,  3u,  2u,  1u,  0u, 9u};

static const embed_u8 *part_page(const Canvas *canvas, embed_u32 part)
{
    return canvas->map[CANVAS_PAGE_PART + part];
}

// the pages of the drum map of `part`, or EMBED_NULL for a part that plays a tone
static const embed_u8 (*drums_of(const Canvas *canvas, embed_u32 part)) [CANVAS_KEYS] {
    const embed_u32 map = part_page(canvas, part)[CANVAS_RHYTHM];
    return (map != 0u) ? &canvas->map[CANVAS_PAGE_DRUM + ((map - 1u) * CANVAS_DRUM_PAGES)] : EMBED_NULL;
}

// the reserve of `part`, whose place in the map is that of its block
static embed_u32 reserve_of(const Canvas *canvas, embed_u32 part)
{
    const embed_u32 block = (part == 9u) ? 0u : ((part < 9u) ? (part + 1u) : part);
    return canvas->map[CANVAS_PAGE_PATCH][CANVAS_RESERVE + block];
}

static embed_u32 used_by(const Canvas *canvas, embed_u32 part)
{
    embed_u32 used = 0u;
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        const CanvasPartial *const partial = &canvas->partial[at];
        used += ((partial->state != CANVAS_FREE) && (partial->part == part)) ? 1u : 0u;
    }
    return used;
}

static embed_u32 free_count(const Canvas *canvas)
{
    embed_u32 count = 0u;
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        count += (canvas->partial[at].state == CANVAS_FREE) ? 1u : 0u;
    }
    return count;
}

// each partial of the oldest note of `part` free
static void oldest_stopped(Canvas *canvas, embed_u32 part)
{
    embed_u64 oldest = ~0ULL;
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        const CanvasPartial *const partial = &canvas->partial[at];
        const int older = (partial->state != CANVAS_FREE) && (partial->part == part) && (partial->begun < oldest);
        oldest = older ? partial->begun : oldest;
    }
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        if ((canvas->partial[at].state != CANVAS_FREE) && (canvas->partial[at].begun == oldest))
        {
            canvas->partial[at].state = CANVAS_FREE;
        }
    }
}

// The part that loses a note, so that `part` can have `needed` partials more. It is the lowest one past its reserve,
// with those partials in the count of `part`. Where none is, it is `part` itself where it plays, and else the lowest
// that does
static embed_u32 loser_of(const Canvas *canvas, embed_u32 part, embed_u32 needed)
{
    embed_u32 lowest = CANVAS_NONE;
    for (embed_u32 at = 0u; at < CANVAS_PARTS; at += 1u)
    {
        const embed_u32 other = s_lowest_first[at];
        const embed_u32 used = used_by(canvas, other);
        const embed_u32 wanted = used + ((other == part) ? needed : 0u);
        if ((used != 0u) && (wanted > reserve_of(canvas, other)))
        {
            return other;
        }
        lowest = ((used != 0u) && (lowest == CANVAS_NONE)) ? other : lowest;
    }
    return (used_by(canvas, part) != 0u) ? part : lowest;
}

// a partial released, or in the state of a pedal where one of `part` has it
static void partial_up(Canvas *canvas, CanvasPartial *partial)
{
    const CanvasPart *const part = &canvas->part[partial->part];
    partial->state = ((part->hold >= 0x40u) || (partial->kept != 0u)) ? CANVAS_PEDAL : CANVAS_RELEASED;
}

// The notes that the new note of `key` stops. A drum stops those of its group. A part with one voice stops its other
// notes. In the mode of one note for each key, the note of the same key stops
static void others_stopped(Canvas *canvas, embed_u32 part, embed_u32 key)
{
    const embed_u8 *const page = part_page(canvas, part);
    const embed_u8(*const drums)[CANVAS_KEYS] = drums_of(canvas, part);
    const embed_u32 group = (drums != EMBED_NULL) ? drums[CANVAS_DRUM_GROUP][key] : 0u;
    const int single = page[CANVAS_ASSIGN] == CANVAS_ASSIGN_SINGLE;
    const int mono = (page[CANVAS_POLY] == 0u) && (drums == EMBED_NULL);
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        CanvasPartial *const partial = &canvas->partial[at];
        if ((partial->state == CANVAS_FREE) || (partial->part != part))
        {
            continue;
        }
        const int grouped = (group != 0u) && (drums[CANVAS_DRUM_GROUP][partial->key] == group);
        if (mono || grouped || (single && (partial->key == key)))
        {
            partial->state = CANVAS_FREE;
        }
    }
}

// The voice of `part` that sounds for the key `source` goes on with the key `key`. The answer is 0 where no key that is
// down or in a pedal has such a voice
static int voice_moved(Canvas *canvas, embed_u32 part, embed_u32 source, embed_u32 key)
{
    embed_u64 note = 0ULL;
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        const CanvasPartial *const partial = &canvas->partial[at];
        const int sounds = ((partial->state == CANVAS_DOWN) || (partial->state == CANVAS_PEDAL)) &&
                           (partial->part == part) && (partial->key == source);
        note = (sounds && (partial->begun > note)) ? partial->begun : note;
    }
    for (embed_u32 at = 0u; (note != 0ULL) && (at < CANVAS_PARTIALS); at += 1u)
    {
        CanvasPartial *const partial = &canvas->partial[at];
        if ((partial->state != CANVAS_FREE) && (partial->begun == note))
        {
            // a key is below 128
            partial->key = (embed_u8)key;
            partial->state = CANVAS_DOWN;
            partial->kept = 0u;
        }
    }
    return note != 0ULL;
}

void canvas_note_on(Canvas *canvas, embed_u32 part, embed_u32 key, embed_u32 velocity, embed_u32 partials)
{
    const embed_u8(*const drums)[CANVAS_KEYS] = drums_of(canvas, part);
    if ((drums != EMBED_NULL) && (drums[CANVAS_DRUM_TAKES_ON][key] == 0u))
    {
        return;
    }
    const embed_u32 source = canvas->part[part].source;
    canvas->part[part].source = CANVAS_NONE;
    if ((source != CANVAS_NONE) && (drums == EMBED_NULL) && voice_moved(canvas, part, source, key))
    {
        return;
    }
    others_stopped(canvas, part, key);
    while (free_count(canvas) < partials)
    {
        oldest_stopped(canvas, loser_of(canvas, part, partials));
    }
    canvas->notes += 1u;
    embed_u32 left = partials;
    for (embed_u32 at = 0u; (at < CANVAS_PARTIALS) && (left != 0u); at += 1u)
    {
        if (canvas->partial[at].state == CANVAS_FREE)
        {
            // a part is below 16, and a key and a velocity are below 128
            canvas->partial[at] = (CanvasPartial){.state = CANVAS_DOWN,
                                                  .part = (embed_u8)part,
                                                  .key = (embed_u8)key,
                                                  .velocity = (embed_u8)velocity,
                                                  .source = source,
                                                  .begun = canvas->notes};
            left -= 1u;
        }
    }
}

void canvas_note_off(Canvas *canvas, embed_u32 part, embed_u32 key)
{
    const embed_u8(*const drums)[CANVAS_KEYS] = drums_of(canvas, part);
    if ((drums != EMBED_NULL) && (drums[CANVAS_DRUM_TAKES_OFF][key] == 0u))
    {
        return;
    }
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        CanvasPartial *const partial = &canvas->partial[at];
        if ((partial->state == CANVAS_DOWN) && (partial->part == part) && (partial->key == key))
        {
            partial_up(canvas, partial);
        }
    }
}

void canvas_notes_off(Canvas *canvas, embed_u32 part)
{
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        CanvasPartial *const partial = &canvas->partial[at];
        if ((partial->state == CANVAS_DOWN) && (partial->part == part))
        {
            partial_up(canvas, partial);
        }
    }
}

void canvas_sounds_off(Canvas *canvas, embed_u32 part)
{
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        CanvasPartial *const partial = &canvas->partial[at];
        partial->state = (partial->part == part) ? CANVAS_FREE : partial->state;
    }
}

void canvas_pedals_changed(Canvas *canvas, embed_u32 part)
{
    const int sostenuto = canvas->part[part].sostenuto >= 0x40u;
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        CanvasPartial *const partial = &canvas->partial[at];
        if (partial->part == part)
        {
            partial->kept = sostenuto ? partial->kept : 0u;
        }
        if ((partial->part == part) && (partial->state == CANVAS_PEDAL))
        {
            partial_up(canvas, partial);
        }
    }
}

void canvas_sostenuto_down(Canvas *canvas, embed_u32 part)
{
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        CanvasPartial *const partial = &canvas->partial[at];
        partial->kept = ((partial->state == CANVAS_DOWN) && (partial->part == part)) ? 1u : partial->kept;
    }
}

void canvas_partial_ended(Canvas *canvas, embed_u32 partial)
{
    canvas->partial[partial].state = CANVAS_FREE;
}
