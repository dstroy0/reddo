// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_view.c: the parts of the window of the studio (studio.h). They are the toolbar, the list of the tracks, the
// ruler with the events under it, the mixer, and the transport. The layout gives each part its place, and the draw of
// a part puts its spots. A press then finds what it does among them
#include "studio.h"

#include "program/command_line/commands.h"
#include "text/messages/messages.h"

// The sizes in pixels of the page. They are those of the ruler, the transport, a button of a toolbar and a switch of a
// channel. Then come a strip of the mixer, the space around a part, and the text
#define RULER_TALL 26
#define TRANSPORT_TALL 34
#define BUTTON_SIDE 28
#define SWITCH_SIDE 18
#define STRIP_WIDE 74
#define PAD 6
#define TEXT 12u
#define TEXT_SMALL 10u
#define TEXT_TIME 15u
#define MIXER_LEAST 150
#define EVENTS_LEAST 90
#define TIME_WIDE 130
#define METER_WIDE 60
// the least pixels between two lines of the ruler, and between two of its numbers
#define LINE_LEAST 12
#define NUMBER_LEAST 56
// a fader has 0 dB at 3/4 of its height, and its foot is silence
#define FADER_ZERO 4
#define FADER_LEAST (-6000)
#define FADER_SILENT (-14400)
#define KNOB_TALL 12

static Rect studio_inset(Rect rect, int pixels)
{
    return (Rect){rect.x + pixels, rect.y + pixels, rect.width - (2 * pixels), rect.height - (2 * pixels)};
}

void studio_spot_put(StudioSpots *spots, Rect rect, unsigned int kind, unsigned int which, const char *command)
{
    // the last place takes each spot past the room, and no press finds a wrong one
    spots->spot[spots->count] = (StudioSpot){rect, kind, which, command};
    spots->count += ((spots->count + 1u) < STUDIO_SPOTS) ? 1u : 0u;
}

const StudioSpot *studio_spot_at(const StudioSpots *spots, int x, int y)
{
    for (unsigned int spot = spots->count; spot != 0u; spot -= 1u)
    {
        if (studio_holds(spots->spot[spot - 1u].rect, x, y))
        {
            return &spots->spot[spot - 1u];
        }
    }
    return EMBED_NULL;
}

unsigned int studio_spot_index(int x, int y)
{
    const StudioSpots *const spots = &studio()->spots;
    const StudioSpot *const spot = studio_spot_at(spots, x, y);
    // the place among the spots is below STUDIO_SPOTS
    return (spot != EMBED_NULL) ? (unsigned int)(spot - spots->spot) : WORK_NOTHING;
}

// the color of a track, by its place in the list
Color studio_track_color(unsigned int track)
{
    static const Color s_colors[] = {FORMATS_RGB(0x5bu, 0x9bu, 0xd5u), FORMATS_RGB(0x6fu, 0xc2u, 0x8bu),
                                     FORMATS_RGB(0xe0u, 0xa4u, 0x58u), FORMATS_RGB(0xd9u, 0x6fu, 0x8eu),
                                     FORMATS_RGB(0x9au, 0x86u, 0xe0u), FORMATS_RGB(0x54u, 0xbfu, 0xc4u),
                                     FORMATS_RGB(0xc8u, 0xbfu, 0x5au), FORMATS_RGB(0xd0u, 0x80u, 0x5eu)};
    return s_colors[track % (unsigned int)(EMBED_SIZEOF(s_colors) / EMBED_SIZEOF(s_colors[0]))];
}

// the name of a channel: what it is, and its number
static const char *channel_name(const Studio *at, embed_u32 channel, char *out)
{
    static const char *const s_kinds[] = {"music.track.none",      "music.track.instrument", "music.track.audio",
                                          "music.track.reverb",    "music.track.chorus",     "music.track.group",
                                          "music.track.compressor"};
    VerbaLinea line = mmgr_line_over(out, LABEL_MAX_LEN);
    if (channel == MIX_MASTER)
    {
        mmgr_line_put(&line, command_line_message("music.track.master"));
    }
    else
    {
        const unsigned int track = studio_track_of(at, channel);
        mmgr_line_put(&line, command_line_message(s_kinds[(track != STUDIO_NONE) ? at->track[track].kind : 0u]));
        mmgr_line_ch(&line, ' ');
        mmgr_line_decimal(&line, channel, 1u);
    }
    (void)mmgr_line_finish(&line);
    return out;
}

static void level_put(VerbaLinea *line, int hundredths)
{
    const int size = (hundredths < 0) ? -hundredths : hundredths;
    if (hundredths <= FADER_SILENT)
    {
        mmgr_line_put(line, command_line_message("music.unit.silent"));
        return;
    }
    if (hundredths < 0)
    {
        mmgr_line_ch(line, '-');
    }
    mmgr_line_decimal(line, (unsigned int)size / 100u, 1u);
    mmgr_line_ch(line, '.');
    mmgr_line_decimal(line, ((unsigned int)size / 10u) % 10u, 1u);
}

// ---- the buttons ----

void studio_button_drawn(Studio *at, Rect rect, const StudioButton *button)
{
    const Palette *const palette = studio_window()->palette;
    const int lit = studio_command_lit(button->command);
    const int off = studio_command_off(button->command);
    studio_round(rect, 4, lit ? palette->signal : palette->surface);
    studio_icon(rect, button->icon, off ? palette->text_3 : (lit ? palette->deep : palette->text), rect);
    studio_spot_put(&at->spots, rect, SPOT_COMMAND, 0u, button->command);
}

// the switch of a mute or of a solo, with its letter
static void switch_drawn(Studio *at, Rect rect, unsigned int kind, embed_u32 channel)
{
    const Palette *const palette = studio_window()->palette;
    const MixChannel *const own = &at->session.channel[channel];
    const int mute = kind == SPOT_MUTE;
    const int on = (mute ? own->muted : own->soloed) != 0u;
    const char *const letter = command_line_message(mute ? "music.switch.mute" : "music.switch.solo");
    const int wide = studio_text_wide(TEXT_SMALL, letter);
    studio_round(rect, 3, on ? (mute ? palette->warning : palette->note) : palette->surface);
    studio_text((Rect){rect.x + ((rect.width - wide) / 2), rect.y, wide, rect.height}, TEXT_SMALL, letter,
                on ? palette->deep : palette->text_2, rect);
    studio_spot_put(&at->spots, rect, kind, channel, EMBED_NULL);
}

// the toolbar in rows of buttons from the top left of `rect`
static void toolbar_drawn(Studio *at, Rect rect)
{
    const int side = studio_paged(BUTTON_SIDE);
    const int pad = studio_paged(PAD);
    int x = rect.x + pad;
    int y = rect.y + ((at->layout.row != 0) ? ((rect.height - side) / 2) : (pad / 2));
    for (unsigned int each = 0u; each < at->layout.tools; each += 1u)
    {
        if ((x + side) > (rect.x + rect.width))
        {
            x = rect.x + pad;
            y += side + (pad / 2);
        }
        // an empty command is a space between two groups
        if (at->layout.tool[each].command[0] != '\0')
        {
            studio_button_drawn(at, (Rect){x, y, side, side}, &at->layout.tool[each]);
            x += side + (pad / 2);
        }
        else
        {
            x += pad;
        }
    }
}

// ---- the tracks ----

static void head_drawn(Studio *at, unsigned int track, Rect row)
{
    const Palette *const palette = studio_window()->palette;
    const Rect clip = at->places.heads;
    const StudioTrack *const own = &at->track[track];
    const int pad = studio_paged(PAD);
    const int side = studio_paged(SWITCH_SIDE);
    const int line = studio_paged((int)TEXT + PAD);
    const int lit = own->channel == at->channel;
    studio_box(row, clip, lit ? palette->selection : palette->surface);
    studio_box((Rect){row.x, row.y, studio_paged(4), row.height}, clip, studio_track_color(track));
    studio_box((Rect){row.x, (row.y + row.height) - 1, row.width, 1}, clip, palette->line);
    studio_spot_put(&at->spots, studio_met(row, clip), SPOT_TRACK, own->channel, EMBED_NULL);
    char name[LABEL_MAX_LEN];
    const int x = row.x + (2 * pad);
    studio_text((Rect){x, row.y + (pad / 2), row.width - (4 * pad) - (2 * side), line}, TEXT,
                channel_name(at, own->channel, name), palette->text, clip);
    const int top = row.y + (pad / 2);
    const Rect mute = {(row.x + row.width) - pad - (2 * side) - (pad / 2), top, side, side};
    const Rect solo = {(row.x + row.width) - pad - side, top, side, side};
    // a switch that does not show whole at the edge of the list takes no press
    if ((mute.y >= clip.y) && ((mute.y + side) <= (clip.y + clip.height)))
    {
        switch_drawn(at, mute, SPOT_MUTE, own->channel);
        switch_drawn(at, solo, SPOT_SOLO, own->channel);
    }
    if (row.height < (2 * line))
    {
        return;
    }
    char number[LABEL_MAX_LEN];
    VerbaLinea put = mmgr_line_over(number, EMBED_SIZEOF(number));
    level_put(&put, studio_level_read(at->session.channel[own->channel].level));
    (void)mmgr_line_finish(&put);
    char level[LABEL_MAX_LEN];
    VerbaLinea text = mmgr_line_over(level, EMBED_SIZEOF(level));
    command_line_message_put(&(MessageCfg){.id = "music.unit.level",
                                           .out = &text,
                                           .names = (const char *const[]){"level"},
                                           .values = (const char *const[]){number},
                                           .count = 1u});
    (void)mmgr_line_finish(&text);
    studio_text((Rect){x, row.y + line, row.width - (2 * pad), line}, TEXT_SMALL, level, palette->text_2, clip);
}

// the pixel of the frame `frame` in the events, which can be far outside them
static int frame_pixel(const Studio *at, embed_u64 frame)
{
    const Rect events = at->places.events;
    if (frame < at->from)
    {
        return events.x - 1;
    }
    const embed_u64 away = (frame - at->from) / at->zoom;
    return events.x + ((away < (embed_u64)events.width) ? (int)away : events.width);
}

static void notes_drawn(const Studio *at, const StudioTrack *own, Rect part, Color color)
{
    const Rect clip = studio_met(part, at->places.events);
    const embed_u64 end = at->from + ((embed_u64)at->places.events.width * at->zoom);
    const embed_u32 keys = (own->high - own->low) + 1u;
    const int tall = (part.height > (int)keys) ? (part.height / (int)keys) : 1;
    const int high = (tall > studio_paged(5)) ? studio_paged(5) : ((tall < 2) ? 2 : tall);
    for (embed_u32 each = 0u; (each < own->count) && (own->notes[each].from < end); each += 1u)
    {
        const StudioNote *const note = &own->notes[each];
        if (note->to < at->from)
        {
            continue;
        }
        const int left = frame_pixel(at, note->from);
        const int right = frame_pixel(at, note->to);
        const int y = part.y + (int)(((own->high - note->key) * (embed_u32)(part.height - high)) /
                                     ((keys > 1u) ? (keys - 1u) : 1u));
        studio_box((Rect){left, y, (right > (left + 1)) ? (right - left) : 2, high}, clip, color);
    }
}

// the loudness of the recording as a column for each pixel
static void louds_drawn(const Studio *at, const StudioTrack *own, Rect part, Color color)
{
    const Rect events = at->places.events;
    const Rect clip = studio_met(part, events);
    for (int x = clip.x; x < (clip.x + clip.width); x += 1)
    {
        const embed_u64 frame = at->from + ((embed_u64)(x - events.x) * at->zoom);
        if ((frame < own->from) || (frame >= own->to))
        {
            continue;
        }
        const embed_u64 first = (frame - own->from) / STUDIO_LOUD_FRAMES;
        embed_u64 last = ((frame - own->from) + at->zoom) / STUDIO_LOUD_FRAMES;
        last = (last < own->louds) ? last : ((embed_u64)own->louds - 1ULL);
        int most = 0;
        for (embed_u64 each = first; each <= last; each += 1ULL)
        {
            most = (own->loud[each] > most) ? own->loud[each] : most;
        }
        const int tall = ((most * part.height) / 255) + 1;
        studio_box((Rect){x, part.y + ((part.height - tall) / 2), 1, tall}, clip, color);
    }
}

static void row_drawn(Studio *at, unsigned int track, Rect row)
{
    const Palette *const palette = studio_window()->palette;
    const Rect clip = at->places.events;
    const StudioTrack *const own = &at->track[track];
    const int lit = own->channel == at->channel;
    studio_box(row, clip, lit ? palette->selection_idle : palette->editor_background);
    studio_box((Rect){row.x, (row.y + row.height) - 1, row.width, 1}, clip, palette->line);
    if (own->to <= own->from)
    {
        return;
    }
    const int left = frame_pixel(at, own->from);
    const int right = frame_pixel(at, own->to);
    const Rect part = {left, row.y + 1, right - left, row.height - 3};
    const Rect seen = studio_met(part, clip);
    const int muted = at->session.channel[own->channel].muted != 0u;
    const Color color = muted ? palette->text_3 : studio_track_color(track);
    if ((seen.width <= 0) || (seen.height <= 0))
    {
        return;
    }
    studio_box(seen, clip, palette->well);
    studio_box((Rect){seen.x, part.y, seen.width, studio_paged(3)}, clip, color);
    const int top = studio_paged(6);
    const Rect inside = {part.x, part.y + top, part.width, part.height - top - studio_paged(2)};
    if (inside.height <= 2)
    {
        return;
    }
    if (own->kind == TRACK_AUDIO)
    {
        louds_drawn(at, own, inside, color);
        return;
    }
    notes_drawn(at, own, inside, color);
}

// ---- the ruler ----

static void place_put(const Studio *at, VerbaLinea *line, embed_u64 quarters)
{
    const MusicPlace place = studio_place(at, quarters);
    // a song has far fewer bars than 32 bits count
    mmgr_line_decimal(line, (unsigned int)place.bar + 1u, 1u);
    mmgr_line_ch(line, '.');
    mmgr_line_decimal(line, place.beat + 1u, 1u);
    mmgr_line_ch(line, '.');
    // the sixteenth in the beat
    mmgr_line_decimal(line, (place.part / (STUDIO_QUARTER / 4u)) + 1u, 1u);
}

// the lines of the bars over the events, and their numbers in the ruler. Far out, each line is 2, 4 or more bars
static void ruler_drawn(Studio *at)
{
    const Palette *const palette = studio_window()->palette;
    const Rect ruler = at->places.ruler;
    const Rect events = at->places.events;
    studio_box(ruler, ruler, palette->surface);
    studio_spot_put(&at->spots, ruler, SPOT_RULER, 0u, EMBED_NULL);
    if ((at->locator[STUDIO_RIGHT] > at->locator[STUDIO_LEFT]) && (at->locator[STUDIO_RIGHT] > at->from))
    {
        const int left = frame_pixel(at, at->locator[STUDIO_LEFT]);
        studio_box((Rect){left, ruler.y, frame_pixel(at, at->locator[STUDIO_RIGHT]) - left, ruler.height}, ruler,
                   at->cycles ? palette->signal : palette->selection);
    }
    const embed_u64 end = at->from + ((embed_u64)events.width * at->zoom);
    const embed_u64 first = studio_place(at, studio_quarters(at, at->from)).bar;
    const embed_u64 wide =
        (studio_frame(at, studio_bar(at, first + 1ULL)) - studio_frame(at, studio_bar(at, first))) / at->zoom;
    embed_u64 step = 1ULL;
    while (((wide * step) < (embed_u64)studio_paged(LINE_LEAST)) && (step < (1ULL << 20u)))
    {
        step *= 2ULL;
    }
    embed_u64 numbers = step;
    while (((wide * numbers) < (embed_u64)studio_paged(NUMBER_LEAST)) && (numbers < (1ULL << 20u)))
    {
        numbers *= 2ULL;
    }
    for (embed_u64 each = first - (first % step);; each += step)
    {
        const embed_u64 frame = studio_frame(at, studio_bar(at, each));
        if (frame >= end)
        {
            break;
        }
        const int x = frame_pixel(at, frame);
        const int numbered = (each % numbers) == 0ULL;
        studio_box((Rect){x, events.y, 1, events.height}, events, numbered ? palette->line : palette->guide);
        studio_box((Rect){x, numbered ? ruler.y : (ruler.y + (ruler.height / 2)), 1, ruler.height}, ruler,
                   palette->text_3);
        if (numbered)
        {
            char number[LABEL_MAX_LEN];
            VerbaLinea line = mmgr_line_over(number, EMBED_SIZEOF(number));
            mmgr_line_decimal(&line, (unsigned int)each + 1u, 1u);
            (void)mmgr_line_finish(&line);
            studio_text((Rect){x + studio_paged(4), ruler.y, studio_paged(NUMBER_LEAST), ruler.height}, TEXT_SMALL,
                        number, palette->text_2, ruler);
        }
    }
}

// the line of the song over the ruler and the events
static void line_drawn(Studio *at)
{
    const Palette *const palette = studio_window()->palette;
    const Rect whole = {at->places.events.x, at->places.ruler.y, at->places.events.width,
                        at->places.ruler.height + at->places.events.height};
    const embed_u64 place = session_place(&at->session);
    at->cursor = frame_pixel(at, place);
    if (place >= at->from)
    {
        studio_box((Rect){at->cursor, whole.y, studio_paged(1), whole.height}, whole, palette->caret);
    }
}

static void tracks_drawn(Studio *at)
{
    const Palette *const palette = studio_window()->palette;
    const Rect events = at->places.events;
    const Rect heads = at->places.heads;
    const int tall = studio_paged(at->tall);
    const int room = ((int)at->tracks * tall) - events.height;
    at->down = (at->down > room) ? room : at->down;
    at->down = (at->down < 0) ? 0 : at->down;
    studio_box(events, events, palette->editor_background);
    studio_box(heads, heads, palette->side_background);
    studio_spot_put(&at->spots, events, SPOT_EVENTS, 0u, EMBED_NULL);
    for (unsigned int track = 0u; track < at->tracks; track += 1u)
    {
        const int y = (events.y + ((int)track * tall)) - at->down;
        if (((y + tall) > events.y) && (y < (events.y + events.height)))
        {
            head_drawn(at, track, (Rect){heads.x, y, heads.width, tall});
            row_drawn(at, track, (Rect){events.x, y, events.width, tall});
        }
    }
    ruler_drawn(at);
    line_drawn(at);
}

// ---- the mixer ----

int studio_fader_read(const Studio *at, Rect rect, int y)
{
    const int knob = studio_paged(KNOB_TALL);
    const int room = (rect.height > (knob + FADER_ZERO)) ? (rect.height - knob) : FADER_ZERO;
    const int away = (y - rect.y) - (knob / 2);
    const int zero = room / FADER_ZERO;
    if (away <= 0)
    {
        return at->layout.most;
    }
    if (away >= room)
    {
        return FADER_SILENT;
    }
    return (away < zero) ? (((zero - away) * at->layout.most) / zero) : (((away - zero) * FADER_LEAST) / (room - zero));
}

// the y of the middle of the knob for the level `hundredths`
static int fader_pixel(const Studio *at, Rect rect, int hundredths)
{
    const int knob = studio_paged(KNOB_TALL);
    const int room = (rect.height > (knob + FADER_ZERO)) ? (rect.height - knob) : FADER_ZERO;
    const int zero = room / FADER_ZERO;
    const int top = (hundredths > at->layout.most) ? at->layout.most : hundredths;
    const int low = (hundredths < FADER_LEAST) ? FADER_LEAST : hundredths;
    const int away =
        (hundredths >= 0) ? (zero - ((top * zero) / at->layout.most)) : (zero + ((low * (room - zero)) / FADER_LEAST));
    return rect.y + (knob / 2) + away;
}

static void strip_drawn(Studio *at, embed_u32 channel, Rect strip)
{
    const Palette *const palette = studio_window()->palette;
    const MixChannel *const own = &at->session.channel[channel];
    const Rect clip = studio_met(strip, at->places.mixer);
    const int pad = studio_paged(PAD) / 2;
    const int side = studio_paged(SWITCH_SIDE);
    const int line = studio_paged((int)TEXT + 4);
    const unsigned int track = studio_track_of(at, channel);
    const int lit = channel == at->channel;
    studio_box(strip, clip, lit ? palette->selection : palette->surface);
    studio_box((Rect){(strip.x + strip.width) - 1, strip.y, 1, strip.height}, clip, palette->line);
    studio_spot_put(&at->spots, clip, SPOT_TRACK, channel, EMBED_NULL);
    const Rect inside = studio_inset(strip, pad);
    // the pan is a bar from its middle
    const Rect pan = {inside.x, inside.y, inside.width, studio_paged(10)};
    const int middle = pan.x + (pan.width / 2);
    const int away = (own->pan * (pan.width / 2)) / MIX_PAN_RIGHT;
    studio_box(pan, clip, palette->well);
    studio_box((Rect){(away < 0) ? (middle + away) : middle, pan.y, (away < 0) ? -away : away, pan.height}, clip,
               palette->signal);
    studio_box((Rect){middle, pan.y, 1, pan.height}, clip, palette->text_3);
    studio_spot_put(&at->spots, studio_met(pan, clip), SPOT_PAN, channel, EMBED_NULL);
    int y = pan.y + pan.height + pad;
    switch_drawn(at, (Rect){inside.x, y, side, side}, SPOT_MUTE, channel);
    switch_drawn(at, (Rect){inside.x + side + pad, y, side, side}, SPOT_SOLO, channel);
    y += side + pad;
    const int foot = (inside.y + inside.height) - (2 * line);
    const Rect fader = {inside.x, y, inside.width, foot - y - pad};
    const int level = studio_level_read(own->level);
    if (fader.height > (2 * studio_paged(KNOB_TALL)))
    {
        const int knob = studio_paged(KNOB_TALL);
        const int groove = fader.x + (fader.width / 2);
        const int zero = fader_pixel(at, fader, 0);
        const int place = fader_pixel(at, fader, level);
        studio_box((Rect){groove - studio_paged(2), fader.y, studio_paged(4), fader.height}, clip, palette->deep);
        studio_box((Rect){fader.x + pad, zero, fader.width - (2 * pad), 1}, clip, palette->text_3);
        const Rect cap = {fader.x + (fader.width / 4), place - (knob / 2), fader.width / 2, knob};
        studio_round(cap, 3, (at->held == SPOT_FADER) && lit ? palette->signal : palette->text_2);
        studio_box((Rect){cap.x, place, cap.width, 1}, clip, palette->deep);
        studio_spot_put(&at->spots, studio_met(fader, clip), SPOT_FADER, channel, EMBED_NULL);
    }
    char text[LABEL_MAX_LEN];
    VerbaLinea number = mmgr_line_over(text, EMBED_SIZEOF(text));
    level_put(&number, level);
    (void)mmgr_line_finish(&number);
    studio_text((Rect){inside.x, foot, inside.width, line}, TEXT_SMALL, text, palette->text, clip);
    studio_box((Rect){strip.x, foot + line, strip.width - 1, strip.height}, clip,
               (track != STUDIO_NONE) ? studio_track_color(track) : palette->text_3);
    studio_text((Rect){inside.x, foot + line, inside.width, line}, TEXT_SMALL, channel_name(at, channel, text),
                palette->deep, clip);
}

static void mixer_drawn(Studio *at)
{
    const Palette *const palette = studio_window()->palette;
    const Rect mixer = at->places.mixer;
    const int wide = studio_paged(STRIP_WIDE);
    studio_box(mixer, mixer, palette->side_background);
    if ((mixer.height <= 0) || (at->session.read == 0u))
    {
        return;
    }
    // the master stays, and the other strips go past it
    const Rect master = {(at->layout.master != 0) ? ((mixer.x + mixer.width) - wide) : mixer.x, mixer.y, wide,
                         mixer.height};
    const int left = (at->layout.master != 0) ? mixer.x : (mixer.x + wide + studio_paged(2));
    const int right = (at->layout.master != 0) ? (master.x - studio_paged(2)) : (mixer.x + mixer.width);
    const unsigned int room = (right > left) ? (unsigned int)((right - left) / wide) : 0u;
    const unsigned int most = (at->tracks > room) ? (at->tracks - room) : 0u;
    at->strips = (at->strips < most) ? at->strips : most;
    for (unsigned int track = at->strips; (track < at->tracks) && (track < (at->strips + room)); track += 1u)
    {
        strip_drawn(at, at->track[track].channel,
                    (Rect){left + ((int)(track - at->strips) * wide), mixer.y, wide, mixer.height});
    }
    strip_drawn(at, MIX_MASTER, master);
}

// ---- the transport ----

static void transport_drawn(Studio *at)
{
    const Palette *const palette = studio_window()->palette;
    const Rect bar = at->places.transport;
    const int side = studio_paged(BUTTON_SIDE);
    const int pad = studio_paged(PAD);
    const int wide = studio_paged(TIME_WIDE);
    studio_box(bar, bar, palette->surface);
    studio_box((Rect){bar.x, bar.y, bar.width, 1}, bar, palette->line);
    const int buttons = (int)at->layout.transports * (side + (pad / 2));
    const int signed_wide = studio_paged(METER_WIDE);
    int x = bar.x + ((bar.width - buttons - (2 * wide) - signed_wide) / 2);
    x = (x < (bar.x + pad)) ? (bar.x + pad) : x;
    for (unsigned int each = 0u; each < at->layout.transports; each += 1u)
    {
        studio_button_drawn(at, (Rect){x, bar.y + ((bar.height - side) / 2), side, side}, &at->layout.transport[each]);
        x += side + (pad / 2);
    }
    const embed_u64 place = session_place(&at->session);
    char text[LABEL_MAX_LEN];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    const embed_u64 quarters = (at->session.read != 0u) ? studio_quarters(at, place) : 0ULL;
    place_put(at, &line, quarters);
    (void)mmgr_line_finish(&line);
    studio_text((Rect){x + (2 * pad), bar.y, wide, bar.height}, TEXT_TIME, text, palette->text, bar);
    line = mmgr_line_over(text, EMBED_SIZEOF(text));
    const embed_u64 tenths = place * 10ULL / SYNTH_RATE;
    // a song of some hours has far fewer tenths of a second than 32 bits count
    mmgr_line_decimal(&line, (unsigned int)(tenths / 600ULL), 1u);
    mmgr_line_ch(&line, ':');
    mmgr_line_decimal(&line, (unsigned int)((tenths / 10ULL) % 60ULL), 2u);
    mmgr_line_ch(&line, '.');
    mmgr_line_decimal(&line, (unsigned int)(tenths % 10ULL), 1u);
    (void)mmgr_line_finish(&line);
    studio_text((Rect){x + wide + (2 * pad), bar.y, wide, bar.height}, TEXT_TIME, text, palette->text_2, bar);
    // the time signature at the place
    const MusicMeter *const meter = studio_meter(at, quarters);
    line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_decimal(&line, meter->beats, 1u);
    mmgr_line_ch(&line, '/');
    mmgr_line_decimal(&line, (4u * STUDIO_QUARTER) / meter->parts, 1u);
    (void)mmgr_line_finish(&line);
    studio_text((Rect){x + (2 * wide) + (2 * pad), bar.y, signed_wide, bar.height}, TEXT_TIME, text, palette->text_2,
                bar);
}

// ---- the whole ----

// the places of the parts in the room `room`
static void places_laid(Studio *at, const WorkCfg *args)
{
    const Rect room = args->rect;
    StudioPlaces *const places = &at->places;
    const StudioLayout *const layout = &at->layout;
    const int transport = at->transport_shown ? studio_paged(TRANSPORT_TALL) : 0;
    const int ruler = studio_paged(RULER_TALL);
    const int split = studio_paged(4);
    const int most = room.height - transport - ruler - split - studio_paged(EVENTS_LEAST);
    // the sequencer has the place of the mixer
    int mixer = (at->mixer_shown || at->steps.shown) ? studio_paged(at->mixer_tall) : 0;
    mixer = (mixer > most) ? ((most > 0) ? most : 0) : mixer;
    const int under = (mixer > 0) ? split : 0;
    const int foot = room.y + room.height;
    places->transport = (Rect){room.x, (layout->foot != 0) ? (foot - transport) : (foot - mixer - under - transport),
                               room.width, transport};
    places->mixer =
        (Rect){room.x, (layout->foot != 0) ? (foot - transport - mixer) : (foot - mixer), room.width, mixer};
    const int wide = studio_paged(layout->wide);
    const int heads = (wide < (room.width / 2)) ? wide : (room.width / 2);
    // a toolbar above the tracks has two rows, and the ruler is as tall as the two
    const int above = (layout->row != 0) ? ruler : studio_paged((2 * BUTTON_SIDE) + (2 * PAD));
    const int tall = room.height - transport - mixer - under - above;
    places->toolbar = (layout->row != 0) ? args->frame->tool_row : (Rect){room.x, room.y, heads, above};
    places->heads = (Rect){room.x, room.y + above, heads, tall};
    places->ruler = (Rect){room.x + heads, room.y, room.width - heads, above};
    places->events = (Rect){room.x + heads, room.y + above, room.width - heads, tall};
    if (mixer > 0)
    {
        const int reach = studio_paged(3);
        studio_spot_put(&at->spots, (Rect){room.x, places->mixer.y - split - reach, room.width, split + (2 * reach)},
                        SPOT_SPLIT, 0u, EMBED_NULL);
    }
}

void studio_fitted(Studio *at)
{
    const int wide = at->places.events.width;
    // before the first draw the events have no width, and that draw does this again
    at->fits = wide <= 0;
    if (wide > 0)
    {
        // the whole song with a small room after it
        at->zoom = ((at->end + (at->end / 32ULL)) / (embed_u64)wide) + 1ULL;
        at->from = 0ULL;
    }
}

void studio_drawn(const WorkCfg *args)
{
    Studio *const at = studio();
    const Rect room = args->rect;
    at->spots.count = 0u;
    places_laid(at, args);
    studio_box(room, room, args->palette->deep);
    if (at->fits)
    {
        studio_fitted(at);
    }
    if (at->session.read != 0u)
    {
        tracks_drawn(at);
    }
    else
    {
        const char *const says = command_line_message("music.say.start");
        const int wide = studio_text_wide(TEXT, says);
        studio_text((Rect){room.x + ((room.width - wide) / 2), room.y, wide, room.height / 2}, TEXT, says,
                    args->palette->text_2, room);
    }
    toolbar_drawn(at, at->places.toolbar);
    if (at->steps.shown)
    {
        studio_steps_drawn(at, at->places.mixer);
    }
    else
    {
        mixer_drawn(at);
    }
    if (at->transport_shown)
    {
        transport_drawn(at);
    }
}
