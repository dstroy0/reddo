// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_highlight.h: Highlight attachments of Spine. The edges of the images under the pointer and of the selected
// images go onto one layer. The calls hold no state (skeleton_highlight.c)
#ifndef REDDO_SKELETON_HIGHLIGHT_H
#define REDDO_SKELETON_HIGHLIGHT_H
#include "../../../includes/reddo/reddo2d/bake.h"
#include "../../../includes/reddo/reddo2d/sheet.h"
#include "skeleton_ghost.h"

// the words of a set with a bit for each `slot`
#define REDDO_SKELETON_HIGHLIGHT_WORDS (REDDO2D_SLOTS / 64u)

typedef struct ReddoSkeletonHighlightCfg ReddoSkeletonHighlightCfg;

// 1 where the place `x`, `y` is in the box of an image, and thus an image can be under it
int reddo_skeleton_highlight_near(const ReddoSkeletonHighlightCfg *args);
// A bit into `slots_out` for each `slot` that shows an image and is `lead`, `hovered` or in `picks_read`. The answer is
// 1 where there is one
int reddo_skeleton_highlight_chosen(const ReddoSkeletonHighlightCfg *args);
// The rectangle that holds the images of `slots_read`, inside a frame of `width` by `height`, into `layer_out`. The
// pixels of the layer stay as they are
void reddo_skeleton_highlight_laid(const ReddoSkeletonHighlightCfg *args);
// The edge of the image of each `slot` of `slots_read` drawn onto the clear layer `layer`. The pose bake of `sheet`
// paints each image alone, from `pose`. The pose is the same after the call. 1, or 0 where the pool gives no cell or
// the paint refuses
int reddo_skeleton_highlight_drawn(const ReddoSkeletonHighlightCfg *args);

// The calls go over the `count` outlines at `outlines_read`, with their places at `places_read`. `picks_read` is
// EMBED_NULL for no selection, and `lead` and `hovered` are REDDO2D_NONE for none
struct ReddoSkeletonHighlightCfg
{
    const Reddo2dBakeOutline *outlines_read;
    unsigned int count;
    const float *places_read;
    float x;
    float y;
    unsigned int lead;
    unsigned int hovered;
    const unsigned long long *picks_read;
    const unsigned long long *slots_read;
    unsigned int width;
    unsigned int height;
    Reddo2dSheet *sheet;
    Reddo2dPose *pose;
    const ReddoSkeletonGhostLayer *layer;
    const CellOwner *owner;
    unsigned long long *slots_out;
    ReddoSkeletonGhostLayer *layer_out;
};

typedef struct
{
    int (*near)(const ReddoSkeletonHighlightCfg *args);
    int (*chosen)(const ReddoSkeletonHighlightCfg *args);
    void (*laid)(const ReddoSkeletonHighlightCfg *args);
    int (*drawn)(const ReddoSkeletonHighlightCfg *args);
} ReddoSkeletonHighlightNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonHighlightNs, near, chosen, laid, drawn);
EMBED_TABLE_STORAGE ReddoSkeletonHighlightNs reddo_skeleton_highlight EMBED_UNUSED = {
    .near = reddo_skeleton_highlight_near,
    .chosen = reddo_skeleton_highlight_chosen,
    .laid = reddo_skeleton_highlight_laid,
    .drawn = reddo_skeleton_highlight_drawn,
};

#endif
