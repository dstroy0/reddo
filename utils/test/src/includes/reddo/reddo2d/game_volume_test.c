// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_volume_test.c: the check that the sounds of an example game stay inside the 16 bits of the mix. The game plays
// by itself for a minute with no window and no device, and the check takes the frames of its mixer. The mixer plays all
// sounds at a quarter of their strength. Thus a sum past 16 bits shows as a sample past a quarter of the range.
//
// On a real clock, two steps are not always the same time apart. Thus the check mixes the same sounds again and again,
// each time with other times between the steps
#include "../../../../../../includes/reddo/reddo2d/answer.h"
#include "../../../../../../includes/reddo/reddo2d/runner.h"
#include "../../../check/check.h"
#include "platform/platform.h"

// the seconds of a play, the part of the strength that the check mixes at, and the most of a sample at that part
#define VOLUME_SECONDS 60u
#define VOLUME_PART 4
#define VOLUME_MOST (32767 / VOLUME_PART)
// the frames of a step of the slowest game of the check, which has 30 steps in a second
#define VOLUME_FRAMES (AUDIO_RATE / 30u)
// the sounds of a play at most, and the times that the check mixes them again
#define VOLUME_SOUNDS 1024u
#define VOLUME_TIMES 64u

// A sound of the play: its step and its place among the sounds, with its gain and its pitch in the mixer
typedef struct
{
    unsigned int step;
    unsigned int sound;
    embed_i32 gain;
    unsigned int pitch;
} VolumeSound;

static Reddo2dRunner s_runner;
// a step can take up to two steps of time
static embed_i16 s_frames[2u * VOLUME_FRAMES * AUDIO_CHANNELS];
static VolumeSound s_sounds[VOLUME_SOUNDS];

// What a play gave: its sounds, the frames with a sample past the top, and the largest sample
typedef struct
{
    unsigned int sounds;
    unsigned int past;
    int peak;
} VolumePlay;

// the frames of one step mixed, with each one past the top counted into `play`
static void step_mixed(VolumePlay *play, unsigned int frames)
{
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_runner.mixer, .out = s_frames, .count = frames);
    for (unsigned int frame = 0u; frame < frames; frame += 1u)
    {
        const int left = s_frames[frame * AUDIO_CHANNELS];
        const int right = s_frames[(frame * AUDIO_CHANNELS) + 1u];
        const int high = (left > right) ? left : right;
        const int low = (left < right) ? left : right;
        const int size = (high > -low) ? high : -low;
        play->past += (size > VOLUME_MOST) ? 1u : 0u;
        play->peak = (size > play->peak) ? size : play->peak;
    }
}

// the line with what the play of the game `name` gave
static void play_said(const char *name, const VolumePlay *play)
{
    char text[160];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "  ");
    mmgr_line_put(&line, name);
    mmgr_line_put(&line, ": ");
    mmgr_line_decimal(&line, play->sounds, 1u);
    mmgr_line_put(&line, " sounds, ");
    mmgr_line_decimal(&line, play->past, 1u);
    mmgr_line_put(&line, " frames past the top, a peak of ");
    // the peak is a size, at most 32768
    mmgr_line_decimal(&line, ((unsigned int)play->peak * 100u) / (unsigned int)VOLUME_MOST, 1u);
    mmgr_line_put(&line, " % of the range\n");
    const embed_word length = mmgr_line_finish(&line);
    (void)platform_line_out_put(text, (unsigned long long)length);
}

// The sounds of the last step of the runner kept after the `count` ones before them. The answer is the new count
static unsigned int sounds_kept(unsigned int step, unsigned int count)
{
    for (unsigned int at = 0u; (at < s_runner.world.sounds_played) && (count < VOLUME_SOUNDS); at += 1u)
    {
        const Reddo2dSoundOrder *const order = &s_runner.world.sound_played[at];
        const embed_i64 volume = (embed_i64)order->volume * s_runner.play.game.sounds[order->sound].volume;
        // two numbers from 0 to 1 in 16.16 leave a gain of 32768 at most, and a pitch is above 0
        s_sounds[count] =
            (VolumeSound){step, order->sound, (embed_i32)(volume / REDDO2D_FIXED(1) / 2), (unsigned int)order->pitch};
        count += (order->kind == REDDO2D_AUDIO_PLAY) ? 1u : 0u;
    }
    return count;
}

// the mixer of the runner begun with the sounds of its game, at a part of their strength
static void mixer_begun(void)
{
    EMBED_CALL(audio.mixer_begun, AudioCfg, .mixer = &s_runner.mixer, .sounds = s_runner.play.sounds,
               .sounds_count = s_runner.play.sounds_read);
    EMBED_CALL(audio.stated, AudioCfg, .mixer = &s_runner.mixer, .state = AUDIO_SOUNDING);
    EMBED_CALL(audio.loudness, AudioCfg, .mixer = &s_runner.mixer, .gain = AUDIO_GAIN_ONE / VOLUME_PART);
}

// The `count` sounds of the play mixed again, with each step up to one step late by chance. `chance` is the state of it
static void sounds_mixed(VolumePlay *play, unsigned int count, unsigned int frames, embed_u32 *chance)
{
    unsigned int next = 0u;
    unsigned int late = 0u;
    mixer_begun();
    for (unsigned int step = 0u; step < ((AUDIO_RATE / frames) * VOLUME_SECONDS); step += 1u)
    {
        for (; (next < count) && (s_sounds[next].step == step); next += 1u)
        {
            (void)EMBED_CALL(audio.played, AudioCfg, .mixer = &s_runner.mixer, .sound = s_sounds[next].sound,
                             .gain = s_sounds[next].gain, .pitch = s_sounds[next].pitch);
        }
        *chance ^= *chance << 13u;
        *chance ^= *chance >> 17u;
        *chance ^= *chance << 5u;
        const unsigned int later = (*chance >> 8u) % frames;
        step_mixed(play, (frames + later) - late);
        late = later;
    }
}

static void game_checked(const char *name, const char *path)
{
    const char *refused = "";
    unsigned int at_line = 0u;
    const unsigned int answer = EMBED_CALL(reddo2d_runner.begun, Reddo2dRunnerCfg, .runner = &s_runner, .path = path,
                                           .owner = g_view_owner, .width = 320u, .height = 180u, .width_max = 3440u,
                                           .height_max = 1440u, .path_out = &refused, .line_out = &at_line);
    check_that(answer == REDDO2D_READ,
               EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = answer, .game = 1u));
    if (answer != REDDO2D_READ)
    {
        return;
    }
    EMBED_CALL(reddo2d_runner.held, Reddo2dRunnerCfg, .runner = &s_runner);
    mixer_begun();
    // the runner gives its sounds to the mixer where a device is open, and the check is that device
    s_runner.device.open = 1u;
    VolumePlay play = {0u, 0u, 0};
    const unsigned int speed = s_runner.play.game.speed;
    const unsigned int frames = AUDIO_RATE / speed;
    for (unsigned int step = 0u; (frames <= VOLUME_FRAMES) && (step < (VOLUME_SECONDS * speed)); step += 1u)
    {
        (void)EMBED_CALL(reddo2d_runner.stepped, Reddo2dRunnerCfg, .runner = &s_runner);
        play.sounds = sounds_kept(step, play.sounds);
        step_mixed(&play, frames);
    }
    play_said(name, &play);
    check_that(play.sounds != 0u, "the game plays sounds by itself");
    check_that(play.past == 0u, "no sum of its sounds goes past the top of 16 bits");
    VolumePlay again = {play.sounds, 0u, 0};
    embed_u32 chance = 2463534242u;
    for (unsigned int time = 0u; (play.sounds < VOLUME_SOUNDS) && (time < VOLUME_TIMES); time += 1u)
    {
        sounds_mixed(&again, play.sounds, frames, &chance);
    }
    play_said("  at 64 other times", &again);
    check_that((play.sounds < VOLUME_SOUNDS) && (again.past == 0u),
               "and none does where the steps come at other times");
    s_runner.device.open = 0u;
    EMBED_CALL(reddo2d_runner.ended, Reddo2dRunnerCfg, .runner = &s_runner);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    game_checked("demo.game", "../../examples/reddo2d/demo.game");
    game_checked("duel.game", "../../examples/art/wizard_duel/duel.game");
    return check_ended();
}
