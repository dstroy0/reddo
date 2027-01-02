// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sheet_cut_internal.h: what the cut of a sheet and the drawings between its views share (sheet_cut.c, sheet_round.c)
#ifndef REDDO2D_SHEET_CUT_INTERNAL_H
#define REDDO2D_SHEET_CUT_INTERNAL_H
#include "bone_id.h"
#include "sheet_cut.h"
#include "turn.h"

// the drawings between the views: two between the front and the side, and two between the side and the back
#define CUT_ROUND_YAWS 4u
// those drawings of a skeleton at most, as a bone has one set for itself and one for what hangs behind it
#define CUT_ROUNDS (REDDO2D_BONES * CUT_ROUND_YAWS)

// the `far` of a part with two bones that the side hides, as the plates of a shoulder. It goes over the limb there
#define CUT_FAR_PART 2u

// the images of a cut at most. Those of a view between two others have no `slot`, as they go into one drawing of a bone
#define CUT_IMAGES 768u

// A line of a bone in a view: its two ends
typedef struct
{
    float from[2];
    float to[2];
} CutLine;

// An image on a bone: the bone, its view, its layer, its name, and its place there. `pixels` is its cell, which the
// image of a hidden limb shares. `far` is 1 for an image of the limb that the view hides, and `given` for one of a
// layer with a bone of its own. `behind` is 1 for one that hangs behind the legs. `yaw` is the yaw of a drawing between
// two views
typedef struct
{
    unsigned int bone;
    unsigned int view;
    unsigned int layer;
    char name[REDDO2D_SHEET_NAME];
    float x;
    float y;
    float rotation;
    float scale_x;
    float scale_y;
    unsigned int width;
    unsigned int height;
    Color *pixels;
    unsigned int far;
    unsigned int given;
    unsigned int behind;
    unsigned int yaw;
} CutImage;

// Where a layer went: on a bone of the body whole, or along a limb of the level `level`. `bone` is REDDO2D_NONE for a
// limb, and `went` is 0 for a layer that went nowhere. `behind` is 1 for a layer of the trunk that the front draws
// under the legs
typedef struct
{
    unsigned int went;
    unsigned int bone;
    unsigned int level;
    unsigned int behind;
} CutWay;

// The room of a cut: the identities of the body, and the place and the line of each bone in the view at work. `limb`
// has the chain of each bone, REDDO2D_NONE for a bone of none. Then come the images with their count, and the drawings
// between the views with theirs. Last is the way of each layer
typedef struct
{
    Reddo2dBoneIds ids;
    Reddo2dTurnPlace place[REDDO2D_BONES];
    CutLine line[REDDO2D_BONES];
    unsigned int limb[REDDO2D_BONES];
    CutImage image[CUT_IMAGES];
    unsigned int images;
    CutImage round[CUT_ROUNDS];
    unsigned int rounds;
    CutWay way[REDDO2D_SHEET_LAYERS];
} CutRoom;

// The cut: its values, the units of the body for a pixel of the sheet, and its room. Last is the layer at work with the
// box of its pixels
typedef struct
{
    const Reddo2dSheetCutCfg *args;
    float unit;
    CutRoom *room;
    const Raster *layer;
    Rect box;
} Cut;

// 1 where the sheet has a layer of the view `view` (sheet_cut.c)
int sheet_cut_has(const Cut *cut, unsigned int view);
// The pixels of the part `own` of an image of the width `width` moved to the start of its cell (sheet_cut.c)
void sheet_cut_trimmed(Color *pixels, unsigned int width, Rect own);
// The drawings between the views of each bone that has images of the front, of the side and of the back. Each one goes
// to `image_put` and into the room (sheet_round.c). The answer is REDDO2D_READ, or a refusal
unsigned int sheet_rounds_put(Cut *cut);

#endif
