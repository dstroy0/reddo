// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_ghost.h: the ghosts of the `Ghosting` view of Spine. The calls list them, lay their images on one layer, and
// make the lines of Xray and Motion Vectors. They hold no state (skeleton_ghost.c)
#ifndef REDDO_SKELETON_GHOST_H
#define REDDO_SKELETON_GHOST_H
#include "../../../includes/reddo/reddo2d/bake.h"
#include "../sheets/sheets.h"
#include "base/callback_cfg/callback_cfg.h"
#include "graphics/raster/raster.h"
#include "skeleton_sheet_key.h"

// The `Ghosting` view of Spine. Its sections are Frames, Keys and Motion Vectors. The checks of a section are Before,
// After and, for Frames alone, Current. Each section has a color for Before and one for After. Frames and Keys have two
// selects each: how a ghost shows its images, and how it shows its outline
#define REDDO_SKELETON_GHOST_FRAMES 0u
#define REDDO_SKELETON_GHOST_KEYS 1u
#define REDDO_SKELETON_GHOST_MOTION 2u
#define REDDO_SKELETON_GHOST_SECTIONS 3u
#define REDDO_SKELETON_GHOST_BEFORE 0u
#define REDDO_SKELETON_GHOST_AFTER 1u
#define REDDO_SKELETON_GHOST_CURRENT 2u
#define REDDO_SKELETON_GHOST_CHECKS 3u
#define REDDO_SKELETON_GHOST_COLORS (2u * REDDO_SKELETON_GHOST_SECTIONS)
#define REDDO_SKELETON_GHOST_LOOKS 4u
// the ways of a select: none, then Images or Silhouette, then Solid or Xray
#define REDDO_SKELETON_GHOST_NONE 0u
#define REDDO_SKELETON_GHOST_IMAGES 1u
#define REDDO_SKELETON_GHOST_SOLID 2u
#define REDDO_SKELETON_GHOST_SILHOUETTE 1u
#define REDDO_SKELETON_GHOST_XRAY 2u
#define REDDO_SKELETON_GHOST_WAYS 3u
// The sliders: three for each section, which are the frames before, the frames after and the step. The third one of
// Motion Vectors is the threshold in pixels. Then come the X offset and the Y offset in pixels for each frame
#define REDDO_SKELETON_GHOST_SECTION_SLIDERS 3u
#define REDDO_SKELETON_GHOST_OFFSETS (REDDO_SKELETON_GHOST_SECTION_SLIDERS * REDDO_SKELETON_GHOST_SECTIONS)
#define REDDO_SKELETON_GHOST_SLIDERS (REDDO_SKELETON_GHOST_OFFSETS + 2u)
#define REDDO_SKELETON_GHOST_FRAMES_MOST 30.0f
#define REDDO_SKELETON_GHOST_OFFSET_MOST 100.0f
// The options, a bit for each. With the last one, a ghost shows its bones. Then come the buttons of the bones, and the
// button that shows and hides all ghosts
#define REDDO_SKELETON_GHOST_ANCHOR 0u
#define REDDO_SKELETON_GHOST_TOP 1u
#define REDDO_SKELETON_GHOST_LOOP 2u
#define REDDO_SKELETON_GHOST_BONED 3u
#define REDDO_SKELETON_GHOST_OPTIONS 4u
#define REDDO_SKELETON_GHOST_BONES 0u
#define REDDO_SKELETON_GHOST_LOCK 1u
#define REDDO_SKELETON_GHOST_REFRESH 2u
#define REDDO_SKELETON_GHOST_SHOWN 3u
#define REDDO_SKELETON_GHOST_BUTTONS 4u

// The numbers of `Ghosting`. First come a bit for each check of each section, the colors 0xRRGGBBAA and the ways of the
// selects. Then come the numbers of the sliders, and a bit for each option
typedef struct
{
    unsigned int checks[REDDO_SKELETON_GHOST_SECTIONS];
    unsigned int colors[REDDO_SKELETON_GHOST_COLORS];
    unsigned int looks[REDDO_SKELETON_GHOST_LOOKS];
    float sliders[REDDO_SKELETON_GHOST_SLIDERS];
    unsigned int options;
} ReddoSkeletonGhostSettings;

// A ghost: its frame, how many frames it is from the frame on show, its color 0xRRGGBBAA, and its two ways. Then come
// whether a pose draws it, and its frame of the bake. A pose has a frame with the size of the whole frame
typedef struct
{
    float frame;
    float distance;
    unsigned int color;
    unsigned int images;
    unsigned int outline;
    int posed;
    ReddoSheetFrame sheet;
} ReddoSkeletonGhost;

// The outlines of a pose, their count, and their vertices. Then come its bones and their count. A bone that does not
// show has its tip at its origin
typedef struct
{
    const Reddo2dBakeOutline *outlines;
    unsigned int count;
    const float *places;
    const Reddo2dBakeBone *bones;
    unsigned int bone_count;
} ReddoSkeletonGhostShape;

// The pixels of a ghost, each multiplied by its alpha, with the pixels from one row to the next. Then comes its
// rectangle in the frame, with y down
typedef struct
{
    const Color *pixels;
    embed_word pitch;
    int x;
    int y;
    unsigned int width;
    unsigned int height;
} ReddoSkeletonGhostPixels;

// the layer of the images of the ghosts, and its rectangle in the frame, with y down
typedef struct
{
    Color *pixels;
    int x;
    int y;
    unsigned int width;
    unsigned int height;
} ReddoSkeletonGhostLayer;

// a line of a ghost in the pixels of the frame before its trim, and its color 0xAARRGGBB
typedef struct
{
    float ends[4];
    unsigned int color;
} ReddoSkeletonGhostLine;

// the lines of one bone
#define REDDO_SKELETON_GHOST_BONE_LINES 4u

typedef struct ReddoSkeletonGhostCfg ReddoSkeletonGhostCfg;

// 1 where the check `check` of the section `section` is on
int reddo_skeleton_ghost_checked(const ReddoSkeletonGhostCfg *args);
// The ghosts round the frame `at` of an animation of `frames` frames into `ghosts_out`, the farthest one first. That of
// Current comes last and stands over the others. With `loops` at 1, a ghost past an end of the animation wraps. `keys`
// has the keys of the overview, in the order of their frames. `spare` has the same room as `ghosts_out`. The answer is
// the count of the ghosts, at most `room`
unsigned int reddo_skeleton_ghost_listed(const ReddoSkeletonGhostCfg *args);
// The rectangle that holds the images of each of the `count` ghosts, into `layer_out`. The frame has the height
// `height`. The answer is the most pixels of one ghost, 0 where no ghost shows pixels
embed_word reddo_skeleton_ghost_laid(const ReddoSkeletonGhostCfg *args);
// The images of `ghost` from `pixels` put over the layer: its colors by the tint, or one color, and then its edge.
// `rows` has two rows of `room` pixels, the second one clear
void reddo_skeleton_ghost_put(const ReddoSkeletonGhostCfg *args);
// Xray: the edge of each image of `shape` as lines, with the move of `ghost`. `hulls` has the hull of each attachment.
// The lines go into `lines_out` after its first `count` lines. The answer is the new count, at most `room`
unsigned int reddo_skeleton_ghost_rayed(const ReddoSkeletonGhostCfg *args);
// The option Bones: the edge of each bone of `shape` as lines, with the move and the color of `ghost`. The lines go out
// as those of Xray do
unsigned int reddo_skeleton_ghost_boned(const ReddoSkeletonGhostCfg *args);
// the frame that Motion Vectors compares with the frame `at`, on the side `check` of it
float reddo_skeleton_ghost_side(const ReddoSkeletonGhostCfg *args);
// Motion Vectors: a line from each vertex of an image of `shape` to its place in `other`, on the side `check`. A line
// shorter than the threshold does not show, and an image that changed between the two has no line. The lines go out as
// those of Xray do
unsigned int reddo_skeleton_ghost_vectors(const ReddoSkeletonGhostCfg *args);
// the hull of each mesh of `skeleton` into `hulls_out`, 0 for another attachment
void reddo_skeleton_ghost_hulls(const ReddoSkeletonGhostCfg *args);
// the number that a drag at the share `number` of the slider `slider` gives, before its ends
float reddo_skeleton_ghost_slid(const ReddoSkeletonGhostCfg *args);
// the number `number` inside the ends of the slider `slider`
float reddo_skeleton_ghost_ended(const ReddoSkeletonGhostCfg *args);

struct ReddoSkeletonGhostCfg
{
    const ReddoSkeletonGhostSettings *settings;
    unsigned int section;
    unsigned int check;
    float at;
    unsigned int frames;
    int loops;
    const ReddoSkeletonSheetKey *keys;
    unsigned int key_count;
    const ReddoSkeletonGhost *ghosts;
    const ReddoSkeletonGhost *ghost;
    unsigned int count;
    unsigned int height;
    const ReddoSkeletonGhostPixels *pixels;
    const ReddoSkeletonGhostLayer *layer;
    Color *rows;
    ReddoSkeletonGhostShape shape;
    ReddoSkeletonGhostShape other;
    const unsigned int *hulls;
    const Reddo2dSkeleton *skeleton;
    unsigned int slider;
    float number;
    unsigned int room;
    ReddoSkeletonGhost *ghosts_out;
    ReddoSkeletonGhost *spare;
    ReddoSkeletonGhostLayer *layer_out;
    ReddoSkeletonGhostLine *lines_out;
    unsigned int *hulls_out;
};

typedef struct
{
    int (*checked)(const ReddoSkeletonGhostCfg *args);
    unsigned int (*listed)(const ReddoSkeletonGhostCfg *args);
    embed_word (*laid)(const ReddoSkeletonGhostCfg *args);
    void (*put)(const ReddoSkeletonGhostCfg *args);
    unsigned int (*rayed)(const ReddoSkeletonGhostCfg *args);
    unsigned int (*boned)(const ReddoSkeletonGhostCfg *args);
    float (*side)(const ReddoSkeletonGhostCfg *args);
    unsigned int (*vectors)(const ReddoSkeletonGhostCfg *args);
    void (*hulls)(const ReddoSkeletonGhostCfg *args);
    float (*slid)(const ReddoSkeletonGhostCfg *args);
    float (*ended)(const ReddoSkeletonGhostCfg *args);
} ReddoSkeletonGhostNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonGhostNs, checked, listed, laid, put, rayed, boned, side, vectors, hulls, slid, ended);
EMBED_TABLE_STORAGE ReddoSkeletonGhostNs reddo_skeleton_ghost EMBED_UNUSED = {
    .checked = reddo_skeleton_ghost_checked,
    .listed = reddo_skeleton_ghost_listed,
    .laid = reddo_skeleton_ghost_laid,
    .put = reddo_skeleton_ghost_put,
    .rayed = reddo_skeleton_ghost_rayed,
    .boned = reddo_skeleton_ghost_boned,
    .side = reddo_skeleton_ghost_side,
    .vectors = reddo_skeleton_ghost_vectors,
    .hulls = reddo_skeleton_ghost_hulls,
    .slid = reddo_skeleton_ghost_slid,
    .ended = reddo_skeleton_ghost_ended,
};

#endif
