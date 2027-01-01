// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// song_files.h: the songs that the checks of a render make, and the WAV files that they read back
#ifndef SONG_FILES_H
#define SONG_FILES_H
#include "../../../../../../includes/reddo/reddo2d/game_files.h"
#include "memoria_operor/memoria_operor.h"
#include "sound_files.h"

#define WAVE_BYTES (4u << 20u)

static embed_u8 s_wave[WAVE_BYTES];

// The bytes of a song: one track of 960 ticks in a second with the events at `events`
static void song_file(const char *name, const embed_u8 *events, embed_u32 size)
{
    static const embed_u8 s_head[] = {0x4du, 0x54u, 0x68u, 0x64u, 0u,    0u,    0u,    6u, 0u, 0u, 0u,
                                      1u,    0x01u, 0xe0u, 0x4du, 0x54u, 0x72u, 0x6bu, 0u, 0u, 0u, 0u};
    embed_u8 song[1024];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = song, .src = s_head, .bytes = EMBED_SIZEOF(s_head));
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = song + EMBED_SIZEOF(s_head), .src = events, .bytes = size);
    // the size is below 1024
    song[20] = (embed_u8)(size >> 8u);
    song[21] = (embed_u8)size;
    bytes_file(name, song, EMBED_SIZEOF(s_head) + size);
}

// the bytes of the WAV file `name` at s_wave
static embed_u64 wave_read(const char *name)
{
    char path[PATH_MAX_LEN];
    unsigned long long size = 0ULL;
    (void)EMBED_CALL(reddo2d_game_files.read, Reddo2dGameFilesCfg, .path = file_path(name, path), .out = s_wave,
                     .capacity = WAVE_BYTES, .bytes_out = &size);
    return size;
}

// the sample `at` of the WAV file at s_wave
static embed_i32 wave_sample(embed_u64 at)
{
    const embed_u8 *const from = s_wave + 44u + (at * 3u);
    const embed_i32 low = (embed_i32)from[0] | ((embed_i32)from[1] << 8) | ((embed_i32)from[2] << 16);
    return (low >= 0x800000) ? (low - 0x1000000) : low;
}

#endif
