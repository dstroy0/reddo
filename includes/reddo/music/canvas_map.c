// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// canvas_map.c: the map of the settings of the module, and the exclusive messages that write it (canvas.h). The rows of
// s_rows have the addresses, the values and the start values of the manual, pages 78 to 82.
//
// The manual gives 40 as the start of the place 40 2n 1A, where each place like it has 00. The machine has 00 there,
// and so does the module. The manual also has no values for the types of the two effects. Those of s_reverb and
// s_chorus are the settings that the machine has after each type
#include "canvas.h"

#include "endian/endian.h"
#include "memoria_operor/memoria_operor.h"

// The parts of an exclusive message of Roland, from the byte after f0. First are the maker, the device, the model and
// the command. Then come the address of 3 bytes, the data, the sum and the f7
#define ROLAND_HEAD 0x4110u
#define ROLAND_SET 0x12u
#define MODEL_GS 0x42u
#define MODEL_DISPLAY 0x45u
#define EXCLUSIVE_HEAD 7u
#define EXCLUSIVE_TAIL 2u
// the reset of General MIDI, 7e 7f 09 01 f7, for each device
#define GM_RESET 0x7e7f0901f7ULL
#define GM_RESET_BYTES 5u
// the addresses of the text and of the dots of the display
#define DISPLAY_LETTERS 0x100000u
#define DISPLAY_DOTS 0x100100u

#define EFFECT_TYPES 8u
#define REVERB_SETTINGS 6u
#define CHORUS_SETTINGS 7u

// Places of a type of page that follow each other, with one range and one start value. `step` is 1 for a run of places.
// It is 16 for the same place of each source of the routes
typedef struct
{
    embed_u8 page;
    embed_u8 first;
    embed_u8 last;
    embed_u8 step;
    embed_u8 low;
    embed_u8 high;
    embed_u8 start;
} CanvasRow;

// a page of the map, with one number for each part and for each drum map
#define ROW_DRUM (CANVAS_PAGE_PART + 2u)
#define ROW_ROUTE (CANVAS_PAGE_PART + 1u)

static const CanvasRow s_rows[] = {
    {CANVAS_PAGE_SYSTEM, 0x00u, 0x00u, 1u, 0x00u, 0x0fu, 0x00u},
    {CANVAS_PAGE_SYSTEM, 0x01u, 0x01u, 1u, 0x00u, 0x0fu, 0x04u},
    {CANVAS_PAGE_SYSTEM, 0x02u, 0x03u, 1u, 0x00u, 0x0fu, 0x00u},
    {CANVAS_PAGE_SYSTEM, CANVAS_MASTER_VOLUME, CANVAS_MASTER_VOLUME, 1u, 0x00u, 0x7fu, 0x7fu},
    {CANVAS_PAGE_SYSTEM, CANVAS_MASTER_KEY, CANVAS_MASTER_KEY, 1u, 0x28u, 0x58u, 0x40u},
    {CANVAS_PAGE_SYSTEM, CANVAS_MASTER_PAN, CANVAS_MASTER_PAN, 1u, 0x01u, 0x7fu, 0x40u},
    {CANVAS_PAGE_SYSTEM, CANVAS_RESET, CANVAS_RESET, 1u, 0x00u, 0x00u, 0x00u},
    {CANVAS_PAGE_PATCH, 0x00u, 0x0fu, 1u, 0x20u, 0x7fu, 0x20u},
    {CANVAS_PAGE_PATCH, 0x10u, 0x10u, 1u, 0x00u, 0x18u, 0x02u},
    {CANVAS_PAGE_PATCH, 0x11u, 0x11u, 1u, 0x00u, 0x18u, 0x06u},
    {CANVAS_PAGE_PATCH, 0x12u, 0x19u, 1u, 0x00u, 0x18u, 0x02u},
    {CANVAS_PAGE_PATCH, 0x1au, 0x1fu, 1u, 0x00u, 0x18u, 0x00u},
    {CANVAS_PAGE_PATCH, CANVAS_REVERB_MACRO, CANVAS_REVERB_FILTER, 1u, 0x00u, 0x07u, 0x04u},
    {CANVAS_PAGE_PATCH, CANVAS_REVERB_LEVEL, CANVAS_REVERB_TO_CHORUS, 1u, 0x00u, 0x7fu, 0x00u},
    {CANVAS_PAGE_PATCH, CANVAS_CHORUS_MACRO, CANVAS_CHORUS_FILTER, 1u, 0x00u, 0x07u, 0x02u},
    {CANVAS_PAGE_PATCH, CANVAS_CHORUS_LEVEL, CANVAS_CHORUS_TO_REVERB, 1u, 0x00u, 0x7fu, 0x00u},
    {CANVAS_PAGE_PART, CANVAS_BANK, CANVAS_PROGRAM, 1u, 0x00u, 0x7fu, 0x00u},
    {CANVAS_PAGE_PART, CANVAS_CHANNEL, CANVAS_CHANNEL, 1u, 0x00u, 0x10u, 0x00u},
    {CANVAS_PAGE_PART, CANVAS_TAKES_BEND, CANVAS_POLY, 1u, 0x00u, 0x01u, 0x01u},
    {CANVAS_PAGE_PART, CANVAS_ASSIGN, CANVAS_ASSIGN, 1u, 0x00u, 0x02u, 0x01u},
    {CANVAS_PAGE_PART, CANVAS_RHYTHM, CANVAS_RHYTHM, 1u, 0x00u, 0x02u, 0x00u},
    {CANVAS_PAGE_PART, CANVAS_KEY_SHIFT, CANVAS_KEY_SHIFT, 1u, 0x28u, 0x58u, 0x40u},
    {CANVAS_PAGE_PART, 0x17u, 0x17u, 1u, 0x00u, 0x0fu, 0x08u},
    {CANVAS_PAGE_PART, 0x18u, 0x18u, 1u, 0x00u, 0x0fu, 0x00u},
    {CANVAS_PAGE_PART, CANVAS_VOLUME, CANVAS_VOLUME, 1u, 0x00u, 0x7fu, 0x64u},
    {CANVAS_PAGE_PART, CANVAS_VELOCITY_DEPTH, CANVAS_PAN, 1u, 0x00u, 0x7fu, 0x40u},
    {CANVAS_PAGE_PART, CANVAS_KEY_LOW, CANVAS_KEY_LOW, 1u, 0x00u, 0x7fu, 0x00u},
    {CANVAS_PAGE_PART, CANVAS_KEY_HIGH, CANVAS_KEY_HIGH, 1u, 0x00u, 0x7fu, 0x7fu},
    {CANVAS_PAGE_PART, CANVAS_FREE_ONE, CANVAS_FREE_ONE, 1u, 0x00u, 0x7fu, 0x10u},
    {CANVAS_PAGE_PART, CANVAS_FREE_TWO, CANVAS_FREE_TWO, 1u, 0x00u, 0x7fu, 0x11u},
    {CANVAS_PAGE_PART, CANVAS_CHORUS_SEND, CANVAS_CHORUS_SEND, 1u, 0x00u, 0x7fu, 0x00u},
    {CANVAS_PAGE_PART, CANVAS_REVERB_SEND, CANVAS_REVERB_SEND, 1u, 0x00u, 0x7fu, 0x28u},
    {CANVAS_PAGE_PART, CANVAS_VIBRATO_RATE, CANVAS_VIBRATO_DELAY, 1u, 0x0eu, 0x72u, 0x40u},
    {CANVAS_PAGE_PART, CANVAS_SCALE, 0x4bu, 1u, 0x00u, 0x7fu, 0x40u},
    {ROW_ROUTE, 0x10u, 0x10u, 16u, 0x40u, 0x58u, 0x42u},
    {ROW_ROUTE, 0x00u, 0x50u, 16u, 0x28u, 0x58u, 0x40u},
    {ROW_ROUTE, 0x01u, 0x51u, 16u, 0x00u, 0x7fu, 0x40u},
    {ROW_ROUTE, 0x02u, 0x52u, 16u, 0x00u, 0x7fu, 0x40u},
    {ROW_ROUTE, 0x03u, 0x53u, 16u, 0x00u, 0x7fu, 0x40u},
    {ROW_ROUTE, 0x04u, 0x04u, 16u, 0x00u, 0x7fu, 0x0au},
    {ROW_ROUTE, 0x04u, 0x54u, 16u, 0x00u, 0x7fu, 0x00u},
    {ROW_ROUTE, 0x05u, 0x55u, 16u, 0x00u, 0x7fu, 0x00u},
    {ROW_ROUTE, 0x06u, 0x56u, 16u, 0x00u, 0x7fu, 0x00u},
    {ROW_ROUTE, 0x07u, 0x57u, 16u, 0x00u, 0x7fu, 0x40u},
    {ROW_ROUTE, 0x08u, 0x58u, 16u, 0x00u, 0x7fu, 0x00u},
    {ROW_ROUTE, 0x09u, 0x59u, 16u, 0x00u, 0x7fu, 0x00u},
    {ROW_ROUTE, 0x0au, 0x5au, 16u, 0x00u, 0x7fu, 0x00u},
};
#define ROWS (EMBED_SIZEOF(s_rows) / EMBED_SIZEOF(s_rows[0]))

// The rows of the pages of a drum map. A page has a place for each key, and that of the name has 12 letters
static const CanvasRow s_drum_rows[CANVAS_DRUM_PAGES] = {
    {ROW_DRUM, 0x00u, 0x0bu, 1u, 0x20u, 0x7fu, 0x20u}, {ROW_DRUM, 0x00u, 0x7fu, 1u, 0x00u, 0x7fu, 0x40u},
    {ROW_DRUM, 0x00u, 0x7fu, 1u, 0x00u, 0x7fu, 0x7fu}, {ROW_DRUM, 0x00u, 0x7fu, 1u, 0x00u, 0x7fu, 0x00u},
    {ROW_DRUM, 0x00u, 0x7fu, 1u, 0x00u, 0x7fu, 0x40u}, {ROW_DRUM, 0x00u, 0x7fu, 1u, 0x00u, 0x7fu, 0x7fu},
    {ROW_DRUM, 0x00u, 0x7fu, 1u, 0x00u, 0x7fu, 0x7fu}, {ROW_DRUM, 0x00u, 0x7fu, 1u, 0x00u, 0x01u, 0x00u},
    {ROW_DRUM, 0x00u, 0x7fu, 1u, 0x00u, 0x01u, 0x01u},
};

// The keys of the standard drum set that stop each other, each with the number of its group. The groups are the
// hi-hats, the whistles, the guiros, the cuicas, the triangles and the surdos
static const embed_u8 s_groups[][2] = {{42u, 1u}, {44u, 1u}, {46u, 1u}, {71u, 2u}, {72u, 2u}, {73u, 3u}, {74u, 3u},
                                       {78u, 4u}, {79u, 4u}, {80u, 5u}, {81u, 5u}, {86u, 6u}, {87u, 6u}};

// the settings of each type of reverb, from the character to the send to the chorus
static const embed_u8 s_reverb[EFFECT_TYPES][REVERB_SETTINGS] = {
    {0u, 3u, 64u, 80u, 0u, 0u}, {1u, 4u, 64u, 56u, 0u, 0u}, {2u, 0u, 64u, 64u, 0u, 0u},  {3u, 4u, 64u, 72u, 0u, 0u},
    {4u, 0u, 64u, 64u, 0u, 0u}, {5u, 0u, 64u, 88u, 0u, 0u}, {6u, 0u, 64u, 32u, 40u, 0u}, {7u, 0u, 64u, 64u, 32u, 0u}};
// the settings of each type of chorus, from the filter to the send to the reverb
static const embed_u8 s_chorus[EFFECT_TYPES][CHORUS_SETTINGS] = {
    {0u, 64u, 0u, 112u, 3u, 5u, 0u},   {0u, 64u, 5u, 80u, 9u, 19u, 0u},   {0u, 64u, 8u, 80u, 3u, 19u, 0u},
    {0u, 64u, 16u, 64u, 9u, 16u, 0u},  {0u, 64u, 64u, 127u, 2u, 24u, 0u}, {0u, 64u, 112u, 127u, 1u, 5u, 0u},
    {0u, 64u, 0u, 127u, 0u, 127u, 0u}, {0u, 64u, 80u, 127u, 0u, 127u, 0u}};

// the row of the place `at` of the page `page`, or EMBED_NULL where the map has no such place
static const CanvasRow *row_of(embed_u32 page, embed_u32 at)
{
    if (page >= CANVAS_PAGE_DRUM)
    {
        const CanvasRow *const row = &s_drum_rows[(page - CANVAS_PAGE_DRUM) % CANVAS_DRUM_PAGES];
        return (at <= row->last) ? row : EMBED_NULL;
    }
    const embed_u32 kind =
        (page >= CANVAS_PAGE_ROUTE) ? ROW_ROUTE : ((page >= CANVAS_PAGE_PART) ? CANVAS_PAGE_PART : page);
    for (embed_u32 each = 0u; each < ROWS; each += 1u)
    {
        const CanvasRow *const row = &s_rows[each];
        if ((row->page == kind) && (at >= row->first) && (at <= row->last) && (((at - row->first) % row->step) == 0u))
        {
            return row;
        }
    }
    return EMBED_NULL;
}

static void copied(void *to, const void *from, embed_u32 bytes)
{
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = to, .src = from, .bytes = bytes);
}

int canvas_put(Canvas *canvas, embed_u32 page, embed_u32 at, embed_u32 value)
{
    const CanvasRow *const row = ((page < CANVAS_PAGES) && (at < CANVAS_KEYS)) ? row_of(page, at) : EMBED_NULL;
    if ((row == EMBED_NULL) || (value < row->low) || (value > row->high))
    {
        return 0;
    }
    if ((page == CANVAS_PAGE_SYSTEM) && (at == CANVAS_RESET))
    {
        canvas_reset(canvas);
        return 1;
    }
    embed_u8 *const patch = canvas->map[CANVAS_PAGE_PATCH];
    // the row keeps the value below 128
    canvas->map[page][at] = (embed_u8)value;
    if ((page == CANVAS_PAGE_PATCH) && (at == CANVAS_REVERB_MACRO))
    {
        copied(&patch[CANVAS_REVERB_CHARACTER], s_reverb[value], REVERB_SETTINGS);
    }
    if ((page == CANVAS_PAGE_PATCH) && (at == CANVAS_CHORUS_MACRO))
    {
        copied(&patch[CANVAS_CHORUS_FILTER], s_chorus[value], CHORUS_SETTINGS);
    }
    if ((page >= CANVAS_PAGE_PART) && (page < CANVAS_PAGE_ROUTE) && (at == CANVAS_POLY))
    {
        // the change of the mode is a message for all notes off too, as the controllers 126 and 127 are
        canvas_notes_off(canvas, page - CANVAS_PAGE_PART);
    }
    return 1;
}

// the start value of each place of `canvas`
static void map_started(Canvas *canvas)
{
    for (embed_u32 page = 0u; page < CANVAS_PAGES; page += 1u)
    {
        for (embed_u32 at = 0u; at < CANVAS_KEYS; at += 1u)
        {
            const CanvasRow *const row = row_of(page, at);
            canvas->map[page][at] = (row != EMBED_NULL) ? row->start : 0u;
        }
    }
    embed_u8 *const patch = canvas->map[CANVAS_PAGE_PATCH];
    copied(&patch[CANVAS_REVERB_CHARACTER], s_reverb[patch[CANVAS_REVERB_MACRO]], REVERB_SETTINGS);
    copied(&patch[CANVAS_CHORUS_FILTER], s_chorus[patch[CANVAS_CHORUS_MACRO]], CHORUS_SETTINGS);
    for (embed_u32 part = 0u; part < CANVAS_PARTS; part += 1u)
    {
        // a part takes the channel of its own number
        canvas->map[CANVAS_PAGE_PART + part][CANVAS_CHANNEL] = (embed_u8)part;
    }
    canvas->map[CANVAS_PAGE_PART + 9u][CANVAS_ASSIGN] = CANVAS_ASSIGN_SINGLE;
    canvas->map[CANVAS_PAGE_PART + 9u][CANVAS_RHYTHM] = 1u;
    for (embed_u32 each = 0u; each < (EMBED_SIZEOF(s_groups) / EMBED_SIZEOF(s_groups[0])); each += 1u)
    {
        canvas->map[CANVAS_PAGE_DRUM + CANVAS_DRUM_GROUP][s_groups[each][0]] = s_groups[each][1];
        canvas->map[CANVAS_PAGE_DRUM + CANVAS_DRUM_PAGES + CANVAS_DRUM_GROUP][s_groups[each][0]] = s_groups[each][1];
    }
}

void canvas_reset(Canvas *canvas)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = canvas, .val = 0, .bytes = EMBED_SIZEOF(*canvas));
    map_started(canvas);
    for (embed_u32 at = 0u; at < CANVAS_PARTS; at += 1u)
    {
        canvas->part[at].bend = 0x2000u;
        canvas->part[at].fine = 0x2000u;
        canvas->part[at].coarse = 0x40u;
        canvas->part[at].expression = 0x7fu;
        canvas->part[at].parameter = CANVAS_NONE;
        canvas->part[at].parameter_high = 0x7fu;
        canvas->part[at].parameter_low = 0x7fu;
        canvas->part[at].source = CANVAS_NONE;
    }
}

// The page of the first two bytes of the address `address`, or CANVAS_PAGES where the map has none. The block 0 is the
// part 10, the blocks 1 to 9 are the parts 1 to 9, and the blocks 10 to 15 are the parts 11 to 16
static embed_u32 page_of(embed_u32 address)
{
    const embed_u32 high = address >> 16u;
    const embed_u32 middle = (address >> 8u) & 0xffu;
    const embed_u32 block = middle & 0x0fu;
    const embed_u32 part = (block == 0u) ? 9u : ((block < 10u) ? (block - 1u) : block);
    if (high == 0x41u)
    {
        return ((block < CANVAS_DRUM_PAGES) && ((middle >> 4u) < CANVAS_DRUM_MAPS))
                   ? (CANVAS_PAGE_DRUM + ((middle >> 4u) * CANVAS_DRUM_PAGES) + block)
                   : CANVAS_PAGES;
    }
    if (high != 0x40u)
    {
        return CANVAS_PAGES;
    }
    switch (middle >> 4u)
    {
    case 0u:
        return (block <= CANVAS_PAGE_PATCH) ? block : CANVAS_PAGES;
    case 1u:
        return CANVAS_PAGE_PART + part;
    case 2u:
        return CANVAS_PAGE_ROUTE + part;
    default:
        return CANVAS_PAGES;
    }
}

// The 8 bytes at `at` of the `length` bytes at `bytes`, the first byte highest, and 0 for each byte past the end
static embed_u64 bytes_at(const embed_u8 *bytes, embed_u32 length, embed_u32 at)
{
    embed_u64 word = 0ULL;
    const embed_u32 left = (at < length) ? (length - at) : 0u;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &word, .src = bytes + at, .bytes = (left < 8u) ? left : 8u);
    return EMBED_CALL(magna_extremitas.rd, EndianCfg, .src = (const embed_u8 *)&word, .width = MMGR_ENDIAN_64);
}

// The low 7 bits of the sum of the `length` bytes at `bytes`, 8 bytes at a time. Two halves of a word have sums of 16
// bits, and the multiply adds the four of them
static embed_u32 sum_of(const embed_u8 *bytes, embed_u32 length)
{
    embed_u32 sum = 0u;
    for (embed_u32 at = 0u; at < length; at += 8u)
    {
        const embed_u64 word = bytes_at(bytes, length, at);
        const embed_u64 pairs = (word & 0x00ff00ff00ff00ffULL) + ((word >> 8u) & 0x00ff00ff00ff00ffULL);
        // the sum of 8 bytes has 11 bits
        sum += (embed_u32)((pairs * 0x0001000100010001ULL) >> 48u);
    }
    return sum & 0x7fu;
}

// the `count` bytes of data at `data` into the display, at the address `address`
static int display_put(Canvas *canvas, embed_u32 address, const embed_u8 *data, embed_u32 count)
{
    if ((address == DISPLAY_LETTERS) && (count <= CANVAS_LETTERS))
    {
        canvas->letters_count = count;
        copied(canvas->letters, data, count);
        return 1;
    }
    if ((address == DISPLAY_DOTS) && (count <= CANVAS_DOTS))
    {
        copied(canvas->dots, data, count);
        return 1;
    }
    return 0;
}

int canvas_exclusive(Canvas *canvas, const embed_u8 *bytes, embed_u32 length)
{
    const embed_u64 head = bytes_at(bytes, length, 0u);
    if ((length == GM_RESET_BYTES) && ((head >> 24u) == GM_RESET))
    {
        canvas_reset(canvas);
        return 1;
    }
    if ((length <= (EXCLUSIVE_HEAD + EXCLUSIVE_TAIL)) || ((head >> 48u) != ROLAND_HEAD) ||
        (((head >> 32u) & 0xffu) != ROLAND_SET) || (bytes[length - 1u] != 0xf7u))
    {
        return 0;
    }
    // the sum goes over the address, the data and the byte that makes it 0
    if (sum_of(bytes + 4u, length - 5u) != 0u)
    {
        return 0;
    }
    // the masks keep the byte of the model and the 3 bytes of the address
    const embed_u32 model = (embed_u32)(head >> 40u) & 0xffu;
    const embed_u32 address = (embed_u32)(head >> 8u) & 0xffffffu;
    const embed_u8 *const data = bytes + EXCLUSIVE_HEAD;
    const embed_u32 count = length - (EXCLUSIVE_HEAD + EXCLUSIVE_TAIL);
    if (model == MODEL_DISPLAY)
    {
        return display_put(canvas, address, data, count);
    }
    if (model != MODEL_GS)
    {
        return 0;
    }
    int taken = 0;
    const embed_u32 page = page_of(address);
    // each byte of the data is a setting of its own, at the address after the one before
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        const embed_u32 place = (address & 0x7fu) + at;
        // the pitch offset has two bytes, and the module takes them in one message alone
        const int apart = (page >= CANVAS_PAGE_PART) && (page < CANVAS_PAGE_ROUTE) &&
                          (((place == CANVAS_PITCH_OFFSET) && ((at + 1u) == count)) ||
                           ((place == CANVAS_PITCH_OFFSET_LOW) && (at == 0u)));
        taken = (!apart && canvas_put(canvas, page, place, data[at])) || taken;
    }
    return taken;
}
