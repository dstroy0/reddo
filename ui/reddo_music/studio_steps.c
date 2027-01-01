// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_steps.c: the step sequencer of the studio (studio.h). It has the place of the mixer, with a row for each key
// and a column for each step. It shows the notes of the instrument chosen, from its MIDI file. A press puts a
// note there or takes it out.
//
// The steps count in the ticks of the file, and the bars are those of the ruler. A bar of 7/8 can end inside of a long
// step, and the next bar then begins at that step. A step with an odd number
// comes later by the swing, at most by a third of a step. Thus each note goes to the column that is the nearest
#include "studio.h"

#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"
#include "program/command_line/commands.h"
#include "text/messages/messages.h"

#define HEAD_TALL 30
#define BEAT_TALL 15
#define ROW_TALL 17
#define KEYS_WIDE 46
#define DRUMS_WIDE 118
// the channel of MIDI with the drums, which is 10 as people count, and the keys that have the name of a drum
#define DRUM_CHANNEL 9u
#define DRUM_FIRST 27u
#define DRUMS 61u
#define BUTTON_SIDE 20
#define VALUE_WIDE 50
#define PAD 6
#define TEXT 12u
#define TEXT_SMALL 10u
// the least pixels of a step, which give the count of the bars on show, and that count at most
#define STEP_WIDE 26
#define BARS_MOST 4u
// the quarter notes of a whole note, which the size of a step is a part of
#define WHOLE_QUARTERS 4u
#define OCTAVE 12u
// a bit for each black key of an octave
#define BLACKS 0x54au
#define VELOCITY_MOST 127u
// a swing of 100 percent puts a step later by 1/3 of its length
#define SWING_PART 300u
#define PERCENT 100u
// the pixels of a drag that change the velocity of a note, and do not take it out
#define DRAG_LEAST 3

// the step where the bar `bar` begins
static embed_u32 bar_step(const Studio *at, embed_u64 bar)
{
    // a song has less than 2^32 steps
    return (embed_u32)(studio_bar(at, bar) * at->steps.size / STUDIO_QUARTER);
}

// the bars on show, from the first one on
static embed_u32 bars_shown(const Studio *at, int width)
{
    const embed_u32 steps = bar_step(at, at->steps.bar + 1ULL) - bar_step(at, at->steps.bar);
    // a bar has 255 quarter notes of 8 steps at most
    const int wide = studio_paged(STEP_WIDE) * (int)((steps != 0u) ? steps : 1u);
    embed_u32 bars = 1u;
    while ((bars < BARS_MOST) && ((wide * (int)(bars * 2u)) <= width))
    {
        bars *= 2u;
    }
    return bars;
}

// the file of the instrument chosen, or EMBED_NULL for a channel with none and for a file with no quarter notes
static const MusicTrack *track_shown(const Studio *at)
{
    const MusicProject *const project = &at->session.project;
    if ((at->session.read == 0u) || (at->channel >= project->mix.channels) ||
        (project->kind[at->channel] != TRACK_INSTRUMENT))
    {
        return EMBED_NULL;
    }
    const MusicTrack *const track = project->track[at->channel];
    const MidiSong *const song = &at->session.song[at->channel];
    const int counts = (song->bytes != EMBED_NULL) && ((song->division & 0x8000u) == 0u);
    return (counts && (song->format < 2u)) ? track : EMBED_NULL;
}

static embed_u32 channel_shown(const MusicTrack *track)
{
    return (track->channel == TRACK_EACH_CHANNEL) ? 0u : track->channel;
}

// the first tick of the step `column` of the song
static embed_u64 step_tick(const Studio *at, embed_u32 column)
{
    const embed_u64 division = at->session.song[at->channel].division;
    const embed_u64 late =
        ((column & 1u) != 0u) ? (division * at->steps.swing / ((embed_u64)at->steps.size * SWING_PART)) : 0ULL;
    return ((embed_u64)column * division / at->steps.size) + late;
}

// the step of the song that is the nearest to `tick`
static embed_u32 step_of(const Studio *at, embed_u64 tick)
{
    const embed_u64 division = at->session.song[at->channel].division;
    // a tick of a song has 36 bits, and a song of 2^32 steps does not fit a file
    return (embed_u32)(((tick * at->steps.size) + (division / 2ULL)) / division);
}

// ---- the notes ----

void studio_steps_ended(Studio *at)
{
    if (at->steps.notes != EMBED_NULL)
    {
        g_platform_guard->buf_release(at->steps.notes, g_game_owner);
    }
    at->steps.notes = EMBED_NULL;
    at->steps.count = 0u;
    at->steps.known = 0;
}

// the notes of `song`, whose events are in ticks, into the table. A release ends the last note of its key
static void notes_taken(StudioSteps *steps, const MidiSong *song, embed_u32 channel)
{
    embed_u32 open[STUDIO_KEYS];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = open, .val = 0, .bytes = EMBED_SIZEOF(open));
    for (embed_u32 each = 0u; each < song->count; each += 1u)
    {
        const MidiEvent *const event = &song->events[each];
        const embed_u32 kind = event->status & 0xf0u;
        if (((kind != 0x80u) && (kind != 0x90u)) || ((event->status & 0x0fu) != channel) || (event->port != 0u))
        {
            continue;
        }
        // the place of the open note of the key counts from 1
        embed_u32 *const place = &open[event->first];
        if (*place != 0u)
        {
            MidiNote *const note = &steps->notes[*place - 1u];
            note->ticks = (event->time > note->tick) ? (event->time - note->tick) : 1ULL;
            *place = 0u;
        }
        if ((kind == 0x90u) && (event->second != 0u))
        {
            steps->notes[steps->count] = (MidiNote){.channel = channel,
                                                    .key = event->first,
                                                    .velocity = event->second,
                                                    .tick = event->time,
                                                    .ticks = song->end - event->time};
            steps->count += 1u;
            *place = steps->count;
        }
    }
}

// the notes of the instrument chosen, read where they are those of another song
static int notes_known(Studio *at, const MusicTrack *track)
{
    StudioSteps *const steps = &at->steps;
    if (steps->known && (steps->channel == at->channel))
    {
        return 1;
    }
    // another instrument has its own range of keys
    steps->fits = steps->fits || (steps->channel != at->channel);
    studio_steps_ended(at);
    MidiSong song = at->session.song[at->channel];
    const embed_word events = ((embed_word)song.count + 1u) * EMBED_SIZEOF(MidiEvent);
    song.events = (MidiEvent *)g_platform_guard->temporary_buf_alloc(events, g_game_owner);
    steps->notes = (MidiNote *)g_platform_guard->persistent_buf_alloc(
        ((embed_word)song.count + 1u) * EMBED_SIZEOF(MidiNote), g_game_owner);
    const int whole = (song.events != EMBED_NULL) && (steps->notes != EMBED_NULL) && (midi_read(&song) == MIDI_READ);
    if (whole)
    {
        notes_taken(steps, &song, channel_shown(track));
        steps->known = 1;
        steps->channel = at->channel;
    }
    if (song.events != EMBED_NULL)
    {
        g_platform_guard->buf_release(song.events, g_game_owner);
    }
    return whole;
}

// the note of `key` at the step `column`, or EMBED_NULL
static const MidiNote *note_at(const Studio *at, embed_u32 key, embed_u32 column)
{
    for (embed_u32 each = 0u; each < at->steps.count; each += 1u)
    {
        const MidiNote *const note = &at->steps.notes[each];
        if ((note->key == key) && (step_of(at, note->tick) == column))
        {
            return note;
        }
    }
    return EMBED_NULL;
}

// The song of `track` without `cut` and with `put`, where they are not EMBED_NULL, as one change. `joins` is 1 for a
// change that goes back with the one before
static int song_edited(Studio *at, const MidiNote *cut, const MidiNote *put, int joins)
{
    const embed_u32 room = at->session.song[at->channel].length + MIDI_EDIT_ROOM;
    embed_u8 *const bytes = (embed_u8 *)g_platform_guard->temporary_buf_alloc((embed_word)room * 2u, g_game_owner);
    if (bytes == EMBED_NULL)
    {
        return studio_answered(PROJECT_NO_CELL);
    }
    MidiSong next = at->session.song[at->channel];
    unsigned int answer = MIDI_READ;
    if (cut != EMBED_NULL)
    {
        answer = midi_note_cut(&next, cut->channel, cut->key, cut->tick, bytes, room, &next.length);
        next.bytes = bytes;
    }
    if ((put != EMBED_NULL) && (answer == MIDI_READ))
    {
        embed_u32 size = 0u;
        answer = midi_note_put(&next, put, bytes + room, room, &size);
        next.bytes = bytes + room;
        next.length = size;
    }
    const int changed = (answer == MIDI_READ) && studio_song_changed(at, at->channel, next.bytes, next.length, joins);
    g_platform_guard->buf_release(bytes, g_game_owner);
    return (answer == MIDI_READ) ? changed : studio_answered(PROJECT_SONG);
}

// a note of `key` at the step `column`. It ends before the next note of that key
static int step_put(Studio *at, const MusicTrack *track, embed_u32 key, embed_u32 column, embed_u32 velocity, int joins)
{
    const embed_u64 tick = step_tick(at, column);
    embed_u64 ticks =
        (embed_u64)at->session.song[at->channel].division * at->steps.length / ((embed_u64)at->steps.size * PERCENT);
    for (embed_u32 each = 0u; each < at->steps.count; each += 1u)
    {
        const MidiNote *const note = &at->steps.notes[each];
        ticks =
            ((note->key == key) && (note->tick > tick) && ((note->tick - tick) < ticks)) ? (note->tick - tick) : ticks;
    }
    const MidiNote note = {.channel = channel_shown(track),
                           .key = key,
                           .velocity = velocity,
                           .tick = tick,
                           .ticks = (ticks != 0ULL) ? ticks : 1ULL};
    return song_edited(at, EMBED_NULL, &note, joins);
}

// the note `note` of the table with another velocity
static int note_leveled(Studio *at, const MidiNote *note, embed_u32 velocity)
{
    const MidiNote old = *note;
    MidiNote next = old;
    next.velocity = velocity;
    return song_edited(at, &old, &next, 0);
}

int studio_step_turned(Studio *at, embed_u32 key, embed_u32 column, embed_u32 velocity, int joins)
{
    const MusicTrack *const track = track_shown(at);
    if (track == EMBED_NULL)
    {
        studio_said("music.say.no-steps", EMBED_NULL, 1);
        return 0;
    }
    if (!notes_known(at, track))
    {
        return studio_answered(PROJECT_NO_CELL);
    }
    const MidiNote *const note = note_at(at, key, column);
    if (note == EMBED_NULL)
    {
        return step_put(at, track, key, column, (velocity != 0u) ? velocity : at->piano.velocity, joins);
    }
    if (velocity != 0u)
    {
        return note_leveled(at, note, velocity);
    }
    const MidiNote old = *note;
    return song_edited(at, &old, EMBED_NULL, 0);
}

// ---- the view ----

// The place of a step in the last draw
int studio_step_rect(const Studio *at, embed_u32 key, embed_u32 column, Rect *rect_out)
{
    const StudioSteps *const steps = &at->steps;
    const embed_u32 first = bar_step(at, steps->bar);
    // a key and a row are small numbers
    const int row = steps->top - (int)key;
    const int names = column == STUDIO_NONE;
    if (!steps->shown || (row < 0) || (row >= steps->rows) ||
        (!names && ((column < first) || (column >= (first + steps->columns)))))
    {
        return 0;
    }
    const int tall = studio_paged(ROW_TALL);
    if (names)
    {
        const int wide = steps->names;
        *rect_out = (Rect){steps->cells.x - wide, steps->cells.y + (row * tall), wide, tall};
        return 1;
    }
    const int left = (int)((column - first) * (embed_u32)steps->cells.width / steps->columns);
    const int right = (int)(((column - first) + 1u) * (embed_u32)steps->cells.width / steps->columns);
    *rect_out = (Rect){steps->cells.x + left, steps->cells.y + (row * tall), right - left, tall};
    return 1;
}

// a label, a value between two buttons, and the left of what comes after them
static int dial_drawn(Studio *at, Rect head, int x, const char *label, const char *value, const StudioButton *buttons)
{
    const Palette *const palette = studio_window()->palette;
    const int pad = studio_paged(PAD);
    const int side = studio_paged(BUTTON_SIDE);
    const int wide = studio_paged(VALUE_WIDE);
    const int top = head.y + ((head.height - side) / 2);
    const char *const text = command_line_message(label);
    const int said = studio_text_wide(TEXT, text);
    studio_text((Rect){x, head.y, said, head.height}, TEXT, text, palette->text_2, head);
    x += said + pad;
    studio_button_drawn(at, (Rect){x, top, side, side}, &buttons[0]);
    x += side;
    const int number = studio_text_wide(TEXT, value);
    studio_text((Rect){x + ((wide - number) / 2), head.y, number, head.height}, TEXT, value, palette->text, head);
    x += wide;
    studio_button_drawn(at, (Rect){x, top, side, side}, &buttons[1]);
    return x + side + (3 * pad);
}

// `number` in the message `id`, or alone where that is EMBED_NULL, into `out` of STUDIO_NAME bytes
static const char *value_put(char *out, const char *id, embed_u32 number)
{
    VerbaLinea line = mmgr_line_over(out, STUDIO_NAME);
    if (id == EMBED_NULL)
    {
        mmgr_line_decimal(&line, number, 1u);
    }
    else
    {
        command_line_message_put(&(MessageCfg){.id = id,
                                               .out = &line,
                                               .number_names = (const char *const[]){"number"},
                                               .numbers = (const unsigned long long[]){number},
                                               .number_count = 1u});
    }
    (void)mmgr_line_finish(&line);
    return out;
}

static void head_drawn(Studio *at, Rect head)
{
    static const StudioButton s_buttons[][2] = {{{"previous-bar", "previous"}, {"next-bar", "next"}},
                                                {{"step-size-down", "previous"}, {"step-size-up", "next"}},
                                                {{"step-length-down", "previous"}, {"step-length-up", "next"}},
                                                {{"step-swing-down", "previous"}, {"step-swing-up", "next"}}};
    const StudioSteps *const steps = &at->steps;
    char value[STUDIO_NAME];
    studio_box(head, head, studio_window()->palette->surface);
    int x = head.x + studio_paged(2 * PAD);
    x = dial_drawn(at, head, x, "music.steps.bar", value_put(value, EMBED_NULL, steps->bar + 1u), s_buttons[0]);
    x = dial_drawn(at, head, x, "music.steps.size", value_put(value, "music.unit.part", steps->size * WHOLE_QUARTERS),
                   s_buttons[1]);
    x = dial_drawn(at, head, x, "music.steps.length", value_put(value, "music.unit.percent", steps->length),
                   s_buttons[2]);
    (void)dial_drawn(at, head, x, "music.steps.swing", value_put(value, "music.unit.percent", steps->swing),
                     s_buttons[3]);
}

static int key_black(embed_u32 key)
{
    return ((BLACKS >> (key % OCTAVE)) & 1u) != 0u;
}

void studio_key_named(const Studio *at, embed_u32 key, char *out)
{
    static const char *const s_names[OCTAVE] = {"music.key.0", "music.key.1", "music.key.2",  "music.key.3",
                                                "music.key.4", "music.key.5", "music.key.6",  "music.key.7",
                                                "music.key.8", "music.key.9", "music.key.10", "music.key.11"};
    char octave[STUDIO_NAME];
    VerbaLinea number = mmgr_line_over(octave, EMBED_SIZEOF(octave));
    // the key 60 is C3 in Cubase and C4 in REAPER, and the number of the layout has the place of its octave
    studio_number_put(&number, (embed_i64)(key / OCTAVE) - at->layout.octave);
    (void)mmgr_line_finish(&number);
    VerbaLinea text = mmgr_line_over(out, STUDIO_NAME);
    command_line_message_put(
        &(MessageCfg){.id = "music.key.octave",
                      .out = &text,
                      .names = (const char *const[]){"key", "octave"},
                      .values = (const char *const[]){command_line_message(s_names[key % OCTAVE]), octave},
                      .count = 2u});
    (void)mmgr_line_finish(&text);
}

// The name of `key` into `out` of STUDIO_NAME bytes. A drum has its name from General MIDI
static void key_named(const Studio *at, embed_u32 key, int drums, char *out)
{
    static const char *const s_drums[DRUMS] = {
        "music.drum.27", "music.drum.28", "music.drum.29", "music.drum.30", "music.drum.31", "music.drum.32",
        "music.drum.33", "music.drum.34", "music.drum.35", "music.drum.36", "music.drum.37", "music.drum.38",
        "music.drum.39", "music.drum.40", "music.drum.41", "music.drum.42", "music.drum.43", "music.drum.44",
        "music.drum.45", "music.drum.46", "music.drum.47", "music.drum.48", "music.drum.49", "music.drum.50",
        "music.drum.51", "music.drum.52", "music.drum.53", "music.drum.54", "music.drum.55", "music.drum.56",
        "music.drum.57", "music.drum.58", "music.drum.59", "music.drum.60", "music.drum.61", "music.drum.62",
        "music.drum.63", "music.drum.64", "music.drum.65", "music.drum.66", "music.drum.67", "music.drum.68",
        "music.drum.69", "music.drum.70", "music.drum.71", "music.drum.72", "music.drum.73", "music.drum.74",
        "music.drum.75", "music.drum.76", "music.drum.77", "music.drum.78", "music.drum.79", "music.drum.80",
        "music.drum.81", "music.drum.82", "music.drum.83", "music.drum.84", "music.drum.85", "music.drum.86",
        "music.drum.87"};
    if (drums && (key >= DRUM_FIRST) && ((key - DRUM_FIRST) < DRUMS))
    {
        VerbaLinea text = mmgr_line_over(out, STUDIO_NAME);
        mmgr_line_put(&text, command_line_message(s_drums[key - DRUM_FIRST]));
        (void)mmgr_line_finish(&text);
        return;
    }
    studio_key_named(at, key, out);
}

// The names of the keys at the left, and the empty steps of each row
static void rows_drawn(const Studio *at, Rect keys, int drums)
{
    const Palette *const palette = studio_window()->palette;
    const StudioSteps *const steps = &at->steps;
    const embed_u32 first = bar_step(at, steps->bar);
    for (int row = 0; row < steps->rows; row += 1)
    {
        // the top is at the count of the rows or above
        const embed_u32 key = (embed_u32)(steps->top - row);
        const int black = key_black(key);
        Rect line = {keys.x, steps->cells.y + (row * studio_paged(ROW_TALL)), keys.width, studio_paged(ROW_TALL)};
        studio_box((Rect){line.x, line.y, line.width - 1, line.height - 1}, keys,
                   black ? palette->deep : palette->surface);
        char name[STUDIO_NAME];
        key_named(at, key, drums, name);
        line.x += studio_paged(PAD);
        studio_text(line, TEXT_SMALL, name, ((key % OCTAVE) == 0u) ? palette->text : palette->text_2, keys);
        for (embed_u32 column = first; column < (first + steps->columns); column += 1u)
        {
            Rect cell;
            if (!studio_step_rect(at, key, column, &cell))
            {
                break;
            }
            const int beat = (studio_place(at, (embed_u64)column * STUDIO_QUARTER / steps->size).all & 1ULL) != 0ULL;
            const Color color = (column == steps->column)
                                    ? palette->side_menu_on
                                    : (black ? palette->deep : (beat ? palette->side_background : palette->surface));
            studio_box((Rect){cell.x, cell.y, cell.width - 1, cell.height - 1}, steps->cells, color);
        }
    }
}

// the number of each bar and the line of each beat, over the steps
static void beats_drawn(const Studio *at, Rect beats)
{
    const Palette *const palette = studio_window()->palette;
    const StudioSteps *const steps = &at->steps;
    const embed_u32 first = bar_step(at, steps->bar);
    embed_u64 beat = studio_place(at, studio_bar(at, steps->bar)).all;
    embed_u32 drawn = STUDIO_NONE;
    for (embed_u32 column = first; column < (first + steps->columns); beat += 1ULL)
    {
        const embed_u64 quarters = meter_beat(at->session.time.meter, at->session.time.meters, beat);
        const MusicPlace place = studio_place(at, quarters);
        // a song has less than 2^32 steps
        column = (embed_u32)(quarters * steps->size / STUDIO_QUARTER);
        // A step longer than a beat has one number, and that is the bar where one begins in the step
        const int bars = (place.beat != 0u) && (bar_step(at, place.bar + 1ULL) == column);
        if (bars || (column == drawn) || (column >= (first + steps->columns)))
        {
            continue;
        }
        drawn = column;
        Rect cell;
        // the row at the top is on show where any row is
        if (!studio_step_rect(at, (embed_u32)steps->top, column, &cell))
        {
            return;
        }
        char name[STUDIO_NAME];
        VerbaLinea text = mmgr_line_over(name, EMBED_SIZEOF(name));
        mmgr_line_decimal(&text, (unsigned int)place.bar + 1u, 1u);
        mmgr_line_ch(&text, '.');
        mmgr_line_decimal(&text, place.beat + 1u, 1u);
        (void)mmgr_line_finish(&text);
        studio_text((Rect){cell.x + studio_paged(2), beats.y, cell.width * 4, beats.height}, TEXT_SMALL, name,
                    (place.beat == 0u) ? palette->text : palette->text_3, beats);
    }
}

// Each note from its tick to its end, as high as its velocity. The one under a drag has the velocity of the drag
static void notes_drawn(const Studio *at)
{
    const Palette *const palette = studio_window()->palette;
    const StudioSteps *const steps = &at->steps;
    const Color color = studio_track_color(studio_track_of(at, at->channel));
    const embed_u64 division = at->session.song[at->channel].division;
    const embed_u64 from = (embed_u64)bar_step(at, steps->bar) * division / steps->size;
    const embed_u64 wide = (embed_u64)steps->columns * division / steps->size;
    const int tall = studio_paged(ROW_TALL);
    for (embed_u32 each = 0u; each < steps->count; each += 1u)
    {
        const MidiNote *const note = &steps->notes[each];
        const int row = steps->top - (int)note->key;
        if ((row < 0) || (row >= steps->rows) || ((note->tick + note->ticks) <= from) || (note->tick >= (from + wide)))
        {
            continue;
        }
        const embed_u64 left = (note->tick > from) ? (note->tick - from) : 0ULL;
        const embed_u64 end = note->tick + note->ticks - from;
        // both are inside the steps on show, and thus inside the width of the window
        const int x = (int)(left * (embed_u64)steps->cells.width / wide);
        const int right = (int)(((end < wide) ? end : wide) * (embed_u64)steps->cells.width / wide);
        const Rect box = {steps->cells.x + x, steps->cells.y + (row * tall), ((right - x) > 4) ? (right - x - 1) : 3,
                          tall - 1};
        const int held = (at->held == SPOT_STEPS) && !steps->paints && (note->key == steps->held_key) &&
                         (step_of(at, note->tick) == steps->held_column);
        const embed_u32 velocity = held ? steps->level : note->velocity;
        // the velocity is VELOCITY_MOST at most
        const int high = ((box.height - 2) * (int)velocity / (int)VELOCITY_MOST) + 2;
        studio_box(box, steps->cells, palette->text_3);
        studio_box((Rect){box.x, box.y + (box.height - high), box.width, high}, steps->cells, color);
    }
}

void studio_steps_drawn(Studio *at, Rect room)
{
    StudioSteps *const steps = &at->steps;
    const Palette *const palette = studio_window()->palette;
    const MusicTrack *const track = track_shown(at);
    const int head = studio_paged(HEAD_TALL);
    const int beats = studio_paged(BEAT_TALL);
    const int drums = (track != EMBED_NULL) && (track->channel == DRUM_CHANNEL);
    const int wide = studio_paged(drums ? DRUMS_WIDE : KEYS_WIDE);
    studio_box(room, room, palette->side_background);
    steps->rows = 0;
    if (room.height <= (head + beats))
    {
        return;
    }
    if ((track == EMBED_NULL) || !notes_known(at, track))
    {
        const char *const says = command_line_message("music.say.no-steps");
        const int text = studio_text_wide(TEXT, says);
        studio_text((Rect){room.x + ((room.width - text) / 2), room.y, text, room.height}, TEXT, says, palette->text_2,
                    room);
        return;
    }
    head_drawn(at, (Rect){room.x, room.y, room.width, head});
    const Rect cells = {room.x + wide, room.y + head + beats, room.width - wide, room.height - head - beats};
    steps->cells = cells;
    steps->names = wide;
    steps->columns = bar_step(at, (embed_u64)steps->bar + bars_shown(at, cells.width)) - bar_step(at, steps->bar);
    steps->columns = (steps->columns != 0u) ? steps->columns : 1u;
    const int rows = cells.height / studio_paged(ROW_TALL);
    steps->rows = (rows < (int)STUDIO_KEYS) ? rows : (int)STUDIO_KEYS;
    if (steps->fits)
    {
        // the keys of the track in the middle
        const unsigned int own = studio_track_of(at, at->channel);
        const int some = (own != STUDIO_NONE) && (at->track[own].count != 0u);
        const int middle = some ? (int)((at->track[own].low + at->track[own].high + 1u) / 2u) : 60;
        steps->top = middle + (steps->rows / 2);
        steps->fits = 0;
    }
    steps->top = (steps->top >= (int)STUDIO_KEYS) ? ((int)STUDIO_KEYS - 1) : steps->top;
    steps->top = (steps->top < (steps->rows - 1)) ? (steps->rows - 1) : steps->top;
    studio_box(cells, cells, palette->line);
    rows_drawn(at, (Rect){room.x, cells.y, wide, cells.height}, drums);
    beats_drawn(at, (Rect){cells.x, room.y + head, cells.width, beats});
    notes_drawn(at);
    studio_spot_put(&at->spots, (Rect){room.x, cells.y, room.width, cells.height}, SPOT_STEPS, 0u, EMBED_NULL);
}

int studio_steps_played(Studio *at)
{
    StudioSteps *const steps = &at->steps;
    const MusicTrack *const track = track_shown(at);
    if (!steps->shown || (track == EMBED_NULL))
    {
        return 0;
    }
    const embed_u64 quarters = studio_quarters(at, session_place(&at->session));
    // a song has less than 2^32 steps
    const embed_u32 column = (embed_u32)(quarters * steps->size / STUDIO_QUARTER);
    const embed_u32 bar = (embed_u32)studio_place(at, quarters).bar;
    const embed_u32 before = steps->column;
    steps->column = column;
    const embed_u32 first = bar_step(at, steps->bar);
    if (at->follows && (at->session.rolls != 0u) && (at->held != SPOT_STEPS) && (steps->columns != 0u) &&
        ((column < first) || (column >= (first + steps->columns))))
    {
        steps->bar = bar;
    }
    return column != before;
}

// ---- the pointer ----

// the key and the step under the pointer, 0 for a place with none
static int step_pointed(const Studio *at, const WorkCfg *input, embed_u32 *key_out, embed_u32 *column_out)
{
    const StudioSteps *const steps = &at->steps;
    const int row = (input->y - steps->cells.y) / studio_paged(ROW_TALL);
    if (!studio_holds(steps->cells, input->x, input->y) || (row >= steps->rows))
    {
        return 0;
    }
    // the place is inside the steps
    *key_out = (embed_u32)(steps->top - row);
    *column_out = bar_step(at, steps->bar) +
                  ((embed_u32)(input->x - steps->cells.x) * steps->columns / (embed_u32)steps->cells.width);
    return 1;
}

// a step that the pointer changed, as the line of the command that does the same
static void step_noted(Studio *at, embed_u32 key, embed_u32 column, embed_u32 velocity, int joins)
{
    const embed_i64 numbers[] = {key, column, velocity, joins};
    studio_noted(at, "step", numbers, (velocity != 0u) ? 4u : 2u);
}

// A press on a note waits for a drag, which changes its velocity. A press on an empty step puts a note
void studio_steps_pressed(Studio *at, const WorkCfg *input)
{
    StudioSteps *const steps = &at->steps;
    const MusicTrack *const track = track_shown(at);
    steps->struck = STUDIO_NONE;
    const int row = (input->y - steps->cells.y) / studio_paged(ROW_TALL);
    if ((track != EMBED_NULL) && (input->x < steps->cells.x) && (row < steps->rows))
    {
        // the name of a key sounds while the button is down
        steps->struck = (embed_u32)(steps->top - row);
        studio_struck(at, steps->struck, 1);
    }
    if ((track == EMBED_NULL) || !notes_known(at, track) ||
        !step_pointed(at, input, &steps->held_key, &steps->held_column))
    {
        steps->held_key = STUDIO_NONE;
        return;
    }
    const MidiNote *const note = note_at(at, steps->held_key, steps->held_column);
    steps->paints = note == EMBED_NULL;
    steps->drags = 0;
    steps->level = (note != EMBED_NULL) ? note->velocity : at->piano.velocity;
    steps->level_from = steps->level;
    if ((note == EMBED_NULL) && step_put(at, track, steps->held_key, steps->held_column, steps->level, 0))
    {
        step_noted(at, steps->held_key, steps->held_column, steps->level, 0);
    }
}

void studio_steps_moved(Studio *at, const WorkCfg *input)
{
    StudioSteps *const steps = &at->steps;
    const MusicTrack *const track = track_shown(at);
    embed_u32 key = 0u;
    embed_u32 column = 0u;
    if ((steps->held_key == STUDIO_NONE) || (track == EMBED_NULL))
    {
        return;
    }
    if (!steps->paints)
    {
        const int up = at->held_y - input->y;
        steps->drags = steps->drags || (up >= studio_paged(DRAG_LEAST)) || (-up >= studio_paged(DRAG_LEAST));
        // a velocity is a small number
        const int level = (int)steps->level_from + (steps->drags ? up : 0);
        steps->level = (level < 1) ? 1u : ((level > (int)VELOCITY_MOST) ? VELOCITY_MOST : (embed_u32)level);
        return;
    }
    // a drag over empty steps of the same key fills them, as one change
    if (step_pointed(at, input, &key, &column) && (key == steps->held_key) && (column != steps->held_column) &&
        notes_known(at, track) && (note_at(at, key, column) == EMBED_NULL))
    {
        steps->held_column = column;
        if (step_put(at, track, key, column, steps->level, 1))
        {
            step_noted(at, key, column, steps->level, 1);
        }
    }
}

void studio_steps_released(Studio *at)
{
    StudioSteps *const steps = &at->steps;
    const MusicTrack *const track = track_shown(at);
    if (steps->struck != STUDIO_NONE)
    {
        studio_struck(at, steps->struck, 0);
        steps->struck = STUDIO_NONE;
    }
    if ((steps->held_key == STUDIO_NONE) || steps->paints || (track == EMBED_NULL) || !notes_known(at, track))
    {
        return;
    }
    const MidiNote *const note = note_at(at, steps->held_key, steps->held_column);
    if (note == EMBED_NULL)
    {
        return;
    }
    if (steps->drags)
    {
        if ((steps->level != note->velocity) && note_leveled(at, note, steps->level))
        {
            step_noted(at, steps->held_key, steps->held_column, steps->level, 0);
        }
        return;
    }
    const MidiNote old = *note;
    if (song_edited(at, &old, EMBED_NULL, 0))
    {
        step_noted(at, steps->held_key, steps->held_column, 0u, 0);
    }
}

void studio_steps_wheeled(Studio *at, const WorkCfg *input)
{
    const int notches = (input->rows < 0) ? -1 : 1;
    if ((input->mods & MOD_SHIFT) != 0u)
    {
        (void)studio_command_ran((notches < 0) ? "previous-bar" : "next-bar", EMBED_NULL, 0u, 0);
        return;
    }
    at->steps.top -= notches * 3;
}
