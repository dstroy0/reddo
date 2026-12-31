// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rpgmaker_tiles.h: the tiles of RPG Maker MV and MZ. The number of a tile tells which parts of the images of its
// tileset make its picture (rpgmaker_tiles.c). The source is `Tilemap` of rmmz_core.js.
//
// A tileset has nine images: A1 to A5, and B to E. A tile of A5 and of B to E is one part of its image. A tile of A1 to
// A4 is an autotile, and four quarters of its block in the image make it. An autotile has 48 numbers, one for each way
// that its neighbors can stand
#ifndef REDDO2D_RPGMAKER_TILES_H
#define REDDO2D_RPGMAKER_TILES_H

// the numbers of the tiles, the images of a tileset, and the parts of a tile at most
#define RPGMAKER_TILES 8192u
#define RPGMAKER_IMAGES 9u
#define RPGMAKER_PARTS 8u
// the images with autotiles, by their place in a tileset
#define RPGMAKER_IMAGE_A1 0u
#define RPGMAKER_IMAGE_A2 1u
#define RPGMAKER_IMAGE_A3 2u
#define RPGMAKER_IMAGE_A4 3u
#define RPGMAKER_IMAGE_A5 4u

// the autotiles of a tileset of XP, which are its first images, and the image of its other tiles
#define RPGMAKER_XP_AUTOTILES 7u
#define RPGMAKER_XP_TILESET 7u

// A part of an image and its place in the tile, each in quarters of the side of a tile
typedef struct
{
    unsigned int from_x;
    unsigned int from_y;
    unsigned int width;
    unsigned int height;
    unsigned int x;
    unsigned int y;
} RpgmakerPart;

// The image of the tile `tile`, or RPGMAKER_IMAGES for a tile that does not draw. Those are the number 0, a number past
// the last tile, and a shape that its autotile does not have
unsigned int rpgmaker_tile_image(unsigned int tile);
// the pictures of the tile: three for water that moves, else one
unsigned int rpgmaker_tile_pictures(unsigned int tile);
// The steps of the animation of the tile. Water shows its pictures 0, 1, 2 and 1, and a waterfall 0, 1 and 2. Another
// tile has one step
unsigned int rpgmaker_tile_steps(unsigned int tile);
// The columns of A2 in VX. The tiles of the last one are tables. Those of the one before it take no shadow of a wall
int rpgmaker_tile_table(unsigned int tile);
// whether the tile is a wall or a roof, which casts a shadow in VX
int rpgmaker_tile_wall(unsigned int tile);
// Whether the tile takes the shadow of a wall in VX. These are the tiles of A2 but for one column, and those of A5 but
// for its two first rows
int rpgmaker_tile_shaded(unsigned int tile);
// The parts of the picture `picture` of the tile into `parts`, each one over those before it. A tile of A2 with `table`
// draws its legs under its front. The answer is their count
unsigned int rpgmaker_tile_parts(unsigned int tile, unsigned int picture, int table, RpgmakerPart *parts);
// The parts of the edge that the table `tile` draws into the cell below it, and their count. With `legs` only a quarter
// that has legs gives a part, as in VX and VX Ace. MV and MZ take both quarters
unsigned int rpgmaker_edge_parts(unsigned int tile, int legs, RpgmakerPart *parts);

// The image of the tile `tile` of XP, or RPGMAKER_IMAGES for a tile that does not draw. Each autotile has 48 numbers
// from 48 on, and the other tiles follow the last of them
unsigned int rpgmaker_xp_image(unsigned int tile);
// The parts of the picture `picture` of a tile of XP into `parts`, and their count. `small` is 1 for an autotile whose
// image has one tile in each picture
unsigned int rpgmaker_xp_parts(unsigned int tile, unsigned int picture, int small, RpgmakerPart *parts);

// A tile of 2000 and 2003 by the number `number` of the file, in the upper layer where `upper` is 1. The tiles of both
// layers go into one row of numbers from 1 on. The answer is 0 for a number of no tile
unsigned int rpgmaker_chip_tile(unsigned int number, int upper);
// the part of the database with the passage of such a tile: 0 to 161 for the lower layer, then 144 for the upper one.
// It is a number past them for no tile
unsigned int rpgmaker_chip_part(unsigned int tile);
// whether the tile is the front of a wall with an edge at its top
int rpgmaker_chip_wall(unsigned int tile);
// 0 for a tile that draws, as a map has one image, else RPGMAKER_IMAGES
unsigned int rpgmaker_chip_image(unsigned int tile);
// the pictures of the tile: three for water, four for the three tiles after it, else one
unsigned int rpgmaker_chip_pictures(unsigned int tile);
// the parts of the picture `picture` of the tile into `parts`, and their count
unsigned int rpgmaker_chip_parts(unsigned int tile, unsigned int picture, RpgmakerPart *parts);

#endif
