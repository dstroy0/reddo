// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sound_files.h: the files that the checks of the sounds read. They are texts, FLAC files and WAV files in a
// folder of the run
#ifndef SOUND_FILES_H
#define SOUND_FILES_H
#include "../../../check/check.h"
#include "base/whole_file/whole_file.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "formats/flac/flac.h"
#include "platform/platform.h"

#define SOUND_FILE_BYTES 262144u
#define SOUND_FILE_RATE 48000u

static char s_folder[PATH_MAX_LEN];
static EMBED_ALIGN(MMGR_ALIGN_BYTES) embed_u8 s_flac_cell[FLAC_CELL];
static embed_u8 s_flac_file[SOUND_FILE_BYTES];

// the path of the file `name` of the folder into `out` of PATH_MAX_LEN bytes
static const char *file_path(const char *name, char *out)
{
    VerbaLinea line = mmgr_line_over(out, PATH_MAX_LEN);
    mmgr_line_put(&line, s_folder);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, name);
    (void)mmgr_line_finish(&line);
    return out;
}

static void bytes_file(const char *name, const void *bytes, embed_u64 size)
{
    char path[PATH_MAX_LEN];
    if (!whole_file_written(file_path(name, path), bytes, size))
    {
        check_that(0, "a file of the check writes");
    }
}

static void text_file(const char *name, const char *text)
{
    bytes_file(name, text, EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = SOUND_FILE_BYTES));
}

// `count` frames of two channels at `samples` into the FLAC file `name`
static void flac_file(const char *name, const short *samples, embed_u32 count)
{
    s_flac_file[0] = 0x66u;
    s_flac_file[1] = 0x4cu;
    s_flac_file[2] = 0x61u;
    s_flac_file[3] = 0x43u;
    unsigned long long size = 0ULL;
    int whole = EMBED_CALL(formats_flac.setup, FlacCfg, .rate = SOUND_FILE_RATE, .total = count, .out = s_flac_file + 4,
                           .room = FLAC_SETUP, .size_out = &size) == FLAC_WRITTEN;
    unsigned long long at = 4ULL + size;
    for (embed_u32 from = 0u; from < count; from += FLAC_BLOCK)
    {
        const embed_u32 left = count - from;
        whole = whole && (EMBED_CALL(formats_flac.frame, FlacCfg, .rate = SOUND_FILE_RATE,
                                     .samples = samples + (from * 2u), .count = (left < FLAC_BLOCK) ? left : FLAC_BLOCK,
                                     .frame = from / FLAC_BLOCK, .cell = s_flac_cell, .out = s_flac_file + at,
                                     .room = SOUND_FILE_BYTES - at, .size_out = &size) == FLAC_WRITTEN);
        at += size;
    }
    if (!whole)
    {
        check_that(0, "the writer of FLAC makes a recording");
    }
    bytes_file(name, s_flac_file, at);
}

// `count` frames of two channels at `samples` into the WAV file `name`, with a loop from the frame `start` to the frame
// `end`, or none where `end` is 0
static void wave_file(const char *name, const short *samples, embed_u32 count, embed_u32 start, embed_u32 end)
{
    const embed_u32 bytes = count * 4u;
    // the mark smpl and the bytes of its chunk, then the count of its loops, and the first and the last frame of its
    // loop
    const embed_u32 loop[17] = {[0] = 0x6c706d73u, [1] = 60u, [9] = 1u, [13] = start, [14] = end};
    const embed_u32 looped = (end != 0u) ? (embed_u32)EMBED_SIZEOF(loop) : 0u;
    // the marks RIFF, WAVE, `fmt ` and data, and between them the numbers of the format. Each number is low byte first
    const embed_u32 head[11] = {0x46464952u,     bytes + 36u + looped, 0x45564157u, 0x20746d66u, 16u,  0x00020001u,
                                SOUND_FILE_RATE, SOUND_FILE_RATE * 4u, 0x00100004u, 0x61746164u, bytes};
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_flac_file, .src = head, .bytes = EMBED_SIZEOF(head));
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_flac_file + EMBED_SIZEOF(head), .src = samples, .bytes = bytes);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_flac_file + EMBED_SIZEOF(head) + bytes, .src = loop, .bytes = looped);
    bytes_file(name, s_flac_file, EMBED_SIZEOF(head) + bytes + looped);
}

#endif
