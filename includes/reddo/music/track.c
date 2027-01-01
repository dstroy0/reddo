// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// track.c: the tracks of a project (track.h). The samples of the mixer have MIX_FINER_BITS more than those of the
// module and of a recording. The work of each track goes between the two
#include "track.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "clz/clz.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

// the bytes of a MIDI file at most
// the controllers of the two pedals that hold keys
#define PEDAL_SUSTAIN 64u
#define PEDAL_SOSTENUTO 66u
#define SONG_MOST (256ULL << 20u)
#define FINER (1LL << MIX_FINER_BITS)
// the message of a program change and those of a note, with no channel
#define MIDI_PROGRAM 0xc0u
#define MIDI_NOTE_OFF 0x80u
#define MIDI_NOTE_ON 0x90u
#define MIDI_CONTROL 0xb0u

// a module for `track`, new and with the sounds of `set`
static embed_u32 module_made(MusicTrack *track, ToneSet *set)
{
    track->synth = (Synth *)g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(Synth), g_game_owner);
    if (track->synth == EMBED_NULL)
    {
        return PROJECT_NO_CELL;
    }
    synth_begun(track->synth, set);
    track->synth->workers = platform_processors();
    return PROJECT_READ;
}

embed_u32 track_song_read(MidiSong *song, const void *bytes, embed_u32 length)
{
    *song = (MidiSong){.bytes = (const embed_u8 *)bytes, .length = length};
    if (midi_counted(song) != MIDI_READ)
    {
        return PROJECT_SONG;
    }
    // a song with no event takes a cell of one
    song->events = (MidiEvent *)g_platform_guard->persistent_buf_alloc(
        ((embed_u64)song->count + 1ULL) * EMBED_SIZEOF(MidiEvent), g_game_owner);
    if (song->events == EMBED_NULL)
    {
        return PROJECT_NO_CELL;
    }
    // the count went over the same bytes, and thus the read has the same answer
    (void)midi_read(song);
    midi_timed(song, SYNTH_RATE);
    return PROJECT_READ;
}

embed_u32 track_song(MusicTrack *track, const char *path)
{
    embed_u64 size = 0ULL;
    const embed_u32 read = music_file_read(path, SONG_MOST, 0, &track->text, &size);
    if (read != MUSIC_FILE_READ)
    {
        return read;
    }
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = track->path, .src = path, .cap = MUSIC_PATH_BYTES);
    // the size is below SONG_MOST
    return track_song_read(&track->song, track->text, (embed_u32)size);
}

embed_u32 track_instrument(MusicTrack *track, const char *path, ToneSet *set, embed_u32 channel)
{
    *track = (MusicTrack){.kind = TRACK_INSTRUMENT, .channel = channel};
    const embed_u32 read = track_song(track, path);
    return (read == PROJECT_READ) ? module_made(track, set) : read;
}

// the recordings of the programs that the parts of `track` have now
static void programs_ahead(MusicTrack *track)
{
    Synth *const synth = track->synth;
    for (embed_u32 each = 0u; each < CANVAS_PARTS; each += 1u)
    {
        const embed_u8 *const page = synth->canvas.map[CANVAS_PAGE_PART + each];
        const embed_u32 file =
            tones_found(synth->set, (page[CANVAS_RHYTHM] != 0u) ? 1u : 0u, page[CANVAS_PROGRAM], page[CANVAS_BANK]);
        if (file != TONE_NONE)
        {
            tones_ahead(synth->set, file);
        }
    }
}

embed_u32 track_live(MusicTrack *track, ToneSet *set, embed_u32 channel)
{
    *track = (MusicTrack){.kind = TRACK_INSTRUMENT, .channel = channel, .live = 1u};
    const embed_u32 made = module_made(track, set);
    if (made == PROJECT_READ)
    {
        track->synth->live = 1u;
        programs_ahead(track);
    }
    return made;
}

void track_message(MusicTrack *track, const MidiMessage *message)
{
    const int exclusive = message->status == MIDI_EXCLUSIVE;
    if (exclusive)
    {
        (void)synth_exclusive(track->synth, message->bytes, message->length);
    }
    else if ((track->channel == TRACK_EACH_CHANNEL) || ((message->status & 0x0fu) == track->channel))
    {
        synth_message(track->synth, message->status, message->first, message->second);
    }
    if (exclusive || ((message->status & 0xf0u) == MIDI_PROGRAM))
    {
        programs_ahead(track);
    }
}

embed_u32 track_audio(MusicTrack *track, const char *path, embed_u64 start)
{
    *track = (MusicTrack){.kind = TRACK_AUDIO, .start = start};
    const embed_u32 read = tones_recording(path, &track->sample);
    if (read != TONES_READ)
    {
        return ((read == TONES_UNREAD) || (read == TONES_NO_CELL)) ? read : PROJECT_RECORDING;
    }
    return (track->sample.rate == SYNTH_RATE) ? PROJECT_READ : PROJECT_RATE;
}

// the setting of the effect `track` into its module
static void macro_put(MusicTrack *track)
{
    (void)canvas_put(&track->synth->canvas, CANVAS_PAGE_PATCH,
                     (track->kind == TRACK_REVERB) ? CANVAS_REVERB_MACRO : CANVAS_CHORUS_MACRO, track->macro);
}

embed_u32 track_effect(MusicTrack *track, embed_u32 kind, embed_u32 macro)
{
    *track = (MusicTrack){.kind = kind, .macro = macro};
    const embed_u32 made = module_made(track, EMBED_NULL);
    if (made == PROJECT_READ)
    {
        macro_put(track);
    }
    return made;
}

// whether `event` is for the channel that `track` takes
static int event_own(const MusicTrack *track, const MidiEvent *event)
{
    return (track->channel == TRACK_EACH_CHANNEL) || ((event->status & 0x0fu) == track->channel);
}

// the key `key` of the channel `channel` of MIDI up in the module of `track`
static void key_lifted(MusicTrack *track, embed_u32 channel, embed_u32 key)
{
    track->sounding[channel][key >> 6u] &= ~(1ULL << (key & 63u));
    synth_message(track->synth, MIDI_NOTE_OFF | channel, key, 0u);
}

// The event `event` of `track` into its module. The module has one port, and it takes the events of the first
static void event_put(MusicTrack *track, const MidiEvent *event)
{
    if ((event->status == MIDI_TEMPO) || (event->status == MIDI_METER) || (event->status == MIDI_ESCAPE))
    {
        return;
    }
    if (event->port != 0u)
    {
        track->other_port += 1u;
        return;
    }
    if (event->status == MIDI_EXCLUSIVE)
    {
        (void)synth_exclusive(track->synth, track->song.bytes + event->at, event->length);
        return;
    }
    if (event_own(track, event))
    {
        const embed_u32 kind = event->status & 0xf0u;
        embed_u64 *const keys = &track->sounding[event->status & 0x0fu][event->first >> 6u];
        const embed_u64 bit = 1ULL << (event->first & 63u);
        if ((kind == MIDI_NOTE_ON) || (kind == MIDI_NOTE_OFF))
        {
            *keys = ((kind == MIDI_NOTE_ON) && (event->second != 0u)) ? (*keys | bit) : (*keys & ~bit);
        }
        synth_message(track->synth, event->status, event->first, event->second);
    }
}

// The keys of `track` that its song does not lift next, up now. `open` has the keys whose next event did not come yet,
// and `left` counts its words with such a key
static void keys_lifted(MusicTrack *track)
{
    const MidiSong *const song = &track->song;
    embed_u64 open[TRACK_MIDI_CHANNELS][2];
    embed_u32 left = 0u;
    for (embed_u32 word = 0u; word < (TRACK_MIDI_CHANNELS * 2u); word += 1u)
    {
        open[word / 2u][word & 1u] = track->sounding[word / 2u][word & 1u];
        left += (open[word / 2u][word & 1u] != 0ULL) ? 1u : 0u;
    }
    for (embed_u32 at = track->event; (left != 0u) && (at < song->count); at += 1u)
    {
        const MidiEvent *const event = &song->events[at];
        const embed_u32 kind = event->status & 0xf0u;
        if (((kind != MIDI_NOTE_ON) && (kind != MIDI_NOTE_OFF)) || (event->port != 0u) || !event_own(track, event))
        {
            continue;
        }
        embed_u64 *const keys = &open[event->status & 0x0fu][event->first >> 6u];
        const embed_u64 bit = 1ULL << (event->first & 63u);
        if ((*keys & bit) == 0ULL)
        {
            continue;
        }
        *keys &= ~bit;
        left -= (*keys == 0ULL) ? 1u : 0u;
        // a key that goes down again first has no end in this song
        if ((kind == MIDI_NOTE_ON) && (event->second != 0u))
        {
            key_lifted(track, event->status & 0x0fu, event->first);
        }
    }
    for (embed_u32 word = 0u; word < (TRACK_MIDI_CHANNELS * 2u); word += 1u)
    {
        for (embed_u64 keys = open[word / 2u][word & 1u]; keys != 0ULL; keys &= keys - 1ULL)
        {
            key_lifted(track, word / 2u, ((word & 1u) * 64u) + (embed_u32)EMBED_CALL(clz.trail, ClzCfg, .val = keys));
        }
    }
}

void track_song_put(MusicTrack *track, TrackSong *next)
{
    const MidiSong song = track->song;
    void *const text = track->text;
    track->song = next->song;
    track->text = next->text;
    next->song = song;
    next->text = text;
    // the first event that the module did not get, as the events are in the order of their times
    embed_u32 least = 0u;
    embed_u32 most = track->song.count;
    while (least < most)
    {
        const embed_u32 middle = least + ((most - least) / 2u);
        const int before = track->song.events[middle].time < track->at;
        least = before ? (middle + 1u) : least;
        most = before ? most : middle;
    }
    track->event = least;
    keys_lifted(track);
}

void track_keyed(MusicTrack *track, embed_u32 live)
{
    track->live = live;
    track->synth->live = live;
    if (live != 0u)
    {
        programs_ahead(track);
    }
}

void track_located(MusicTrack *track, embed_u64 frame)
{
    track->at = frame;
    track->event = 0u;
    track->other_port = 0u;
    track->piece_from = 0u;
    track->piece_count = 0u;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = track->sounding, .val = 0, .bytes = EMBED_SIZEOF(track->sounding));
    if (track->kind == TRACK_COMPRESSOR)
    {
        const Compressor old = track->compressor;
        track->compressor =
            (Compressor){.threshold = old.threshold, .ratio = old.ratio, .attack = old.attack, .release = old.release};
    }
    if (track->synth == EMBED_NULL)
    {
        return;
    }
    const embed_u32 workers = track->synth->workers;
    synth_begun(track->synth, track->synth->set);
    track->synth->workers = workers;
    if (track->kind != TRACK_INSTRUMENT)
    {
        macro_put(track);
        return;
    }
    const MidiSong *const song = &track->song;
    while ((track->event < song->count) && (song->events[track->event].time < frame))
    {
        const MidiEvent *const event = &song->events[track->event];
        const embed_u32 kind = event->status & 0xf0u;
        if ((kind != MIDI_NOTE_OFF) && (kind != MIDI_NOTE_ON))
        {
            event_put(track, event);
        }
        track->event += 1u;
    }
    track_keyed(track, track->live);
}

// The song of `track` from the start of its cycle again. Its keys and its pedals go up. Each controller gets the value
// that the song has there
static void track_turned(MusicTrack *track)
{
    const MidiSong *const song = &track->song;
    for (embed_u32 channel = 0u; channel < TRACK_MIDI_CHANNELS; channel += 1u)
    {
        for (embed_u32 word = 0u; word < 2u; word += 1u)
        {
            for (embed_u64 keys = track->sounding[channel][word]; keys != 0ULL; keys &= keys - 1ULL)
            {
                key_lifted(track, channel, (word * 64u) + (embed_u32)EMBED_CALL(clz.trail, ClzCfg, .val = keys));
            }
        }
        if ((track->channel == TRACK_EACH_CHANNEL) || (track->channel == channel))
        {
            synth_message(track->synth, MIDI_CONTROL | channel, PEDAL_SUSTAIN, 0u);
            synth_message(track->synth, MIDI_CONTROL | channel, PEDAL_SOSTENUTO, 0u);
        }
    }
    track->at = track->cycle.from;
    track->event = 0u;
    while ((track->event < song->count) && (song->events[track->event].time < track->at))
    {
        const MidiEvent *const event = &song->events[track->event];
        const embed_u32 kind = event->status & 0xf0u;
        // a reset of the module would cut the sounds that fade
        if ((kind != MIDI_NOTE_OFF) && (kind != MIDI_NOTE_ON) && (event->status != MIDI_EXCLUSIVE))
        {
            event_put(track, event);
        }
        track->event += 1u;
    }
}

// The next block of the module of `track`. It stops at the next event and at the end of the song, and thus each block
// has the place that the song gives it
static void piece_made(MusicTrack *track)
{
    const MidiSong *const song = &track->song;
    if (track->rests != 0u)
    {
        track->piece_from = 0u;
        track->piece_count = SYNTH_BLOCK;
        synth_played(track->synth, track->piece, SYNTH_BLOCK);
        return;
    }
    if ((track->cycle.to != 0ULL) && (track->at == track->cycle.to))
    {
        track_turned(track);
    }
    while ((track->event < song->count) && (song->events[track->event].time <= track->at))
    {
        event_put(track, &song->events[track->event]);
        track->event += 1u;
    }
    embed_u64 run = SYNTH_BLOCK;
    if (track->event < song->count)
    {
        const embed_u64 next = song->events[track->event].time - track->at;
        run = (next < run) ? next : run;
    }
    if (track->at < song->end)
    {
        const embed_u64 left = song->end - track->at;
        run = (left < run) ? left : run;
    }
    if (track->at < track->cycle.to)
    {
        const embed_u64 left = track->cycle.to - track->at;
        run = (left < run) ? left : run;
    }
    track->piece_from = 0u;
    // the run is at most SYNTH_BLOCK
    track->piece_count = (embed_u32)run;
    synth_played(track->synth, track->piece, track->piece_count);
    track->at += run;
}

// the blocks of the module onto the two sides. The answer is 0 for a silent module
static int instrument_played(MusicTrack *track, embed_i64 *const side[SYNTH_SIDES], embed_u32 count)
{
    embed_i32 loud = 0;
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        if (track->piece_from == track->piece_count)
        {
            piece_made(track);
        }
        const embed_i32 *const frame = &track->piece[(embed_u64)track->piece_from * SYNTH_SIDES];
        side[0][at] += frame[0] * FINER;
        side[1][at] += frame[1] * FINER;
        loud |= frame[0] | frame[1];
        track->piece_from += 1u;
    }
    return loud != 0;
}

// the frames of the recording that are in the next `count` ones, onto the two sides
static int audio_played(MusicTrack *track, embed_i64 *const side[SYNTH_SIDES], embed_u32 count)
{
    if (track->rests != 0u)
    {
        return 0;
    }
    const ToneSample *const sample = &track->sample;
    const embed_u64 end = track_end(track);
    embed_i32 loud = 0;
    for (embed_u32 done = 0u; done < count;)
    {
        track->at = ((track->cycle.to != 0ULL) && (track->at == track->cycle.to)) ? track->cycle.from : track->at;
        const embed_u64 left = (track->at < track->cycle.to) ? (track->cycle.to - track->at) : count;
        // the run is at most `count`
        const embed_u32 run = (left < (count - done)) ? (embed_u32)left : (count - done);
        const embed_u64 stop = ((track->at + run) < end) ? (track->at + run) : end;
        for (embed_u64 at = (track->at > track->start) ? track->at : track->start; at < stop; at += 1ULL)
        {
            const embed_i32 *const frame = &sample->frames[(at - track->start) * sample->channels];
            // a recording of one channel goes to both sides
            const embed_i32 right = frame[sample->channels - 1u];
            side[0][done + (at - track->at)] += frame[0] * FINER;
            side[1][done + (at - track->at)] += right * FINER;
            loud |= frame[0] | right;
        }
        track->at += run;
        done += run;
    }
    return loud != 0;
}

// The sound of the effect in place of what came in. It goes through the bus of the effect in the module
static int effect_played(MusicTrack *track, embed_i64 *const side[SYNTH_SIDES], embed_u32 count)
{
    Synth *const synth = track->synth;
    embed_i64(*const in)[SYNTH_BLOCK] = synth->bus[(track->kind == TRACK_REVERB) ? SYNTH_BUS_REVERB : SYNTH_BUS_CHORUS];
    embed_i64 loud = 0;
    for (embed_u32 done = 0u; done < count; done += SYNTH_BLOCK)
    {
        const embed_u32 run = ((count - done) < SYNTH_BLOCK) ? (count - done) : SYNTH_BLOCK;
        EMBED_CALL(memor.set, MemoriaCfg, .dst = synth->bus, .val = 0, .bytes = EMBED_SIZEOF(synth->bus));
        for (embed_u32 at = 0u; at < run; at += 1u)
        {
            in[0][at] = (side[0][done + at] + (FINER / 2)) >> MIX_FINER_BITS;
            in[1][at] = (side[1][done + at] + (FINER / 2)) >> MIX_FINER_BITS;
        }
        synth_effects_played(synth, run);
        for (embed_u32 at = 0u; at < run; at += 1u)
        {
            side[0][done + at] = synth->bus[SYNTH_BUS_OUT][0][at] * FINER;
            side[1][done + at] = synth->bus[SYNTH_BUS_OUT][1][at] * FINER;
            loud |= side[0][done + at] | side[1][done + at];
        }
    }
    return loud != 0;
}

int track_played(void *context, embed_i64 *const side[MIX_INPUTS], embed_u32 count, int sounds)
{
    MusicTrack *const track = (MusicTrack *)context;
    switch (track->kind)
    {
    case TRACK_INSTRUMENT:
        return instrument_played(track, side, count) || sounds;
    case TRACK_AUDIO:
        return audio_played(track, side, count) || sounds;
    case TRACK_REVERB:
    case TRACK_CHORUS:
        return effect_played(track, side, count);
    case TRACK_COMPRESSOR:
        // the key moves the gain in a silence of the sound too
        compressor_played(&track->compressor, side, side + MIX_KEY, count);
        return sounds;
    default:
        return sounds;
    }
}

embed_u64 track_end(const MusicTrack *track)
{
    return (track->kind == TRACK_AUDIO) ? (track->start + track->sample.count) : track->song.end;
}

static void released(void *cell)
{
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, g_game_owner);
    }
}

void track_ended(MusicTrack *track)
{
    released(track->sample.frames);
    released(track->synth);
    released(track->song.events);
    released(track->text);
    *track = (MusicTrack){0};
}
