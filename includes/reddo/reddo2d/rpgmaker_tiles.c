// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rpgmaker_tiles.c: the number of a tile of RPG Maker MV and MZ (rpgmaker_tiles.h). The first number of each image, the
// block of an autotile and the quarters of its shapes are those of `Tilemap` of rmmz_core.js
#include "rpgmaker_tiles.h"

// the first number of A5 and of each image with autotiles, the numbers of an autotile, and its kinds in a row
#define TILES_A5 1536u
#define TILES_A1 2048u
#define TILES_A2 2816u
#define TILES_A3 4352u
#define TILES_A4 5888u
#define TILES_SHAPES 48u
#define TILES_KINDS 8u
// the tiles of B to E, 256 of each
#define TILES_PLAIN 1024u

#define TILES_WALLS 16u
#define TILES_FALLS 4u

// The quarters of each shape: top left, top right, bottom left and bottom right. Each is a column and a row of the
// block of the autotile, in halves of a tile
static const unsigned char s_floors[TILES_SHAPES][4][2] = {
    {{2u, 4u}, {1u, 4u}, {2u, 3u}, {1u, 3u}}, {{2u, 0u}, {1u, 4u}, {2u, 3u}, {1u, 3u}},
    {{2u, 4u}, {3u, 0u}, {2u, 3u}, {1u, 3u}}, {{2u, 0u}, {3u, 0u}, {2u, 3u}, {1u, 3u}},
    {{2u, 4u}, {1u, 4u}, {2u, 3u}, {3u, 1u}}, {{2u, 0u}, {1u, 4u}, {2u, 3u}, {3u, 1u}},
    {{2u, 4u}, {3u, 0u}, {2u, 3u}, {3u, 1u}}, {{2u, 0u}, {3u, 0u}, {2u, 3u}, {3u, 1u}},
    {{2u, 4u}, {1u, 4u}, {2u, 1u}, {1u, 3u}}, {{2u, 0u}, {1u, 4u}, {2u, 1u}, {1u, 3u}},
    {{2u, 4u}, {3u, 0u}, {2u, 1u}, {1u, 3u}}, {{2u, 0u}, {3u, 0u}, {2u, 1u}, {1u, 3u}},
    {{2u, 4u}, {1u, 4u}, {2u, 1u}, {3u, 1u}}, {{2u, 0u}, {1u, 4u}, {2u, 1u}, {3u, 1u}},
    {{2u, 4u}, {3u, 0u}, {2u, 1u}, {3u, 1u}}, {{2u, 0u}, {3u, 0u}, {2u, 1u}, {3u, 1u}},
    {{0u, 4u}, {1u, 4u}, {0u, 3u}, {1u, 3u}}, {{0u, 4u}, {3u, 0u}, {0u, 3u}, {1u, 3u}},
    {{0u, 4u}, {1u, 4u}, {0u, 3u}, {3u, 1u}}, {{0u, 4u}, {3u, 0u}, {0u, 3u}, {3u, 1u}},
    {{2u, 2u}, {1u, 2u}, {2u, 3u}, {1u, 3u}}, {{2u, 2u}, {1u, 2u}, {2u, 3u}, {3u, 1u}},
    {{2u, 2u}, {1u, 2u}, {2u, 1u}, {1u, 3u}}, {{2u, 2u}, {1u, 2u}, {2u, 1u}, {3u, 1u}},
    {{2u, 4u}, {3u, 4u}, {2u, 3u}, {3u, 3u}}, {{2u, 4u}, {3u, 4u}, {2u, 1u}, {3u, 3u}},
    {{2u, 0u}, {3u, 4u}, {2u, 3u}, {3u, 3u}}, {{2u, 0u}, {3u, 4u}, {2u, 1u}, {3u, 3u}},
    {{2u, 4u}, {1u, 4u}, {2u, 5u}, {1u, 5u}}, {{2u, 0u}, {1u, 4u}, {2u, 5u}, {1u, 5u}},
    {{2u, 4u}, {3u, 0u}, {2u, 5u}, {1u, 5u}}, {{2u, 0u}, {3u, 0u}, {2u, 5u}, {1u, 5u}},
    {{0u, 4u}, {3u, 4u}, {0u, 3u}, {3u, 3u}}, {{2u, 2u}, {1u, 2u}, {2u, 5u}, {1u, 5u}},
    {{0u, 2u}, {1u, 2u}, {0u, 3u}, {1u, 3u}}, {{0u, 2u}, {1u, 2u}, {0u, 3u}, {3u, 1u}},
    {{2u, 2u}, {3u, 2u}, {2u, 3u}, {3u, 3u}}, {{2u, 2u}, {3u, 2u}, {2u, 1u}, {3u, 3u}},
    {{2u, 4u}, {3u, 4u}, {2u, 5u}, {3u, 5u}}, {{2u, 0u}, {3u, 4u}, {2u, 5u}, {3u, 5u}},
    {{0u, 4u}, {1u, 4u}, {0u, 5u}, {1u, 5u}}, {{0u, 4u}, {3u, 0u}, {0u, 5u}, {1u, 5u}},
    {{0u, 2u}, {3u, 2u}, {0u, 3u}, {3u, 3u}}, {{0u, 2u}, {1u, 2u}, {0u, 5u}, {1u, 5u}},
    {{0u, 4u}, {3u, 4u}, {0u, 5u}, {3u, 5u}}, {{2u, 2u}, {3u, 2u}, {2u, 5u}, {3u, 5u}},
    {{0u, 2u}, {3u, 2u}, {0u, 5u}, {3u, 5u}}, {{0u, 0u}, {1u, 0u}, {0u, 1u}, {1u, 1u}}};
static const unsigned char s_walls[TILES_WALLS][4][2] = {
    {{2u, 2u}, {1u, 2u}, {2u, 1u}, {1u, 1u}}, {{0u, 2u}, {1u, 2u}, {0u, 1u}, {1u, 1u}},
    {{2u, 0u}, {1u, 0u}, {2u, 1u}, {1u, 1u}}, {{0u, 0u}, {1u, 0u}, {0u, 1u}, {1u, 1u}},
    {{2u, 2u}, {3u, 2u}, {2u, 1u}, {3u, 1u}}, {{0u, 2u}, {3u, 2u}, {0u, 1u}, {3u, 1u}},
    {{2u, 0u}, {3u, 0u}, {2u, 1u}, {3u, 1u}}, {{0u, 0u}, {3u, 0u}, {0u, 1u}, {3u, 1u}},
    {{2u, 2u}, {1u, 2u}, {2u, 3u}, {1u, 3u}}, {{0u, 2u}, {1u, 2u}, {0u, 3u}, {1u, 3u}},
    {{2u, 0u}, {1u, 0u}, {2u, 3u}, {1u, 3u}}, {{0u, 0u}, {1u, 0u}, {0u, 3u}, {1u, 3u}},
    {{2u, 2u}, {3u, 2u}, {2u, 3u}, {3u, 3u}}, {{0u, 2u}, {3u, 2u}, {0u, 3u}, {3u, 3u}},
    {{2u, 0u}, {3u, 0u}, {2u, 3u}, {3u, 3u}}, {{0u, 0u}, {3u, 0u}, {0u, 3u}, {3u, 3u}}};
static const unsigned char s_falls[TILES_FALLS][4][2] = {{{2u, 0u}, {1u, 0u}, {2u, 1u}, {1u, 1u}},
                                                         {{0u, 0u}, {1u, 0u}, {0u, 1u}, {1u, 1u}},
                                                         {{2u, 0u}, {3u, 0u}, {2u, 1u}, {3u, 1u}},
                                                         {{0u, 0u}, {3u, 0u}, {0u, 1u}, {3u, 1u}}};

// the kind of an autotile, and its shape
static unsigned int tile_kind(unsigned int tile)
{
    return (tile - TILES_A1) / TILES_SHAPES;
}

static unsigned int tile_shape(unsigned int tile)
{
    return (tile - TILES_A1) % TILES_SHAPES;
}

// whether the tile is a waterfall: an odd kind of A1 past its four first
static int tile_falls(unsigned int tile)
{
    return (tile >= (TILES_A1 + (4u * TILES_SHAPES))) && (tile < TILES_A2) && ((tile_kind(tile) % 2u) == 1u);
}

// whether the tile is of the form of a wall: each of A3, and the odd rows of A4
static int tile_walls(unsigned int tile)
{
    return (tile >= TILES_A3) && ((tile < TILES_A4) || (((tile_kind(tile) / TILES_KINDS) % 2u) == 1u));
}

unsigned int rpgmaker_tile_image(unsigned int tile)
{
    if ((tile == 0u) || (tile >= RPGMAKER_TILES))
    {
        return RPGMAKER_IMAGES;
    }
    if (tile < TILES_A1)
    {
        const unsigned int plain = (tile < TILES_PLAIN) ? (RPGMAKER_IMAGE_A5 + 1u + (tile / 256u)) : RPGMAKER_IMAGES;
        return (tile >= TILES_A5) ? RPGMAKER_IMAGE_A5 : plain;
    }
    const unsigned int shapes = tile_falls(tile) ? TILES_FALLS : (tile_walls(tile) ? TILES_WALLS : TILES_SHAPES);
    // each comparison that is true moves on by one image
    const unsigned int image =
        (unsigned int)(tile >= TILES_A2) + (unsigned int)(tile >= TILES_A3) + (unsigned int)(tile >= TILES_A4);
    return (tile_shape(tile) < shapes) ? image : RPGMAKER_IMAGES;
}

int rpgmaker_tile_table(unsigned int tile)
{
    return (tile >= TILES_A2) && (tile < TILES_A3) && ((tile_kind(tile) % TILES_KINDS) == (TILES_KINDS - 1u));
}

int rpgmaker_tile_wall(unsigned int tile)
{
    return (tile >= TILES_A3) && (tile < RPGMAKER_TILES);
}

int rpgmaker_tile_shaded(unsigned int tile)
{
    const int ground =
        (tile >= TILES_A2) && (tile < TILES_A3) && ((tile_kind(tile) % TILES_KINDS) != (TILES_KINDS - 2u));
    return ground || ((tile >= (TILES_A5 + (2u * TILES_KINDS))) && (tile < TILES_A1));
}

unsigned int rpgmaker_tile_pictures(unsigned int tile)
{
    return (rpgmaker_tile_steps(tile) > 1u) ? 3u : 1u;
}

unsigned int rpgmaker_tile_steps(unsigned int tile)
{
    // the kinds 2 and 3 of A1 stand still
    const int moves = (rpgmaker_tile_image(tile) == RPGMAKER_IMAGE_A1) && ((tile_kind(tile) / 2u) != 1u);
    return moves ? (tile_falls(tile) ? 3u : 4u) : 1u;
}

// whether a quarter from the line `line` of a block has the legs of a table
static int tile_legs(unsigned int line)
{
    return (line == 1u) || (line == 5u);
}

// The block of the autotile in its image for the picture `picture`, in tiles: the column into `x`, and the row as the
// answer
static unsigned int tile_block(unsigned int tile, unsigned int picture, unsigned int *x)
{
    const unsigned int kind = tile_kind(tile);
    const unsigned int across = kind % TILES_KINDS;
    const unsigned int down = kind / TILES_KINDS;
    *x = across * 2u;
    switch (rpgmaker_tile_image(tile))
    {
    case RPGMAKER_IMAGE_A1:
        if (kind < 4u)
        {
            *x = (kind < 2u) ? (picture * 2u) : 6u;
            return (kind % 2u) * 3u;
        }
        *x = ((across / 4u) * 8u) + (tile_falls(tile) ? 6u : (picture * 2u));
        return (down * 6u) + (((across / 2u) % 2u) * 3u) + (tile_falls(tile) ? picture : 0u);
    case RPGMAKER_IMAGE_A2:
        return (down - 2u) * 3u;
    case RPGMAKER_IMAGE_A3:
        return (down - 6u) * 2u;
    default:
        // a row of tops has three tiles, and a row of walls has two
        return (((down - 10u) * 5u) + (down % 2u)) / 2u;
    }
}

unsigned int rpgmaker_tile_parts(unsigned int tile, unsigned int picture, int table, RpgmakerPart *parts)
{
    const unsigned int image = rpgmaker_tile_image(tile);
    if (image >= RPGMAKER_IMAGES)
    {
        return 0u;
    }
    if (image >= RPGMAKER_IMAGE_A5)
    {
        const unsigned int column = (((tile / 128u) % 2u) * 8u) + (tile % 8u);
        parts[0] = (RpgmakerPart){
            .from_x = column * 4u, .from_y = (((tile % 256u) / 8u) % 16u) * 4u, .width = 4u, .height = 4u};
        return 1u;
    }
    unsigned int block = 0u;
    const unsigned int row = tile_block(tile, picture, &block);
    const unsigned int shape = tile_shape(tile);
    const unsigned char (*const quarters)[2] =
        tile_falls(tile) ? s_falls[shape] : (tile_walls(tile) ? s_walls[shape] : s_floors[shape]);
    unsigned int count = 0u;
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        const unsigned int column = quarters[at][0];
        const unsigned int line = quarters[at][1];
        RpgmakerPart part = {.from_x = ((block * 2u) + column) * 2u,
                             .from_y = ((row * 2u) + line) * 2u,
                             .width = 2u,
                             .height = 2u,
                             .x = (at % 2u) * 2u,
                             .y = (at / 2u) * 2u};
        if (table && tile_legs(line))
        {
            // the quarter with the legs goes under the front, which moves down by half of a quarter
            const unsigned int under = (line == 1u) ? ((4u - column) % 4u) : column;
            parts[count] = part;
            parts[count].from_x = ((block * 2u) + under) * 2u;
            parts[count].from_y = ((row * 2u) + 3u) * 2u;
            count += 1u;
            part.y += 1u;
            part.height = 1u;
        }
        parts[count] = part;
        count += 1u;
    }
    return count;
}

unsigned int rpgmaker_edge_parts(unsigned int tile, int legs, RpgmakerPart *parts)
{
    if (rpgmaker_tile_image(tile) != RPGMAKER_IMAGE_A2)
    {
        return 0u;
    }
    unsigned int block = 0u;
    const unsigned int row = tile_block(tile, 0u, &block);
    unsigned int count = 0u;
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        const unsigned char *const quarter = s_floors[tile_shape(tile)][2u + at];
        if (legs && !tile_legs(quarter[1]))
        {
            continue;
        }
        // the lower half of the quarter goes to the top of the cell
        parts[count] = (RpgmakerPart){.from_x = ((block * 2u) + quarter[0]) * 2u,
                                      .from_y = (((row * 2u) + quarter[1]) * 2u) + 1u,
                                      .width = 2u,
                                      .height = 1u,
                                      .x = at * 2u};
        count += 1u;
    }
    return count;
}

// the quarter `at` of the tile at `column`, `row` of an image, at the same quarter of a tile
static RpgmakerPart tile_quarter(unsigned int column, unsigned int row, unsigned int at)
{
    const unsigned int across = at % 2u;
    const unsigned int down = at / 2u;
    return (RpgmakerPart){.from_x = ((column * 2u) + across) * 2u,
                          .from_y = ((row * 2u) + down) * 2u,
                          .width = 2u,
                          .height = 2u,
                          .x = across * 2u,
                          .y = down * 2u};
}

// The tile of a block that gives the quarter `at` of the shape `shape`: its column as the answer, and its row into
// `row`.
//
// XP, 2000 and 2003 have such a block, and its shapes have the edges and the corners of the same shapes of a floor. The
// first row of the block has a tile alone and the four inner corners. The three rows below it have an edge all round.
// The edges of the shape tell which tile gives a quarter
static unsigned int tile_block_quarter(unsigned int shape, unsigned int at, unsigned int *row)
{
    const unsigned char (*const quarters)[2] = s_floors[shape];
    int left = 0;
    int right = 0;
    int top = 0;
    int bottom = 0;
    for (unsigned int each = 0u; each < 4u; each += 1u)
    {
        const int block = quarters[each][1] >= 2u;
        left = (block && (quarters[each][0] == 0u)) || left;
        right = (block && (quarters[each][0] == 3u)) || right;
        top = (block && (quarters[each][1] == 2u)) || top;
        bottom = (block && (quarters[each][1] == 5u)) || bottom;
    }
    if (quarters[at][1] < 2u)
    {
        *row = 0u;
        return (shape == (TILES_SHAPES - 1u)) ? 0u : 2u;
    }
    // the edge of the own side goes first, then that of the other side, and a quarter with none is in the middle
    *row = ((at / 2u) == 0u) ? (top ? 1u : (bottom ? 3u : 2u)) : (bottom ? 3u : (top ? 1u : 2u));
    return ((at % 2u) == 0u) ? (left ? 0u : (right ? 2u : 1u)) : (right ? 2u : (left ? 0u : 1u));
}

unsigned int rpgmaker_xp_image(unsigned int tile)
{
    const unsigned int group = tile / TILES_SHAPES;
    const unsigned int autotile = (group != 0u) ? (group - 1u) : RPGMAKER_IMAGES;
    const int plain = (group > RPGMAKER_XP_AUTOTILES) && (tile < RPGMAKER_TILES);
    return plain ? RPGMAKER_XP_TILESET : ((group <= RPGMAKER_XP_AUTOTILES) ? autotile : RPGMAKER_IMAGES);
}

unsigned int rpgmaker_xp_parts(unsigned int tile, unsigned int picture, int small, RpgmakerPart *parts)
{
    const unsigned int image = rpgmaker_xp_image(tile);
    if (image >= RPGMAKER_XP_TILESET)
    {
        const unsigned int plain = tile - (TILES_SHAPES * (RPGMAKER_XP_AUTOTILES + 1u));
        parts[0] = (RpgmakerPart){.from_x = (plain % 8u) * 4u, .from_y = (plain / 8u) * 4u, .width = 4u, .height = 4u};
        return (image == RPGMAKER_XP_TILESET) ? 1u : 0u;
    }
    if (small)
    {
        parts[0] = (RpgmakerPart){.from_x = picture * 4u, .width = 4u, .height = 4u};
        return 1u;
    }
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        unsigned int row = 0u;
        const unsigned int column = tile_block_quarter(tile % TILES_SHAPES, at, &row);
        parts[at] = tile_quarter((picture * 3u) + column, row, at);
    }
    return 4u;
}

// ---- the tiles of 2000 and 2003 ----

// The first number of each block of the file. The water goes from 0, and then come the three tiles with four pictures.
// The autotiles follow them, and then the other tiles of the lower layer. Those of the upper layer are the last, and
// CHIP_UPPER_AT is where they go in the row of the tiles
#define CHIP_MOVES 3000u
#define CHIP_AUTOTILES 4000u
#define CHIP_LOWER 5000u
#define CHIP_UPPER 10000u
#define CHIP_UPPER_AT 6000u
// the tiles of each layer that are no autotiles, and the numbers of an autotile or of a tile with four pictures
#define CHIP_PLAIN 144u
#define CHIP_STRIDE 50u
#define CHIP_WATERS 47u

unsigned int rpgmaker_chip_tile(unsigned int number, int upper)
{
    if (upper)
    {
        const int is = (number >= CHIP_UPPER) && (number < (CHIP_UPPER + CHIP_PLAIN));
        return is ? ((number - CHIP_UPPER) + CHIP_UPPER_AT + 1u) : 0u;
    }
    const int is = (number < (CHIP_MOVES + (3u * CHIP_STRIDE))) ||
                   ((number >= CHIP_AUTOTILES) && (number < (CHIP_AUTOTILES + (12u * CHIP_STRIDE)))) ||
                   ((number >= CHIP_LOWER) && (number < (CHIP_LOWER + CHIP_PLAIN)));
    return is ? (number + 1u) : 0u;
}

unsigned int rpgmaker_chip_part(unsigned int tile)
{
    const unsigned int number = tile - 1u;
    if ((tile == 0u) || (number >= (CHIP_UPPER_AT + CHIP_PLAIN)))
    {
        return RPGMAKER_TILES;
    }
    return (number >= CHIP_UPPER_AT)    ? (162u + (number - CHIP_UPPER_AT))
           : (number >= CHIP_LOWER)     ? (18u + (number - CHIP_LOWER))
           : (number >= CHIP_AUTOTILES) ? (6u + ((number - CHIP_AUTOTILES) / CHIP_STRIDE))
           : (number >= CHIP_MOVES)     ? (3u + ((number - CHIP_MOVES) / CHIP_STRIDE))
                                        : (number / 1000u);
}

int rpgmaker_chip_wall(unsigned int tile)
{
    const unsigned int number = tile - 1u;
    const unsigned int shape = number % CHIP_STRIDE;
    const int autotile = (number >= CHIP_AUTOTILES) && (number < CHIP_LOWER);
    return autotile && (((shape >= 20u) && (shape <= 23u)) || ((shape >= 33u) && (shape <= 37u)) || (shape == 42u) ||
                        (shape == 43u) || (shape == 45u) || (shape == 46u));
}

unsigned int rpgmaker_chip_image(unsigned int tile)
{
    const unsigned int number = tile - 1u;
    const int water = (tile != 0u) && (number < CHIP_MOVES);
    // a tile of water has a shape of its shore and one of its deep part
    const int shaped = !water || (((number % CHIP_STRIDE) < CHIP_WATERS) && (((number % 1000u) / CHIP_STRIDE) < 16u));
    return ((tile != 0u) && (tile < RPGMAKER_TILES) && shaped) ? 0u : RPGMAKER_IMAGES;
}

unsigned int rpgmaker_chip_pictures(unsigned int tile)
{
    const unsigned int number = tile - 1u;
    return (rpgmaker_chip_image(tile) != 0u) ? 1u : (number < CHIP_MOVES) ? 3u : (number < CHIP_AUTOTILES) ? 4u : 1u;
}

// The parts of a tile of water. `number` has its form in the thousands: the first shore, the second one, or the deep
// water. The fifties are a bit for each quarter, and the rest is the shape of the shore
static void chip_water_parts(unsigned int number, unsigned int picture, RpgmakerPart *parts)
{
    const unsigned int form = number / 1000u;
    const unsigned int deep = (number % 1000u) / CHIP_STRIDE;
    const unsigned int shape = number % CHIP_STRIDE;
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        const unsigned int across = s_floors[shape][at][0];
        const unsigned int down = s_floors[shape][at][1];
        const unsigned int bit = (deep >> at) & 1u;
        const int side = (down >= 2u) && ((across == 0u) || (across == 3u));
        const int edge = (down == 2u) || (down == 5u);
        // the rows of a shore: its outer corner, its sides, its top and foot, and its inner corner. The water has none
        const unsigned int row = (down < 2u) ? 3u : (side ? (edge ? 0u : 1u) : 2u);
        const int open = (down >= 2u) && !side && !edge;
        const unsigned int below = (form == 2u) ? (bit ^ 3u) : bit;
        const unsigned int over = (form == 2u) ? (bit * 2u) : bit;
        const int mixed = (deep != 0u) && (shape != 0u) && (over != 0u);
        const unsigned int shore = picture + ((form == 1u) ? 3u : 0u);
        parts[at] =
            tile_quarter((open || mixed) ? picture : shore, mixed ? (4u + over) : (open ? (4u + below) : row), at);
    }
}

unsigned int rpgmaker_chip_parts(unsigned int tile, unsigned int picture, RpgmakerPart *parts)
{
    const unsigned int number = tile - 1u;
    if (rpgmaker_chip_image(tile) != 0u)
    {
        return 0u;
    }
    if (number < CHIP_MOVES)
    {
        chip_water_parts(number, picture, parts);
        return 4u;
    }
    if ((number >= CHIP_AUTOTILES) && (number < CHIP_LOWER))
    {
        const unsigned int block = (number - CHIP_AUTOTILES) / CHIP_STRIDE;
        const unsigned int own = (number - CHIP_AUTOTILES) % CHIP_STRIDE;
        // the shapes 47 and 48 are the middle of the block, and the last one is the tile alone
        const unsigned int shape = (own < CHIP_WATERS) ? own : ((own == (CHIP_STRIDE - 1u)) ? (TILES_SHAPES - 1u) : 0u);
        const unsigned int left = ((block < 4u) ? 0u : 6u) + ((block % 2u) * 3u);
        const unsigned int top = (block < 4u) ? (8u + ((block / 2u) * 4u)) : (((block - 4u) / 2u) * 4u);
        for (unsigned int at = 0u; at < 4u; at += 1u)
        {
            unsigned int row = 0u;
            const unsigned int column = tile_block_quarter(shape, at, &row);
            parts[at] = tile_quarter(left + column, top + row, at);
        }
        return 4u;
    }
    unsigned int column = 0u;
    unsigned int row = 0u;
    if (number < CHIP_AUTOTILES)
    {
        column = 3u + ((number - CHIP_MOVES) / CHIP_STRIDE);
        row = 4u + picture;
    }
    else
    {
        // the tiles stand in two columns of six, and the second column of the upper layer is longer
        const int upper = number >= CHIP_UPPER_AT;
        const unsigned int plain = number - (upper ? CHIP_UPPER_AT : CHIP_LOWER);
        const unsigned int first = upper ? 48u : 96u;
        const unsigned int own = (plain < first) ? plain : (plain - first);
        column = (upper ? 18u : 12u) + ((plain < first) ? 0u : 6u) + (own % 6u);
        row = ((upper && (plain < first)) ? 8u : 0u) + (own / 6u);
    }
    parts[0] = (RpgmakerPart){.from_x = column * 4u, .from_y = row * 4u, .width = 4u, .height = 4u};
    return 1u;
}
