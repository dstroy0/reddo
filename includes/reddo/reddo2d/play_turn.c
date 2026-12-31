// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// play_turn.c: the turned regions of a page, put upright. A packer turns a region to save room, and the draw takes a
// rectangle of a page as it lies. Thus the play copies each turned region upright into rows that it adds below the
// page. The frame of the region then names its place in those rows.
//
// The rows fill from the left in the order of the frames, and a new line of them starts where a region finds no room.
// Clear pixels stay between two regions, thus a filter that blends pixels takes none of a neighbor. The normal map and
// the mask of a page take the same rows. The atlas keeps its regions as the read gave them
#include "atlas_turn.h"
#include "memoria_operor/memoria_operor.h"
#include "play_internal.h"

// the clear pixels on each side of an upright region
#define TURN_GAP 2u

// The place of the next upright region in the rows below a page: its left, its top, and the height of its line. Then
// come the width of the page with its rows, and the height of both
typedef struct
{
    unsigned int left;
    unsigned int top;
    unsigned int tall;
    unsigned int width;
    unsigned int height;
} TurnRows;

// A walk over the turned regions of the image `base` of `play`. The raster `from` is the page, and `to` is the page with
// its rows, EMBED_NULL for a walk that takes the sizes alone. With `framed` each frame takes its new place
typedef struct
{
    Reddo2dPlay *play;
    unsigned int base;
    const Raster *from;
    const Raster *to;
    unsigned int framed;
} TurnWalk;

// The place of `region` taken from `rows`. The width of the rows holds each region with its gaps
static void turn_placed(TurnRows *rows, const Reddo2dAtlasRegion *region, unsigned int *across, unsigned int *down)
{
    const int fits = (rows->left + region->width + TURN_GAP) <= rows->width;
    rows->top += fits ? 0u : (rows->tall + TURN_GAP);
    rows->tall = fits ? rows->tall : 0u;
    rows->left = fits ? rows->left : TURN_GAP;
    *across = rows->left;
    *down = rows->top;
    rows->left += region->width + TURN_GAP;
    rows->tall = (region->height > rows->tall) ? region->height : rows->tall;
    rows->height = rows->top + rows->tall + TURN_GAP;
}

// The pixels of `region` copied by the walk `turn` from the page `from` upright to the place `across`, `down` of `to`
static void turn_copied(const Raster *from, const Raster *to, const Reddo2dAtlasRegion *region, AtlasTurn turn,
                        unsigned int across, unsigned int down)
{
    for (unsigned int line = 0u; line < region->height; line += 1u)
    {
        // a side of a page is far below 2 to the power 31, and thus each step of the walk fits the word
        const Color *source = from->pixels + turn.first + ((embed_i64)line * turn.down);
        Color *const row = to->pixels + ((embed_word)(down + line) * to->width) + across;
        for (unsigned int at = 0u; at < region->width; at += 1u)
        {
            row[at] = source[(embed_i64)at * turn.across];
        }
    }
}

// Each turned region of the walk `walk` placed in `rows`, copied where the walk has the rasters, and put into its frame
// where the walk says so. The answer is REDDO2D_READ, or REDDO2D_RANGE for a region past its page, put into the play at
// the line of the region
static unsigned int turn_walked(const TurnWalk *walk, TurnRows *rows)
{
    Reddo2dPlay *const play = walk->play;
    // the frames of the scene go in the order of the atlases, one for each region
    Reddo2dSceneFrame *frames = play->scene.frames;
    for (unsigned int file = 0u; file < play->game.count.atlases; file += 1u)
    {
        const Reddo2dAtlas *const atlas = &play->atlases[file];
        for (unsigned int at = 0u; at < atlas->regions_count; at += 1u)
        {
            const Reddo2dAtlasRegion *const region = &atlas->regions[at];
            if ((region->rotate == 0.0f) || (frames[at].image != walk->base))
            {
                continue;
            }
            // a region inside its page has sides far below 2 to the power 31, and thus the sums of its place fit
            const AtlasTurn turn = atlas_turn_of(region, walk->from->width, walk->from->height);
            if (turn.inside == 0u)
            {
                char path[REDDO2D_MAP_PATH_BYTES];
                const unsigned int found = play_beside(path, play->game_path, play->game.atlases[file].path);
                return play_refused(play, (found == REDDO2D_READ) ? path : play->game_path, region->line,
                                    REDDO2D_RANGE);
            }
            unsigned int across = 0u;
            unsigned int down = 0u;
            turn_placed(rows, region, &across, &down);
            if (walk->to != EMBED_NULL)
            {
                turn_copied(walk->from, walk->to, region, turn, across, down);
            }
            frames[at].source_x = (walk->framed != 0u) ? across : frames[at].source_x;
            frames[at].source_y = (walk->framed != 0u) ? down : frames[at].source_y;
        }
        frames += atlas->regions_count;
    }
    return REDDO2D_READ;
}

// The width that the widest turned region of the image `base` of `play` needs with its gaps, 0 for no such region
static unsigned int turn_widest(const Reddo2dPlay *play, unsigned int base)
{
    const Reddo2dSceneFrame *frames = play->scene.frames;
    unsigned int widest = 0u;
    for (unsigned int file = 0u; file < play->game.count.atlases; file += 1u)
    {
        const Reddo2dAtlas *const atlas = &play->atlases[file];
        for (unsigned int at = 0u; at < atlas->regions_count; at += 1u)
        {
            const int turned = (atlas->regions[at].rotate != 0.0f) && (frames[at].image == base);
            const unsigned int needed = turned ? (atlas->regions[at].width + (2u * TURN_GAP)) : 0u;
            widest = (needed > widest) ? needed : widest;
        }
        frames += atlas->regions_count;
    }
    return widest;
}

// the refusal `answer` of the image `image` of `play`, at the path of its file
static unsigned int turn_refused(Reddo2dPlay *play, unsigned int image, unsigned int answer)
{
    char path[REDDO2D_MAP_PATH_BYTES];
    const unsigned int found = play_beside(path, play->game_path, play->scene.images[image].path);
    return play_refused(play, (found == REDDO2D_READ) ? path : play->game_path, 0u, answer);
}

unsigned int play_image_uprighted(Reddo2dPlay *play, unsigned int image, unsigned int base, unsigned int svg,
                                  const CellOwner *owner)
{
    const unsigned int widest = turn_widest(play, base);
    const Raster page = play->images[image];
    if (widest == 0u)
    {
        return REDDO2D_READ;
    }
    if (svg != 0u)
    {
        // an SVG paints again at each scale, and the rows of the scale 1 are not in that paint
        return turn_refused(play, base, REDDO2D_RANGE);
    }
    if (page.pixels == EMBED_NULL)
    {
        // a companion with no file has no pixels to turn
        return REDDO2D_READ;
    }
    const TurnRows begun = {.left = TURN_GAP,
                            .top = page.height + TURN_GAP,
                            .width = (page.width > widest) ? page.width : widest,
                            .height = page.height};
    TurnRows rows = begun;
    TurnWalk walk = {.play = play, .base = base, .from = &page};
    const unsigned int walked = turn_walked(&walk, &rows);
    if (walked != REDDO2D_READ)
    {
        // A companion that does not hold a region of its page has another size. It stays as it is, and the check of the
        // sizes of the drawn images stops the play at its path
        return (image == base) ? walked : REDDO2D_READ;
    }
    const unsigned long long pixels = (unsigned long long)rows.width * rows.height;
    if (pixels > PLAY_DRAWN_PIXELS)
    {
        return turn_refused(play, image, REDDO2D_RANGE);
    }
    // the page with its rows lasts as long as the play, past this call: the persistent tier
    Color *const cell =
        (Color *)g_platform_guard->persistent_buf_alloc((embed_word)pixels * EMBED_SIZEOF(Color), owner);
    if (cell == EMBED_NULL)
    {
        return turn_refused(play, image, REDDO2D_NO_CELL);
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = cell, .val = 0u, .bytes = (embed_word)pixels * EMBED_SIZEOF(Color));
    const Raster whole = {.width = rows.width, .height = rows.height, .pixels = cell};
    for (unsigned int line = 0u; line < page.height; line += 1u)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = cell + ((embed_word)line * whole.width),
                   .src = page.pixels + ((embed_word)line * page.width),
                   .bytes = (embed_word)page.width * EMBED_SIZEOF(Color));
    }
    rows = begun;
    walk.to = &whole;
    walk.framed = (image == base) ? 1u : 0u;
    // the first walk found each region inside the page, and thus this one refuses none
    const unsigned int answer = turn_walked(&walk, &rows);
    // the play gives back the cell of a taken image at its end, and thus the new cell takes the place of the old one
    play->images[image] = whole;
    g_platform_guard->buf_release(page.pixels, owner);
    return answer;
}
