// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_pack_write.c: a pack made (game_pack.h). The program that makes one runs a play. Each file that the play opens
// comes here through game_files.h, and the play puts each sheet and each image that it makes. An entry goes to the file
// at once, and thus the pool holds the blocks of one part of one entry.
//
// A block of one word again and again has no packed bytes. Another block packs with LZ4, which unpacks fast. A block
// that LZ4 does not make smaller stays as it is
#include "cellularum_laboro/cellularum_laboro.h"
#include "codecs/lz4/lz4_block.h"
#include "codecs/zip/zip.h"
#include "game_files.h"
#include "game_pack.h"
#include "memoria_operor/memoria_operor.h"

// the blocks that pack at the same time, whose bytes one cell holds
#define PACKER_BATCH 64u
// The room of a block in that cell: its whole bytes, then its LZ4. A pack of more bytes than the whole ones does not
// fit
#define PACKER_ROOM (2u * REDDO2D_PACK_BLOCK)
// LZ4 takes a block where it saves more than one part of this many
#define PACKER_SAVED 16u
// the most entries of a pack, and the most bytes of all their names
#define PACKER_ENTRIES 65536ULL
#define PACKER_NAMES (PACKER_ENTRIES * 256ULL)

// The pack that the process makes, EMBED_NULL for none. One command makes one pack, and the holder of the files has no
// context of its own
static Reddo2dPacker *s_packer;

// A pack of the blocks of one entry: its bytes or its raster, its kind and its whole bytes. Then come the first block
// of the batch, and the cell of the batch. Last are the heads of its blocks
typedef struct
{
    const unsigned char *data;
    const Raster *raster;
    unsigned int kind;
    unsigned long long bytes;
    unsigned long long first;
    unsigned char *room;
    Reddo2dPackBlock *heads;
} PackBatch;

// the parts of `size` that hold `whole`
static unsigned long long packer_parts(unsigned long long whole, unsigned long long size)
{
    return (whole / size) + (((whole % size) != 0ULL) ? 1ULL : 0ULL);
}

// The whole bytes of the block `item` put at the start of its room, and its place and their count into `head`. A tile
// has its rows one after the other
static void packer_block_gathered(const PackBatch *batch, unsigned long long item, Reddo2dPackBlock *head,
                                  unsigned char *whole)
{
    *head = (Reddo2dPackBlock){0};
    if (batch->kind != REDDO2D_PACK_IMAGE)
    {
        const unsigned long long from = item * REDDO2D_PACK_BLOCK;
        const unsigned long long left = batch->bytes - from;
        // a block is REDDO2D_PACK_BLOCK bytes at most
        head->bytes = (embed_u32)((left < REDDO2D_PACK_BLOCK) ? left : REDDO2D_PACK_BLOCK);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = whole, .src = batch->data + from, .bytes = head->bytes);
        return;
    }
    const Raster *const raster = batch->raster;
    const unsigned long long across = packer_parts(raster->width, REDDO2D_PACK_TILE);
    // the tiles of a raster of the pool are below 65536 each way
    head->x = (embed_u16)(item % across);
    head->y = (embed_u16)(item / across);
    const unsigned int left = head->x * REDDO2D_PACK_TILE;
    const unsigned int top = head->y * REDDO2D_PACK_TILE;
    const unsigned int width =
        ((raster->width - left) < REDDO2D_PACK_TILE) ? (raster->width - left) : REDDO2D_PACK_TILE;
    const unsigned int height =
        ((raster->height - top) < REDDO2D_PACK_TILE) ? (raster->height - top) : REDDO2D_PACK_TILE;
    const unsigned int row = width * REDDO2D_PACK_PIXEL;
    for (unsigned int down = 0u; down < height; down += 1u)
    {
        // the pixel is inside the raster, whose pixels fit a size
        const embed_word at = ((embed_word)(top + down) * raster->width) + left;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = whole + ((embed_word)down * row), .src = raster->pixels + at,
                   .bytes = row);
    }
    head->bytes = height * row;
}

// whether the `bytes` bytes at `whole` are their first word again and again. They are then the same as themselves one
// word on
static int packer_filled(const unsigned char *whole, unsigned int bytes)
{
    return (bytes >= REDDO2D_PACK_PIXEL) && ((bytes % REDDO2D_PACK_PIXEL) == 0u) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = whole, .other = whole + REDDO2D_PACK_PIXEL,
                       .bytes = bytes - REDDO2D_PACK_PIXEL) == 0);
}

// The block `place` of the batch `context` packed in its room, with its codec, its count and its sum in its head. `at`
// of the head is the place of the packed bytes in the room until the batch goes to the file. The answer is 1
static int packer_block_packed(void *context, unsigned long long place)
{
    const PackBatch *const batch = (const PackBatch *)context;
    Reddo2dPackBlock *const head = &batch->heads[batch->first + place];
    unsigned char *const whole = batch->room + (place * PACKER_ROOM);
    packer_block_gathered(batch, batch->first + place, head, whole);
    if (packer_filled(whole, head->bytes))
    {
        head->codec = REDDO2D_PACK_FILL;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &head->word, .src = whole, .bytes = REDDO2D_PACK_PIXEL);
        return 1;
    }
    const EngineBytesRequest request = {
        .in = whole, .in_bytes = head->bytes, .out = whole + REDDO2D_PACK_BLOCK, .out_capacity = head->bytes};
    const long long got = lz4_encode(&request);
    // a block of LZ4 has a token at least, and it fits its room
    const int saves = (got > 0LL) && (got < (long long)(head->bytes - (head->bytes / PACKER_SAVED)));
    head->codec = saves ? REDDO2D_PACK_LZ4 : REDDO2D_PACK_STORED;
    head->packed = saves ? (embed_u32)got : head->bytes;
    head->at = saves ? REDDO2D_PACK_BLOCK : 0ULL;
    // the sum has 32 bits
    head->sum = (embed_u32)zip_crc32(whole + head->at, head->packed);
    return 1;
}

// `bytes` bytes at `data` put to the file of the pack
static void packer_put(Reddo2dPacker *packer, const void *data, unsigned long long bytes)
{
    // Explicit cast reads the bytes as those of a text, which a line takes. They are in memory and fit a size
    (void)mmgr_line_put_n(packer->line, (const char *)data, (embed_word)bytes);
    packer->at += bytes;
}

// zeros put to the file up to the next multiple of `multiple`
static void packer_aligned(Reddo2dPacker *packer, unsigned int multiple)
{
    static const unsigned char s_zeros[REDDO2D_PACK_ALIGNED] = {0u};
    const unsigned long long over = packer->at % multiple;
    packer_put(packer, s_zeros, (over != 0ULL) ? (multiple - over) : 0ULL);
}

// the refusal `answer` of `path` kept, where the pack has none yet
static void packer_refused(Reddo2dPacker *packer, unsigned int answer, const char *path)
{
    if (packer->answer == REDDO2D_READ)
    {
        packer->answer = answer;
        EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = packer->path, .src = path, .cap = REDDO2D_ART_PATH);
    }
}

// The name in the pack of the file at `path` into `name`, and its bytes as the answer. A path that does not start in
// the folder of the game, or a name that does not fit, is a refusal and 0
static embed_word packer_named(Reddo2dPacker *packer, const char *path, char *name)
{
    const int under = (packer->folder_bytes == 0u) ? !EMBED_CALL(reddo2d_art.rooted, Reddo2dArtCfg, .images = path)
                                                   : EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = path,
                                                                .cap = REDDO2D_ART_PATH, .other = packer->folder);
    if (!under)
    {
        packer_refused(packer, REDDO2D_RANGE, path);
        return 0u;
    }
    const embed_word bytes =
        EMBED_CALL(reddo2d_game_pack.named, Reddo2dGamePackCfg, .path = path + packer->folder_bytes, .path_out = name);
    if ((bytes == 0u) || (bytes >= REDDO2D_ART_PATH))
    {
        packer_refused(packer, REDDO2D_TEXT_LONG, path);
        return 0u;
    }
    return bytes;
}

// the entries that the pack has so far
static embed_word packer_count(const Reddo2dPacker *packer)
{
    return (embed_word)(platform_text_size(&packer->entries) / EMBED_SIZEOF(Reddo2dPackEntry));
}

// Whether the pack has the entry `entry` with the name `name` already. The entries are in the order of their puts until
// the end, and a game has few. Thus the search goes over each of them
static int packer_has(Reddo2dPacker *packer, const Reddo2dPackEntry *entry, const char *name)
{
    // Explicit cast reads the records that the puts below wrote into the text, whose cell is at a multiple of 8 bytes
    const Reddo2dPackEntry *const entries =
        (const Reddo2dPackEntry *)(const void *)platform_text_bytes(&packer->entries);
    const char *const names = platform_text_bytes(&packer->names);
    const embed_word count = packer_count(packer);
    int has = 0;
    for (embed_word at = 0u; !has && (at < count); at += 1u)
    {
        const Reddo2dPackEntry *const other = &entries[at];
        has = (other->name_bytes == entry->name_bytes) && (other->kind == entry->kind) &&
              (other->scale == entry->scale) && (other->part == entry->part) &&
              (EMBED_CALL(memor.cmp, MemoriaCfg, .src = names + other->name_at, .other = name,
                          .bytes = entry->name_bytes) == 0);
    }
    return has;
}

// The blocks of `entry` packed a batch at a time and put to the file, then their heads. 1, or 0 where the pool has no
// cell
static int packer_blocks_put(Reddo2dPacker *packer, Reddo2dPackEntry *entry, const void *data, const Raster *raster)
{
    const embed_word heads = (embed_word)entry->blocks * EMBED_SIZEOF(Reddo2dPackBlock);
    const unsigned int most = (entry->blocks < PACKER_BATCH) ? entry->blocks : PACKER_BATCH;
    // the heads come first, and thus the rooms start at a multiple of 8 bytes too
    unsigned char *const cell = (unsigned char *)g_platform_guard->temporary_buf_alloc(
        heads + ((embed_word)most * PACKER_ROOM) + 8u, packer->owner);
    if (cell == EMBED_NULL)
    {
        return 0;
    }
    PackBatch batch = {.data = data,
                       .raster = raster,
                       .kind = entry->kind,
                       .bytes = entry->bytes,
                       .room = cell + heads,
                       .heads = (Reddo2dPackBlock *)(void *)cell};
    for (; batch.first < entry->blocks; batch.first += most)
    {
        const unsigned long long left = entry->blocks - batch.first;
        const unsigned long long count = (left < most) ? left : most;
        (void)platform_each(count, platform_processors(), packer_block_packed, &batch);
        for (unsigned long long at = 0ULL; at < count; at += 1ULL)
        {
            Reddo2dPackBlock *const head = &batch.heads[batch.first + at];
            const unsigned char *const packed = batch.room + (at * PACKER_ROOM) + head->at;
            head->at = packer->at;
            packer_put(packer, packed, head->packed);
        }
    }
    packer_aligned(packer, EMBED_SIZEOF(embed_u64));
    entry->blocks_at = packer->at;
    packer_put(packer, batch.heads, heads);
    g_platform_guard->buf_release(cell, packer->owner);
    return 1;
}

void reddo2d_game_pack_put(const Reddo2dGamePackCfg *args)
{
    Reddo2dPacker *const packer = s_packer;
    char name[REDDO2D_ART_PATH];
    if ((packer == EMBED_NULL) || (packer->answer != REDDO2D_READ))
    {
        return;
    }
    const embed_word bytes = packer_named(packer, args->path, name);
    const int image = args->kind == REDDO2D_PACK_IMAGE;
    const unsigned int width = image ? args->raster->width : 0u;
    const unsigned int height = image ? args->raster->height : 0u;
    // the names are PACKER_NAMES bytes at most, and a name is below REDDO2D_ART_PATH
    Reddo2dPackEntry entry = {.bytes = image ? ((unsigned long long)width * height * REDDO2D_PACK_PIXEL) : args->bytes,
                              .name_at = (embed_u32)platform_text_size(&packer->names),
                              .name_bytes = (embed_u32)bytes,
                              .kind = args->kind,
                              .scale = args->scale,
                              .part = args->part,
                              .width = width,
                              .height = height};
    if ((bytes == 0u) || packer_has(packer, &entry, name))
    {
        return;
    }
    const unsigned long long blocks =
        image ? (packer_parts(width, REDDO2D_PACK_TILE) * packer_parts(height, REDDO2D_PACK_TILE))
              : packer_parts(entry.bytes, REDDO2D_PACK_BLOCK);
    // the bytes of an entry are in memory, and thus its blocks fit 32 bits
    entry.blocks = (embed_u32)blocks;
    if (!packer_blocks_put(packer, &entry, args->data, args->raster))
    {
        packer_refused(packer, REDDO2D_NO_CELL, args->path);
        return;
    }
    // Explicit cast puts the record as its bytes
    (void)mmgr_line_put_n(&packer->entries.line, (const char *)&entry, EMBED_SIZEOF(entry));
    (void)mmgr_line_put_n(&packer->names.line, name, bytes);
}

int reddo2d_game_pack_making(void)
{
    return s_packer != EMBED_NULL;
}

// the file at `path`, which a read of the play opened, put into the pack
static void packer_heard(const char *path)
{
    unsigned long long size = 0ULL;
    const unsigned char *const file = platform_file_mapped(path, &size);
    if (file == EMBED_NULL)
    {
        packer_refused(s_packer, REDDO2D_UNREAD, path);
        return;
    }
    EMBED_CALL(reddo2d_game_pack.put, Reddo2dGamePackCfg, .path = path, .kind = REDDO2D_PACK_FILE, .data = file,
               .bytes = size);
    platform_file_unmapped(file, size);
}

void reddo2d_game_pack_begun(const Reddo2dGamePackCfg *args)
{
    static const Reddo2dGameFilesOver s_files = {.heard = packer_heard};
    Reddo2dPacker *const packer = args->packer;
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->path, .cap = REDDO2D_ART_PATH - 1u);
    const embed_word name =
        EMBED_CALL(cellul.span_not_last, CatenaFinitaCfg, .src = args->path, .cap = length, .other = "/\\");
    EMBED_CALL(memor.set, MemoriaCfg, .dst = packer, .val = 0u, .bytes = EMBED_SIZEOF(Reddo2dPacker));
    packer->line = args->line;
    packer->owner = args->owner;
    packer->folder_bytes = length - name;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = packer->folder, .src = args->path, .bytes = packer->folder_bytes);
    // the two texts grow with each entry of the play, and they outlast each call that puts one
    platform_text_begun(&packer->entries, PACKER_ENTRIES * EMBED_SIZEOF(Reddo2dPackEntry),
                        platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&packer->names, PACKER_NAMES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    s_packer = packer;
    EMBED_CALL(reddo2d_game_files.over, Reddo2dGameFilesCfg, .over = &s_files);
}

// The names of the pack that packer_order reads, as the order of a sort takes no context. One command makes one pack
static const char *s_names;

// the order of two entries: by the bytes of their names, then by their kind, their scale and their part
static int packer_order(const void *left, const void *right)
{
    const Reddo2dPackEntry *const one = (const Reddo2dPackEntry *)left;
    const Reddo2dPackEntry *const other = (const Reddo2dPackEntry *)right;
    const embed_word bytes = (one->name_bytes < other->name_bytes) ? one->name_bytes : other->name_bytes;
    const embed_iword name = EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_names + one->name_at,
                                        .other = s_names + other->name_at, .bytes = bytes);
    const embed_u32 firsts[4] = {one->name_bytes, one->kind, one->scale, one->part};
    const embed_u32 seconds[4] = {other->name_bytes, other->kind, other->scale, other->part};
    int order = (name > 0) - (name < 0);
    for (unsigned int at = 0u; (order == 0) && (at < 4u); at += 1u)
    {
        order = (firsts[at] > seconds[at]) - (firsts[at] < seconds[at]);
    }
    return order;
}

// The `count` entries sorted, then put to the file with the names and the end. The first entry of the puts is the game,
// as a play reads its game first. 1, or 0 where the pool has no cell
static int packer_index_put(Reddo2dPacker *packer, embed_word count)
{
    const embed_word bytes = count * EMBED_SIZEOF(Reddo2dPackEntry);
    Reddo2dPackEntry *const entries =
        (Reddo2dPackEntry *)g_platform_guard->temporary_buf_alloc(2u * bytes, packer->owner);
    if (entries == EMBED_NULL)
    {
        return 0;
    }
    const embed_word names = (embed_word)platform_text_size(&packer->names);
    s_names = platform_text_bytes(&packer->names);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = entries, .src = platform_text_bytes(&packer->entries), .bytes = bytes);
    const embed_u32 game = entries[0].name_at;
    (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = entries, .bytes = EMBED_SIZEOF(Reddo2dPackEntry),
                     .scratch = entries + count, .count = count, .order = packer_order);
    packer_aligned(packer, REDDO2D_PACK_ALIGNED);
    // the count of the entries is PACKER_ENTRIES at most
    Reddo2dPackEnd end = {.version = REDDO2D_PACK_VERSION,
                          .entries = (embed_u32)count,
                          .entries_at = packer->at,
                          .names_at = packer->at + bytes,
                          .names_bytes = names};
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = end.mark, .src = REDDO2D_PACK_MARK, .bytes = REDDO2D_PACK_MARK_BYTES);
    for (unsigned int at = 0u; at < end.entries; at += 1u)
    {
        end.game = (entries[at].name_at == game) ? at : end.game;
    }
    // Explicit casts read the records and the names as their bytes. The sum has 32 bits
    end.sum = (embed_u32)zip_crc32_continue(zip_crc32((const unsigned char *)entries, bytes),
                                            (const unsigned char *)s_names, names);
    packer_put(packer, entries, bytes);
    packer_put(packer, s_names, names);
    packer_aligned(packer, EMBED_SIZEOF(embed_u64));
    end.bytes = packer->at + EMBED_SIZEOF(end);
    packer_put(packer, &end, EMBED_SIZEOF(end));
    s_names = EMBED_NULL;
    g_platform_guard->buf_release(entries, packer->owner);
    return 1;
}

unsigned int reddo2d_game_pack_ended(const Reddo2dGamePackCfg *args)
{
    Reddo2dPacker *const packer = args->packer;
    EMBED_CALL(reddo2d_game_files.over, Reddo2dGameFilesCfg, .over = EMBED_NULL);
    s_packer = EMBED_NULL;
    const embed_word count = packer_count(packer);
    const int kept = mmgr_line_ok(&packer->entries.line) && mmgr_line_ok(&packer->names.line);
    if ((packer->answer == REDDO2D_READ) && (!kept || (count == 0u) || !packer_index_put(packer, count)))
    {
        packer_refused(packer, kept ? ((count == 0u) ? REDDO2D_UNREAD : REDDO2D_NO_CELL) : REDDO2D_TABLE_FULL,
                       packer->folder);
    }
    platform_text_ended(&packer->names);
    platform_text_ended(&packer->entries);
    // the count of the entries is PACKER_ENTRIES at most
    *args->count_out = (unsigned int)count;
    return packer->answer;
}
