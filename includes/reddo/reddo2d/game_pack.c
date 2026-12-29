// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_pack.c: the pack of the process read. The open maps the file, checks each record against the bounds of the pack,
// and takes no cell. A find is a binary search over the entries where they lie. An unpack takes each block alone, and
// a large entry goes to each processor (game_pack.h).
//
// A pack comes from outside the program. Thus the open refuses each record that points out of the pack. The unpack
// checks the sum of each block before its codec reads it
#include "game_pack.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "codecs/lz4/lz4_block.h"
#include "codecs/zip/zip.h"
#include "game_files.h"
#include "memoria_operor/memoria_operor.h"

// the bytes of a row of a whole tile
#define PACK_ROW (REDDO2D_PACK_TILE * REDDO2D_PACK_PIXEL)
// An entry of fewer bytes unpacks on the thread of the call, as a new thread takes longer than its blocks
#define PACK_PARALLEL (512ULL << 10u)
// the tiles that the head of a block counts each way
#define PACK_TILES 65536ULL

// The open pack. It holds the whole file in the map, and its size. Then come the start of the pack in it, its end, its
// entries and its names. The process has one pack, and it stays open while the game plays
typedef struct
{
    const unsigned char *file;
    unsigned long long file_bytes;
    const unsigned char *start;
    const Reddo2dPackEnd *end;
    const Reddo2dPackEntry *entries;
    const char *names;
} OpenPack;

static OpenPack s_pack;

// An unpack of an entry: the entry and the heads of its blocks. Then come where the bytes go, and the block of a file
// or a table that goes to the first of them
typedef struct
{
    const Reddo2dPackEntry *entry;
    const Reddo2dPackBlock *blocks;
    unsigned char *out;
    unsigned long long first;
} PackUnpack;

// a key of a find: the name with its bytes, the kind, the scale and the part
typedef struct
{
    const char *name;
    embed_word bytes;
    unsigned int kind;
    unsigned int scale;
    unsigned int part;
} PackKey;

embed_word reddo2d_game_pack_named(const Reddo2dGamePackCfg *args)
{
    const char *const path = args->path;
    char *const out = args->path_out;
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = REDDO2D_ART_PATH);
    embed_word put = 0u;
    embed_word bytes = 0u;
    for (embed_word at = 0u; at < length; at += bytes + 1u)
    {
        const char *const name = path + at;
        bytes = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = name, .cap = length - at, .other = "/\\");
        const int up = (bytes == 2u) && (name[0] == '.') && (name[1] == '.');
        if ((bytes == 0u) || ((bytes == 1u) && (name[0] == '.')))
        {
            continue;
        }
        const char *const slash =
            (put != 0u) ? EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = out, .cap = put, .byte = '/')
                        : EMBED_NULL;
        // the slash lies inside the name
        const embed_word last = (slash != EMBED_NULL) ? ((embed_word)(slash - out) + 1u) : 0u;
        const int above = ((put - last) == 2u) && (out[last] == '.') && (out[last + 1u] == '.');
        if (up && (put != 0u) && !above)
        {
            // the name before a `..` goes with it
            put = (last != 0u) ? (last - 1u) : 0u;
            continue;
        }
        if ((put + 1u + bytes + 1u) > REDDO2D_ART_PATH)
        {
            return REDDO2D_ART_PATH;
        }
        if (put != 0u)
        {
            out[put] = '/';
            put += 1u;
        }
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out + put, .src = name, .bytes = bytes);
        put += bytes;
    }
    out[put] = '\0';
    return put;
}

// whether the `bytes` bytes from `at` lie in the `whole` bytes of the pack
static int pack_inside(unsigned long long at, unsigned long long bytes, unsigned long long whole)
{
    return (at <= whole) && (bytes <= (whole - at));
}

// the parts of `size` that hold `whole`
static unsigned long long pack_parts(unsigned long long whole, unsigned long long size)
{
    return (whole / size) + (((whole % size) != 0ULL) ? 1ULL : 0ULL);
}

// the blocks that an entry of these sizes has, 0 for an image with no pixel or with too many tiles
static unsigned long long pack_blocks(const Reddo2dPackEntry *entry)
{
    const unsigned long long across = pack_parts(entry->width, REDDO2D_PACK_TILE);
    const unsigned long long down = pack_parts(entry->height, REDDO2D_PACK_TILE);
    const int tiles = (across <= PACK_TILES) && (down <= PACK_TILES);
    return (entry->kind != REDDO2D_PACK_IMAGE) ? pack_parts(entry->bytes, REDDO2D_PACK_BLOCK)
                                               : (tiles ? (across * down) : 0ULL);
}

// The order of the entry `entry` and `key`: below 0 where the entry comes first, 0 where the two are the same, else
// above 0
static int pack_order(const Reddo2dPackEntry *entry, const char *names, const PackKey *key)
{
    const embed_word bytes = (entry->name_bytes < key->bytes) ? entry->name_bytes : key->bytes;
    const embed_iword name =
        EMBED_CALL(memor.cmp, MemoriaCfg, .src = names + entry->name_at, .other = key->name, .bytes = bytes);
    const unsigned long long one[4] = {entry->name_bytes, entry->kind, entry->scale, entry->part};
    const unsigned long long other[4] = {key->bytes, key->kind, key->scale, key->part};
    int order = (name > 0) - (name < 0);
    for (unsigned int at = 0u; (order == 0) && (at < 4u); at += 1u)
    {
        order = (one[at] > other[at]) - (one[at] < other[at]);
    }
    return order;
}

// Whether the entry `at` of the pack at `start` stays in the bounds of the pack, with a name that a path can have. It
// must also come after the entry before it
static int pack_entry_whole(const unsigned char *start, const Reddo2dPackEnd *end, const Reddo2dPackEntry *entries,
                            unsigned int at)
{
    const Reddo2dPackEntry *const entry = &entries[at];
    // Explicit cast reads the bytes of the names as a text
    const char *const names = (const char *)start + end->names_at;
    const int bounds =
        (entry->kind < REDDO2D_PACK_KINDS) && (entry->name_bytes < REDDO2D_ART_PATH) &&
        pack_inside(entry->name_at, entry->name_bytes, end->names_bytes) &&
        ((entry->blocks_at % EMBED_SIZEOF(embed_u64)) == 0ULL) &&
        pack_inside(entry->blocks_at, (unsigned long long)entry->blocks * EMBED_SIZEOF(Reddo2dPackBlock), end->bytes) &&
        (pack_blocks(entry) == entry->blocks);
    // a side of an image with whole bounds is 2^22 pixels at most, and its bytes fit 64 bits
    const int sized =
        bounds && ((entry->kind != REDDO2D_PACK_IMAGE) ||
                   ((entry->blocks != 0u) &&
                    (entry->bytes == ((unsigned long long)entry->width * entry->height * REDDO2D_PACK_PIXEL))));
    if (!sized || (at == 0u))
    {
        return sized;
    }
    const PackKey key = {names + entry->name_at, entry->name_bytes, entry->kind, entry->scale, entry->part};
    return pack_order(&entries[at - 1u], names, &key) < 0;
}

// The pack at the end of the `size` bytes at `file` into `pack`. The answer is as for reddo2d_game_pack_opened
static unsigned int pack_mapped(OpenPack *pack, const unsigned char *file, unsigned long long size)
{
    const unsigned long long ends = EMBED_SIZEOF(Reddo2dPackEnd);
    if ((size < ends) || ((size % EMBED_SIZEOF(embed_u64)) != 0ULL))
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    // Explicit cast reads the end where it lies, at a multiple of 8 bytes in a map that starts at a page
    const Reddo2dPackEnd *const end = (const Reddo2dPackEnd *)(const void *)(file + size - ends);
    if (EMBED_CALL(memor.cmp, MemoriaCfg, .src = end->mark, .other = REDDO2D_PACK_MARK,
                   .bytes = REDDO2D_PACK_MARK_BYTES) != 0)
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    const unsigned long long entries = (unsigned long long)end->entries * EMBED_SIZEOF(Reddo2dPackEntry);
    if ((end->version != REDDO2D_PACK_VERSION) || (end->bytes > size) ||
        ((end->bytes % EMBED_SIZEOF(embed_u64)) != 0ULL) || ((end->entries_at % EMBED_SIZEOF(embed_u64)) != 0ULL) ||
        !pack_inside(end->entries_at, entries, end->bytes) || (end->names_at != (end->entries_at + entries)) ||
        !pack_inside(end->names_at, end->names_bytes, end->bytes) || (end->game >= end->entries))
    {
        return REDDO2D_UNREAD;
    }
    const unsigned char *const start = file + size - end->bytes;
    // Explicit cast reads the entries where they lie, at a multiple of 8 bytes as checked
    const Reddo2dPackEntry *const read = (const Reddo2dPackEntry *)(const void *)(start + end->entries_at);
    int whole = zip_crc32(start + end->entries_at, entries + end->names_bytes) == end->sum;
    for (unsigned int at = 0u; whole && (at < end->entries); at += 1u)
    {
        whole = pack_entry_whole(start, end, read, at);
    }
    // Explicit cast reads the bytes of the names as a text
    *pack = (OpenPack){file, size, start, end, read, (const char *)start + end->names_at};
    return (whole && (read[end->game].kind == REDDO2D_PACK_FILE)) ? REDDO2D_READ : REDDO2D_UNREAD;
}

// the place of the first entry that does not come before `key`
static unsigned int pack_from(const PackKey *key)
{
    unsigned int low = 0u;
    unsigned int high = s_pack.end->entries;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = pack_order(&s_pack.entries[middle], s_pack.names, key) < 0;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    return low;
}

// whether `path` is under the root of the pack
static int pack_holds(const char *path)
{
    return EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = path, .cap = REDDO2D_ART_PATH, .other = REDDO2D_PACK_ROOT);
}

const Reddo2dPackEntry *reddo2d_game_pack_found(const Reddo2dGamePackCfg *args)
{
    if ((s_pack.end == EMBED_NULL) || !pack_holds(args->path))
    {
        return EMBED_NULL;
    }
    char name[REDDO2D_ART_PATH];
    const embed_word bytes = EMBED_CALL(reddo2d_game_pack.named, Reddo2dGamePackCfg,
                                        .path = args->path + REDDO2D_PACK_ROOT_BYTES, .path_out = name);
    const PackKey key = {name, bytes, args->kind, args->scale, args->part};
    const unsigned int at = (bytes < REDDO2D_ART_PATH) ? pack_from(&key) : s_pack.end->entries;
    const int found = (at < s_pack.end->entries) && (pack_order(&s_pack.entries[at], s_pack.names, &key) == 0);
    return found ? &s_pack.entries[at] : EMBED_NULL;
}

// The whole bytes of `block`, of LZ4 or as they are, into `out`, its packed bytes at `packed`. 1, or 0 where LZ4
// refuses them
static int pack_block_decoded(const Reddo2dPackBlock *block, const unsigned char *packed, unsigned char *out)
{
    const EngineBytesRequest request = {
        .in = packed, .in_bytes = block->packed, .out = out, .out_capacity = block->bytes};
    if (block->codec == REDDO2D_PACK_LZ4)
    {
        return lz4_decode(&request) == (long long)block->bytes;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out, .src = packed, .bytes = block->bytes);
    return 1;
}

// `bytes` bytes at `out` filled with the word `word`, a multiple of its four bytes
static void pack_filled(unsigned char *out, unsigned int bytes, embed_u32 word)
{
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out, .src = &word, .bytes = REDDO2D_PACK_PIXEL);
    for (unsigned int put = REDDO2D_PACK_PIXEL; put < bytes;)
    {
        // each copy doubles the bytes that are there
        const unsigned int count = (put < (bytes - put)) ? put : (bytes - put);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out + put, .src = out, .bytes = count);
        put += count;
    }
}

// The tile of `block`, `width` by `height` pixels, put into the image of `unpack`. 1, or 0 where the codec refuses. A
// tile with its bytes as they are goes from the pack into the image, and one of one word needs one row
static int pack_tile_put(const PackUnpack *unpack, const Reddo2dPackBlock *block, const unsigned char *packed,
                         unsigned int width, unsigned int height)
{
    unsigned char tile[REDDO2D_PACK_TILE * PACK_ROW];
    const embed_word pitch = (embed_word)unpack->entry->width * REDDO2D_PACK_PIXEL;
    const unsigned int row = width * REDDO2D_PACK_PIXEL;
    unsigned char *const to =
        unpack->out + ((embed_word)block->y * REDDO2D_PACK_TILE * pitch) + ((embed_word)block->x * PACK_ROW);
    const int fill = block->codec == REDDO2D_PACK_FILL;
    const int stored = block->codec == REDDO2D_PACK_STORED;
    const unsigned char *const from = stored ? packed : tile;
    if (fill)
    {
        pack_filled(tile, row, block->word);
    }
    else if (!stored && !pack_block_decoded(block, packed, tile))
    {
        return 0;
    }
    for (unsigned int down = 0u; down < height; down += 1u)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = to + (down * pitch), .src = from + (fill ? 0u : (down * row)),
                   .bytes = row);
    }
    return 1;
}

// Whether the packed bytes of `block`, a block of `bytes` whole bytes, are those of its codec, inside the pack, with
// their sum
static int pack_block_whole(const Reddo2dPackBlock *block, unsigned long long bytes)
{
    const int packs = (block->codec == REDDO2D_PACK_FILL)
                          ? ((block->packed == 0u) && ((bytes % REDDO2D_PACK_PIXEL) == 0ULL))
                      : (block->codec == REDDO2D_PACK_STORED) ? (block->packed == bytes)
                                                              : (block->codec < REDDO2D_PACK_CODECS);
    return packs && (block->bytes == bytes) && pack_inside(block->at, block->packed, s_pack.end->bytes) &&
           (zip_crc32(s_pack.start + block->at, block->packed) == block->sum);
}

// The block `item` of the unpack `context`. Its head must have the place and the bytes that its number gives. 1, or 0
// for a damaged block
static int pack_block_unpacked(void *context, unsigned long long item)
{
    const PackUnpack *const unpack = (const PackUnpack *)context;
    const Reddo2dPackEntry *const entry = unpack->entry;
    const Reddo2dPackBlock *const block = &unpack->blocks[item];
    if (entry->kind == REDDO2D_PACK_IMAGE)
    {
        const unsigned long long across = pack_parts(entry->width, REDDO2D_PACK_TILE);
        // a tile is below 65536 each way, as the open checked
        const unsigned int x = (unsigned int)(item % across);
        const unsigned int y = (unsigned int)(item / across);
        const unsigned int right = entry->width - (x * REDDO2D_PACK_TILE);
        const unsigned int below = entry->height - (y * REDDO2D_PACK_TILE);
        const unsigned int width = (right < REDDO2D_PACK_TILE) ? right : REDDO2D_PACK_TILE;
        const unsigned int height = (below < REDDO2D_PACK_TILE) ? below : REDDO2D_PACK_TILE;
        return (block->x == x) && (block->y == y) &&
               pack_block_whole(block, (unsigned long long)width * height * REDDO2D_PACK_PIXEL) &&
               pack_tile_put(unpack, block, s_pack.start + block->at, width, height);
    }
    const unsigned long long left = entry->bytes - (item * REDDO2D_PACK_BLOCK);
    unsigned char *const out = unpack->out + ((item - unpack->first) * REDDO2D_PACK_BLOCK);
    if (!pack_block_whole(block, (left < REDDO2D_PACK_BLOCK) ? left : REDDO2D_PACK_BLOCK))
    {
        return 0;
    }
    if (block->codec == REDDO2D_PACK_FILL)
    {
        pack_filled(out, block->bytes, block->word);
        return 1;
    }
    return pack_block_decoded(block, s_pack.start + block->at, out);
}

// the heads of the blocks of `entry`
static const Reddo2dPackBlock *pack_heads(const Reddo2dPackEntry *entry)
{
    // Explicit cast reads the heads where they lie, at a multiple of 8 bytes as the open checked
    return (const Reddo2dPackBlock *)(const void *)(s_pack.start + entry->blocks_at);
}

int reddo2d_game_pack_unpacked(const Reddo2dGamePackCfg *args)
{
    PackUnpack unpack = {args->entry, pack_heads(args->entry), args->out, 0ULL};
    const unsigned long long workers = (args->entry->bytes < PACK_PARALLEL) ? 1ULL : platform_processors();
    return platform_each(args->entry->blocks, workers, pack_block_unpacked, &unpack);
}

// the entry of the file at the path of `args`, EMBED_NULL for none
static const Reddo2dPackEntry *pack_file(const Reddo2dGameFilesCfg *args)
{
    return EMBED_CALL(reddo2d_game_pack.found, Reddo2dGamePackCfg, .path = args->path, .kind = REDDO2D_PACK_FILE);
}

static int pack_size(const Reddo2dGameFilesCfg *args)
{
    const Reddo2dPackEntry *const entry = pack_file(args);
    *args->bytes_out = (entry != EMBED_NULL) ? entry->bytes : 0ULL;
    return entry != EMBED_NULL;
}

static int pack_read(const Reddo2dGameFilesCfg *args)
{
    const Reddo2dPackEntry *const entry = pack_file(args);
    const int read = (entry != EMBED_NULL) && (entry->bytes <= args->capacity) &&
                     EMBED_CALL(reddo2d_game_pack.unpacked, Reddo2dGamePackCfg, .entry = entry, .out = args->out);
    *args->bytes_out = read ? entry->bytes : 0ULL;
    return read;
}

// A piece of a file, through the blocks that hold it. The read of the head of an image asks for the first block alone
static int pack_read_at(const Reddo2dGameFilesCfg *args)
{
    const Reddo2dPackEntry *const entry = pack_file(args);
    *args->bytes_out = 0ULL;
    if (entry == EMBED_NULL)
    {
        return 0;
    }
    const unsigned long long from = (args->from < entry->bytes) ? args->from : entry->bytes;
    const unsigned long long left = entry->bytes - from;
    const unsigned long long count = (args->capacity < left) ? args->capacity : left;
    unsigned char *const cell =
        (unsigned char *)platform_cell_taken(REDDO2D_PACK_BLOCK, platform_place_g_view_owner, PLATFORM_TIER_TEMPORARY);
    int read = cell != EMBED_NULL;
    for (unsigned long long done = 0ULL; read && (done < count);)
    {
        const unsigned long long item = (from + done) / REDDO2D_PACK_BLOCK;
        const unsigned long long inside = (from + done) % REDDO2D_PACK_BLOCK;
        const unsigned long long rest = REDDO2D_PACK_BLOCK - inside;
        const unsigned long long piece = (rest < (count - done)) ? rest : (count - done);
        PackUnpack unpack = {entry, pack_heads(entry), cell, item};
        read = pack_block_unpacked(&unpack, item);
        if (read)
        {
            // Explicit casts step through the room of the caller by its bytes. The piece is one block at most
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = (unsigned char *)args->out + done, .src = cell + inside,
                       .bytes = (embed_word)piece);
            done += piece;
        }
    }
    if (cell != EMBED_NULL)
    {
        platform_cell_released(cell, platform_place_g_view_owner);
    }
    *args->bytes_out = read ? count : 0ULL;
    return read;
}

// The files of the folder at the path of `args`. Those of one folder stand together in the order of the names, and thus
// an inner folder comes once, at the first of its files
static int pack_listed(const Reddo2dGameFilesCfg *args)
{
    char name[REDDO2D_ART_PATH + 1u];
    embed_word bytes = EMBED_CALL(reddo2d_game_pack.named, Reddo2dGamePackCfg,
                                  .path = args->path + REDDO2D_PACK_ROOT_BYTES, .path_out = name);
    if (bytes >= REDDO2D_ART_PATH)
    {
        return 0;
    }
    if (bytes != 0u)
    {
        name[bytes] = '/';
        bytes += 1u;
    }
    char inner[REDDO2D_ART_PATH] = "";
    const PackKey key = {name, bytes, 0u, 0u, 0u};
    int there = bytes == 0u;
    int inside = 1;
    for (unsigned int at = pack_from(&key); inside && (at < s_pack.end->entries); at += 1u)
    {
        const Reddo2dPackEntry *const entry = &s_pack.entries[at];
        const char *const whole = s_pack.names + entry->name_at;
        inside = (entry->name_bytes > bytes) &&
                 (EMBED_CALL(memor.cmp, MemoriaCfg, .src = whole, .other = name, .bytes = bytes) == 0);
        if (!inside || (entry->kind != REDDO2D_PACK_FILE))
        {
            continue;
        }
        const char *const rest = whole + bytes;
        const embed_word left = entry->name_bytes - bytes;
        const embed_word part = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = rest, .cap = left, .other = "/");
        const int again = (inner[part] == '\0') &&
                          (EMBED_CALL(memor.cmp, MemoriaCfg, .src = inner, .other = rest, .bytes = part) == 0);
        const int above = (part == 2u) && (rest[0] == '.') && (rest[1] == '.');
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = inner, .src = rest, .bytes = part);
        inner[part] = '\0';
        there = 1;
        if (!again && !above)
        {
            args->each(args->context, inner, part < left);
        }
    }
    return there;
}

unsigned int reddo2d_game_pack_opened(const Reddo2dGamePackCfg *args)
{
    static const Reddo2dGameFilesOver s_files = {
        .holds = pack_holds, .size = pack_size, .read = pack_read, .read_at = pack_read_at, .listed = pack_listed};
    unsigned long long size = 0ULL;
    const unsigned char *const file = platform_file_mapped(args->path, &size);
    if (file == EMBED_NULL)
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    OpenPack pack = {0};
    unsigned int answer = pack_mapped(&pack, file, size);
    if (answer == REDDO2D_READ)
    {
        const Reddo2dPackEntry *const game = &pack.entries[pack.end->game];
        VerbaLinea line = mmgr_line_over(args->path_out, args->path_room);
        mmgr_line_put(&line, REDDO2D_PACK_ROOT);
        (void)mmgr_line_put_n(&line, pack.names + game->name_at, game->name_bytes);
        answer = (mmgr_line_finish(&line) != 0u) ? REDDO2D_READ : REDDO2D_TEXT_LONG;
    }
    if (answer != REDDO2D_READ)
    {
        platform_file_unmapped(file, size);
        return answer;
    }
    s_pack = pack;
    EMBED_CALL(reddo2d_game_files.over, Reddo2dGameFilesCfg, .over = &s_files);
    return REDDO2D_READ;
}

void reddo2d_game_pack_closed(void)
{
    if (s_pack.file != EMBED_NULL)
    {
        EMBED_CALL(reddo2d_game_files.over, Reddo2dGameFilesCfg, .over = EMBED_NULL);
        platform_file_unmapped(s_pack.file, s_pack.file_bytes);
        s_pack = (OpenPack){0};
    }
}
