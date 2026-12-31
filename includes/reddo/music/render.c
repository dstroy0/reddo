// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// render.c: the render of a song (render.h). The song plays into a cell for all of its frames, as the level of the file
// comes from the largest of them. After the last event the voices and the reverb go on until they are silent
#include "render.h"

#include "../reddo2d/game_files.h"
#include "base/whole_file/whole_file.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "endian/endian.h"
#include "memoria_operor/memoria_operor.h"
#include "midi.h"
#include "music_rules.h"

// the bytes of a MIDI file at most
#define SONG_MOST (256ULL << 20u)
// the most frames after the last event, and those of one step of the wait for silence
#define TAIL_FRAMES (12u * SYNTH_RATE)
#define QUIET_FRAMES (SYNTH_RATE / 4u)
// the largest sample of a silent step, near -96 dB
#define QUIET_PEAK 128u
// the top of a sample of 24 bits, and the largest one of a song that came down, 0.3 dB below it
#define SAMPLE_TOP 0x7fffffu
#define SAMPLE_DOWN 8103830u
// the bytes of a sample, of the head of a WAV file and of its chunk of the format, and the kind of PCM
#define SAMPLE_BYTES 3u
#define WAVE_HEAD_BYTES 44u
#define WAVE_FORMAT_BYTES 16u
#define WAVE_PCM 1u
#define WAVE_MOST 0xffffff00ULL
// the frames of one write
#define WRITE_FRAMES 4096u

// what the render has in cells
typedef struct
{
    MidiSong song;
    void *text;
    Synth *synth;
    ToneSet *set;
    embed_i32 *frames;
} RenderCells;

static void released(void *cell)
{
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, g_game_owner);
    }
}

// the song at the path of `render` into its events, with their times in frames
static embed_u32 song_read(const MusicRender *render, RenderCells *cells)
{
    unsigned long long size = 0ULL;
    unsigned long long got = 0ULL;
    if (!EMBED_CALL(reddo2d_game_files.size, Reddo2dGameFilesCfg, .path = render->song, .bytes_out = &size) ||
        (size > SONG_MOST))
    {
        return RENDER_SONG_UNREAD;
    }
    cells->text = g_platform_guard->persistent_buf_alloc(size + 1ULL, g_game_owner);
    if (cells->text == EMBED_NULL)
    {
        return RENDER_NO_CELL;
    }
    if (!EMBED_CALL(reddo2d_game_files.read, Reddo2dGameFilesCfg, .path = render->song, .out = cells->text,
                    .capacity = size, .bytes_out = &got) ||
        (got != size))
    {
        return RENDER_SONG_UNREAD;
    }
    MidiSong *const song = &cells->song;
    // the size is below SONG_MOST
    *song = (MidiSong){.bytes = (const embed_u8 *)cells->text, .length = (embed_u32)size};
    if (midi_counted(song) != MIDI_READ)
    {
        return RENDER_SONG;
    }
    // a song with no event takes a cell of one
    song->events = (MidiEvent *)g_platform_guard->persistent_buf_alloc(
        ((embed_u64)song->count + 1ULL) * EMBED_SIZEOF(MidiEvent), g_game_owner);
    if (song->events == EMBED_NULL)
    {
        return RENDER_NO_CELL;
    }
    if (midi_read(song) != MIDI_READ)
    {
        return RENDER_SONG;
    }
    midi_timed(song, SYNTH_RATE);
    return RENDER_DONE;
}

// The event `event` of `song` into the module. The module has one port, and it takes the events of the first. The
// render counts the others
static void event_put(MusicRender *render, Synth *synth, const MidiSong *song, const MidiEvent *event)
{
    if ((event->status == MIDI_TEMPO) || (event->status == MIDI_ESCAPE))
    {
        return;
    }
    if (event->port != 0u)
    {
        render->other_port += 1u;
        return;
    }
    if (event->status == MIDI_EXCLUSIVE)
    {
        (void)synth_exclusive(synth, song->bytes + event->at, event->length);
        return;
    }
    synth_message(synth, event->status, event->first, event->second);
}

// the largest of the `count` samples at `samples`, with no sign
static embed_u32 peak_of(const embed_i32 *samples, embed_u64 count)
{
    embed_u32 peak = 0u;
    for (embed_u64 at = 0ULL; at < count; at += 1ULL)
    {
        const embed_i32 value = samples[at];
        // no sample is the least number of 32 bits, as the sum of all voices is far below it
        const embed_u32 size = (embed_u32)((value < 0) ? -value : value);
        peak = (size > peak) ? size : peak;
    }
    return peak;
}

// the song of `cells` through the module, into the cell of its frames
static void song_played(MusicRender *render, const RenderCells *cells)
{
    const MidiSong *const song = &cells->song;
    embed_u64 done = 0ULL;
    embed_u32 event = 0u;
    while (done < song->end)
    {
        while ((event < song->count) && (song->events[event].time <= done))
        {
            event_put(render, cells->synth, song, &song->events[event]);
            event += 1u;
        }
        const embed_u64 next = (event < song->count) ? song->events[event].time : song->end;
        const embed_u64 stop = (next < song->end) ? next : song->end;
        // the run is at most WRITE_FRAMES
        const embed_u32 run = (embed_u32)(((stop - done) < WRITE_FRAMES) ? (stop - done) : WRITE_FRAMES);
        synth_played(cells->synth, cells->frames + (done * SYNTH_SIDES), run);
        done += run;
    }
    for (; event < song->count; event += 1u)
    {
        event_put(render, cells->synth, song, &song->events[event]);
    }
    int quiet = 0;
    for (embed_u32 tail = 0u; !quiet && (tail < TAIL_FRAMES); tail += QUIET_FRAMES)
    {
        embed_i32 *const from = cells->frames + (done * SYNTH_SIDES);
        synth_played(cells->synth, from, QUIET_FRAMES);
        done += QUIET_FRAMES;
        quiet = peak_of(from, (embed_u64)QUIET_FRAMES * SYNTH_SIDES) < QUIET_PEAK;
    }
    render->frames = done;
    render->peak = peak_of(cells->frames, done * SYNTH_SIDES);
}

// the number `value` of `width` bytes, low byte first, at `at` of `out`
static void number_put(embed_u8 *out, embed_u32 at, embed_u64 value, mmgr_endian_width width)
{
    (void)EMBED_CALL(parva_extremitas.wr, EndianCfg, .dst = out + at, .val = value, .width = width);
}

static void mark_put(embed_u8 *out, embed_u32 at, embed_u32 code)
{
    (void)EMBED_CALL(magna_extremitas.wr, EndianCfg, .dst = out + at, .val = music_mark(MUSIC_WORDS_WAVE, code),
                     .width = MMGR_ENDIAN_32);
}

// the head of a WAV file with `bytes` bytes of samples
static void wave_head_put(embed_u8 *out, embed_u64 bytes)
{
    const embed_u64 frame = (embed_u64)SAMPLE_BYTES * SYNTH_SIDES;
    mark_put(out, 0u, MUSIC_WAVE_FILE);
    number_put(out, 4u, bytes + WAVE_HEAD_BYTES - 8u, MMGR_ENDIAN_32);
    mark_put(out, 8u, MUSIC_WAVE_FORM);
    mark_put(out, 12u, MUSIC_WAVE_FORMAT);
    number_put(out, 16u, WAVE_FORMAT_BYTES, MMGR_ENDIAN_32);
    number_put(out, 20u, WAVE_PCM, MMGR_ENDIAN_16);
    number_put(out, 22u, SYNTH_SIDES, MMGR_ENDIAN_16);
    number_put(out, 24u, SYNTH_RATE, MMGR_ENDIAN_32);
    number_put(out, 28u, SYNTH_RATE * frame, MMGR_ENDIAN_32);
    number_put(out, 32u, frame, MMGR_ENDIAN_16);
    number_put(out, 34u, SAMPLE_BYTES * 8u, MMGR_ENDIAN_16);
    mark_put(out, 36u, MUSIC_WAVE_DATA);
    number_put(out, 40u, bytes, MMGR_ENDIAN_32);
}

// the frames of the render into its WAV file
static int wave_written(const MusicRender *render, const embed_i32 *frames)
{
    const embed_u64 values = render->frames * SYNTH_SIDES;
    if ((values * SAMPLE_BYTES) > WAVE_MOST)
    {
        return 0;
    }
    WholeFile *const file = whole_file_opened(render->out);
    if (file == EMBED_NULL)
    {
        return 0;
    }
    embed_u8 text[WRITE_FRAMES * SYNTH_SIDES * SAMPLE_BYTES];
    wave_head_put(text, values * SAMPLE_BYTES);
    int whole = whole_file_put(file, (const char *)text, WAVE_HEAD_BYTES);
    // a song with no peak past the top keeps each of its samples
    const embed_i64 down = (render->peak > SAMPLE_TOP) ? SAMPLE_DOWN : 1;
    const embed_i64 from = (render->peak > SAMPLE_TOP) ? render->peak : 1;
    for (embed_u64 at = 0ULL; whole && (at < values);)
    {
        const embed_u64 left = values - at;
        const embed_u64 run = (left < (WRITE_FRAMES * SYNTH_SIDES)) ? left : (WRITE_FRAMES * SYNTH_SIDES);
        for (embed_u32 one = 0u; one < run; one += 1u)
        {
            const embed_i64 value = (embed_i64)frames[at + one] * down / from;
            // the write takes the low 24 bits, the sign among them
            number_put(text, one * SAMPLE_BYTES, (embed_u64)value, MMGR_ENDIAN_24);
        }
        whole = whole_file_put(file, (const char *)text, run * SAMPLE_BYTES);
        at += run;
    }
    return whole_file_closed(file, whole);
}

// the song of `render` with its cells, which the caller gives back
static embed_u32 rendered(MusicRender *render, RenderCells *cells)
{
    embed_u32 answer = song_read(render, cells);
    if (answer != RENDER_DONE)
    {
        return answer;
    }
    cells->set = (ToneSet *)g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(ToneSet), g_game_owner);
    cells->synth = (Synth *)g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(Synth), g_game_owner);
    if ((cells->set == EMBED_NULL) || (cells->synth == EMBED_NULL))
    {
        return RENDER_NO_CELL;
    }
    const embed_u32 read = tones_read(cells->set, render->sounds, render->refused, &render->line);
    if (read != TONES_READ)
    {
        return (read == TONES_NO_CELL) ? RENDER_NO_CELL : RENDER_SOUNDS;
    }
    const embed_u64 most = cells->song.end + TAIL_FRAMES + QUIET_FRAMES;
    cells->frames =
        (embed_i32 *)g_platform_guard->persistent_buf_alloc(most * SYNTH_SIDES * EMBED_SIZEOF(embed_i32), g_game_owner);
    if (cells->frames == EMBED_NULL)
    {
        return RENDER_NO_CELL;
    }
    synth_begun(cells->synth, cells->set);
    song_played(render, cells);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = render->absent, .src = cells->synth->absent,
               .bytes = EMBED_SIZEOF(render->absent));
    if (cells->synth->unread != EMBED_NULL)
    {
        (void)tones_path(cells->set->files[cells->synth->unread_file], cells->synth->unread, render->refused);
        render->line = 0u;
        return RENDER_RECORDING;
    }
    return wave_written(render, cells->frames) ? RENDER_DONE : RENDER_UNWRITTEN;
}

embed_u32 music_rendered(MusicRender *render)
{
    RenderCells cells = {0};
    const embed_u32 answer = rendered(render, &cells);
    if (cells.set != EMBED_NULL)
    {
        tones_ended(cells.set);
    }
    released(cells.frames);
    released(cells.synth);
    released(cells.set);
    released(cells.song.events);
    released(cells.text);
    return answer;
}
