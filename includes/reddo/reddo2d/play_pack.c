// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// play_pack.c: what a play takes from an open pack in place of its own work. It is also what a play puts into a pack
// that the program makes (game_pack.h). That is the sheet of a baked skeleton and the raster of an image, each at one
// scale.
//
// The sheet of a skeleton is a table and some images, all with the path of the skeleton and the scale. The table has a
// head, the regions, the pages and the live limbs, in the records of this program. The head holds the size of each
// record, and a play leaves a table of other sizes. The images are the pages, and the normal maps and the masks after
// them
#include "game_pack.h"
#include "memoria_operor/memoria_operor.h"
#include "play_internal.h"

// the part of the table of a sheet, that of its first page, and the parts from one kind of image to the next
#define PACK_PART_TABLE 0u
#define PACK_PART_PAGE 0u
#define PACK_PART_KIND 65536u
// the largest scale of a pack, one for each bit of the word of the scales
#define PACK_SCALES 32u
// the pixels that the title of a window and the taskbar take from the height of a monitor
#define PACK_BARS 80u

_Static_assert(REDDO2D_PAGES <= PACK_PART_KIND, "each page of a sheet has a part of its own");

// The head of the table of a sheet: the bytes of a region, of a page and of the live limbs. Then come the counts of the
// regions, the pages, the capsules, the frames and the slots
typedef struct
{
    embed_u32 region_bytes;
    embed_u32 page_bytes;
    embed_u64 live_bytes;
    embed_u32 regions;
    embed_u32 pages;
    embed_u32 capsules;
    embed_u32 frames;
    embed_u32 slots;
    embed_u32 spare;
} PackSheet;
_Static_assert((EMBED_SIZEOF(PackSheet) % 8u) == 0u, "the records after the head start at a multiple of 8 bytes");

// the bytes of the live limbs that `sheet` counts, 0 for a skeleton that does not play live
static unsigned long long pack_live_bytes(const PackSheet *sheet)
{
    return (sheet->frames == 0u) ? 0ULL
                                 : EMBED_CALL(reddo2d_live.bytes, Reddo2dLiveCfg, .capsules = sheet->capsules,
                                              .frames = sheet->frames, .slots = sheet->slots);
}

// the part of the page `page` of the companion `kind`
static unsigned int pack_companion_part(unsigned int kind, unsigned int page)
{
    return ((kind + 1u) * PACK_PART_KIND) + page;
}

void play_pack_sheet_put(const PlayPackCfg *args)
{
    const Reddo2dSheet *const sheet = args->sheet_read;
    if (!reddo2d_game_pack.making())
    {
        return;
    }
    PackSheet head = {.region_bytes = EMBED_SIZEOF(Reddo2dAtlasRegion),
                      .page_bytes = EMBED_SIZEOF(Reddo2dAtlasPage),
                      .regions = sheet->atlas.regions_count,
                      .pages = sheet->atlas.pages_count,
                      .capsules = sheet->live.capsules_count,
                      .frames = (sheet->live_cell != EMBED_NULL) ? sheet->live.frames : 0u,
                      .slots = sheet->live.slots};
    head.live_bytes = pack_live_bytes(&head);
    const embed_word regions = (embed_word)head.regions * EMBED_SIZEOF(Reddo2dAtlasRegion);
    const embed_word pages = (embed_word)head.pages * EMBED_SIZEOF(Reddo2dAtlasPage);
    // the records of one bake are in the pool now, and thus the bytes of their copy fit a size
    const embed_word live = (embed_word)head.live_bytes;
    const embed_word bytes = EMBED_SIZEOF(head) + regions + pages + live;
    unsigned char *const cell = (unsigned char *)g_platform_guard->temporary_buf_alloc(bytes, args->owner);
    if (cell == EMBED_NULL)
    {
        // a sheet with no place in the pack bakes in the player
        return;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = cell, .src = &head, .bytes = EMBED_SIZEOF(head));
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = cell + EMBED_SIZEOF(head), .src = sheet->atlas.regions, .bytes = regions);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = cell + EMBED_SIZEOF(head) + regions, .src = sheet->atlas.pages,
               .bytes = pages);
    if (live != 0u)
    {
        // the tables of the limbs lie in one cell, the capsules first, as reddo2d_live_laid lays them
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = cell + EMBED_SIZEOF(head) + regions + pages,
                   .src = sheet->live.capsules, .bytes = live);
    }
    EMBED_CALL(reddo2d_game_pack.put, Reddo2dGamePackCfg, .path = args->path, .kind = REDDO2D_PACK_TABLE,
               .scale = args->scale, .part = PACK_PART_TABLE, .data = cell, .bytes = bytes);
    g_platform_guard->buf_release(cell, args->owner);
    for (unsigned int page = 0u; page < head.pages; page += 1u)
    {
        EMBED_CALL(reddo2d_game_pack.put, Reddo2dGamePackCfg, .path = args->path, .kind = REDDO2D_PACK_IMAGE,
                   .scale = args->scale, .part = PACK_PART_PAGE + page, .raster = &args->pages[page]);
    }
}

void play_pack_companion_put(const PlayPackCfg *args)
{
    if (reddo2d_game_pack.making())
    {
        EMBED_CALL(reddo2d_game_pack.put, Reddo2dGamePackCfg, .path = args->path, .kind = REDDO2D_PACK_IMAGE,
                   .scale = args->scale, .part = pack_companion_part(args->kind, args->page), .raster = args->raster);
    }
}

// The image `part` of the sheet at the path of `args` unpacked into a cell of its own. The cell is persistent, as the
// compositor reads its pixels while the play lasts. The answer is REDDO2D_READ, REDDO2D_NONE where the pack has no such
// image, REDDO2D_NO_CELL, or REDDO2D_UNREAD
static unsigned int pack_page_taken(const PlayPackCfg *args, unsigned int part, Raster *raster)
{
    const Reddo2dPackEntry *const entry = EMBED_CALL(reddo2d_game_pack.found, Reddo2dGamePackCfg, .path = args->path,
                                                     .kind = REDDO2D_PACK_IMAGE, .scale = args->scale, .part = part);
    if (entry == EMBED_NULL)
    {
        return REDDO2D_NONE;
    }
    if (entry->bytes > ((unsigned long long)PLAY_DRAWN_PIXELS * EMBED_SIZEOF(Color)))
    {
        return REDDO2D_UNREAD;
    }
    // the bytes are inside the bound of a drawn image, and fit a size
    Color *const pixels = (Color *)g_platform_guard->persistent_buf_alloc((embed_word)entry->bytes, args->owner);
    if (pixels == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    if (!EMBED_CALL(reddo2d_game_pack.unpacked, Reddo2dGamePackCfg, .entry = entry, .out = pixels))
    {
        g_platform_guard->buf_release(pixels, args->owner);
        return REDDO2D_UNREAD;
    }
    *raster = (Raster){.width = entry->width, .height = entry->height, .pixels = pixels};
    return REDDO2D_READ;
}

// The table of a sheet in `cell` of `bytes` bytes laid into the sheet of `args`, whose atlas then takes the cell. The
// live limbs take a cell of their own. The answer is REDDO2D_READ, REDDO2D_NONE for a table of records of other sizes,
// or REDDO2D_NO_CELL
static unsigned int pack_table_laid(const PlayPackCfg *args, unsigned char *cell, unsigned long long bytes)
{
    Reddo2dSheet *const sheet = args->sheet;
    PackSheet head = {0};
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &head, .src = cell, .bytes = EMBED_SIZEOF(head));
    const int counted = (head.region_bytes == EMBED_SIZEOF(Reddo2dAtlasRegion)) &&
                        (head.page_bytes == EMBED_SIZEOF(Reddo2dAtlasPage)) && (head.regions <= REDDO2D_REGIONS) &&
                        (head.pages <= REDDO2D_PAGES);
    const embed_word regions = counted ? ((embed_word)head.regions * EMBED_SIZEOF(Reddo2dAtlasRegion)) : 0u;
    const embed_word pages = counted ? ((embed_word)head.pages * EMBED_SIZEOF(Reddo2dAtlasPage)) : 0u;
    const embed_word tables = EMBED_SIZEOF(head) + regions + pages;
    if (!counted || (head.live_bytes != pack_live_bytes(&head)) || (tables > bytes) ||
        ((bytes - tables) != head.live_bytes))
    {
        return REDDO2D_NONE;
    }
    if (head.live_bytes != 0ULL)
    {
        // the bytes of the limbs are inside those of the table, which is in memory
        sheet->live_cell =
            g_platform_guard->temporary_buf_alloc((embed_word)head.live_bytes + EMBED_SIZEOF(embed_u64), args->owner);
        if (sheet->live_cell == EMBED_NULL)
        {
            return REDDO2D_NO_CELL;
        }
        EMBED_CALL(reddo2d_live.laid, Reddo2dLiveCfg, .capsules = head.capsules, .frames = head.frames,
                   .slots = head.slots, .live = &sheet->live, .cell = sheet->live_cell);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = sheet->live.capsules, .src = cell + tables,
                   .bytes = (embed_word)head.live_bytes);
    }
    // a region and a page hold numbers of 32 bits at most, and the head has a multiple of 8 bytes
    sheet->atlas = (Reddo2dAtlas){
        .regions = (Reddo2dAtlasRegion *)(void *)(cell + EMBED_SIZEOF(head)),
        .regions_count = head.regions,
        .regions_room = head.regions,
        .pages = (Reddo2dAtlasPage *)(void *)(cell + EMBED_SIZEOF(head) + regions),
        .pages_count = head.pages,
        .pages_room = head.pages,
    };
    return REDDO2D_READ;
}

unsigned int play_pack_sheet_taken(const PlayPackCfg *args)
{
    Reddo2dSheet *const sheet = args->sheet;
    const Reddo2dPackEntry *const entry =
        EMBED_CALL(reddo2d_game_pack.found, Reddo2dGamePackCfg, .path = args->path, .kind = REDDO2D_PACK_TABLE,
                   .scale = args->scale, .part = PACK_PART_TABLE);
    if ((entry == EMBED_NULL) || (entry->bytes < EMBED_SIZEOF(PackSheet)) || (entry->bytes > PLAY_FILE_BYTES))
    {
        return REDDO2D_NONE;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = sheet, .val = 0u, .bytes = EMBED_SIZEOF(*sheet));
    unsigned char *const cell =
        (unsigned char *)g_platform_guard->temporary_buf_alloc((embed_word)entry->bytes, args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    sheet->atlas_cell = cell;
    unsigned int answer = EMBED_CALL(reddo2d_game_pack.unpacked, Reddo2dGamePackCfg, .entry = entry, .out = cell)
                              ? pack_table_laid(args, cell, entry->bytes)
                              : REDDO2D_UNREAD;
    for (unsigned int page = 0u; (answer == REDDO2D_READ) && (page < sheet->atlas.pages_count); page += 1u)
    {
        answer = pack_page_taken(args, PACK_PART_PAGE + page, &args->pages[page]);
        // a sheet with no such page is a damaged one
        answer = (answer == REDDO2D_NONE) ? REDDO2D_UNREAD : answer;
        for (unsigned int kind = 0u; (answer == REDDO2D_READ) && (kind < REDDO2D_COMPANIONS); kind += 1u)
        {
            Raster companion = {0};
            const unsigned int taken = pack_page_taken(args, pack_companion_part(kind, page), &companion);
            answer = (taken == REDDO2D_READ)   ? args->companion_kept(args->context, kind, page, &companion)
                     : (taken == REDDO2D_NONE) ? REDDO2D_READ
                                               : taken;
        }
    }
    if (answer != REDDO2D_READ)
    {
        EMBED_CALL(reddo2d_sheet.ended, Reddo2dSheetCfg, .sheet = sheet, .owner = args->owner);
    }
    return answer;
}

void play_pack_image_put(const PlayPackCfg *args)
{
    if (reddo2d_game_pack.making())
    {
        EMBED_CALL(reddo2d_game_pack.put, Reddo2dGamePackCfg, .path = args->path, .kind = REDDO2D_PACK_IMAGE,
                   .scale = args->scale, .part = args->kind, .raster = args->raster);
    }
}

const Reddo2dPackEntry *play_pack_image_found(const PlayPackCfg *args)
{
    return EMBED_CALL(reddo2d_game_pack.found, Reddo2dGamePackCfg, .path = args->path, .kind = REDDO2D_PACK_IMAGE,
                      .scale = args->scale, .part = args->kind);
}

// The scales that the usual monitors show the game of `play` at, a bit for each. The player opens its window at three
// quarters of the monitor. A person can make that window as large as it goes, or give the game the whole screen. A game
// with an upscale draws at the scale 1 alone
static unsigned int pack_scales(const Reddo2dGame *game)
{
    static const unsigned int s_monitors[][2] = {{1920u, 1080u}, {2560u, 1440u}, {3840u, 2160u}};
    unsigned int scales = 1u;
    for (unsigned int at = 0u; at < (3u * (EMBED_SIZEOF(s_monitors) / EMBED_SIZEOF(s_monitors[0]))); at += 1u)
    {
        const unsigned int *const monitor = s_monitors[at / 3u];
        const unsigned int widths[3] = {(monitor[0] * 3u) / 4u, monitor[0], monitor[0]};
        const unsigned int heights[3] = {(monitor[1] * 3u) / 4u, monitor[1] - PACK_BARS, monitor[1]};
        const unsigned int across = widths[at % 3u] / game->view_width;
        const unsigned int down = heights[at % 3u] / game->view_height;
        const unsigned int scale = (across < down) ? across : down;
        const int packs = (scale != 0u) && (scale <= PACK_SCALES) && (game->grid_snapping != REDDO2D_SNAPPING_UPSCALE);
        scales |= packs ? (1u << (scale - 1u)) : 0u;
    }
    return scales;
}

unsigned int reddo2d_play_packed(const Reddo2dPlayCfg *args)
{
    // a run of a program makes one pack
    static Reddo2dPacker s_packer;
    Reddo2dPlay *const play = args->play;
    EMBED_CALL(reddo2d_game_pack.begun, Reddo2dGamePackCfg, .packer = &s_packer, .path = args->path, .line = args->line,
               .owner = args->owner);
    unsigned int answer =
        EMBED_CALL(reddo2d_play.made, Reddo2dPlayCfg, .play = play, .path = args->path, .owner = args->owner);
    const int made = answer == REDDO2D_READ;
    const unsigned int scales = ((args->scales == 0u) && made) ? pack_scales(&play->game) : args->scales;
    for (unsigned int left = scales, scale = 1u; (answer == REDDO2D_READ) && (left != 0u); left >>= 1u)
    {
        answer = ((left & 1u) != 0u) ? EMBED_CALL(reddo2d_play.scaled, Reddo2dPlayCfg, .play = play, .scale = scale,
                                                  .owner = args->owner)
                                     : answer;
        scale += 1u;
    }
    if (made)
    {
        EMBED_CALL(reddo2d_play.ended, Reddo2dPlayCfg, .play = play, .owner = args->owner);
    }
    const unsigned int packed =
        EMBED_CALL(reddo2d_game_pack.ended, Reddo2dGamePackCfg, .packer = &s_packer, .count_out = args->count_out);
    return ((answer == REDDO2D_READ) && (packed != REDDO2D_READ)) ? play_refused(play, s_packer.path, 0u, packed)
                                                                  : answer;
}
