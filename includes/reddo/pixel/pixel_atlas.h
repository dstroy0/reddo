// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_atlas.h: a sprite as an atlas that a game plays from (atlas.h), with the pages of its images. A GIF, an
// animated PNG and a file of Aseprite thus go into a game with no other program.
//
// The whole sprite is an animation of the name `name`, with a region for each frame. Each tag is an animation of its
// own name, with the frames in the direction of the tag. A frame has its time in milliseconds, its trim, and its place
// in the whole image. The first slice with a pivot gives the origin of each frame.
//
// Two frames with the same pixels have one place on a page (art_pack.h)
#ifndef REDDO_PIXEL_ATLAS_H
#define REDDO_PIXEL_ATLAS_H
#include "embed_dispatch_layout.h"
#include "pixel.h"

typedef struct PixelAtlasCfg PixelAtlasCfg;

// The page `page` of the atlas, one of `pages`, given to the caller, whole and with straight colors. The caller puts
// the name of its file into `name`, of REDDO2D_CHAIN_BYTES bytes. The answer is REDDO2D_READ, or a refusal, which ends
// the atlas
typedef unsigned int (*PixelAtlasPage)(void *context, unsigned int page, unsigned int pages, const Raster *raster,
                                       char *name);

// The atlas of `sprite` onto `text_out`, after each page went to `page_put`. A tag can have the name of the sprite or
// of a tag before it. Its animation then has a number after the name, as in `walk_2`. A colon in a name becomes a line,
// and a tag with no name gives no animation. The answer is REDDO2D_READ, the refusal of a page, or one of these:
// - REDDO2D_TOO_LARGE for more than REDDO2D_REGIONS frames, and for a frame that is larger than a page
// - REDDO2D_TEXT_LONG for a name past its bound
// - REDDO2D_NO_CELL
unsigned int pixel_atlas_made(const PixelAtlasCfg *args);

struct PixelAtlasCfg
{
    const PixelSprite *sprite;
    const char *name;
    PixelAtlasPage page_put;
    void *context;
    Reddo2dShadow *text_out;
    const CellOwner *owner;
};

typedef struct
{
    unsigned int (*made)(const PixelAtlasCfg *args);
} PixelAtlasNs;
EMBED_TABLE_LAYOUT(PixelAtlasNs, made);
EMBED_TABLE_STORAGE PixelAtlasNs pixel_atlas EMBED_UNUSED = {
    .made = pixel_atlas_made,
};

#endif
