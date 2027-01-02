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

// The views of a sheet. The last four are between the front or the back and the sides. A sheet can have none of them,
// or those that look to the left alone. The ones to the right are then the turn of them
#define REDDO2D_SHEET_FRONT 0u
#define REDDO2D_SHEET_SIDE 1u
#define REDDO2D_SHEET_BACK 2u
#define REDDO2D_SHEET_FRONT_LEFT 3u
#define REDDO2D_SHEET_BACK_LEFT 4u
#define REDDO2D_SHEET_FRONT_RIGHT 5u
#define REDDO2D_SHEET_BACK_RIGHT 6u
#define REDDO2D_SHEET_VIEWS 7u
// a layer of a thing that stands alone on the sheet, as the edge of a sword does
#define REDDO2D_SHEET_PIECE 7u
// the layers of a sheet at most
#define REDDO2D_SHEET_LAYERS 512u
// the bytes of the name of an image
#define REDDO2D_SHEET_NAME 128u

// A layer of a sheet: its name with no view before it, and its view. `skin` is the skin that its images go into,
// EMBED_NULL for the skin `default`. A weapon in a skin of its own is apart from the character, and it shows with that
// skin alone.
//
// `bone` is the name of the bone that takes it
// whole, EMBED_NULL for the bone that the cut finds. `other` is a second such bone, EMBED_NULL for none. The layer then
// goes to the nearer one. Thus one name does for the left arm and for the right arm
typedef struct
{
    char name[REDDO2D_SHEET_NAME];
    unsigned int view;
    const char *bone;
    const char *other;
    const char *skin;
    const char *piece;
    float place[2];
} Reddo2dSheetLayer;

// The layers of one bone and one skin of its own in a view become one image, as the parts of a weapon do.
//
// A layer of the view REDDO2D_SHEET_PIECE is a part of the drawing `piece`, and `place` is the place on the sheet that
// goes on the bone. The drawings of a bone are the attachments of one `slot`, `<bone>.pieces`. One shows where an
// animation picks it. An animation thus turns a sword with its bone and picks the side of it that shows
//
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
// `pose` is the name of the pose of the character on the sheet, EMBED_NULL for the setup pose. The animations
// `<pose>_front`,
// `<pose>_side` and `<pose>_back` of the body have it for each view, and a view with none takes the setup pose. An arm
// that bends on the sheet then lies on its own bones. The new text keeps those animations, and no other one.
//
// Each image goes to `image_put`, and its path in the text has `folder` before it. An image shows from its own view
// alone, as its attachment ends with `_front`, `_side` or `_back`. The side of a sheet looks to the left. A limb that
// the side hides takes the images of the one before it, without those of a layer with a `bone`.
//
// Each bone with images of the front or of the back, and of the side, gets a drawing for the yaws between them: 45,
// 135, 225 and 315. Where the sheet has a view of its own there, its images show, and they turn round for
// the other side. The attachment ends with `_45` and so on, and the turn shows it there (sheet_round.c).
//
// A layer of the trunk that the front draws under the legs hangs behind the body, as a cape does. From the side, the
// new text draws the layer of that name over the legs. A leg that goes back then does not show through it.
//
// The cells come from `owner`. The answer is REDDO2D_READ, REDDO2D_NO_CELL, or REDDO2D_RANGE for a body with no limbs.
// REDDO2D_NAME_UNKNOWN is for a `bone` or a `pose` that the body does not have. REDDO2D_TABLE_FULL is for more images
// than a skeleton has slots, or for more layers than REDDO2D_SHEET_LAYERS. It is also the refusal of an `image_put`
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
    const char *pose;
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
