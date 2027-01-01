// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_command.c: the commands of the window (studio.h), one table with a row for each. A command that names no
// channel acts on the channel chosen. `music-pointer` and `music-input` are for the door. They drive the pointer by the
// words of pointer_words.h, and they take the lines of a macro (input_lines.h)
#include "studio.h"

#include "../../includes/reddo/music/music_files.h"
#include "../../includes/reddo/music/render.h"
#include "../../includes/reddo/window/driven.h"
#include "base/job_ring/job_workers.h"
#include "base/system_calls/system_calls.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "program/command_line/saved_setting.h"
#include "program/machine/reach.h"
#include "window/pointer_words.h"
#include "window/side_menu.h"
#include "window/window_hands.h"

// what the commands of one function do
#define PLAY_TURNS_OVER 0u
#define PLAY_STARTS 1u
#define PLAY_STOPS 2u
#define PLAY_PAUSES 3u
#define GO_START 0u
#define GO_END 1u
#define GO_BACK 2u
#define GO_ON 3u
#define ZOOM_IN 0u
#define ZOOM_OUT 1u
#define ZOOM_FULL 2u
#define ZOOM_TALL 3u
#define ZOOM_LOW 4u
#define SHOW_MIXER 0u
#define SHOW_TRANSPORT 1u
#define SHOW_PIANO 2u
#define SHOW_FOLLOW 3u
#define SHOW_STEPS 4u
// what a command of a step setting does, and the count of these ways
#define STEP_TO 0u
#define STEP_DOWN 1u
#define STEP_UP 2u
#define STEP_WAYS 3u
// the last step of a song, and the part of a key in the number of a step at the door
#define STEP_LAST 99999
#define STEP_KEY 100000u

// the two switches of the metronome
#define CLICK_SONG 0u
#define CLICK_COUNT 1u
// the steps of a fader and of the heights of the tracks
#define LEVEL_STEP 100
#define TALL_STEP 8
#define TALL_LEAST 20
#define TALL_MOST 240
#define LEVEL_LEAST (-14400)
// the most frames in a pixel, which show an hour in the width of a window
#define ZOOM_MOST (1ULL << 18u)

// the places of the ring of the picker, as a shift
#define PICK_JOBS_SHIFT 2u

static Studio s_studio;

Studio *studio(void)
{
    return &s_studio;
}

static int name_is(const char *name, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = other, .cap = LABEL_MAX_LEN) != 0;
}

// a command that runs: its words, and what its row has for it
typedef struct
{
    const char *const *words;
    unsigned int count;
    unsigned int what;
    int asking;
} CommandRun;

static int refused(const char *id, const char *text)
{
    studio_said(id, text, 1);
    return 0;
}

const char *studio_refusal(embed_u32 answer)
{
    static const char *const s_refusals[RENDER_ANSWERS] = {
        "",
        "music.render.unread",
        "music.render.line",
        "music.render.no-cell",
        "music.render.song",
        "music.render.sounds",
        "music.render.recording",
        "music.render.rate",
        "music.render.circle",
        "music.render.unwritten",
        "music.render.no-output",
        "music.render.output-lost",
        "music.render.no-midi",
        "music.render.no-port",
    };
    return s_refusals[answer];
}

// the answer `answer` of the session, with its refusal on the status bar
int studio_answered(embed_u32 answer)
{
    if (answer == PROJECT_READ)
    {
        return 1;
    }
    const MusicProject *const project = &s_studio.session.project;
    char text[PATH_MAX_LEN + LABEL_MAX_LEN];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, (answer < RENDER_UNWRITTEN) ? project->refused : "");
    if (project->line != 0u)
    {
        mmgr_line_ch(&line, ':');
        mmgr_line_decimal(&line, project->line, 1u);
    }
    (void)mmgr_line_finish(&line);
    return refused(studio_refusal(answer), text);
}

// the number of the word `at` times `scale`, from `low` to `high`
static int number_read(const CommandRun *run, unsigned int at, int low, int high, int scale, int *out)
{
    const char *const word = run->words[at];
    embed_i32 value = 0;
    // a word of a command is far below 2^32 bytes
    const StatementWord text = {
        word, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = word, .cap = LABEL_MAX_LEN)};
    if (!music_number(text, low, high, scale, &value))
    {
        return refused("music.say.number", word);
    }
    *out = value;
    return 1;
}

int studio_whole_read(const char *word, embed_u64 most, embed_u64 *out)
{
    const StatementWord text = {
        word, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = word, .cap = LABEL_MAX_LEN)};
    double number = 0.0;
    // a double has each whole number up to 2^53, and `most` is below that
    if ((statement_number(text, &number) != REDDO2D_READ) || !(number >= 0.0) || (number > (double)most))
    {
        return 0;
    }
    *out = (embed_u64)number;
    return (double)*out == number;
}

// the last frame that a command takes, a day
#define FRAME_MOST (86400ULL * SYNTH_RATE)

// the frame of the song that the first word names
static int frame_read(const CommandRun *run, embed_u64 *out)
{
    return studio_whole_read(run->words[0], FRAME_MOST, out) || refused("music.say.number", run->words[0]);
}

// A switch after the command: what the word `at` says, on or off, or the other one of `now` where there is no such
// word. The answer is 0 for another word
static int switch_read(const CommandRun *run, unsigned int at, int now, int *out)
{
    *out = (at < run->count) ? studio_switch_word(run->words[at]) : !now;
    return (*out >= 0) || refused("music.say.switch", run->words[at]);
}

// the `count` numbers at `numbers` as the answer of a command at the door
static int numbers_told(const embed_u64 *numbers, unsigned int count)
{
    VerbaLinea line = mmgr_line_over(s_studio.state, EMBED_SIZEOF(s_studio.state));
    for (unsigned int each = 0u; each < count; each += 1u)
    {
        if (each != 0u)
        {
            mmgr_line_ch(&line, ' ');
        }
        mmgr_line_decimal(&line, numbers[each], 1u);
    }
    (void)mmgr_line_finish(&line);
    return REACH_HOLD;
}

// the channel that the word `at` names, or the channel chosen where there is no such word
static int channel_read(const CommandRun *run, unsigned int at, embed_u32 *out)
{
    int channel = (int)s_studio.channel;
    if ((at < run->count) && !number_read(run, at, 0, (int)MIX_CHANNELS - 1, 1, &channel))
    {
        return 0;
    }
    // the number is at 0 or above
    *out = (embed_u32)channel;
    return ((*out == MIX_MASTER) || (studio_track_of(&s_studio, *out) != STUDIO_NONE)) ||
           refused("music.say.channel", EMBED_NULL);
}

// ---- the project ----

static void studio_emptied(void)
{
    // the instrument is still there, and it gets the end of each note
    studio_keys_up(&s_studio, 1);
    studio_tracks_ended(&s_studio);
    studio_steps_ended(&s_studio);
    studio_history_ended(&s_studio);
    s_studio.steps.bar = 0u;
    s_studio.steps.fits = 1;
    s_studio.path[0] = '\0';
    s_studio.channel = MIX_MASTER;
    s_studio.from = 0ULL;
    s_studio.down = 0;
    s_studio.strips = 0u;
    s_studio.end = 0ULL;
    s_studio.locator[STUDIO_LEFT] = 0ULL;
    s_studio.locator[STUDIO_RIGHT] = 0ULL;
    s_studio.session.cycle = (MusicCycle){0};
}

int studio_opened(const char *path)
{
    char own[PATH_MAX_LEN];
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = own, .src = path, .cap = PATH_MAX_LEN);
    studio_emptied();
    if (!studio_answered(session_read(&s_studio.session, own)))
    {
        return 0;
    }
    if (!studio_tracks_read(&s_studio))
    {
        session_ended(&s_studio.session);
        studio_emptied();
        return studio_answered(PROJECT_NO_CELL);
    }
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_studio.path, .src = own, .cap = PATH_MAX_LEN);
    s_studio.channel = (s_studio.tracks != 0u) ? s_studio.track[0].channel : MIX_MASTER;
    s_studio.fits = 1;
    studio_keys_given(&s_studio);
    studio_session_noted(&s_studio, 0);
    studio_said("music.say.opened", own, 0);
    return 1;
}

// The picker of the system, which waits for a person. It runs on a worker, and the window goes on meanwhile. `state` is
// PICK_WAITS, then the answer of the picker, and the window takes that before a frame
#define PICK_NONE 0u
#define PICK_WAITS 1u
#define PICK_CHOSEN 2u
#define PICK_LEFT 3u
typedef struct
{
    char path[PATH_MAX_LEN];
    embed_atomic_u32 state;
} StudioPick;
static StudioPick s_pick;

static void pick_ran(void *context)
{
    StudioPick *const pick = (StudioPick *)context;
    const int chosen = EMBED_CALL(path_capacity_internal.file_pick, PathCapacityCtx, .path_out = pick->path,
                                  .capacity_bytes = EMBED_SIZEOF(pick->path), .type = PICK_FILE);
    (void)EMBED_ATOMIC_EXCHANGE_32(&pick->state, chosen ? PICK_CHOSEN : PICK_LEFT);
    studio_woken();
}

// a job of the ring is the pick itself
static int job_ran(void *job)
{
    pick_ran(job);
    return 1;
}

static EmbedTicketRingSlot s_pick_jobs[1u << PICK_JOBS_SHIFT];
static JobWorkers s_pick_workers = JOB_WORKERS_INIT(job_ran, s_pick_jobs, PICK_JOBS_SHIFT);

void studio_picked(void)
{
    const embed_u32 state = EMBED_ATOMIC_LOAD(&s_pick.state);
    if ((state == PICK_CHOSEN) || (state == PICK_LEFT))
    {
        (void)EMBED_ATOMIC_EXCHANGE_32(&s_pick.state, PICK_NONE);
        (void)((state == PICK_CHOSEN) && studio_opened(s_pick.path));
    }
}

int studio_leaves(void)
{
    // the notes of a take go into the song first
    (void)(s_studio.recording && studio_recorded(&s_studio));
    if (!studio_unsaved(&s_studio) || s_studio.warned)
    {
        return 1;
    }
    s_studio.warned = 1;
    return refused("music.say.unsaved", EMBED_NULL);
}

static int opened(const CommandRun *run)
{
    if (!studio_leaves())
    {
        return 0;
    }
    if (run->count != 0u)
    {
        return studio_opened(run->words[0]);
    }
    if (!run->asking)
    {
        return refused("music.say.words", "open");
    }
    if (EMBED_ATOMIC_LOAD(&s_pick.state) != PICK_NONE)
    {
        return 1;
    }
    if (job_workers_started(&s_pick_workers, 1u) == 0u)
    {
        return studio_answered(PROJECT_NO_CELL);
    }
    (void)EMBED_ATOMIC_EXCHANGE_32(&s_pick.state, PICK_WAITS);
    (void)job_workers_push(&s_pick_workers, &s_pick);
    return 1;
}

static int closed(const CommandRun *run)
{
    (void)run;
    if (!studio_leaves())
    {
        return 0;
    }
    session_ended(&s_studio.session);
    studio_emptied();
    return 1;
}

static int left(const CommandRun *run)
{
    (void)run;
    if (!studio_leaves())
    {
        return 0;
    }
    studio_window_closed();
    return 1;
}

// ---- the transport ----

static int played(const CommandRun *run)
{
    MusicSession *const session = &s_studio.session;
    if (session->read == 0u)
    {
        return refused("music.say.no-project", EMBED_NULL);
    }
    const embed_u32 rolls = (run->what == PLAY_STARTS) ? 1u : (run->what == PLAY_STOPS) ? 0u : (1u - session->rolls);
    if ((rolls != 0u) && (session->rolls == 0u) && (session_place(session) >= s_studio.end))
    {
        (void)session_located(session, 0ULL);
    }
    const embed_u32 answer = session_rolled(session, rolls);
    studio_keys_given(&s_studio);
    return studio_answered(answer);
}

static int recorded(const CommandRun *run)
{
    (void)run;
    return studio_recorded(&s_studio);
}

static int remembered(const CommandRun *run)
{
    (void)run;
    return studio_remembered(&s_studio);
}

// the metronome in the song, or its bars before a record, on or off and saved
static int clicked(const CommandRun *run)
{
    int on = 0;
    if (!switch_read(run, 0u, (run->what == CLICK_SONG) ? (s_studio.session.clicks != 0u) : s_studio.counts, &on))
    {
        return 0;
    }
    if (run->what == CLICK_SONG)
    {
        session_clicked(&s_studio.session, on ? 1u : 0u);
    }
    else
    {
        s_studio.counts = on;
    }
    EMBED_CALL(saved_setting.save, SavedSettingCfg,
               .key = (run->what == CLICK_SONG) ? STUDIO_CLICKS_KEY : STUDIO_COUNTS_KEY,
               .value = on ? "true" : EMBED_NULL);
    return 1;
}

static int gone(const CommandRun *run)
{
    MusicSession *const session = &s_studio.session;
    const embed_u64 now = studio_quarters(&s_studio, session_place(session));
    // the same place of the bar before and of the next one, or the end of a shorter one
    const embed_u64 bar = studio_place(&s_studio, now).bar;
    const embed_u64 into = now - studio_bar(&s_studio, bar);
    embed_u64 place = 0ULL;
    if (run->what == GO_END)
    {
        place = s_studio.end;
    }
    else if (run->what == GO_BACK)
    {
        const embed_u64 back = (bar != 0ULL) ? (studio_bar(&s_studio, bar - 1ULL) + into) : 0ULL;
        place = studio_frame(&s_studio, (back < (now - into)) ? back : (now - into));
    }
    else if (run->what == GO_ON)
    {
        const embed_u64 on = studio_bar(&s_studio, bar + 1ULL) + into;
        const embed_u64 last = studio_bar(&s_studio, bar + 2ULL);
        place = studio_frame(&s_studio, (on < last) ? on : last);
    }
    s_studio.from = (run->what == GO_START) ? 0ULL : s_studio.from;
    return studio_answered(session_located(session, place));
}

// the place in seconds
static int located(const CommandRun *run)
{
    int hundredths = 0;
    // a day in 1/100 s is inside 32 bits
    return number_read(run, 0u, 0, 8640000, 100, &hundredths) &&
           studio_answered(session_located(&s_studio.session, (embed_u64)hundredths * SYNTH_RATE / 100ULL));
}

static int frame_located(const CommandRun *run)
{
    embed_u64 place = 0ULL;
    return frame_read(run, &place) && studio_answered(session_located(&s_studio.session, place));
}

// ---- the time of a scene ----

// The frames in a second of a scene that names none, as on the timeline of a skeleton. Then the most of them, and the
// beats of one answer
#define SCENE_RATE 30
#define SCENE_RATE_MOST 1000
#define BEATS_MOST 16
// the last bar that a command takes, about 5 hours at 120 quarter notes a minute
#define BARS_MOST 9999

// the frames in a second that the word `at` names, or SCENE_RATE
static int rate_read(const CommandRun *run, unsigned int at, int *out)
{
    *out = SCENE_RATE;
    return (at >= run->count) || number_read(run, at, 1, SCENE_RATE_MOST, 1, out);
}

// the frame of a scene with `rate` frames in a second that is the nearest to the frame `frame` of the song
static embed_u64 scene_frame(embed_u64 frame, int rate)
{
    return ((frame * (embed_u64)rate) + (SYNTH_RATE / 2ULL)) / SYNTH_RATE;
}

// the frame of the song for the beat `beat` of the whole song, from 0 on
static embed_u64 beat_frame(embed_u64 beat)
{
    const MusicTime *const time = &s_studio.session.time;
    return studio_frame(&s_studio, meter_beat(time->meter, time->meters, beat));
}

// The time of the song for a scene, as numbers. They are whether the song goes on, the bar, the beat and its parts, of
// which a quarter note has TEMPO_QUARTER. Then come the microseconds of a beat, and the frame of the scene
static int timed(const CommandRun *run)
{
    const MusicSession *const session = &s_studio.session;
    int rate = 0;
    if (!rate_read(run, 0u, &rate))
    {
        return 0;
    }
    const embed_u64 place = session_place(session);
    const embed_u64 quarters = studio_quarters(&s_studio, place);
    const MusicPlace at = studio_place(&s_studio, quarters);
    const embed_u64 micros = tempo_at(session->time.tempo, session->time.tempos, place)->micros;
    const embed_u64 numbers[] = {session->rolls,
                                 at.bar + 1ULL,
                                 at.beat + 1ULL,
                                 at.part,
                                 micros * studio_meter(&s_studio, quarters)->parts / TEMPO_QUARTER,
                                 scene_frame(place, rate)};
    return numbers_told(numbers, EMBED_SIZEOF(numbers) / EMBED_SIZEOF(numbers[0]));
}

// the frames of a scene for the beats from a bar on
static int beats_told(const CommandRun *run)
{
    embed_u64 numbers[BEATS_MOST];
    int bar = 0;
    int count = 0;
    int rate = 0;
    if (!number_read(run, 0u, 1, BARS_MOST, 1, &bar) || !number_read(run, 1u, 1, BEATS_MOST, 1, &count) ||
        !rate_read(run, 2u, &rate))
    {
        return 0;
    }
    // the count and the bar are at 1 or above
    const unsigned int beats = (unsigned int)count;
    const embed_u64 first = studio_place(&s_studio, studio_bar(&s_studio, (embed_u64)bar - 1ULL)).all;
    for (unsigned int at = 0u; at < beats; at += 1u)
    {
        numbers[at] = scene_frame(beat_frame(first + at), rate);
    }
    return numbers_told(numbers, beats);
}

// the frame of the beat that the words name, a bar and then a beat of it or its first one
static int beat_read(const CommandRun *run, embed_u64 *out)
{
    int bar = 0;
    int beat = 1;
    if (!number_read(run, 0u, 1, BARS_MOST, 1, &bar))
    {
        return 0;
    }
    // the bar is at 1 or above, and a bar has 255 beats at most
    const embed_u64 quarters = studio_bar(&s_studio, (embed_u64)bar - 1ULL);
    if ((run->count > 1u) && !number_read(run, 1u, 1, (int)studio_meter(&s_studio, quarters)->beats, 1, &beat))
    {
        return 0;
    }
    *out = beat_frame(studio_place(&s_studio, quarters).all + ((embed_u64)beat - 1ULL));
    return 1;
}

// the time signature of a bar, or of the place of the song, as its beats and the note of one
static int meter_told(const CommandRun *run)
{
    int bar = 0;
    if ((run->count != 0u) && !number_read(run, 0u, 1, BARS_MOST, 1, &bar))
    {
        return 0;
    }
    const embed_u64 quarters = (bar != 0) ? studio_bar(&s_studio, (embed_u64)bar - 1ULL)
                                          : studio_quarters(&s_studio, session_place(&s_studio.session));
    const MusicMeter *const meter = studio_meter(&s_studio, quarters);
    const embed_u64 numbers[] = {meter->beats, (4u * TEMPO_QUARTER) / meter->parts};
    return numbers_told(numbers, EMBED_SIZEOF(numbers) / EMBED_SIZEOF(numbers[0]));
}

// the tempos that the commands take, in 1/1000 of a quarter note in a minute, and the microseconds of a minute in the
// same unit. The slowest one fits the 24 bits that a MIDI file has for it
#define TEMPO_SCALE 1000
#define TEMPO_LEAST (4 * TEMPO_SCALE)
#define TEMPO_MOST (1000 * TEMPO_SCALE)
#define TEMPO_MINUTE 60000000000ULL
#define METER_BEATS_MOST 99
#define METER_NOTE_MOST 64

// the tempo of the second word from the bar of the first word on
static int tempo_set(const CommandRun *run)
{
    int bar = 0;
    int tempo = 0;
    if (!number_read(run, 0u, 1, BARS_MOST, 1, &bar) ||
        !number_read(run, 1u, TEMPO_LEAST, TEMPO_MOST, TEMPO_SCALE, &tempo))
    {
        return 0;
    }
    // the tempo is above 0, and the microseconds of a quarter note are below 2^24
    const embed_u64 whole = (embed_u64)tempo;
    const MidiEvent mark = {.status = MIDI_TEMPO, .at = (embed_u32)((TEMPO_MINUTE + (whole / 2ULL)) / whole)};
    return studio_mark_put(&s_studio, (embed_u64)bar - 1ULL, &mark);
}

// the time signature of the second and the third word from the bar of the first word on
static int meter_set(const CommandRun *run)
{
    int bar = 0;
    int beats = 0;
    int note = 0;
    if (!number_read(run, 0u, 1, BARS_MOST, 1, &bar) || !number_read(run, 1u, 1, METER_BEATS_MOST, 1, &beats) ||
        !number_read(run, 2u, 1, METER_NOTE_MOST, 1, &note))
    {
        return 0;
    }
    embed_u32 power = 0u;
    while ((1 << power) < note)
    {
        power += 1u;
    }
    if ((1 << power) != note)
    {
        return refused("music.say.number", run->words[2]);
    }
    const MidiEvent mark = {.status = MIDI_METER, .first = (embed_u8)beats, .second = (embed_u8)power};
    return studio_mark_put(&s_studio, (embed_u64)bar - 1ULL, &mark);
}

static int beat_located(const CommandRun *run)
{
    embed_u64 place = 0ULL;
    return beat_read(run, &place) && studio_answered(session_located(&s_studio.session, place));
}

// ---- the locators ----

// a locator at the beat that the words name, or at the place of the song
static int locator_set(const CommandRun *run)
{
    embed_u64 place = session_place(&s_studio.session);
    if ((run->count != 0u) && !beat_read(run, &place))
    {
        return 0;
    }
    s_studio.locator[run->what] = place;
    return studio_cycled(&s_studio);
}

static int cycled(const CommandRun *run)
{
    return switch_read(run, 0u, s_studio.cycles, &s_studio.cycles) && studio_cycled(&s_studio);
}

static int locator_framed(const CommandRun *run)
{
    return frame_read(run, &s_studio.locator[run->what]) && studio_cycled(&s_studio);
}

static int locator_gone(const CommandRun *run)
{
    return studio_answered(session_located(&s_studio.session, s_studio.locator[run->what]));
}

// A record that goes in or out at its locator, on or off. STUDIO_LOCATORS is both of them, as REAPER has it
static int punched(const CommandRun *run)
{
    const int both = run->what == STUDIO_LOCATORS;
    int on = both ? (s_studio.punches[STUDIO_LEFT] && s_studio.punches[STUDIO_RIGHT]) : s_studio.punches[run->what];
    if (!switch_read(run, 0u, on, &on))
    {
        return 0;
    }
    for (unsigned int at = 0u; at < STUDIO_LOCATORS; at += 1u)
    {
        s_studio.punches[at] = (both || (at == run->what)) ? on : s_studio.punches[at];
    }
    return 1;
}

// ---- the mixer ----

static int chosen(const CommandRun *run)
{
    embed_u32 channel = 0u;
    if (!channel_read(run, 0u, &channel))
    {
        return 0;
    }
    s_studio.channel = channel;
    studio_keys_given(&s_studio);
    return 1;
}

// the track before or after the track chosen
static int stepped(const CommandRun *run)
{
    const unsigned int track = studio_track_of(&s_studio, s_studio.channel);
    if (s_studio.tracks == 0u)
    {
        return 0;
    }
    const unsigned int last = s_studio.tracks - 1u;
    const unsigned int before = ((track == STUDIO_NONE) || (track == 0u)) ? 0u : (track - 1u);
    const unsigned int after = (track == STUDIO_NONE) ? 0u : ((track < last) ? (track + 1u) : last);
    s_studio.channel = s_studio.track[(run->what != 0u) ? after : before].channel;
    studio_keys_given(&s_studio);
    return 1;
}

// the mute or the solo of a channel turned over
static int switched(const CommandRun *run)
{
    embed_u32 channel = 0u;
    if (!channel_read(run, 0u, &channel))
    {
        return 0;
    }
    const MixChannel *const own = &s_studio.session.channel[channel];
    int on = 0;
    if (!switch_read(run, 1u, ((run->what == PLAY_TURN_MUTE) ? own->muted : own->soloed) != 0u, &on))
    {
        return 0;
    }
    session_turned(&s_studio.session, run->what, channel, on);
    return 1;
}

static int leveled(const CommandRun *run)
{
    embed_u32 channel = 0u;
    int hundredths = 0;
    if (!channel_read(run, 1u, &channel) || !number_read(run, 0u, LEVEL_LEAST, 1200, 100, &hundredths))
    {
        return 0;
    }
    session_turned(&s_studio.session, PLAY_TURN_LEVEL, channel, studio_level(hundredths));
    return 1;
}

// the level of the channel chosen a step up or down
static int nudged(const CommandRun *run)
{
    const int now = studio_level_read(s_studio.session.channel[s_studio.channel].level);
    const int next = now + ((run->what != 0u) ? LEVEL_STEP : -LEVEL_STEP);
    const int most = s_studio.layout.most;
    session_turned(&s_studio.session, PLAY_TURN_LEVEL, s_studio.channel,
                   studio_level((next > most) ? most : ((next < LEVEL_LEAST) ? LEVEL_LEAST : next)));
    return 1;
}

static int panned(const CommandRun *run)
{
    embed_u32 channel = 0u;
    int pan = 0;
    if (!channel_read(run, 1u, &channel) ||
        !number_read(run, 0u, -MIX_PAN_RIGHT, MIX_PAN_RIGHT, MIX_PAN_RIGHT / 100, &pan))
    {
        return 0;
    }
    session_turned(&s_studio.session, PLAY_TURN_PAN, channel, pan);
    return 1;
}

// ---- the view ----

void studio_zoomed(Studio *at, embed_u64 zoom, int x)
{
    const embed_u64 next = (zoom < 1ULL) ? 1ULL : ((zoom > ZOOM_MOST) ? ZOOM_MOST : zoom);
    // the pixel is inside the events, and thus at 0 or above
    const embed_u64 held = at->from + ((embed_u64)x * at->zoom);
    const embed_u64 before = (embed_u64)x * next;
    at->from = (held > before) ? (held - before) : 0ULL;
    at->zoom = next;
}

static int zoomed(const CommandRun *run)
{
    Studio *const at = &s_studio;
    const embed_u64 place = session_place(&at->session);
    const int wide = at->places.events.width;
    // the zoom goes around the line of the song where it shows, and else around the middle
    const embed_u64 away = (place > at->from) ? ((place - at->from) / at->zoom) : 0ULL;
    const int around = ((place >= at->from) && (away < (embed_u64)wide)) ? (int)away : (wide / 2);
    const int tall = at->tall + ((run->what == ZOOM_TALL) ? TALL_STEP : -TALL_STEP);
    switch (run->what)
    {
    case ZOOM_IN:
        studio_zoomed(at, (at->zoom * 2ULL) / 3ULL, around);
        break;
    case ZOOM_OUT:
        studio_zoomed(at, ((at->zoom * 3ULL) + 1ULL) / 2ULL, around);
        break;
    case ZOOM_FULL:
        studio_fitted(at);
        break;
    default:
        at->tall = (tall < TALL_LEAST) ? TALL_LEAST : ((tall > TALL_MOST) ? TALL_MOST : tall);
        break;
    }
    return 1;
}

void studio_keys_given(Studio *at)
{
    // a song that goes on keeps its keys, as their end would leave a gap in the sound
    const int stays = (at->session.rolls != 0u) && (at->session.keyed == at->channel);
    const int wants = at->piano.shown || at->steps.shown || at->recording || stays;
    const embed_u32 wanted = wants ? at->channel : MIX_MASTER;
    if (wanted != at->session.keyed)
    {
        // the keys go up on the instrument before
        studio_keys_up(at, 1);
        (void)studio_answered(session_keyed(&at->session, wanted));
    }
    studio_piano_owed();
}

static int shown(const CommandRun *run)
{
    int *const parts[] = {&s_studio.mixer_shown, &s_studio.transport_shown, &s_studio.piano.shown, &s_studio.follows,
                          &s_studio.steps.shown};
    if (!switch_read(run, 0u, *parts[run->what], parts[run->what]))
    {
        return 0;
    }
    // the mixer and the sequencer have one place
    s_studio.steps.shown = s_studio.steps.shown && !((run->what == SHOW_MIXER) && s_studio.mixer_shown);
    s_studio.mixer_shown = s_studio.mixer_shown && !((run->what == SHOW_STEPS) && s_studio.steps.shown);
    studio_keys_given(&s_studio);
    if (run->what == SHOW_PIANO)
    {
        studio_piano_shown(&s_studio);
    }
    return 1;
}

// The layout changes before the next frame, as the command can come from a row of the menus that go
static int laid(const CommandRun *run)
{
    s_studio.wanted = run->what;
    return 1;
}

// ---- the keys ----

// a key of the keyboard on the screen down or up, by its number
static int struck(const CommandRun *run)
{
    int key = 0;
    if (!number_read(run, 0u, 0, (int)STUDIO_KEYS - 1, 1, &key))
    {
        return 0;
    }
    if (s_studio.session.keyed == MIX_MASTER)
    {
        return refused("music.say.no-keys", EMBED_NULL);
    }
    // the number is at 0 or above
    studio_struck(&s_studio, (embed_u32)key, (int)run->what);
    return 1;
}

// a message of a keyboard as its three bytes, as the macro of a session has it
static int heard(const CommandRun *run)
{
    int status = 0;
    int first = 0;
    int second = 0;
    if (!number_read(run, 0u, 128, 239, 1, &status) || !number_read(run, 1u, 0, 127, 1, &first) ||
        ((run->count > 2u) && !number_read(run, 2u, 0, 127, 1, &second)))
    {
        return 0;
    }
    // the numbers are at 0 or above
    return session_struck(&s_studio.session, (embed_u32)status, (embed_u32)first, (embed_u32)second) ||
           refused("music.say.no-keys", EMBED_NULL);
}

static int octaved(const CommandRun *run)
{
    const int next = s_studio.piano.octave + ((run->what != 0u) ? 1 : -1);
    s_studio.piano.octave = (next < 0) ? 0 : ((next > 7) ? 7 : next);
    studio_piano_owed();
    return 1;
}

static int velocitied(const CommandRun *run)
{
    int velocity = 0;
    if (!number_read(run, 0u, 1, 127, 1, &velocity))
    {
        return 0;
    }
    // the number is above 0
    s_studio.piano.velocity = (embed_u32)velocity;
    return 1;
}

// ---- the steps and the songs ----

// The step `STEP` of the song with the key `KEY`, from 0, and the velocity of its note. A last word of 1 makes it one
// change with the step before it
static int step_turned(const CommandRun *run)
{
    int key = 0;
    int column = 0;
    int velocity = 0;
    int joins = 0;
    if (!number_read(run, 0u, 0, (int)STUDIO_KEYS - 1, 1, &key) || !number_read(run, 1u, 0, STEP_LAST, 1, &column) ||
        ((run->count > 2u) && !number_read(run, 2u, 1, 127, 1, &velocity)) ||
        ((run->count > 3u) && !number_read(run, 3u, 0, 1, 1, &joins)))
    {
        return 0;
    }
    // the numbers are at 0 or above
    return studio_step_turned(&s_studio, (embed_u32)key, (embed_u32)column, (embed_u32)velocity, joins);
}

static int barred(const CommandRun *run)
{
    embed_u32 *const bar = &s_studio.steps.bar;
    *bar = (run->what != 0u) ? (*bar + 1u) : ((*bar != 0u) ? (*bar - 1u) : 0u);
    return 1;
}

// A setting of the steps with the word of the command, or the next one down or up
static int step_set(const CommandRun *run)
{
    static const struct
    {
        int least;
        int most;
        int by;
    } s_ranges[] = {{1, 8, 0}, {10, 1600, 10}, {0, 100, 5}};
    embed_u32 *const settings[] = {&s_studio.steps.size, &s_studio.steps.length, &s_studio.steps.swing};
    const unsigned int which = run->what / STEP_WAYS;
    const unsigned int way = run->what % STEP_WAYS;
    embed_u32 *const setting = settings[which];
    const int least = s_ranges[which].least;
    const int most = s_ranges[which].most;
    // the settings are small numbers
    const int old = (int)*setting;
    int next = old;
    if (way == STEP_TO)
    {
        if (!number_read(run, 0u, least, most, 1, &next))
        {
            return 0;
        }
    }
    else if (s_ranges[which].by == 0)
    {
        next = (way == STEP_UP) ? (old * 2) : (old / 2);
    }
    else
    {
        next = (way == STEP_UP) ? (old + s_ranges[which].by) : (old - s_ranges[which].by);
    }
    next = (next < least) ? least : ((next > most) ? most : next);
    // the steps of a quarter note are a power of two
    *setting = (embed_u32)(((s_ranges[which].by == 0) && ((next & (next - 1)) != 0)) ? old : next);
    return 1;
}

static int undone(const CommandRun *run)
{
    return studio_song_stepped(&s_studio, run->what != 0u);
}

static int saved(const CommandRun *run)
{
    (void)run;
    if (!studio_songs_saved(&s_studio))
    {
        return 0;
    }
    // the files of the project are those of now, and thus an open gives this state from here on
    studio_session_noted(&s_studio, 1);
    return 1;
}

// ---- the macros ----

#define MACRO_FILE 0u
#define MACRO_SESSION 1u
#define MACRO_STOPS 2u
#define MACRO_SAVES 3u

static int macro_ran(const CommandRun *run)
{
    if (run->what == MACRO_STOPS)
    {
        studio_macro_ended();
        return 1;
    }
    if (run->what == MACRO_SAVES)
    {
        // with no name the macro goes beside the project
        char path[PATH_MAX_LEN];
        VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
        mmgr_line_put(&line, (run->count != 0u) ? run->words[0] : s_studio.path);
        mmgr_line_put(&line, (run->count != 0u) ? "" : ".macro");
        return ((mmgr_line_finish(&line) != 0ULL) || refused("music.say.not-saved", EMBED_NULL)) &&
               studio_session_saved(&s_studio, path);
    }
    if (studio_macro_plays())
    {
        return refused("music.say.macro-plays", EMBED_NULL);
    }
    if (run->what == MACRO_FILE)
    {
        return studio_macro_played(run->words[0]);
    }
    // the session opens its project again, and the changes with no file go
    return studio_leaves() && studio_session_played(&s_studio);
}

// ---- the door ----

// the types of a control that a door names, each as the place of its word. The first ones are parts with a number
enum
{
    CONTROL_TRACK,
    CONTROL_MUTE,
    CONTROL_SOLO,
    CONTROL_FADER,
    CONTROL_PAN,
    CONTROL_KEY,
    CONTROL_TOOL,
    CONTROL_STEP,
    CONTROL_ROW,
    CONTROL_STRIP,
    CONTROLS
};

// the type of the word `type`, CONTROLS where none is
static unsigned int control_typed(const char *type)
{
    static const char *const s_types[CONTROLS] = {"track", "mute", "solo", "fader", "pan",
                                                  "key",   "tool", "step", "row",   "strip"};
    unsigned int at = 0u;
    while ((at < CONTROLS) && !name_is(type, s_types[at]))
    {
        at += 1u;
    }
    return at;
}

// The middle of a control. A tool of the `strip` and a `tool` of a toolbar go by their command. A part goes by its kind
// and its number
static int control_found(void *context, const PointerDrive *drive, int *to_x, int *to_y)
{
    const unsigned int type = control_typed(drive->type);
    // Explicit cast reads the context as the window that pointer_driven gave
    const StudioWindow *const window = (const StudioWindow *)context;
    Rect rect = {0, 0, 0, 0};
    int over_x = 0;
    int over_y = 0;
    if (type == CONTROL_STEP)
    {
        // the key and the step as one number, KEY * STEP_KEY + STEP
        int number = 0;
        if (!pointer_words_number(drive->name, &number) || (number < 0) ||
            !studio_step_rect(&s_studio, (embed_u32)number / STEP_KEY, (embed_u32)number % STEP_KEY, &rect))
        {
            return 0;
        }
    }
    else if (type == CONTROL_ROW)
    {
        int key = 0;
        if (!pointer_words_number(drive->name, &key) || (key < 0) ||
            !studio_step_rect(&s_studio, (embed_u32)key, STUDIO_NONE, &rect))
        {
            return 0;
        }
    }
    else if (type == CONTROL_STRIP)
    {
        unsigned int tool = 0u;
        while ((tool < STUDIO_TOOLS) && !name_is(g_studio_tools[tool].command, drive->name))
        {
            tool += 1u;
        }
        if (tool == STUDIO_TOOLS)
        {
            return 0;
        }
        rect = EMBED_CALL(window_side_menu.button, SideMenuCfg, .side_menu_read = &window->chrome.side_menu,
                          .frame = &window->frame, .at = tool);
    }
    else
    {
        static const unsigned int s_kinds[CONTROL_TOOL] = {SPOT_TRACK, SPOT_MUTE, SPOT_SOLO,
                                                           SPOT_FADER, SPOT_PAN,  SPOT_KEY};
        const int named = type == CONTROL_TOOL;
        int number = 0;
        if (!named && ((type == CONTROLS) || !pointer_words_number(drive->name, &number) || (number < 0)))
        {
            return 0;
        }
        // the keyboard is over the window of the studio, and its places go first
        const int floats = studio_piano_place(&over_x, &over_y);
        const StudioSpots *const lists[] = {&s_studio.piano.spots, &s_studio.spots};
        const StudioSpot *found = EMBED_NULL;
        for (unsigned int list = floats ? 0u : 1u; (list < 2u) && (found == EMBED_NULL); list += 1u)
        {
            over_x = (list == 0u) ? over_x : 0;
            over_y = (list == 0u) ? over_y : 0;
            for (unsigned int spot = lists[list]->count; (spot != 0u) && (found == EMBED_NULL); spot -= 1u)
            {
                const StudioSpot *const each = &lists[list]->spot[spot - 1u];
                const int is = named ? ((each->kind == SPOT_COMMAND) && name_is(each->command, drive->name))
                                     : ((each->kind == s_kinds[type]) && (each->at == (unsigned int)number));
                found = is ? each : EMBED_NULL;
            }
        }
        if (found == EMBED_NULL)
        {
            return 0;
        }
        rect = found->rect;
        // a black key covers the upper part of its neighbors
        rect.y += (found->kind == SPOT_KEY) ? ((rect.height * 2) / 5) : 0;
    }
    *to_x = over_x + rect.x + (rect.width / 2);
    *to_y = over_y + rect.y + (rect.height / 2);
    return 1;
}

static int pointer_driven(const CommandRun *run)
{
    StudioWindow *const window = studio_window();
    return reddo_drive_pointer(&(ReddoDrivePointerCfg){.words = run->words,
                                                       .count = run->count,
                                                       .pointer = &window->pointer,
                                                       .menubar = &window->menubar,
                                                       .scale = window->frame.scale,
                                                       .found = control_found,
                                                       .context = window});
}

static int input_driven(const CommandRun *run)
{
    return reddo_drive_lines(run->words, run->count);
}

// ---- what the studio is ----

// The state of the studio on the status bar, for a program at the door, as numbers in this order:
//   - the layout and the channel.
//   - whether the song goes on, and its place.
//   - the first frame and the zoom of the view, and the parts on show.
//   - the level, the pan, the mute and the solo of the channel.
//   - the channel of the keys, and the count of the keys that are down.
//   - the counts of the tracks and of the notes struck, and whether the view follows the song.
//   - whether the sequencer shows, its first bar, its steps of a quarter note, its length and its swing.
//   - the notes of its track, the changes that Undo and Redo have, and whether a change has no file.
//   - whether the keys go into a take, the two switches of the metronome, and the frames that it counts first.
//   - the frames of the two locators, and whether a record goes in and out at them.
//   - whether the song goes around between them, and whether a macro plays.
static int told(const CommandRun *run)
{
    (void)run;
    const MusicSession *const session = &s_studio.session;
    const MixChannel *const own = &session->channel[s_studio.channel];
    const unsigned int track = studio_track_of(&s_studio, s_studio.channel);
    // the place of a song of some hours is inside 31 bits
    const int state[] = {(int)s_studio.which,
                         (int)s_studio.channel,
                         (int)session->rolls,
                         (int)session_place(session),
                         (int)s_studio.from,
                         (int)s_studio.zoom,
                         s_studio.mixer_shown,
                         s_studio.transport_shown,
                         s_studio.piano.shown,
                         s_studio.tall,
                         studio_level_read(own->level),
                         own->pan,
                         (int)own->muted,
                         (int)own->soloed,
                         (int)session->keyed,
                         (int)s_studio.piano.sounding,
                         (int)s_studio.tracks,
                         (int)s_studio.piano.struck,
                         s_studio.follows,
                         s_studio.steps.shown,
                         (int)s_studio.steps.bar,
                         (int)s_studio.steps.size,
                         (int)s_studio.steps.length,
                         (int)s_studio.steps.swing,
                         (track != STUDIO_NONE) ? (int)s_studio.track[track].count : 0,
                         (int)s_studio.history.done,
                         (int)(s_studio.history.count - s_studio.history.done),
                         studio_unsaved(&s_studio),
                         s_studio.recording,
                         (int)session->clicks,
                         s_studio.counts,
                         (int)session->lead,
                         (int)s_studio.locator[STUDIO_LEFT],
                         (int)s_studio.locator[STUDIO_RIGHT],
                         s_studio.punches[STUDIO_LEFT],
                         s_studio.punches[STUDIO_RIGHT],
                         s_studio.cycles,
                         studio_macro_plays()};
    VerbaLinea line = mmgr_line_over(s_studio.state, EMBED_SIZEOF(s_studio.state));
    for (unsigned int each = 0u; each < (EMBED_SIZEOF(state) / EMBED_SIZEOF(state[0])); each += 1u)
    {
        if (each != 0u)
        {
            mmgr_line_ch(&line, ' ');
        }
        studio_number_put(&line, state[each]);
    }
    (void)mmgr_line_finish(&line);
    return REACH_HOLD;
}

// ---- the table ----

// A command: its name, the words that it needs, whether it needs a project, what it runs, and what its function does
typedef struct
{
    const char *name;
    unsigned int least;
    int project;
    int (*run)(const CommandRun *run);
    unsigned int what;
} StudioCommand;

static const StudioCommand s_commands[] = {
    {"open", 0u, 0, opened, 0u},
    {"close", 0u, 1, closed, 0u},
    {"exit", 0u, 0, left, 0u},
    {"play-stop", 0u, 1, played, PLAY_TURNS_OVER},
    {"play-pause", 0u, 1, played, PLAY_PAUSES},
    {"play", 0u, 1, played, PLAY_STARTS},
    {"stop", 0u, 1, played, PLAY_STOPS},
    {"go-to-start", 0u, 1, gone, GO_START},
    {"go-to-end", 0u, 1, gone, GO_END},
    {"rewind", 0u, 1, gone, GO_BACK},
    {"fast-forward", 0u, 1, gone, GO_ON},
    {"locate", 1u, 1, located, 0u},
    {"locate-beat", 1u, 1, beat_located, 0u},
    {"locate-frame", 1u, 1, frame_located, 0u},
    {"left-locator-frame", 1u, 1, locator_framed, STUDIO_LEFT},
    {"right-locator-frame", 1u, 1, locator_framed, STUDIO_RIGHT},
    {"go-to-left-locator", 0u, 1, locator_gone, STUDIO_LEFT},
    {"go-to-right-locator", 0u, 1, locator_gone, STUDIO_RIGHT},
    {"set-left-locator", 0u, 1, locator_set, STUDIO_LEFT},
    {"set-right-locator", 0u, 1, locator_set, STUDIO_RIGHT},
    {"cycle", 0u, 1, cycled, 0u},
    {"punch-in", 0u, 0, punched, STUDIO_LEFT},
    {"punch-out", 0u, 0, punched, STUDIO_RIGHT},
    {"auto-punch", 0u, 0, punched, STUDIO_LOCATORS},
    {"time", 0u, 1, timed, 0u},
    {"time-signature", 0u, 1, meter_told, 0u},
    {"set-tempo", 2u, 1, tempo_set, 0u},
    {"set-time-signature", 3u, 1, meter_set, 0u},
    {"beats", 2u, 1, beats_told, 0u},
    {"select-track", 1u, 1, chosen, 0u},
    {"previous-track", 0u, 1, stepped, 0u},
    {"next-track", 0u, 1, stepped, 1u},
    {"mute", 0u, 1, switched, PLAY_TURN_MUTE},
    {"solo", 0u, 1, switched, PLAY_TURN_SOLO},
    {"level", 1u, 1, leveled, 0u},
    {"level-down", 0u, 1, nudged, 0u},
    {"level-up", 0u, 1, nudged, 1u},
    {"pan", 1u, 1, panned, 0u},
    {"zoom-in", 0u, 1, zoomed, ZOOM_IN},
    {"zoom-out", 0u, 1, zoomed, ZOOM_OUT},
    {"zoom-full", 0u, 1, zoomed, ZOOM_FULL},
    {"zoom-in-tracks", 0u, 1, zoomed, ZOOM_TALL},
    {"zoom-out-tracks", 0u, 1, zoomed, ZOOM_LOW},
    {"show-mixer", 0u, 0, shown, SHOW_MIXER},
    {"show-transport", 0u, 0, shown, SHOW_TRANSPORT},
    {"show-sequencer", 0u, 0, shown, SHOW_STEPS},
    {"show-keyboard", 0u, 0, shown, SHOW_PIANO},
    {"auto-scroll", 0u, 0, shown, SHOW_FOLLOW},
    {"layout-cubase", 0u, 0, laid, STUDIO_CUBASE},
    {"layout-nuendo", 0u, 0, laid, STUDIO_NUENDO},
    {"layout-reaper", 0u, 0, laid, STUDIO_REAPER},
    {"key-down", 1u, 1, struck, 1u},
    {"key-up", 1u, 1, struck, 0u},
    {"midi", 2u, 1, heard, 0u},
    {"octave-down", 0u, 0, octaved, 0u},
    {"octave-up", 0u, 0, octaved, 1u},
    {"velocity", 1u, 0, velocitied, 0u},
    {"step", 2u, 1, step_turned, 0u},
    {"previous-bar", 0u, 1, barred, 0u},
    {"next-bar", 0u, 1, barred, 1u},
    {"step-size", 1u, 0, step_set, STEP_TO},
    {"step-size-down", 0u, 0, step_set, STEP_DOWN},
    {"step-size-up", 0u, 0, step_set, STEP_UP},
    {"step-length", 1u, 0, step_set, STEP_WAYS + STEP_TO},
    {"step-length-down", 0u, 0, step_set, STEP_WAYS + STEP_DOWN},
    {"step-length-up", 0u, 0, step_set, STEP_WAYS + STEP_UP},
    {"step-swing", 1u, 0, step_set, (2u * STEP_WAYS) + STEP_TO},
    {"step-swing-down", 0u, 0, step_set, (2u * STEP_WAYS) + STEP_DOWN},
    {"step-swing-up", 0u, 0, step_set, (2u * STEP_WAYS) + STEP_UP},
    {"record", 0u, 1, recorded, 0u},
    {"retrospective-record", 0u, 1, remembered, 0u},
    {"metronome", 0u, 0, clicked, CLICK_SONG},
    {"count-in", 0u, 0, clicked, CLICK_COUNT},
    {"undo", 0u, 1, undone, 1u},
    {"redo", 0u, 1, undone, 0u},
    {"save", 0u, 1, saved, 0u},
    {"macro-play", 1u, 0, macro_ran, MACRO_FILE},
    {"macro-stop", 0u, 0, macro_ran, MACRO_STOPS},
    {"replay-session", 0u, 1, macro_ran, MACRO_SESSION},
    {"save-session", 0u, 1, macro_ran, MACRO_SAVES},
    {"state", 0u, 0, told, 0u},
    {"music-pointer", 1u, 0, pointer_driven, 0u},
    {"music-input", 1u, 0, input_driven, 0u},
};
#define COMMANDS ((unsigned int)(EMBED_SIZEOF(s_commands) / EMBED_SIZEOF(s_commands[0])))

static const StudioCommand *command_of(const char *name)
{
    unsigned int at = 0u;
    while ((at < COMMANDS) && !name_is(name, s_commands[at].name))
    {
        at += 1u;
    }
    return (at < COMMANDS) ? &s_commands[at] : EMBED_NULL;
}

int studio_command_off(const char *name)
{
    const StudioCommand *const command = command_of(name);
    return (command == EMBED_NULL) || ((command->project != 0) && (s_studio.session.read == 0u));
}

int studio_command_lit(const char *name)
{
    const StudioCommand *const command = command_of(name);
    if (command == EMBED_NULL)
    {
        return 0;
    }
    const MixChannel *const own = &s_studio.session.channel[s_studio.channel];
    if (command->run == shown)
    {
        const int parts[] = {s_studio.mixer_shown, s_studio.transport_shown, s_studio.piano.shown, s_studio.follows,
                             s_studio.steps.shown};
        return parts[command->what];
    }
    return ((command->run == laid) && (s_studio.which == command->what)) ||
           ((command->run == played) && (command->what == PLAY_STARTS) && (s_studio.session.rolls != 0u)) ||
           ((command->run == recorded) && s_studio.recording) || ((command->run == cycled) && s_studio.cycles) ||
           ((command->run == punched) && ((command->what == STUDIO_RIGHT) || s_studio.punches[STUDIO_LEFT]) &&
            ((command->what == STUDIO_LEFT) || s_studio.punches[STUDIO_RIGHT])) ||
           ((command->run == clicked) &&
            ((command->what == CLICK_SONG) ? (s_studio.session.clicks != 0u) : (s_studio.counts != 0))) ||
           ((command->run == switched) && (((command->what == PLAY_TURN_MUTE) ? own->muted : own->soloed) != 0u));
}

// The lines of `command`, which ran from the time `ms` on, for the macro of the session. A command that goes to a place
// gives the frame of it. One that only tells something, or that has lines of its own, gives none
static void command_noted(const StudioCommand *command, const CommandRun *run, embed_u32 ms)
{
    Studio *const at = &s_studio;
    const int quiet = (command->run == opened) || (command->run == saved) || (command->run == left) ||
                      (command->run == struck) || (command->run == heard) || (command->run == macro_ran) ||
                      (command->run == pointer_driven) || (command->run == input_driven);
    if (quiet)
    {
        return;
    }
    if ((command->run == gone) || (command->run == located) || (command->run == beat_located) ||
        (command->run == frame_located) || (command->run == locator_gone))
    {
        studio_place_noted(at);
        return;
    }
    if (command->run == locator_set)
    {
        const embed_i64 place = (embed_i64)at->locator[command->what];
        studio_noted(at, (command->what == STUDIO_LEFT) ? "left-locator-frame" : "right-locator-frame", &place, 1u);
        return;
    }
    studio_command_noted(at, ms, command->name, run->words, run->count);
    if ((command->run == played) && (at->session.rolls == 0u))
    {
        // a stop comes some milliseconds sooner or later in a play, and the song goes on from the same frame
        studio_place_noted(at);
    }
}

int studio_command_ran(const char *name, const char *const *words, unsigned int count, int asking)
{
    const StudioCommand *const command = command_of(name);
    if (command == EMBED_NULL)
    {
        return REACH_NONE;
    }
    if (studio_command_off(name))
    {
        return refused("music.say.no-project", EMBED_NULL);
    }
    if (count < command->least)
    {
        CommandLineItem item;
        // a person who chose the command in a menu knows its label there, and a program knows its name
        const int listed = asking && menus_named(&(MenusCfg){.name = name, .item = &item});
        return refused(asking ? "music.say.asks" : "music.say.words", listed ? item.label : name);
    }
    const CommandRun run = {.words = words, .count = count, .what = command->what, .asking = asking};
    const embed_u32 ms = take_clock_ms();
    const int done = command->run(&run);
    if (done && (done != REACH_HOLD))
    {
        command_noted(command, &run, ms);
    }
    // a command can end a take, as a stop does
    (void)studio_record_watched(&s_studio);
    return done;
}
