// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// flac_read.h: a FLAC file read into its samples, as RFC 9639 gives them. Each sample comes back with no loss, at the
// depth of the file. The writer of FLAC is in formats/flac/flac.h (flac_read.c)
#ifndef REDDO_FLAC_READ_H
#define REDDO_FLAC_READ_H
#include "embed_types.h"

// the channels and the bits of a sample at most
#define FLAC_READ_CHANNELS 2u
#define FLAC_READ_DEPTH 24u
// the bytes of the cell that a read works in, at a multiple of 8
#define FLAC_READ_CELL 528384u

// The answers: the file reads, or it is no FLAC file. Next is a file of more channels or bits than the read takes, or
// one that does not say how many samples it has. Last is a file with a frame that has a wrong sum or no end
#define FLAC_READ 0u
#define FLAC_READ_NOT 1u
#define FLAC_READ_FORMAT 2u
#define FLAC_READ_DAMAGED 3u

// a sound of FLAC: its rate in a second, its channels, the bits of a sample, and the samples of each channel
typedef struct
{
    embed_u32 rate;
    embed_u32 channels;
    embed_u32 depth;
    embed_u32 count;
} FlacSound;

// what the `length` bytes at `text` say of their sound, into `sound`
embed_u32 flac_counted(const embed_u8 *text, embed_u64 length, FlacSound *sound);
// The samples of the `length` bytes at `text` into `samples`, the channels of each sample side by side. It has room for
// the channels times the count that flac_counted gives. `cell` has FLAC_READ_CELL bytes
embed_u32 flac_samples(const embed_u8 *text, embed_u64 length, embed_i32 *samples, void *cell);

#endif
