// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sheet_cut.h: the layers of a character sheet on the bones of a body. The sheet shows the character from the front,
// from the side and from behind, each part on a layer of its own. The body has the joints, and the turn of it gives
// their places in each of the three views (turn.h).
//
// A layer that lies along a limb goes on that limb, and a joint inside it cuts it in two. Each other layer goes on the
// trunk or on the head. The front decides, as the limbs lie apart there. A layer of the side or of the back with the
// same name goes the same way. Thus the words of a name do not count. An image has a place on its bone that puts it
// where the sheet has it (sheet_cut.c)
#ifndef REDDO2D_SHEET_CUT_H
#define REDDO2D_SHEET_CUT_H
#include "embed_dispatch_layout.h"
#include "graphics/raster/raster.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "skeleton.h"

// the views of a sheet
#define REDDO2D_SHEET_FRONT 0u
#define REDDO2D_SHEET_SIDE 1u
#define REDDO2D_SHEET_BACK 2u
#define REDDO2D_SHEET_VIEWS 3u
// the layers of a sheet at most
#define REDDO2D_SHEET_LAYERS 512u
// the bytes of the name of an image
#define REDDO2D_SHEET_NAME 128u

// A layer of a sheet: its name with no view before it, and its view. `bone` is the name of the bone that takes it
// whole, EMBED_NULL for the bone that the cut finds
typedef struct
{
    char name[REDDO2D_SHEET_NAME];
    unsigned int view;
    const char *bone;
} Reddo2dSheetLayer;

// The call that gives the pixels of the layer `layer`, a raster with the size of the sheet. It lasts until the next
// call, and EMBED_NULL is a layer that does not read
typedef const Raster *(*Reddo2dSheetLayerRead)(void *context, unsigned int layer);
// the call that takes the image `name`. The raster lasts until the call returns. The answer is REDDO2D_READ, or a
// refusal
typedef unsigned int (*Reddo2dSheetImagePut)(void *context, const char *name, const Raster *image);

typedef struct Reddo2dSheetCutCfg Reddo2dSheetCutCfg;

// The body `skeleton_read`, whose text is the `length` bytes at `text`, with the images of a sheet, onto the empty text
// `text_out`. The `layers` layers at `layers_read` go from the lowest up, and `layer_read` gives the pixels of each
// with `context`. `places_read` has the place of the character on the sheet in each view, x and y of the ground under
// it.
//
// `scale` is the size of the character on the sheet as a part of the size of the body, and 0 is 1.
//
// Each image goes to `image_put`, and its path in the text has `folder` before it. An image shows from its own view
// alone, as its attachment ends with `_front`, `_side` or `_back`. The side of a sheet looks to the left. A limb that
// the side hides takes the images of the one before it.
//
// The cells come from `owner`. The answer is REDDO2D_READ, REDDO2D_NO_CELL, or REDDO2D_RANGE for a body with no limbs.
// REDDO2D_NAME_UNKNOWN is for a `bone` that the body does not have. REDDO2D_TABLE_FULL is for more images than a
// skeleton has slots, or for more layers than REDDO2D_SHEET_LAYERS. It is also the refusal of an `image_put`
unsigned int reddo2d_sheet_cut_made(const Reddo2dSheetCutCfg *args);

struct Reddo2dSheetCutCfg
{
    const Reddo2dSkeleton *skeleton_read;
    const char *text;
    unsigned int length;
    const Reddo2dSheetLayer *layers_read;
    unsigned int layers;
    Reddo2dSheetLayerRead layer_read;
    Reddo2dSheetImagePut image_put;
    void *context;
    const float (*places_read)[2];
    float scale;
    const char *folder;
    PlatformText *text_out;
    const CellOwner *owner;
};

typedef struct
{
    unsigned int (*made)(const Reddo2dSheetCutCfg *args);
} Reddo2dSheetCutNs;
EMBED_TABLE_LAYOUT(Reddo2dSheetCutNs, made);
EMBED_TABLE_STORAGE Reddo2dSheetCutNs reddo2d_sheet_cut EMBED_UNUSED = {
    .made = reddo2d_sheet_cut_made,
};

#endif
