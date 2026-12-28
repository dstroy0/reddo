// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_audio.h: the sound of the skeleton editor. A playback plays the sound of each event key that it meets, at
// the volume and the balance of the key. The sounds stay read between two plays while their files stay the same. The
// device of the system is open from the first sound of a play to its stop. Thus an editor at rest takes no power for it
// (skeleton_audio.c)
#ifndef REDDO_SKELETON_AUDIO_H
#define REDDO_SKELETON_AUDIO_H
#include "../../../includes/reddo/audio/audio_device.h"
#include "../../../includes/reddo/reddo2d/sound_bank.h"
#include "base/callback_cfg/callback_cfg.h"

typedef struct ReddoSkeletonAudioCfg ReddoSkeletonAudioCfg;

// the event keys with a sound at most, and the most of the volume, in percent
#define REDDO_SKELETON_AUDIO_KEYS 1024u
#define REDDO_SKELETON_AUDIO_VOLUME_MOST 100u
// the rows of the list of the Audio pane, and the frames of a sound that one peak of its wave covers
#define REDDO_SKELETON_AUDIO_ROWS 4u
#define REDDO_SKELETON_AUDIO_PEAK 64u

// An event key with a sound. It holds the place of its event in the table, its place in parts of a frame, and the sound
// in the bank. Then come its gain and its balance, as the mixer takes them, and the name of its event
typedef struct
{
    unsigned int event;
    unsigned int place;
    unsigned int sound;
    embed_i32 gain;
    embed_i32 balance;
    char name[REDDO2D_CHAIN_BYTES];
} ReddoSkeletonAudioKey;

// What the Audio pane shows: the keys, and the places of those whose event has its visibility dot on, with their count.
// Then come the first of them in the list, and the chosen key, REDDO2D_NONE for none. The sounds, the frames a second,
// the volume and the silence are next. `held` is 1 while a drag holds the slider.
//
// Then come the outputs of the select box, the default one first, with their count and the first one in the list. Last
// is the id of the chosen one, and 1 while the list shows the outputs
typedef struct
{
    const ReddoSkeletonAudioKey *keys;
    const unsigned int *rows;
    unsigned int row_count;
    unsigned int first;
    unsigned int chosen;
    const AudioSound *sounds;
    double fps;
    unsigned int volume;
    unsigned int muted;
    int held;
    const AudioOutput *outputs;
    unsigned int output_count;
    unsigned int output_first;
    const char *output;
    int choosing;
} ReddoSkeletonAudioShown;

// The event keys of the animation `animation` of `skeleton_read` read, with their sounds. The folder of the skeleton
// file is `folder`. The sounds read again only where a file or a path is another one, and the sounds that play then
// stop. `owner` has the cells of the sounds up to the end
void reddo_skeleton_audio_read(const ReddoSkeletonAudioCfg *args);
// The sound of each key of the event `event` in the `parts` parts from the place `place` started. The answer is the
// count of the sounds that started
unsigned int reddo_skeleton_audio_played(const ReddoSkeletonAudioCfg *args);
// each sound stopped at once and the device closed. A second call changes nothing
void reddo_skeleton_audio_stopped(const ReddoSkeletonAudioCfg *args);
// 1 from the first sound of a play to its stop
int reddo_skeleton_audio_sounding(const ReddoSkeletonAudioCfg *args);
// The volume `volume` in percent put on all sounds, and silence where `muted` is 1. The sounds that play take both
void reddo_skeleton_audio_loudness(const ReddoSkeletonAudioCfg *args);
// the sounds given back, for a file that closes
void reddo_skeleton_audio_ended(const ReddoSkeletonAudioCfg *args);
// The events with their visibility dot off, a bit each in the REDDO2D_EVENTS bits at `hidden`. Their keys leave the
// list and the plot
void reddo_skeleton_audio_hidden(const ReddoSkeletonAudioCfg *args);
// what the Audio pane shows, into `shown_out`
void reddo_skeleton_audio_view(const ReddoSkeletonAudioCfg *args);
// The key in the row `row` of the list chosen, or no key chosen where it was the chosen one. The answer is its place,
// and REDDO2D_NONE for a row with no key
unsigned int reddo_skeleton_audio_picked(const ReddoSkeletonAudioCfg *args);
// The select box pressed: the list shows the outputs of the system in place of the keys, and a second press shows the
// keys again
void reddo_skeleton_audio_choosing(const ReddoSkeletonAudioCfg *args);
// The output in the row `row` of the list chosen, and the keys on show again. The next sound opens it
void reddo_skeleton_audio_chosen(const ReddoSkeletonAudioCfg *args);
// The output with the id `output` chosen, empty for the default one. The default one plays where the system has it no
// more
void reddo_skeleton_audio_named(const ReddoSkeletonAudioCfg *args);
// the list on show scrolled by `rows` rows
void reddo_skeleton_audio_scrolled(const ReddoSkeletonAudioCfg *args);
// the volume `volume` from a drag of the slider, which holds it up to the release
void reddo_skeleton_audio_slid(const ReddoSkeletonAudioCfg *args);
void reddo_skeleton_audio_released(const ReddoSkeletonAudioCfg *args);
// The strongest sample of the sound `sound` from its frame `from` up to `to`, from 0 to 1. The peaks that hold the two
// frames count whole
float reddo_skeleton_audio_peak(const ReddoSkeletonAudioCfg *args);

struct ReddoSkeletonAudioCfg
{
    const Reddo2dSkeleton *skeleton_read;
    unsigned int animation;
    const char *folder;
    unsigned int event;
    unsigned int place;
    unsigned int parts;
    unsigned int volume;
    unsigned int muted;
    const unsigned long long *hidden;
    ReddoSkeletonAudioShown *shown_out;
    unsigned int row;
    int rows;
    unsigned int sound;
    unsigned int from;
    unsigned int to;
    const char *output;
    const CellOwner *owner;
};

typedef struct
{
    void (*read)(const ReddoSkeletonAudioCfg *args);
    unsigned int (*played)(const ReddoSkeletonAudioCfg *args);
    void (*stopped)(const ReddoSkeletonAudioCfg *args);
    int (*sounding)(const ReddoSkeletonAudioCfg *args);
    void (*loudness)(const ReddoSkeletonAudioCfg *args);
    void (*ended)(const ReddoSkeletonAudioCfg *args);
    void (*hidden)(const ReddoSkeletonAudioCfg *args);
    void (*view)(const ReddoSkeletonAudioCfg *args);
    unsigned int (*picked)(const ReddoSkeletonAudioCfg *args);
    void (*choosing)(const ReddoSkeletonAudioCfg *args);
    void (*chosen)(const ReddoSkeletonAudioCfg *args);
    void (*named)(const ReddoSkeletonAudioCfg *args);
    void (*scrolled)(const ReddoSkeletonAudioCfg *args);
    void (*slid)(const ReddoSkeletonAudioCfg *args);
    void (*released)(const ReddoSkeletonAudioCfg *args);
    float (*peak)(const ReddoSkeletonAudioCfg *args);
} ReddoSkeletonAudioNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonAudioNs, read, played, stopped, sounding, loudness, ended, hidden, view, picked,
                   choosing, chosen, named, scrolled, slid, released, peak);
EMBED_TABLE_STORAGE ReddoSkeletonAudioNs reddo_skeleton_audio EMBED_UNUSED = {
    .read = reddo_skeleton_audio_read,
    .played = reddo_skeleton_audio_played,
    .stopped = reddo_skeleton_audio_stopped,
    .sounding = reddo_skeleton_audio_sounding,
    .loudness = reddo_skeleton_audio_loudness,
    .ended = reddo_skeleton_audio_ended,
    .hidden = reddo_skeleton_audio_hidden,
    .view = reddo_skeleton_audio_view,
    .picked = reddo_skeleton_audio_picked,
    .choosing = reddo_skeleton_audio_choosing,
    .chosen = reddo_skeleton_audio_chosen,
    .named = reddo_skeleton_audio_named,
    .scrolled = reddo_skeleton_audio_scrolled,
    .slid = reddo_skeleton_audio_slid,
    .released = reddo_skeleton_audio_released,
    .peak = reddo_skeleton_audio_peak,
};

#endif
