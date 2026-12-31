// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// image_keyed.h: an image with a palette whose first color is clear, as RPG Maker 2000 and 2003 read their images. The
// file is a PNG, a BMP of 4 or 8 bits, or an XYZ. An XYZ is `XYZ1`, the width and the height in 16 bits each, and then
// zlib data with 256 colors and an index for each pixel. The first bytes of the file tell which it is.
//
// Only the index 0 is clear. A second color of the palette with the same red, green and blue is not
#ifndef REDDO2D_IMAGE_KEYED_H
#define REDDO2D_IMAGE_KEYED_H
#include "graphics/raster/raster.h"
#include "locus_carcerum/locus_carcerum.h"

typedef struct Reddo2dImageKeyedCfg Reddo2dImageKeyedCfg;

// The image at `path` into `raster`, with its size. Its pixels go into a cell of the temporary tier of `owner`, with
// straight colors, for the caller to give back. The answer is REDDO2D_READ, or one of these refusals:
// - REDDO2D_NAME_UNKNOWN for a file that does not open
// - REDDO2D_UNREAD for a file of another kind, or one that is not whole
// - REDDO2D_RANGE for a side of 0 or past REDDO2D_PNG_SIDE, and REDDO2D_NO_CELL
unsigned int reddo2d_image_keyed_read(const Reddo2dImageKeyedCfg *args);

struct Reddo2dImageKeyedCfg
{
    const char *path;
    Raster *raster;
    const CellOwner *owner;
};

#endif
