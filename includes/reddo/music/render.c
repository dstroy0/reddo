// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// render.c: the render of a project (render.h). Its sound goes into a cell for all of its frames, as the level of the
// file comes from the largest of them. After the last track, the sound goes on until it is silent
#include "render.h"

#include "base/whole_file/whole_file.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "endian/endian.h"
#include "memoria_operor/memoria_operor.h"
#include "music_rules.h"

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
    embed_u8 *const text =
        (embed_u8 *)g_platform_guard->temporary_buf_alloc(WRITE_FRAMES * SYNTH_SIDES * SAMPLE_BYTES, g_game_owner);
    if (text == EMBED_NULL)
    {
        return whole_file_closed(file, 0);
    }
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
    g_platform_guard->buf_release(text, g_game_owner);
    return whole_file_closed(file, whole);
}

// the next `count` frames of `project` after the `done` ones at `frames`
static embed_u32 run_played(MusicProject *project, embed_i32 *frames, embed_u64 done, embed_u64 count)
{
    embed_u32 answer = PROJECT_READ;
    for (embed_u64 at = 0ULL; (answer == PROJECT_READ) && (at < count);)
    {
        const embed_u32 run = ((count - at) < WRITE_FRAMES) ? (embed_u32)(count - at) : WRITE_FRAMES;
        answer = project_played(project, frames + ((done + at) * SYNTH_SIDES), run);
        at += run;
    }
    return answer;
}

// the sound of `project` into `frames`, without the frames that its late work holds it back
static embed_u32 sound_played(MusicRender *render, MusicProject *project, embed_i32 *frames)
{
    embed_u32 answer = PROJECT_READ;
    for (embed_u32 late = 0u; (answer == PROJECT_READ) && (late < project->mix.late);)
    {
        const embed_u32 left = project->mix.late - late;
        const embed_u32 run = (left < QUIET_FRAMES) ? left : QUIET_FRAMES;
        // the first frames of the song go over these
        answer = run_played(project, frames, 0ULL, run);
        late += run;
    }
    embed_u64 done = project_end(project);
    answer = (answer == PROJECT_READ) ? run_played(project, frames, 0ULL, done) : answer;
    int quiet = 0;
    for (embed_u32 tail = 0u; (answer == PROJECT_READ) && !quiet && (tail < TAIL_FRAMES); tail += QUIET_FRAMES)
    {
        answer = run_played(project, frames, done, QUIET_FRAMES);
        quiet = peak_of(frames + (done * SYNTH_SIDES), (embed_u64)QUIET_FRAMES * SYNTH_SIDES) < QUIET_PEAK;
        done += QUIET_FRAMES;
    }
    render->frames = done;
    render->peak = peak_of(frames, done * SYNTH_SIDES);
    return answer;
}

// What the modules of `project` say after the play, into `render`. A recording of a sound set that did not read gives
// the answer PROJECT_RECORDING
static embed_u32 modules_told(MusicRender *render, const MusicProject *project)
{
    for (embed_u32 at = 0u; at < project->mix.channels; at += 1u)
    {
        if (project->kind[at] != TRACK_INSTRUMENT)
        {
            continue;
        }
        const MusicTrack *const track = project->track[at];
        const Synth *const synth = track->synth;
        render->other_port += track->other_port;
        for (embed_u32 word = 0u; word < SYNTH_ABSENT_WORDS; word += 1u)
        {
            render->absent[0][word] |= synth->absent[0][word];
            render->absent[1][word] |= synth->absent[1][word];
        }
        if (synth->unread != EMBED_NULL)
        {
            (void)tones_path(synth->set->files[synth->unread_file], synth->unread, render->refused);
            return PROJECT_RECORDING;
        }
    }
    return PROJECT_READ;
}

// the sound of `project`, which read, into the file of `render`
static embed_u32 project_rendered(MusicRender *render, MusicProject *project)
{
    const embed_u64 most = project_end(project) + TAIL_FRAMES + QUIET_FRAMES;
    embed_i32 *const frames =
        (embed_i32 *)g_platform_guard->persistent_buf_alloc(most * SYNTH_SIDES * EMBED_SIZEOF(embed_i32), g_game_owner);
    if (frames == EMBED_NULL)
    {
        return PROJECT_NO_CELL;
    }
    embed_u32 answer = sound_played(render, project, frames);
    answer = (answer == PROJECT_READ) ? modules_told(render, project) : answer;
    if ((answer == PROJECT_READ) && !wave_written(render, frames))
    {
        answer = RENDER_UNWRITTEN;
    }
    g_platform_guard->buf_release(frames, g_game_owner);
    return answer;
}

embed_u32 music_rendered(MusicRender *render)
{
    MusicProject *const project =
        (MusicProject *)g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(MusicProject), g_game_owner);
    if (project == EMBED_NULL)
    {
        return PROJECT_NO_CELL;
    }
    embed_u32 answer = (render->project != EMBED_NULL) ? project_read(project, render->project)
                                                       : project_plain(project, render->song, render->sounds);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = render->refused, .src = project->refused, .bytes = MUSIC_PATH_BYTES);
    render->line = project->line;
    answer = (answer == PROJECT_READ) ? project_rendered(render, project) : answer;
    project_ended(project);
    g_platform_guard->buf_release(project, g_game_owner);
    return answer;
}
