// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_pack.h: a pack, a whole game in one file. It holds what a play makes from the files of the game, and the player
// thus does not make it again. That is the sheet of each baked skeleton, and each image with its colors multiplied by
// their alpha. It has them at some scales of the window. It holds the source files too, and a play at another scale
// bakes from those (play_pack.c).
//
// A pack is a list of entries. An entry is a file, a table or an image, and its bytes lie in blocks. A block of an
// image is a tile of REDDO2D_PACK_TILE pixels a side, and a block of the others is REDDO2D_PACK_BLOCK bytes. Each block
// packs alone and has a head: its codec, its place, its bytes packed and whole, and the sum of the packed bytes. Thus
// the blocks of an entry unpack at the same time, one on each processor, and a damaged block shows by its sum.
//
// The file has the blocks of each entry in the order that a play asks for them, and the heads of the blocks after them.
// Then come the entries in the order of their names, the names, and the end. The end has a fixed size, and it gives the
// place of the rest. Thus a pack can stand behind the program that plays it.
//
// Each number is the least significant byte first, and each record is at a multiple of 8 bytes. The program maps the
// file and reads the records where they lie (game_pack.c, game_pack_write.c)
#ifndef REDDO2D_GAME_PACK_H
#define REDDO2D_GAME_PACK_H
#include "art.h"
#include "embed_dispatch_layout.h"
#include "graphics/raster/raster.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "reddo2d.h"

typedef struct Reddo2dGamePackCfg Reddo2dGamePackCfg;

// The first eight bytes of the end, and the version of the format. A pack of another version does not open. A change of
// the picture that a bake gives, or of a record here, takes a new version
#define REDDO2D_PACK_MARK "reddopak"
#define REDDO2D_PACK_MARK_BYTES 8u
#define REDDO2D_PACK_VERSION 5u
// the root of the paths of an open pack, which no disk has
#define REDDO2D_PACK_ROOT "pack:/"
#define REDDO2D_PACK_ROOT_BYTES 6u
// the end of the name of a pack
#define REDDO2D_PACK_END ".pack"

// The bytes of a block of a file or a table, and the side of a tile in pixels. Then comes the multiple that a pack
// starts at
#define REDDO2D_PACK_BLOCK 65536u
#define REDDO2D_PACK_TILE 64u
#define REDDO2D_PACK_ALIGNED 64u
// the bytes of a pixel
#define REDDO2D_PACK_PIXEL 4u

// The kinds of an entry: a file of the game, a table of a play, and an image
#define REDDO2D_PACK_FILE 0u
#define REDDO2D_PACK_TABLE 1u
#define REDDO2D_PACK_IMAGE 2u
#define REDDO2D_PACK_KINDS 3u

// The codecs of a block: its bytes as they are, one word again and again, and a block of LZ4
#define REDDO2D_PACK_STORED 0u
#define REDDO2D_PACK_FILL 1u
#define REDDO2D_PACK_LZ4 2u
#define REDDO2D_PACK_CODECS 3u

// The head of a block. `at` is the place of its packed bytes from the start of the pack, and `packed` is their count,
// with their CRC-32 in `sum`. `bytes` is the count of its whole bytes. `word` is the word of REDDO2D_PACK_FILL, which
// has no packed bytes. `x` and `y` are the tile of an image, across and down, and 0 for another entry
typedef struct
{
    embed_u64 at;
    embed_u32 packed;
    embed_u32 sum;
    embed_u32 bytes;
    embed_u32 word;
    embed_u16 x;
    embed_u16 y;
    embed_u32 codec;
} Reddo2dPackBlock;
_Static_assert(EMBED_SIZEOF(Reddo2dPackBlock) == 32u, "the head of a block has 32 bytes in the file");

// An entry. `blocks_at` is the place of the heads of its blocks from the start of the pack, and `blocks` is their
// count. `bytes` is the count of its whole bytes. `name_at` is the place of its name in the names, with `name_bytes`
// bytes.
//
// `scale` and `part` tell the entries of one name apart: the scale of the window, and the page of a sheet or the kind
// of an image. `width` and `height` are those of an image, else 0
typedef struct
{
    embed_u64 blocks_at;
    embed_u64 bytes;
    embed_u32 name_at;
    embed_u32 name_bytes;
    embed_u32 kind;
    embed_u32 scale;
    embed_u32 part;
    embed_u32 width;
    embed_u32 height;
    embed_u32 blocks;
    embed_u32 spare[4];
} Reddo2dPackEntry;
_Static_assert(EMBED_SIZEOF(Reddo2dPackEntry) == 64u, "an entry has 64 bytes in the file");

// The end of a pack. `bytes` counts the whole pack with its end. The entries and then the names lie at their places
// from the start, and `sum` is the CRC-32 of both. `game` is the place of the entry of the `.game` file
typedef struct
{
    unsigned char mark[REDDO2D_PACK_MARK_BYTES];
    embed_u32 version;
    embed_u32 entries;
    embed_u64 bytes;
    embed_u64 entries_at;
    embed_u64 names_at;
    embed_u64 names_bytes;
    embed_u32 sum;
    embed_u32 game;
    embed_u32 spare[2];
} Reddo2dPackEnd;
_Static_assert(EMBED_SIZEOF(Reddo2dPackEnd) == 64u, "the end of a pack has 64 bytes in the file");
_Static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "a program reads the records of a pack where they lie");

// The pack that a program makes. It holds the line that takes the bytes and the place in the pack. Then it holds the
// entries and their names, which grow on the movable tier until the end. Then come the folder of the game with its last
// slash, and the owner of the cells. Last are the answer and the path of the file that gave it
typedef struct
{
    VerbaLinea *line;
    unsigned long long at;
    PlatformText entries;
    PlatformText names;
    char folder[REDDO2D_ART_PATH];
    embed_word folder_bytes;
    const CellOwner *owner;
    unsigned int answer;
    char path[REDDO2D_ART_PATH];
} Reddo2dPacker;

// The pack in the file at `path` opened for the process, and the path of its game into `path_out`, which holds
// `path_room` bytes. The file can have other bytes before the pack. The reads of game_files.h then take each path under
// REDDO2D_PACK_ROOT from the pack. The answer is REDDO2D_READ, or REDDO2D_NAME_UNKNOWN for a file with no pack at its
// end. It is REDDO2D_UNREAD for a damaged pack and for one of another version. A process has one pack open
unsigned int reddo2d_game_pack_opened(const Reddo2dGamePackCfg *args);
// the pack of the process closed, and the files of the disk again
void reddo2d_game_pack_closed(void);
// The entry of the open pack for `kind`, `path`, `scale` and `part`. EMBED_NULL where the pack has none, or where no
// pack is open
const Reddo2dPackEntry *reddo2d_game_pack_found(const Reddo2dGamePackCfg *args);
// The bytes of `entry` unpacked into `out`, which holds `entry->bytes`. An image has its rows one after the other. The
// answer is 1, or 0 for a damaged block
int reddo2d_game_pack_unpacked(const Reddo2dGamePackCfg *args);

// The pack `packer` begun for the game at `path`. Its bytes go to `line`. Until reddo2d_game_pack_ended, each file that
// a read opens goes into the pack, and each put below too
void reddo2d_game_pack_begun(const Reddo2dGamePackCfg *args);
// whether the process makes a pack
int reddo2d_game_pack_making(void);
// An entry put into the pack that the process makes: the `bytes` bytes at `data`, or the raster `raster` for an image.
// An entry that the pack has already stays as it is. A put after a refusal does nothing
void reddo2d_game_pack_put(const Reddo2dGamePackCfg *args);
// The entries, the names and the end of `packer` put to its line, and its cells given back. The count of its entries
// goes into `count_out`. The answer is REDDO2D_READ, or the first refusal with its path in the packer. That is
// REDDO2D_RANGE for a file with a path from the root of a drive, REDDO2D_UNREAD, REDDO2D_TEXT_LONG, or REDDO2D_NO_CELL
unsigned int reddo2d_game_pack_ended(const Reddo2dGamePackCfg *args);
// The name in a pack of `path`, the path of a file from the folder of the game, into `path_out` of REDDO2D_ART_PATH
// bytes. A name has a `/` between two folders. It has no `.`, and a `..` comes at its start alone. The answer is its
// bytes, or REDDO2D_ART_PATH for a name that does not fit
embed_word reddo2d_game_pack_named(const Reddo2dGamePackCfg *args);

struct Reddo2dGamePackCfg
{
    const char *path;
    char *path_out;
    embed_word path_room;
    unsigned int kind;
    unsigned int scale;
    unsigned int part;
    const Reddo2dPackEntry *entry;
    void *out;
    Reddo2dPacker *packer;
    VerbaLinea *line;
    const void *data;
    unsigned long long bytes;
    const Raster *raster;
    const CellOwner *owner;
    unsigned int *count_out;
};

typedef struct
{
    unsigned int (*opened)(const Reddo2dGamePackCfg *args);
    void (*closed)(void);
    const Reddo2dPackEntry *(*found)(const Reddo2dGamePackCfg *args);
    int (*unpacked)(const Reddo2dGamePackCfg *args);
    void (*begun)(const Reddo2dGamePackCfg *args);
    int (*making)(void);
    void (*put)(const Reddo2dGamePackCfg *args);
    unsigned int (*ended)(const Reddo2dGamePackCfg *args);
    embed_word (*named)(const Reddo2dGamePackCfg *args);
} Reddo2dGamePackNs;
EMBED_TABLE_LAYOUT(Reddo2dGamePackNs, opened, closed, found, unpacked, begun, making, put, ended, named);
EMBED_TABLE_STORAGE Reddo2dGamePackNs reddo2d_game_pack EMBED_UNUSED = {
    .opened = reddo2d_game_pack_opened,
    .closed = reddo2d_game_pack_closed,
    .found = reddo2d_game_pack_found,
    .unpacked = reddo2d_game_pack_unpacked,
    .begun = reddo2d_game_pack_begun,
    .making = reddo2d_game_pack_making,
    .put = reddo2d_game_pack_put,
    .ended = reddo2d_game_pack_ended,
    .named = reddo2d_game_pack_named,
};

#endif
