// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// project.c: the read of a project (project.h). The text reads twice. The first read makes the channels, and the second
// one sets them. Thus a channel can go out to one that a later line makes
#include "project.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "music_rules.h"
#include "platform/platform.h"

// the words of the lines of a project. Those up to PROJECT_WORD_GROUP make something, and the next ones set a channel
#define PROJECT_WORD_HEAD 0u
#define PROJECT_WORD_SOUNDS 1u
#define PROJECT_WORD_INSTRUMENT 2u
#define PROJECT_WORD_AUDIO 3u
#define PROJECT_WORD_REVERB 4u
#define PROJECT_WORD_CHORUS 5u
#define PROJECT_WORD_LIVE 6u
#define PROJECT_WORD_COMPRESSOR 7u
#define PROJECT_WORD_GROUP 8u
#define PROJECT_WORD_LEVEL 9u
#define PROJECT_WORD_PAN 10u
#define PROJECT_WORD_MUTE 11u
#define PROJECT_WORD_SOLO 12u
#define PROJECT_WORD_PHASE 13u
#define PROJECT_WORD_OUT 14u
#define PROJECT_WORD_SEND 15u
#define PROJECT_WORD_KEY 16u
#define PROJECT_WORD_PRE 17u
#define PROJECT_WORD_NOTE 18u

// the least and the most level, in 1/100 dB, and the last second that a recording can start at
#define LEVEL_LEAST (-14400)
#define LEVEL_MOST 1200
#define START_MOST 86400.0
// The most ratio of a compressor, in 1/100. Then the least and the most time of its gain, in 1/100 ms, and the units of
// a second
#define RATIO_MOST 10000
#define TIME_LEAST 1
#define TIME_MOST 500000
#define TIME_SECOND 100000u

// a read of the text of a project. `sets` is 1 in the second read
typedef struct
{
    MusicProject *project;
    const char *path;
    int sets;
} ProjectRead;

// the cell of a persistent thing of `bytes` bytes, all zeros
static void *cell_made(embed_word bytes)
{
    void *const cell = g_platform_guard->persistent_buf_alloc(bytes, g_game_owner);
    if (cell != EMBED_NULL)
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = cell, .val = 0, .bytes = bytes);
    }
    return cell;
}

// The channel `channel` of the kind `kind`, which goes out to the master. The answer is its track, or EMBED_NULL
static MusicTrack *channel_made(MusicProject *project, embed_u32 channel, embed_u32 kind)
{
    MusicTrack *const track = (MusicTrack *)cell_made(EMBED_SIZEOF(MusicTrack));
    if (track == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    Mix *const mix = &project->mix;
    track->kind = kind;
    project->track[channel] = track;
    project->kind[channel] = kind;
    project->out[channel] = mix->feeds;
    mix->feed[mix->feeds] = (MixFeed){.from = channel, .to = MIX_MASTER};
    mix->feeds += 1u;
    mix->channel[channel].context = track;
    mix->channel[channel].work = (kind == TRACK_GROUP) ? EMBED_NULL : track_played;
    mix->channels = (channel < mix->channels) ? mix->channels : (channel + 1u);
    return track;
}

// the sound set at `path` into the place `place`, whose refusal goes into `project`
static embed_u32 set_made(MusicProject *project, embed_u32 place, const char *path)
{
    project->set[place] = (ToneSet *)cell_made(EMBED_SIZEOF(ToneSet));
    if (project->set[place] == EMBED_NULL)
    {
        return PROJECT_NO_CELL;
    }
    const embed_u32 read = tones_read(project->set[place], path, project->refused, &project->line);
    if (read == TONES_READ)
    {
        project->line = 0u;
        return PROJECT_READ;
    }
    return (read == TONES_NO_CELL) ? PROJECT_NO_CELL : PROJECT_SOUNDS;
}

// a number of a line that is a channel of the project, or a new one where `is_new` is 1
static int channel_read(const ProjectRead *read, StatementWord word, int is_new, embed_u32 *channel)
{
    embed_i32 number = 0;
    if (!music_number(word, 0, (embed_i32)MIX_CHANNELS - 1, 1, &number))
    {
        return 0;
    }
    // the number is at 0 or above
    *channel = (embed_u32)number;
    return is_new == (read->project->kind[number] == TRACK_NONE);
}

// the word `word` of the table `table` into `code`
static int word_read(StatementWord word, embed_u32 table, embed_u32 *code)
{
    unsigned int found = 0u;
    const int whole = statement_code(word, music_words(table), &found) == REDDO2D_READ;
    *code = found;
    return whole;
}

// the path of `word` from the folder of the project, into the place of a refusal
static int path_read(ProjectRead *read, StatementWord word)
{
    return music_path_joined(read->project->refused, read->path, word, (StatementWord){word.text, 0u});
}

// the line `sounds NUMBER FILE`
static embed_u32 sounds_read(ProjectRead *read, const StatementWord *words, embed_u32 count)
{
    embed_i32 place = 0;
    if ((count != 3u) || !music_number(words[1], 1, (embed_i32)PROJECT_SETS, 1, &place) ||
        (read->project->set[place - 1] != EMBED_NULL))
    {
        return PROJECT_LINE;
    }
    char path[MUSIC_PATH_BYTES];
    if (!music_path_joined(path, read->path, words[2], (StatementWord){words[2].text, 0u}))
    {
        return PROJECT_LINE;
    }
    // the place is 1 or above
    return set_made(read->project, (embed_u32)place - 1u, path);
}

// the line `instrument CHANNEL SONG SOUNDS [MIDI CHANNEL]`, whose channel is free
static embed_u32 instrument_read(ProjectRead *read, embed_u32 channel, const StatementWord *words, embed_u32 count)
{
    embed_i32 place = 0;
    embed_i32 from = 0;
    if (((count != 4u) && (count != 5u)) || !music_number(words[3], 1, (embed_i32)PROJECT_SETS, 1, &place) ||
        (read->project->set[place - 1] == EMBED_NULL) || ((count == 5u) && !music_number(words[4], 1, 16, 1, &from)) ||
        !path_read(read, words[2]))
    {
        return PROJECT_LINE;
    }
    MusicTrack *const track = channel_made(read->project, channel, TRACK_INSTRUMENT);
    return (track == EMBED_NULL) ? PROJECT_NO_CELL
                                 : track_instrument(track, read->project->refused, read->project->set[place - 1],
                                                    // the channels of MIDI count from 1 in the text
                                                    (count == 5u) ? ((embed_u32)from - 1u) : TRACK_EACH_CHANNEL);
}

// the line `live CHANNEL SOUNDS [MIDI CHANNEL]`, whose channel is free
static embed_u32 live_read(ProjectRead *read, embed_u32 channel, const StatementWord *words, embed_u32 count)
{
    embed_i32 place = 0;
    embed_i32 from = 0;
    if (((count != 3u) && (count != 4u)) || !music_number(words[2], 1, (embed_i32)PROJECT_SETS, 1, &place) ||
        (read->project->set[place - 1] == EMBED_NULL) || ((count == 4u) && !music_number(words[3], 1, 16, 1, &from)))
    {
        return PROJECT_LINE;
    }
    MusicTrack *const track = channel_made(read->project, channel, TRACK_INSTRUMENT);
    read->project->live += 1u;
    return (track == EMBED_NULL) ? PROJECT_NO_CELL
                                 : track_live(track, read->project->set[place - 1],
                                              // the channels of MIDI count from 1 in the text
                                              (count == 4u) ? ((embed_u32)from - 1u) : TRACK_EACH_CHANNEL);
}

// the line `audio CHANNEL FILE [SECONDS]`, whose channel is free
static embed_u32 audio_read(ProjectRead *read, embed_u32 channel, const StatementWord *words, embed_u32 count)
{
    double start = 0.0;
    if (((count != 3u) && (count != 4u)) ||
        ((count == 4u) &&
         ((statement_number(words[3], &start) != REDDO2D_READ) || !(start >= 0.0) || !(start <= START_MOST))) ||
        !path_read(read, words[2]))
    {
        return PROJECT_LINE;
    }
    MusicTrack *const track = channel_made(read->project, channel, TRACK_AUDIO);
    // the nearest frame of a time that the bounds above hold
    return (track == EMBED_NULL)
               ? PROJECT_NO_CELL
               : track_audio(track, read->project->refused, (embed_u64)((start * (double)SYNTH_RATE) + 0.5));
}

// the line `reverb CHANNEL TYPE` or `chorus CHANNEL TYPE`, whose channel is free
static embed_u32 effect_read(ProjectRead *read, embed_u32 channel, embed_u32 kind, const StatementWord *words,
                             embed_u32 count)
{
    embed_u32 macro = 0u;
    if ((count != 3u) || !word_read(words[2], (kind == TRACK_REVERB) ? MUSIC_WORDS_REVERB : MUSIC_WORDS_CHORUS, &macro))
    {
        return PROJECT_LINE;
    }
    MusicTrack *const track = channel_made(read->project, channel, kind);
    return (track == EMBED_NULL) ? PROJECT_NO_CELL : track_effect(track, kind, macro);
}

// a level in dB as the cents of the mixer
static int level_read(StatementWord word, embed_i32 *level)
{
    embed_i32 number = 0;
    const int whole = music_number(word, LEVEL_LEAST, LEVEL_MOST, 100, &number);
    // the bounds keep the product inside 64 bits and the cents inside 32
    *level = (embed_i32)((embed_i64)number * SYNTH_CENTIBEL_CENTS / 1000);
    return whole;
}

// The line `compressor CHANNEL THRESHOLD RATIO ATTACK RELEASE`, whose channel is free. The level is in dB and the times
// are in milliseconds
static embed_u32 compressor_read(ProjectRead *read, embed_u32 channel, const StatementWord *words, embed_u32 count)
{
    Compressor compressor = {0};
    embed_i32 ratio = 0;
    embed_i32 attack = 0;
    embed_i32 release = 0;
    if ((count != 6u) || !level_read(words[2], &compressor.threshold) ||
        !music_number(words[3], DYNAMICS_RATIO_ONE, RATIO_MOST, 100, &ratio) ||
        !music_number(words[4], TIME_LEAST, TIME_MOST, 100, &attack) ||
        !music_number(words[5], TIME_LEAST, TIME_MOST, 100, &release))
    {
        return PROJECT_LINE;
    }
    // the three numbers are above 0, and 5 seconds are far below 2^32 in the product
    compressor.ratio = (embed_u32)ratio;
    compressor.attack = (embed_u32)((embed_u64)attack * SYNTH_RATE / TIME_SECOND);
    compressor.release = (embed_u32)((embed_u64)release * SYNTH_RATE / TIME_SECOND);
    MusicTrack *const track = channel_made(read->project, channel, TRACK_COMPRESSOR);
    if (track == EMBED_NULL)
    {
        return PROJECT_NO_CELL;
    }
    track->compressor = compressor;
    return PROJECT_READ;
}

// a line that makes a sound set or a channel
static embed_u32 line_made(ProjectRead *read, embed_u32 code, const StatementWord *words, embed_u32 count)
{
    embed_u32 channel = 0u;
    if (code == PROJECT_WORD_SOUNDS)
    {
        return sounds_read(read, words, count);
    }
    if ((count < 2u) || !channel_read(read, words[1], 1, &channel))
    {
        return PROJECT_LINE;
    }
    switch (code)
    {
    case PROJECT_WORD_INSTRUMENT:
        return instrument_read(read, channel, words, count);
    case PROJECT_WORD_LIVE:
        return live_read(read, channel, words, count);
    case PROJECT_WORD_AUDIO:
        return audio_read(read, channel, words, count);
    case PROJECT_WORD_REVERB:
        return effect_read(read, channel, TRACK_REVERB, words, count);
    case PROJECT_WORD_CHORUS:
        return effect_read(read, channel, TRACK_CHORUS, words, count);
    case PROJECT_WORD_COMPRESSOR:
        return compressor_read(read, channel, words, count);
    default:
        if (count != 2u)
        {
            return PROJECT_LINE;
        }
        return (channel_made(read->project, channel, TRACK_GROUP) == EMBED_NULL) ? PROJECT_NO_CELL : PROJECT_READ;
    }
}

// The line `send CHANNEL CHANNEL dB [pre]`, or `key` with the same words, where `key` is 1. The key goes to a
// compressor
static int send_read(const ProjectRead *read, embed_u32 from, embed_u32 key, const StatementWord *words,
                     embed_u32 count)
{
    Mix *const mix = &read->project->mix;
    embed_u32 code = PROJECT_WORD_PRE;
    MixFeed feed = {.from = from, .before = (count == 5u) ? 1u : 0u, .key = key};
    const int whole = ((count == 4u) || (count == 5u)) && channel_read(read, words[2], 0, &feed.to) &&
                      level_read(words[3], &feed.level) &&
                      ((count == 4u) || word_read(words[4], MUSIC_WORDS_PROJECT, &code)) &&
                      (code == PROJECT_WORD_PRE) && (mix->feeds < MIX_FEEDS) &&
                      ((key == 0u) || (read->project->kind[feed.to] == TRACK_COMPRESSOR));
    if (whole)
    {
        mix->feed[mix->feeds] = feed;
        mix->feeds += 1u;
    }
    return whole;
}

// a line that sets a channel
static int line_set(const ProjectRead *read, embed_u32 code, const StatementWord *words, embed_u32 count)
{
    embed_u32 channel = 0u;
    if ((count < 2u) || !channel_read(read, words[1], 0, &channel))
    {
        return 0;
    }
    Mix *const mix = &read->project->mix;
    MixChannel *const at = &mix->channel[channel];
    switch (code)
    {
    case PROJECT_WORD_LEVEL:
        return (count == 3u) && level_read(words[2], &at->level);
    case PROJECT_WORD_PAN:
        // the pan of the text goes to 100
        return (count == 3u) && music_number(words[2], -MIX_PAN_RIGHT, MIX_PAN_RIGHT, MIX_PAN_RIGHT / 100, &at->pan);
    case PROJECT_WORD_MUTE:
        at->muted = 1u;
        return count == 2u;
    case PROJECT_WORD_SOLO:
        at->soloed = 1u;
        return count == 2u;
    case PROJECT_WORD_PHASE:
        at->turned = 1u;
        return count == 2u;
    case PROJECT_WORD_OUT:
        return (count == 3u) && (channel != MIX_MASTER) &&
               channel_read(read, words[2], 0, &mix->feed[read->project->out[channel]].to);
    case PROJECT_WORD_SEND:
        return send_read(read, channel, 0u, words, count);
    case PROJECT_WORD_KEY:
        return send_read(read, channel, 1u, words, count);
    default:
        return 0;
    }
}

// a line of the project, in the read that it belongs to
static embed_u32 line_read(void *context, const StatementWord *words, embed_u32 count)
{
    ProjectRead *const read = (ProjectRead *)context;
    embed_u32 code = 0u;
    if (!word_read(words[0], MUSIC_WORDS_PROJECT, &code) || (code == PROJECT_WORD_HEAD))
    {
        return PROJECT_LINE;
    }
    const int sets = code > PROJECT_WORD_GROUP;
    if (sets != read->sets)
    {
        return PROJECT_READ;
    }
    return sets ? (line_set(read, code, words, count) ? PROJECT_READ : PROJECT_LINE)
                : line_made(read, code, words, count);
}

// `project` with its master alone
static void project_begun(MusicProject *project)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = project, .val = 0, .bytes = EMBED_SIZEOF(*project));
    project->kind[MIX_MASTER] = TRACK_GROUP;
    project->mix.channels = 1u;
    project->mix.workers = platform_processors();
}

// the mix of `project`, ready to play
static embed_u32 project_ready(MusicProject *project)
{
    const embed_u32 ready = mix_ready(&project->mix);
    if (ready == MIX_READY)
    {
        return PROJECT_READ;
    }
    // each feed of the text names a channel that is there
    return (ready == MIX_CIRCLE) ? PROJECT_CIRCLE : PROJECT_NO_CELL;
}

static void path_put(MusicProject *project, const char *path)
{
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = project->refused, .src = path, .cap = MUSIC_PATH_BYTES);
}

embed_u32 project_read(MusicProject *project, const char *path)
{
    project_begun(project);
    // the file of a refusal is the project, up to the read of a file that a line names
    path_put(project, path);
    ProjectRead read = {.project = project, .path = path};
    embed_u32 answer = PROJECT_READ;
    for (read.sets = 0; (answer == PROJECT_READ) && (read.sets < 2); read.sets += 1)
    {
        MusicText text = {.path = path,
                          .table = MUSIC_WORDS_PROJECT,
                          .head = PROJECT_WORD_HEAD,
                          .note = PROJECT_WORD_NOTE,
                          .each = line_read,
                          .context = &read};
        answer = music_text_read(&text);
        if ((answer == PROJECT_LINE) || (answer == PROJECT_READ))
        {
            path_put(project, path);
            project->line = (answer == PROJECT_LINE) ? text.line : 0u;
        }
    }
    return (answer == PROJECT_READ) ? project_ready(project) : answer;
}

embed_u32 project_plain(MusicProject *project, const char *song, const char *sounds)
{
    project_begun(project);
    MusicTrack *const track = channel_made(project, 1u, TRACK_INSTRUMENT);
    if (track == EMBED_NULL)
    {
        return PROJECT_NO_CELL;
    }
    const embed_u32 made = set_made(project, 0u, sounds);
    if (made != PROJECT_READ)
    {
        return made;
    }
    path_put(project, song);
    const embed_u32 answer = track_instrument(track, song, project->set[0], TRACK_EACH_CHANNEL);
    return (answer == PROJECT_READ) ? project_ready(project) : answer;
}

embed_u32 project_played(MusicProject *project, embed_i32 *out, embed_u32 count)
{
    return (mix_played(&project->mix, out, count) == MIX_READY) ? PROJECT_READ : PROJECT_NO_CELL;
}

embed_u32 project_live(MusicProject *project, const char *sounds)
{
    project_begun(project);
    MusicTrack *const track = channel_made(project, 1u, TRACK_INSTRUMENT);
    if (track == EMBED_NULL)
    {
        return PROJECT_NO_CELL;
    }
    embed_u32 answer = set_made(project, 0u, sounds);
    answer = (answer == PROJECT_READ) ? track_live(track, project->set[0], TRACK_EACH_CHANNEL) : answer;
    project->live = 1u;
    return (answer == PROJECT_READ) ? project_ready(project) : answer;
}

void project_message(MusicProject *project, const MidiMessage *message)
{
    for (embed_u32 at = 1u; at < project->mix.channels; at += 1u)
    {
        MusicTrack *const track = project->track[at];
        if ((track != EMBED_NULL) && (track->live != 0u))
        {
            MidiMessage own = *message;
            if ((at == project->keyed) && (track->channel != TRACK_EACH_CHANNEL) && (own.status < MIDI_EXCLUSIVE))
            {
                // a channel of MIDI is below 16
                own.status = (embed_u8)((own.status & 0xf0u) | track->channel);
            }
            track_message(track, &own);
        }
    }
}

void project_arrived(MusicProject *project)
{
    for (embed_u32 at = 0u; at < PROJECT_SETS; at += 1u)
    {
        if (project->set[at] != EMBED_NULL)
        {
            tones_arrived(project->set[at]);
        }
    }
}

embed_u32 project_located(MusicProject *project, embed_u64 frame)
{
    for (embed_u32 at = 1u; at < project->mix.channels; at += 1u)
    {
        if (project->track[at] != EMBED_NULL)
        {
            track_located(project->track[at], frame);
        }
    }
    return project_ready(project);
}

void project_rested(MusicProject *project, embed_u32 rests)
{
    for (embed_u32 at = 1u; at < project->mix.channels; at += 1u)
    {
        if (project->track[at] != EMBED_NULL)
        {
            project->track[at]->rests = rests;
        }
    }
}

void project_cycled(MusicProject *project, const MusicCycle *cycle)
{
    for (embed_u32 at = 1u; at < project->mix.channels; at += 1u)
    {
        if (project->track[at] != EMBED_NULL)
        {
            project->track[at]->cycle = *cycle;
        }
    }
}

void project_keyed(MusicProject *project, embed_u32 channel)
{
    project->live = 0u;
    project->keyed = channel;
    for (embed_u32 at = 1u; at < project->mix.channels; at += 1u)
    {
        if (project->kind[at] == TRACK_INSTRUMENT)
        {
            // an instrument with no song is a live one of the project
            const int keyed = (at == channel) || (project->track[at]->text == EMBED_NULL);
            track_keyed(project->track[at], keyed ? 1u : 0u);
            project->live += keyed ? 1u : 0u;
        }
    }
}

embed_u32 project_started(MusicProject *project)
{
    embed_i32 *const away = (embed_i32 *)g_platform_guard->temporary_buf_alloc(
        MIX_BLOCK * MIX_SIDES * EMBED_SIZEOF(embed_i32), g_game_owner);
    if (away == EMBED_NULL)
    {
        return PROJECT_NO_CELL;
    }
    embed_u32 answer = PROJECT_READ;
    for (embed_u32 late = 0u; (answer == PROJECT_READ) && (late < project->mix.late);)
    {
        const embed_u32 left = project->mix.late - late;
        const embed_u32 run = (left < MIX_BLOCK) ? left : MIX_BLOCK;
        answer = project_played(project, away, run);
        late += run;
    }
    g_platform_guard->buf_release(away, g_game_owner);
    return answer;
}

embed_u64 project_end(const MusicProject *project)
{
    embed_u64 end = 0ULL;
    for (embed_u32 at = 1u; at < project->mix.channels; at += 1u)
    {
        const embed_u64 own = (project->track[at] != EMBED_NULL) ? track_end(project->track[at]) : 0ULL;
        end = (own > end) ? own : end;
    }
    return end;
}

void project_ended(MusicProject *project)
{
    mix_ended(&project->mix);
    for (embed_u32 at = 0u; at < MIX_CHANNELS; at += 1u)
    {
        if (project->track[at] != EMBED_NULL)
        {
            track_ended(project->track[at]);
            g_platform_guard->buf_release(project->track[at], g_game_owner);
            project->track[at] = EMBED_NULL;
        }
    }
    for (embed_u32 at = 0u; at < PROJECT_SETS; at += 1u)
    {
        if (project->set[at] != EMBED_NULL)
        {
            tones_ended(project->set[at]);
            g_platform_guard->buf_release(project->set[at], g_game_owner);
            project->set[at] = EMBED_NULL;
        }
    }
}
