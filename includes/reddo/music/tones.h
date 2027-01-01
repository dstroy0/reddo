// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// tones.h: the sounds of the module. A sound set is a text that names an SFZ file for each tone and for each drum set.
// An SFZ file has zones. A zone plays one recording for a range of keys and velocities.
//
// A set has a line `sounds 1` and then one line for each tone. `tone 1 0 piano.sfz -6` is the program 1 with the
// variation 0, at 6 dB less. `drums 1 kit.sfz` is the drum set 1. The programs count from 1, as in the manual, and a
// path goes from the folder of the set. A name with a blank has double quotes.
//
// A recording is a FLAC file or a WAV file. It reads into its cell when the first note needs it, and it stays there
// (tones.c)
#ifndef REDDO_TONES_H
#define REDDO_TONES_H
#include "embed_types.h"
#include "music_files.h"
#include "platform/platform_pool.h"

#define TONE_KEYS 128u
#define TONE_FILES 256u
#define TONE_PATH_BYTES MUSIC_PATH_BYTES
#define TONE_NONE 0xffffffffu

// The answers of a read. A text that is not there, one with a line that is no statement of it, and a pool with no cell.
// Then a set of more than TONE_FILES files, and a recording that is no whole FLAC file or WAV file
#define TONES_READ MUSIC_FILE_READ
#define TONES_UNREAD MUSIC_FILE_UNREAD
#define TONES_LINE MUSIC_FILE_LINE
#define TONES_NO_CELL MUSIC_FILE_NO_CELL
#define TONES_FULL MUSIC_FILE_ANSWERS
#define TONES_SOUND (MUSIC_FILE_ANSWERS + 1u)

// The loops of a zone. A one shot plays to its end after the key goes up. A loop goes on for the whole note, or as long
// as the key is down. A zone that names no loop has that of its recording, and it is TONE_LOOP_OWN up to the read of
// the recording
#define TONE_LOOP_NONE 0u
#define TONE_LOOP_SHOT 1u
#define TONE_LOOP_ON 2u
#define TONE_LOOP_KEY 3u
#define TONE_LOOP_OWN 4u
// a place of a loop that comes from the recording, up to its read
#define TONE_FRAME_OWN 0xffffffffu

// A zone: its recording, its keys, its velocities and the key of its pitch. `turns` zones with the same keys play one
// after the other, and `turn` counts from 1. The tune is in cents, the volume in 1/100 dB, and the pan from -100 to
// 100. The times are in ms, and the sustain in 1/1000. The cutoff is in Hz, 0 for no filter. In the
// time `crossfade` ahead of the end of the loop, the sound ahead of its start comes in
typedef struct
{
    embed_u32 sample;
    embed_u8 key_low;
    embed_u8 key_high;
    embed_u8 velocity_low;
    embed_u8 velocity_high;
    embed_u8 root;
    embed_u8 loop;
    embed_u8 turns;
    embed_u8 turn;
    embed_i32 tune;
    embed_i32 volume;
    embed_i32 pan;
    embed_u32 from;
    embed_u32 loop_start;
    embed_u32 loop_end;
    embed_u32 attack;
    embed_u32 hold;
    embed_u32 decay;
    embed_u32 sustain;
    embed_u32 release;
    embed_u32 cutoff;
    embed_u32 crossfade;
} ToneZone;

// A recording: the place and the length of its folder and of its name in the text of its file. Then its samples, which
// are there once `tried` is 1 and `answer` is TONES_READ. The samples of all channels lie side by side, in 24 bits. The
// first and the last frame of its own loop are both 0 where it has none.
//
// `asked` is 1 for a recording that a live note asked for. `file` has it, and `ticket` is that of its read
typedef struct
{
    embed_u32 folder;
    embed_u32 folder_length;
    embed_u32 name;
    embed_u32 name_length;
    embed_i32 *frames;
    embed_u32 count;
    embed_u32 channels;
    embed_u32 rate;
    embed_u32 loop_start;
    embed_u32 loop_end;
    embed_atomic_word tried;
    embed_u32 answer;
    embed_atomic_u32 asked;
    embed_u32 ticket;
    void *file;
} ToneSample;

// An SFZ file, whose zones, recordings and text are in one cell. Its path is in the set. `ahead` is 1 for a file whose
// recordings read ahead, as the job `ticket`, and `left` ends that job early. `held` is the count of the set, which
// that job adds to
typedef struct
{
    void *cell;
    const char *text;
    embed_u32 length;
    ToneZone *zones;
    embed_u32 zones_count;
    ToneSample *samples;
    embed_u32 samples_count;
    embed_u32 drums;
    embed_u32 program;
    embed_u32 variation;
    embed_i32 volume;
    embed_u32 ahead;
    embed_u32 ticket;
    embed_atomic_u32 left;
    embed_u64 *held;
    char path[TONE_PATH_BYTES];
} ToneFile;

// A sound set, with one file for each of its lines. `held` is the count of the samples that the reads ahead found or
// read
typedef struct
{
    ToneFile *files[TONE_FILES];
    embed_u32 count;
    embed_u64 held;
} ToneSet;

// The set at `path` into `set`, with its SFZ files. A refusal puts the path of the file into `refused`, which has
// TONE_PATH_BYTES bytes, and its line into `line`, 0 for none. The caller ends the set after a refusal too
embed_u32 tones_read(ToneSet *set, const char *path, char *refused, embed_u32 *line);
// each cell of `set` given back
void tones_ended(ToneSet *set);
// The file of the program `program`, from 0, with the variation `variation`. `drums` is 1 for a drum set. A program
// that the set does not have takes the variation 0, and then the nearest program below it or else the first one. The
// answer is the place of the file, or TONE_NONE for a set with no file of that type
embed_u32 tones_found(const ToneSet *set, embed_u32 drums, embed_u32 program, embed_u32 variation);
// The recordings that the next note of `key` at `velocity` plays at once from the file `file`, 1 or 2. A third zone
// does not play, as a tone of the module has two partials at most. `turn` is the count of the notes of that key of the
// file up to now. Each module has its own counts, and thus two modules can share a set
embed_u32 tones_layers(const ToneSet *set, embed_u32 file, embed_u32 key, embed_u32 velocity, embed_u32 turn);
// The zone of the file `file` for a note of `key` at `velocity`, or EMBED_NULL. The layer 0 goes first, and a file with
// turns gives its next zone. The layer 1 is the second zone of the same note. The layer 0 counts the note in `turn`
const ToneZone *tones_zone(const ToneSet *set, embed_u32 file, embed_u32 key, embed_u32 velocity, embed_u32 layer,
                           embed_u32 *turn);
// The recording at `path` into `sample`, whose frames take a persistent cell that the caller gives back. The answer is
// a TONES_*
embed_u32 tones_recording(const char *path, ToneSample *sample);
// The recording of the zone `zone` of the file `file`, or EMBED_NULL where it does not read. More than one thread can
// ask for it, and one of them reads it while the others wait
const ToneSample *tones_sample(ToneSet *set, embed_u32 file, const ToneZone *zone);
// Whether the recording of `zone` is there or refused to read, and thus tones_sample gives it with no wait. Where it is
// not, this call puts its read on a ring and returns at once
int tones_asked(ToneSet *set, embed_u32 file, const ToneZone *zone);
// The recordings of the file `file` read ahead on a thread of their own, and the wait for all of these of `set`. A note
// that comes before its recording reads it. One thread at a time asks.
//
// A large set does not fit the memory of a small system. Past TONE_AHEAD_MOST samples, the other recordings wait for
// their notes
#define TONE_AHEAD_MOST (192ULL << 20u)
void tones_ahead(ToneSet *set, embed_u32 file);
void tones_arrived(ToneSet *set);
// The path of the recording `sample` of the file `file` into `out` of TONE_PATH_BYTES bytes. The answer is 0 for a path
// that is too long
int tones_path(const ToneFile *file, const ToneSample *sample, char *out);

#endif
