// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// canvas_test.c: the check of the messages of the sound module. Each message that an SC-55 takes has a case. They are
// the controllers, the RPN and the NRPN, the messages of the mode and the exclusive ones. The bytes of the exclusive
// messages are those of the manual, with their sums.
//
// The notes follow the pedals, the modes and the drum groups. Where all partials play, the part with the lowest
// priority loses its oldest note, and a part keeps its reserve. Last, random messages leave each place of the map in
// its range
#include "../../../../../../includes/reddo/music/canvas.h"
#include "../../../check/check.h"
#include "platform/platform.h"

#define RANDOM_MESSAGES 200000u

static Canvas s_canvas;

static const embed_u8 *part_page(embed_u32 part)
{
    return s_canvas.map[CANVAS_PAGE_PART + part];
}

// a text of bytes as an exclusive message, from the byte after f0 to the f7
#define EXCLUSIVE(bytes_)                                                                                              \
    canvas_exclusive(&s_canvas, (const embed_u8 *)(bytes_), (embed_u32)(EMBED_SIZEOF(bytes_) - 1u))

static void control(embed_u32 channel, embed_u32 number, embed_u32 value)
{
    canvas_message(&s_canvas, 0xb0u | channel, number, value);
}

// a parameter with the number of the bytes `high` and `low` set to `value`, registered or not
static void parameter(embed_u32 channel, int registered, embed_u32 high, embed_u32 low, embed_u32 value)
{
    control(channel, registered ? 101u : 99u, high);
    control(channel, registered ? 100u : 98u, low);
    control(channel, 6u, value);
}

static void note(embed_u32 channel, embed_u32 key, embed_u32 velocity)
{
    canvas_message(&s_canvas, 0x90u | channel, key, velocity);
}

// the partials of `part` in the state `state`
static embed_u32 count_of(embed_u32 part, embed_u32 state)
{
    embed_u32 count = 0u;
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        count += ((s_canvas.partial[at].state == state) && (s_canvas.partial[at].part == part)) ? 1u : 0u;
    }
    return count;
}

// whether a partial of `part` with `key` is in the state `state`
static int plays(embed_u32 part, embed_u32 key, embed_u32 state)
{
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        const CanvasPartial *const partial = &s_canvas.partial[at];
        if ((partial->state == state) && (partial->part == part) && (partial->key == key))
        {
            return 1;
        }
    }
    return 0;
}

static void start_checked(void)
{
    canvas_reset(&s_canvas);
    const embed_u8 *const patch = s_canvas.map[CANVAS_PAGE_PATCH];
    check_that((part_page(0u)[CANVAS_VOLUME] == 100u) && (part_page(0u)[CANVAS_PAN] == 64u) &&
                   (part_page(0u)[CANVAS_REVERB_SEND] == 40u) && (part_page(5u)[CANVAS_CHANNEL] == 5u),
               "a part starts at volume 100, in the middle, with reverb 40 and on its own channel");
    check_that((part_page(9u)[CANVAS_RHYTHM] == 1u) && (part_page(9u)[CANVAS_ASSIGN] == CANVAS_ASSIGN_SINGLE) &&
                   (part_page(8u)[CANVAS_RHYTHM] == 0u) && (part_page(8u)[CANVAS_ASSIGN] == CANVAS_ASSIGN_LIMITED),
               "part 10 alone starts as the drums");
    check_that((patch[CANVAS_REVERB_MACRO] == 4u) && (patch[CANVAS_REVERB_LEVEL] == 64u) &&
                   (patch[CANVAS_CHORUS_FEEDBACK] == 8u) && (patch[CANVAS_CHORUS_DEPTH] == 19u),
               "the effects start as hall 2 and chorus 3");
    embed_u32 reserve = 0u;
    for (embed_u32 at = 0u; at < CANVAS_PARTS; at += 1u)
    {
        reserve += patch[CANVAS_RESERVE + at];
    }
    check_that(reserve == CANVAS_PARTIALS, "the reserves of all parts have the 24 partials");
    check_that((s_canvas.map[CANVAS_PAGE_ROUTE][CANVAS_ROUTE_BEND] == 0x42u) &&
                   (s_canvas.map[CANVAS_PAGE_ROUTE][0x04u] == 0x0au) && (s_canvas.map[CANVAS_PAGE_ROUTE][0x1au] == 0u),
               "the bend starts at two semitones, and the modulation at a vibrato");
}

static void exclusive_checked(void)
{
    canvas_reset(&s_canvas);
    const embed_u8 *const system = s_canvas.map[CANVAS_PAGE_SYSTEM];
    const embed_u8 *const patch = s_canvas.map[CANVAS_PAGE_PATCH];
    check_that(EXCLUSIVE("\x41\x10\x42\x12\x40\0\4\x64\x58\xf7") && (system[CANVAS_MASTER_VOLUME] == 100u),
               "the message of the manual for the master volume");
    check_that(EXCLUSIVE("\x41\x10\x42\x12\x40\0\0\0\7\x0e\x08\x23\xf7") && (system[1] == 7u) && (system[2] == 14u) &&
                   (system[3] == 8u),
               "the message of the manual for the master tune, one byte for each address");
    check_that(EXCLUSIVE("\x41\x10\x42\x12\x40\1\x30\2\4\0\x7f\x0a\xf7") && (patch[CANVAS_REVERB_CHARACTER] == 4u) &&
                   (patch[CANVAS_REVERB_LEVEL] == 127u) && (patch[CANVAS_REVERB_TIME] == 64u),
               "a type of reverb and settings after it in one message");
    check_that(EXCLUSIVE("\x41\x10\x42\x12\x40\1\x38\4\3\xf7") && (patch[CANVAS_CHORUS_FEEDBACK] == 64u) &&
                   (patch[CANVAS_CHORUS_DELAY] == 127u) && (patch[CANVAS_CHORUS_RATE] == 2u),
               "a type of chorus sets the settings of that type");
    check_that(EXCLUSIVE("\x41\x10\x42\x12\x40\x12\2\0\x2c\xf7") && (part_page(1u)[CANVAS_CHANNEL] == 0u),
               "part 2 takes channel 1");
    check_that(EXCLUSIVE("\x41\x10\x42\x12\x40\x1a\x15\2\x0f\xf7") && (part_page(10u)[CANVAS_RHYTHM] == 2u),
               "the block A is part 11, which plays the drum map 2");
    check_that(EXCLUSIVE("\x41\x10\x42\x12\x40\x11\x40\x40\x72\x40\x40\x0e\x40\x40\x40\x0e\x40\x40\x0e\x53\xf7") &&
                   (part_page(0u)[CANVAS_SCALE + 1u] == 0x72u) && (part_page(0u)[CANVAS_SCALE + 11u] == 0x0eu),
               "the tuning of all twelve notes of a scale");
    check_that(EXCLUSIVE("\x41\x10\x42\x12\x41\x13\x26\7\x7f\xf7") &&
                   (s_canvas.map[CANVAS_PAGE_DRUM + CANVAS_DRUM_PAGES + CANVAS_DRUM_GROUP][38] == 7u),
               "a key of the drum map 2 has its group");

    check_that(!EXCLUSIVE("\x41\x10\x42\x12\x40\0\4\x50\x58\xf7") && (system[CANVAS_MASTER_VOLUME] == 100u),
               "a message with a wrong sum changes nothing");
    check_that(!EXCLUSIVE("\x41\x11\x42\x12\x40\0\4\x50\x6c\xf7") && !EXCLUSIVE("\x43\x10\x42\x12\x40\0\4\x50\x6c\xf7"),
               "a message to another device or of another maker changes nothing");
    check_that(!EXCLUSIVE("\x41\x10\x42\x12\x40\0\5\x20\x1b\xf7") && (system[CANVAS_MASTER_KEY] == 0x40u),
               "a value outside of the range of its place changes nothing");
    check_that(!EXCLUSIVE("\x41\x10\x42\x12\x40\0\7\1\x38\xf7") && !EXCLUSIVE("\x41\x10\x42\x12\xf7") && !EXCLUSIVE(""),
               "a place that the map does not have refuses, and so does a short message");

    check_that(EXCLUSIVE("\x41\x10\x45\x12\x10\0\0RPRO\x2d\xf7") && (s_canvas.letters_count == 4u) &&
                   (s_canvas.letters[0] == 0x52u) && (s_canvas.letters[3] == 0x4fu),
               "a song writes letters on the display");
    check_that(EXCLUSIVE("\x41\x10\x45\x12\x10\1\0\x1f\x11\x3f\xf7") && (s_canvas.dots[0] == 0x1fu) &&
                   (s_canvas.dots[1] == 0x11u),
               "a song draws dots on the display");
    note(0u, 60u, 100u);
    check_that(EXCLUSIVE("\x41\x10\x42\x12\x40\0\x7f\0\x41\xf7") && (system[CANVAS_MASTER_VOLUME] == 127u) &&
                   (part_page(1u)[CANVAS_CHANNEL] == 1u) && (count_of(0u, CANVAS_DOWN) == 0u),
               "the reset of GS gives each start value back and stops the notes");
    control(0u, 7u, 3u);
    check_that(EXCLUSIVE("\x7e\x7f\x09\1\xf7") && (part_page(0u)[CANVAS_VOLUME] == 100u), "so does the reset of GM");
}

static void controllers_checked(void)
{
    canvas_reset(&s_canvas);
    static const embed_u8 s_settings[4][2] = {
        {7u, CANVAS_VOLUME}, {10u, CANVAS_PAN}, {91u, CANVAS_REVERB_SEND}, {93u, CANVAS_CHORUS_SEND}};
    int right = 1;
    for (embed_u32 at = 0u; at < 4u; at += 1u)
    {
        control(3u, s_settings[at][0], 33u + at);
        right = right && (part_page(3u)[s_settings[at][1]] == (33u + at)) &&
                (part_page(2u)[s_settings[at][1]] != (33u + at));
    }
    check_that(right, "volume, pan, reverb and chorus write the map of the part of their channel alone");
    control(3u, 10u, 0u);
    check_that(part_page(3u)[CANVAS_PAN] == 1u, "a pan of 0 is the left side, and not the random place of the map");

    const CanvasPart *const part = &s_canvas.part[3];
    control(3u, 1u, 11u);
    control(3u, 5u, 12u);
    control(3u, 11u, 13u);
    control(3u, 65u, 127u);
    control(3u, 67u, 127u);
    control(3u, 16u, 14u);
    control(3u, 17u, 15u);
    canvas_message(&s_canvas, 0xd3u, 16u, 0u);
    canvas_message(&s_canvas, 0xa3u, 60u, 17u);
    canvas_message(&s_canvas, 0xe3u, 0x12u, 0x34u);
    check_that((part->modulation == 11u) && (part->portamento_time == 12u) && (part->expression == 13u) &&
                   (part->portamento == 127u) && (part->soft == 127u) && (part->free_one == 14u) &&
                   (part->free_two == 15u),
               "modulation, portamento, expression, the soft pedal and the two free controllers");
    check_that((part->pressure == 16u) && (part->key_pressure[60] == 17u) && (part->bend == 0x1a12u),
               "the pressure of a channel and of a key, and the bend of 14 bits");
    control(3u, 84u, 57u);
    check_that(part->source == 57u, "the controller 84 has the key that the next note comes from");
    control(3u, 121u, 0u);
    check_that(part->source == CANVAS_NONE, "the reset of the controllers takes that key away");
    check_that((part->modulation == 0u) && (part->expression == 127u) && (part->bend == 0x2000u) &&
                   (part->pressure == 0u) && (part->key_pressure[60] == 0u) && (part->portamento == 0u) &&
                   (part->soft == 0u) && (part_page(3u)[CANVAS_VOLUME] == 33u),
               "the reset of the controllers leaves the volume as it is");

    control(3u, 0u, 8u);
    check_that(part_page(3u)[CANVAS_BANK] == 0u, "a bank waits for the next program change");
    control(3u, 32u, 5u);
    canvas_message(&s_canvas, 0xc3u, 24u, 0u);
    check_that((part_page(3u)[CANVAS_BANK] == 8u) && (part_page(3u)[CANVAS_PROGRAM] == 24u),
               "the program change takes the bank, whose low byte has no effect");

    // each switch off, and then the message that it stops
    static const struct
    {
        embed_u8 place;
        embed_u8 status;
        embed_u8 first;
        embed_u8 second;
    } stopped[] = {{CANVAS_TAKES_BEND, 0xe4u, 1u, 1u},         {CANVAS_TAKES_PRESSURE, 0xd4u, 9u, 0u},
                   {CANVAS_TAKES_PROGRAM, 0xc4u, 9u, 0u},      {CANVAS_TAKES_KEY_PRESSURE, 0xa4u, 9u, 9u},
                   {CANVAS_TAKES_NOTE, 0x94u, 9u, 9u},         {CANVAS_TAKES_MODULATION, 0xb4u, 1u, 9u},
                   {CANVAS_TAKES_VOLUME, 0xb4u, 7u, 9u},       {CANVAS_TAKES_PAN, 0xb4u, 10u, 9u},
                   {CANVAS_TAKES_EXPRESSION, 0xb4u, 11u, 9u},  {CANVAS_TAKES_HOLD, 0xb4u, 64u, 99u},
                   {CANVAS_TAKES_PORTAMENTO, 0xb4u, 65u, 99u}, {CANVAS_TAKES_SOSTENUTO, 0xb4u, 66u, 99u},
                   {CANVAS_TAKES_SOFT, 0xb4u, 67u, 99u},       {CANVAS_TAKES_CONTROL, 0xb4u, 91u, 9u},
                   {CANVAS_TAKES_RPN, 0xb4u, 100u, 0u},        {CANVAS_TAKES_NRPN, 0xb4u, 98u, 0u}};
    static Canvas s_before;
    right = 1;
    for (embed_u32 at = 0u; at < (EMBED_SIZEOF(stopped) / EMBED_SIZEOF(stopped[0])); at += 1u)
    {
        canvas_reset(&s_canvas);
        right = right && canvas_put(&s_canvas, CANVAS_PAGE_PART + 4u, stopped[at].place, 0u);
        s_before = s_canvas;
        canvas_message(&s_canvas, stopped[at].status, stopped[at].first, stopped[at].second);
        right = right && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = &s_before, .other = &s_canvas,
                                     .bytes = EMBED_SIZEOF(s_canvas)) == 0);
        (void)canvas_put(&s_canvas, CANVAS_PAGE_PART + 4u, stopped[at].place, 1u);
        canvas_message(&s_canvas, stopped[at].status, stopped[at].first, stopped[at].second);
        right = right && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = &s_before, .other = &s_canvas,
                                     .bytes = EMBED_SIZEOF(s_canvas)) != 0);
    }
    check_that(right, "each of the 16 switches of a part stops its own type of message");
}

static void parameters_checked(void)
{
    canvas_reset(&s_canvas);
    parameter(0u, 1, 0u, 0u, 12u);
    check_that(s_canvas.map[CANVAS_PAGE_ROUTE][CANVAS_ROUTE_BEND] == 0x4cu, "the range of the bend is an octave");
    parameter(0u, 1, 0u, 0u, 25u);
    check_that(s_canvas.map[CANVAS_PAGE_ROUTE][CANVAS_ROUTE_BEND] == 0x4cu, "a range past two octaves changes nothing");
    parameter(0u, 1, 0u, 1u, 0x20u);
    control(0u, 38u, 0x11u);
    parameter(0u, 1, 0u, 2u, 0x34u);
    check_that((s_canvas.part[0].fine == 0x1011u) && (s_canvas.part[0].coarse == 0x34u), "the fine and coarse tuning");
    control(0u, 101u, 127u);
    control(0u, 100u, 127u);
    control(0u, 6u, 0x40u);
    check_that(s_canvas.part[0].coarse == 0x34u, "the number for none ends the data entries");

    static const embed_u8 s_tone[8][2] = {{0x08u, CANVAS_VIBRATO_RATE},  {0x09u, CANVAS_VIBRATO_DEPTH},
                                          {0x0au, CANVAS_VIBRATO_DELAY}, {0x20u, CANVAS_CUTOFF},
                                          {0x21u, CANVAS_RESONANCE},     {0x63u, CANVAS_ATTACK},
                                          {0x64u, CANVAS_DECAY},         {0x66u, CANVAS_RELEASE}};
    int right = 1;
    for (embed_u32 at = 0u; at < 8u; at += 1u)
    {
        parameter(1u, 0, 1u, s_tone[at][0], 0x50u + at);
        right = right && (part_page(1u)[s_tone[at][1]] == (0x50u + at));
        parameter(1u, 0, 1u, s_tone[at][0], 0x73u);
        right = right && (part_page(1u)[s_tone[at][1]] == (0x50u + at));
    }
    check_that(right, "the eight changes of a tone, each inside its range");

    static const embed_u8 s_drum[4][2] = {
        {0x18u, CANVAS_DRUM_PITCH}, {0x1au, CANVAS_DRUM_LEVEL}, {0x1cu, CANVAS_DRUM_PAN}, {0x1du, CANVAS_DRUM_REVERB}};
    right = 1;
    for (embed_u32 at = 0u; at < 4u; at += 1u)
    {
        parameter(9u, 0, s_drum[at][0], 38u, 0x20u + at);
        right = right && (s_canvas.map[CANVAS_PAGE_DRUM + s_drum[at][1]][38] == (0x20u + at));
        parameter(1u, 0, s_drum[at][0], 40u, 0x20u + at);
        right = right && (s_canvas.map[CANVAS_PAGE_DRUM + s_drum[at][1]][40] != (0x20u + at));
    }
    check_that(right, "pitch, level, pan and reverb of a drum, on a part that plays drums alone");
}

static void pedals_checked(void)
{
    canvas_reset(&s_canvas);
    note(0u, 60u, 100u);
    check_that(plays(0u, 60u, CANVAS_DOWN), "a note takes a partial");
    note(0u, 60u, 0u);
    check_that(plays(0u, 60u, CANVAS_RELEASED), "a note on with the velocity 0 ends the note");
    note(0u, 62u, 100u);
    control(0u, 64u, 127u);
    canvas_message(&s_canvas, 0x80u, 62u, 64u);
    check_that(plays(0u, 62u, CANVAS_PEDAL), "the hold pedal has a note after its key goes up");
    control(0u, 64u, 63u);
    check_that(plays(0u, 62u, CANVAS_RELEASED), "the pedal goes up below 64, and the note ends");

    canvas_reset(&s_canvas);
    note(0u, 60u, 100u);
    control(0u, 66u, 127u);
    note(0u, 64u, 100u);
    note(0u, 60u, 0u);
    note(0u, 64u, 0u);
    check_that(plays(0u, 60u, CANVAS_PEDAL) && plays(0u, 64u, CANVAS_RELEASED),
               "the sostenuto pedal has the keys that were down before it, and no key after it");
    control(0u, 66u, 0u);
    check_that(plays(0u, 60u, CANVAS_RELEASED), "the sostenuto pedal goes up");

    canvas_reset(&s_canvas);
    note(0u, 60u, 100u);
    control(0u, 64u, 127u);
    control(0u, 123u, 0u);
    check_that(plays(0u, 60u, CANVAS_PEDAL), "the end of all notes leaves those of a pedal");
    control(0u, 120u, 0u);
    check_that(count_of(0u, CANVAS_FREE) >= 1u && !plays(0u, 60u, CANVAS_PEDAL), "the end of all sounds leaves none");

    canvas_reset(&s_canvas);
    control(0u, 126u, 1u);
    note(0u, 60u, 100u);
    note(0u, 64u, 100u);
    check_that((count_of(0u, CANVAS_DOWN) == 1u) && plays(0u, 64u, CANVAS_DOWN), "a part with one voice");
    control(0u, 127u, 0u);
    check_that(plays(0u, 64u, CANVAS_RELEASED), "the change of the mode ends the notes");
    (void)canvas_put(&s_canvas, CANVAS_PAGE_PART, CANVAS_KEY_LOW, 48u);
    note(0u, 47u, 100u);
    check_that(!plays(0u, 47u, CANVAS_DOWN), "a key below the range of the part plays nothing");
}

static void drums_checked(void)
{
    canvas_reset(&s_canvas);
    note(9u, 46u, 100u);
    note(9u, 38u, 100u);
    note(9u, 42u, 100u);
    check_that(!plays(9u, 46u, CANVAS_DOWN) && plays(9u, 42u, CANVAS_DOWN) && plays(9u, 38u, CANVAS_DOWN),
               "the closed hi-hat stops the open one, and not the snare");
    note(9u, 38u, 0u);
    check_that(plays(9u, 38u, CANVAS_DOWN), "a drum plays to its end after its key goes up");
    note(9u, 38u, 90u);
    check_that(count_of(9u, CANVAS_DOWN) == 2u, "a drum that plays again takes the place of its first note");
    (void)canvas_put(&s_canvas, CANVAS_PAGE_DRUM + CANVAS_DRUM_TAKES_OFF, 38u, 1u);
    note(9u, 38u, 0u);
    check_that(plays(9u, 38u, CANVAS_RELEASED), "a drum with its switch on takes the end of its note");
    (void)canvas_put(&s_canvas, CANVAS_PAGE_DRUM + CANVAS_DRUM_TAKES_ON, 36u, 0u);
    note(9u, 36u, 100u);
    check_that(!plays(9u, 36u, CANVAS_DOWN), "a drum with its switch off plays nothing");
}

static void stealing_checked(void)
{
    canvas_reset(&s_canvas);
    // the part 16 has the lowest priority and no reserve, and the part 1 has a reserve of 6
    for (embed_u32 at = 0u; at < 6u; at += 1u)
    {
        note(0u, 40u + at, 100u);
    }
    for (embed_u32 at = 0u; at < 18u; at += 1u)
    {
        note(15u, 60u + at, 100u);
    }
    note(9u, 36u, 100u);
    check_that(!plays(15u, 60u, CANVAS_DOWN) && plays(15u, 61u, CANVAS_DOWN) && plays(9u, 36u, CANVAS_DOWN) &&
                   (count_of(0u, CANVAS_DOWN) == 6u),
               "a drum takes the oldest note of the part with the lowest priority");
    canvas_note_on(&s_canvas, 4u, 70u, 100u, 2u);
    check_that(!plays(15u, 61u, CANVAS_DOWN) && !plays(15u, 62u, CANVAS_DOWN) && (count_of(4u, CANVAS_DOWN) == 2u),
               "a tone of two partials takes two notes of one partial");
    for (embed_u32 at = 0u; at < 30u; at += 1u)
    {
        note(15u, 80u + at, 100u);
    }
    check_that((count_of(0u, CANVAS_DOWN) == 6u) && (count_of(4u, CANVAS_DOWN) == 2u) &&
                   (count_of(9u, CANVAS_DOWN) == 1u) && (count_of(15u, CANVAS_DOWN) == 15u),
               "many notes of a low part take its own notes, and each other part keeps its reserve");

    canvas_reset(&s_canvas);
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        note(0u, 40u + at, 100u);
    }
    note(15u, 90u, 100u);
    check_that(!plays(0u, 40u, CANVAS_DOWN) && plays(0u, 41u, CANVAS_DOWN) && plays(15u, 90u, CANVAS_DOWN),
               "a new note always plays, and takes the oldest note of a part past its reserve");
}

// whether each place of the map has a value that the map takes, and each partial a state and a part
static int whole(void)
{
    static Canvas s_copy;
    s_copy = s_canvas;
    int right = 1;
    for (embed_u32 page = 0u; page < CANVAS_PAGES; page += 1u)
    {
        for (embed_u32 at = 0u; at < CANVAS_KEYS; at += 1u)
        {
            const embed_u32 value = s_canvas.map[page][at];
            const int reset = (page == CANVAS_PAGE_SYSTEM) && (at == CANVAS_RESET);
            right = right && (reset || canvas_put(&s_copy, page, at, value) || (value == 0u));
        }
    }
    for (embed_u32 at = 0u; at < CANVAS_PARTIALS; at += 1u)
    {
        right = right && (s_canvas.partial[at].state <= CANVAS_RELEASED) && (s_canvas.partial[at].part < CANVAS_PARTS);
    }
    return right;
}

static void random_checked(void)
{
    canvas_reset(&s_canvas);
    embed_u32 random = 0x9e3779b9u;
    int right = 1;
    for (embed_u32 at = 0u; at < RANDOM_MESSAGES; at += 1u)
    {
        random ^= random << 13u;
        random ^= random >> 17u;
        random ^= random << 5u;
        if ((random & 7u) != 0u)
        {
            canvas_message(&s_canvas, 0x80u + ((random >> 4u) % 0x70u), (random >> 12u) & 0x7fu,
                           (random >> 20u) & 0x7fu);
        }
        else
        {
            // a setting of a random part or drum map, with a right sum
            embed_u8 bytes[10] = {0x41u, 0x10u, 0x42u, 0x12u, 0x40u, 0u, 0u, 0u, 0u, 0xf7u};
            bytes[4] = (embed_u8)(0x40u + ((random >> 3u) & 1u));
            bytes[5] = (embed_u8)((random >> 4u) & 0x3fu);
            bytes[6] = (embed_u8)((random >> 12u) & 0x7fu);
            bytes[7] = (embed_u8)((random >> 20u) & 0x7fu);
            bytes[8] = (embed_u8)((0u - (bytes[4] + (embed_u32)bytes[5] + bytes[6] + bytes[7])) & 0x7fu);
            (void)canvas_exclusive(&s_canvas, bytes, 10u);
        }
        right = right && (((at % 1000u) != 0u) || whole());
    }
    check_that(right && whole(), "random messages leave each place of the map in its range");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    start_checked();
    exclusive_checked();
    controllers_checked();
    parameters_checked();
    pedals_checked();
    drums_checked();
    stealing_checked();
    random_checked();
    return check_ended();
}
