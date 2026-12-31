// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_turn.h: where the pixels of a turned region lie on its page. The unpack of an atlas and a play both read a
// region through this one walk.
//
// The turn of a region is against the clock. The pixel at `i` across and `j` down of an image of `width` by `height`
// lies on its page at one of these places:
// - with no turn: `i` across and `j` down.
// - at 90: `j` across and `width - 1 - i` down.
// - at 180: `width - 1 - i` across and `height - 1 - j` down.
// - at 270: `height - 1 - j` across and `i` down
#ifndef REDDO2D_ATLAS_TURN_H
#define REDDO2D_ATLAS_TURN_H
#include "atlas.h"

// The walk over the pixels of a region on its page. `first` is the place of the top left pixel of its image. `across`
// and `down` are the steps to the next pixel of the image across and down. `inside` is 1 for a region that turns by
// whole quarters and lies inside its page. The other values are 0 where it is 0, and for a region of no pixels
typedef struct
{
    embed_word first;
    embed_i64 across;
    embed_i64 down;
    unsigned int inside;
} AtlasTurn;

// the walk of `region` on a page of `page_width` by `page_height` pixels
static inline AtlasTurn atlas_turn_of(const Reddo2dAtlasRegion *region, unsigned int page_width,
                                      unsigned int page_height)
{
    // the read keeps a turn from 0 to below 360 degrees, and so the cast gives the quarters 0 to 3
    const unsigned int quarters = (unsigned int)(region->rotate / 90.0f);
    const int sideways = (quarters % 2u) != 0u;
    const unsigned long long wide = sideways ? region->height : region->width;
    const unsigned long long tall = sideways ? region->width : region->height;
    const int inside = (region->rotate == (90.0f * (float)quarters)) && (quarters < 4u) &&
                       ((region->x + wide) <= page_width) && ((region->y + tall) <= page_height);
    // a packer gives a region of no pixels to an image that is all clear
    if (!inside || (region->width == 0u) || (region->height == 0u))
    {
        return (AtlasTurn){.inside = inside ? 1u : 0u};
    }
    const unsigned int right = region->width - 1u;
    const unsigned int foot = region->height - 1u;
    const unsigned int x[4] = {0u, 0u, right, foot};
    const unsigned int y[4] = {0u, right, foot, 0u};
    const embed_i64 stride = (embed_i64)page_width;
    const embed_i64 across[4] = {1, -stride, -1, stride};
    const embed_i64 down[4] = {stride, 1, -stride, -1};
    // the place is inside the page, whose pixels are in one cell, and so it fits a size
    return (AtlasTurn){.first = ((embed_word)(region->y + y[quarters]) * page_width) + region->x + x[quarters],
                       .across = across[quarters],
                       .down = down[quarters],
                       .inside = 1u};
}

#endif
