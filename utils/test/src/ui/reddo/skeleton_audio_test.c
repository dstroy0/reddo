// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_audio_test.c: the check of the sound of the skeleton editor. The check mutes its sounds. A
// play starts the sound of each key in its frame, a stop closes the device, and the end gives each cell back
#include "../../../../../includes/reddo/reddo2d/dopesheet.h"
#include "../../../../../includes/reddo/reddo2d/sheet.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_audio.h"
#include "../../check/check.h"
#include "platform/platform.h"

// the samples of a sound of the check, and the bytes of a WAV file before its data
#define CHECK_SAMPLES 64u
#define CHECK_WAVE_HEAD 44u

static char s_root[PATH_MAX_LEN];
static Reddo2dSheet s_sheet;

void reddo_said(const ReddoCfg *args)
{
    (void)args;
}

int reddo_refused(const ReddoCfg *args)
{
    (void)args;
    return 1;
}

static const char s_text[] =
    "skeleton box\nsize 40 40\nfps 10\nbone root\nslot root.a attachment square\nskin default\n"
    "attachment root.a.square region\nrect 0 0 10 10 color ff0000ff\nend\nend\n"
    "event step audio step\nevent gone audio gone\nevent plain int 3\n"
    "animation move\ntime 0\nevent step volume 0.5\nevent gone\ntime 0.5\nevent step balance -1\nevent plain\n"
    "time 0.55\nevent step\ntime 1\nroot.translate(px 4 0)\nend\n"
    "animation still\ntime 0\nroot.translate(px 4 0)\nend\n";

// a WAV file `relative` of one sound among silence, one channel at 48000 samples a second
static void silence_written(const char *relative)
{
    static const unsigned char s_head[CHECK_WAVE_HEAD] = {
        'R', 'I', 'F',  'F',  164u, 0u, 0u, 0u,   'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16u, 0u,  0u,   0u, 1u, 0u,
        1u,  0u,  128u, 187u, 0u,   0u, 0u, 119u, 1u,  0u,  2u,  0u,  16u, 0u,  'd', 'a', 't', 'a', 128u, 0u, 0u, 0u};
    static unsigned char s_wave[CHECK_WAVE_HEAD + (2u * CHECK_SAMPLES)];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_wave, .src = s_head, .bytes = CHECK_WAVE_HEAD);
    // the tenth sample is half of the most, and the mute of the check keeps it from the speakers
    s_wave[CHECK_WAVE_HEAD + 21u] = 0x40u;
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, s_root);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, relative);
    (void)mmgr_line_finish(&line);
    check_that(platform_file_written(path, s_wave, EMBED_SIZEOF(s_wave)), relative);
}

// the sounds that the event `event` starts in the frame `frame`
static unsigned int played(unsigned int event, unsigned int frame)
{
    return EMBED_CALL(reddo_skeleton_audio.played, ReddoSkeletonAudioCfg, .event = event,
                      .place = frame * REDDO2D_DOPESHEET_PARTS, .parts = REDDO2D_DOPESHEET_PARTS);
}

static void animation_read(unsigned int animation)
{
    EMBED_CALL(reddo_skeleton_audio.read, ReddoSkeletonAudioCfg, .skeleton_read = &s_sheet.skeleton,
               .animation = animation, .folder = s_root, .owner = g_reddo_owner);
}

static ReddoSkeletonAudioShown shown_read(void)
{
    ReddoSkeletonAudioShown shown;
    EMBED_CALL(reddo_skeleton_audio.view, ReddoSkeletonAudioCfg, .shown_out = &shown);
    return shown;
}

// the list of the Audio pane: a press, a dot that is off, and the volume
static void view_checked(void)
{
    static unsigned long long s_hidden[REDDO2D_EVENTS / 64u];
    const ReddoSkeletonAudioShown begun = shown_read();
    // the keys are step, gone, step, step
    check_that((begun.row_count == 4u) && (begun.chosen == REDDO2D_NONE) && (begun.fps == 10.0) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = begun.keys[1].name, .other = "gone",
                              .cap = REDDO2D_CHAIN_BYTES),
               "the list has each key of an event with an audio path, by the name of its event");
    const unsigned int picked = EMBED_CALL(reddo_skeleton_audio.picked, ReddoSkeletonAudioCfg, .row = 2u);
    animation_read(0u);
    const unsigned int stays = shown_read().chosen;
    s_hidden[0] = 2ULL;
    EMBED_CALL(reddo_skeleton_audio.hidden, ReddoSkeletonAudioCfg, .hidden = s_hidden);
    const ReddoSkeletonAudioShown fewer = shown_read();
    check_that((picked == 2u) && (stays == 2u) && (fewer.row_count == 3u) && (fewer.rows[1] == 2u) &&
                   (fewer.chosen == 2u),
               "a read keeps the chosen key, and an event with its dot off leaves the list");
    s_hidden[0] = 1ULL;
    EMBED_CALL(reddo_skeleton_audio.hidden, ReddoSkeletonAudioCfg, .hidden = s_hidden);
    check_that((shown_read().row_count == 1u) && (shown_read().chosen == REDDO2D_NONE),
               "a chosen key that leaves the list is chosen no more");
    s_hidden[0] = 0ULL;
    EMBED_CALL(reddo_skeleton_audio.hidden, ReddoSkeletonAudioCfg, .hidden = s_hidden);
}

int program_main(int argument_count, char **argument_values)
{
    (void)argument_count;
    (void)argument_values;
    (void)pool_made(POOL_BYTES);
    check_folder("skeleton_audio", s_root);
    silence_written("step.wav");
    const embed_word before = mmgr_owner_in_use(g_reddo_owner);
    unsigned int line = 0u;
    unsigned int step = 0u;
    const unsigned int read =
        EMBED_CALL(reddo2d_sheet.read, Reddo2dSheetCfg, .text = s_text, .length = EMBED_SIZEOF(s_text) - 1u,
                   .sheet = &s_sheet, .owner = g_reddo_owner, .line_out = &line, .step_out = &step);
    check_that(read == REDDO2D_READ, "the skeleton of the check reads");
    if (read == REDDO2D_READ)
    {
        // the volume 0 keeps the check silent in each case
        EMBED_CALL(reddo_skeleton_audio.loudness, ReddoSkeletonAudioCfg, .volume = 0u, .muted = 1u);
        animation_read(0u);
        check_that((played(0u, 0u) == 1u) && (played(0u, 1u) == 0u), "a key starts its sound in its frame alone");
        check_that(played(0u, 5u) == 2u, "a key between two frames starts its sound with the frame before it");
        check_that((played(1u, 0u) == 0u) && (played(2u, 5u) == 0u),
                   "a file that is not there and an event with no path start nothing");
        const embed_word banked = mmgr_owner_in_use(g_reddo_owner);
        animation_read(0u);
        check_that((mmgr_owner_in_use(g_reddo_owner) == banked) && (played(0u, 0u) == 1u),
                   "a second read of the same files keeps the sounds");
        const float peak = EMBED_CALL(reddo_skeleton_audio.peak, ReddoSkeletonAudioCfg, .sound = 0u, .to = 63u);
        const float past =
            EMBED_CALL(reddo_skeleton_audio.peak, ReddoSkeletonAudioCfg, .sound = 0u, .from = 64u, .to = 90u);
        check_that((peak == 0.5f) && (past == 0.0f), "the peak of a sound is its strongest sample, and 0 past its end");
        view_checked();
        EMBED_CALL(reddo_skeleton_audio.stopped, ReddoSkeletonAudioCfg, .event = 0u);
        check_that(!EMBED_CALL(reddo_skeleton_audio.sounding, ReddoSkeletonAudioCfg, .event = 0u),
                   "a stop closes the device");
        animation_read(1u);
        check_that(played(0u, 0u) == 0u, "an animation with no key of an event starts nothing");
        EMBED_CALL(reddo_skeleton_audio.ended, ReddoSkeletonAudioCfg, .event = 0u);
    }
    EMBED_CALL(reddo2d_sheet.ended, Reddo2dSheetCfg, .sheet = &s_sheet, .owner = g_reddo_owner);
    check_that(mmgr_owner_in_use(g_reddo_owner) == before, "each cell of the sounds goes back");
    return check_ended();
}
