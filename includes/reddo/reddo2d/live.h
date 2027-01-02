// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// live.h: the live limbs of a skeleton. A skeleton whose regions are strokes and images plays live. Its bake paints no
// page of frames. It keeps the joints of each frame instead, and the draw puts each limb through the compositor.
//
// A stroke is a `line`, a `quad` or a `cubic` with a pen, a `dot`, or a `circle` with no pen. Its `slot` blends
// normal, as two strokes overlap at a joint and each other blend would show that. The bake cuts each curve into
// REDDO2D_LIVE_STEPS capsules once. Each capsule has its ends and its radius in the units of its bone.
//
// An image is a PNG file. Most images are pictures. The pixels of a picture go on the page of the skeleton. The draw
// gives its triangles to the compositor in each frame, as the runtimes of Spine give a region or a mesh to a renderer.
// A vertex of a picture is a vertex of its mesh, or a corner of its region.
//
// A small image of REDDO2D_LIVE_SIDE pixels a side at most gives capsules instead, in a skeleton that also has strokes.
// The bake cuts each row of it into runs of one color, and each run is a capsule. Thus it keeps the look of its pixels.
// The pixels of such a region must stay as wide as they are tall, and its `slot` must blend normal.
//
// A mesh can move an image, as hair moves on a head. Its picture or its capsules then have vertices, and a vertex
// has weights. A weight is a place on a bone with its share of the vertex. Thus the image bends with the bones
// (bake_live_warp.c). Each frame holds the matrix of each bone that a weight names.
//
// Each frame also holds the offsets that a deform key gives the vertices of a mesh.
//
// A clip has vertices as a mesh has them. The draw cuts the pictures of the slots from the clip to its end by its
// polygon (scene_clip.c). A skeleton with strokes has no live clip, as a capsule takes no cut.
//
// A joint is the place of one `slot` in one frame: the matrix of its bone, the scale of its pen, and its light color.
// The matrix takes a point of the bone to the units of the skeleton, from the root of the frame. The joints of a frame
// go by `slot`, and the order of the frame gives the draw order. The frames go in the order of the bake, and the
// `frame` of each region of the atlas is the place of its frame. Each value is in 16.16 (live.c, bake_live.c)
#ifndef REDDO2D_LIVE_H
#define REDDO2D_LIVE_H
#include "../physics/physics.h"
#include "embed_dispatch_layout.h"
#include "png_art.h"
#include "skeleton.h"

typedef struct Reddo2dLiveCfg Reddo2dLiveCfg;

// the capsules of a `quad` or a `cubic`
#define REDDO2D_LIVE_STEPS 8u
// the most pixels of a side of an image that plays live
#define REDDO2D_LIVE_SIDE 64u
// The most pixels of a side of a picture, and of the pictures of a skeleton. A skeleton past them bakes its frames
#define REDDO2D_LIVE_PICTURE_SIDE 4096u
#define REDDO2D_LIVE_PICTURE_PIXELS (1ULL << 24u)
// the count of the capsules of a joint that draws a picture, and its first is then the place of the picture
#define REDDO2D_LIVE_PICTURED 0xffffffffu
// the same for a joint that starts a clip, and its first is then the place of the clip
#define REDDO2D_LIVE_CLIPPED 0xfffffffeu

// A capsule: its ends and its radius in the units of its bone, and its color, BGRA multiplied by its alpha. `from` and
// `to` are the places of its ends among the vertices plus 1, where a mesh moves it, or 0 (bake_live_warp.c)
typedef struct
{
    embed_i32 x0;
    embed_i32 y0;
    embed_i32 x1;
    embed_i32 y1;
    embed_i32 radius;
    embed_u32 color;
    embed_u32 from;
    embed_u32 to;
} Reddo2dLiveCapsule;

// A joint: the first of the capsules of its attachment and their count, 0 where it draws nothing, or
// REDDO2D_LIVE_PICTURED. Then the matrix of
// its bone as a, b, c, d, x and y. A point x, y of the bone goes to a x + b y + x across and c x + d y + y down. Last
// come the scale of a pen on the bone, and the light color, BGRA multiplied by its alpha. `dark` has the dark color
// and the blend (REDDO2D_LIVE_DARK)
typedef struct
{
    embed_u32 first;
    embed_u32 count;
    embed_i32 matrix[6];
    embed_i32 pen;
    embed_u32 light;
    embed_u32 dark;
} Reddo2dLiveJoint;

// the dark color of a joint as BGR, and the blend of its `slot`, a code of REDDO2D_BLEND_* of skeleton.h
#define REDDO2D_LIVE_DARK(dark_) ((dark_) & 0x00ffffffu)
#define REDDO2D_LIVE_BLEND(dark_) ((dark_) >> 24u)

// The most points of the ragdoll of a skeleton: one at the origin and one at the end of each of its bones. Then the
// place of no point
#define REDDO2D_LIVE_POINTS (2u * REDDO2D_BONES)
#define REDDO2D_LIVE_NO_POINT 65535u

// The most reaches of the ragdoll of a skeleton: one for each of its constraints
#define REDDO2D_LIVE_REACHES REDDO2D_CONSTRAINTS

// A reach of a rig: an `ik` constraint of the skeleton on the points of its bones. `bone` is the chain of its target
// bone. `root` is the point at the origin of its first bone. `joint` is the point at the origin of its second bone,
// REDDO2D_LIVE_NO_POINT for a limb of one bone. `end` is the point at the end of its last bone. `softness` is in the
// units of the skeleton in 16.16, and `bend` is 1 for `bendPositive`, else -1
typedef struct
{
    char bone[REDDO2D_CHAIN_BYTES];
    embed_u16 root;
    embed_u16 joint;
    embed_u16 end;
    embed_i32 softness;
    embed_i32 bend;
} Reddo2dLiveReach;

// The rig of the ragdoll of a skeleton: the count of its points, and the parent of each point, REDDO2D_LIVE_NO_POINT
// for the root. A parent comes before its child. Each point is a place on a bone: its bone, and its place in the units
// of the bone in 16.16. `radius` is the most radius in those units of a capsule that ends at the point.
//
// The origin of each bone under the root of the drawn bones is a point. A bone within 4 units of the origin of its
// parent shares the point of its parent. A drawn bone with no point at the end of it takes one more point at the far
// end of its capsules. A count of 0 points is a skeleton with no ragdoll.
//
// A bone at the origin of a parent that draws has no point where no key and no constraint turns it. Its slots take the
// body of the parent. Thus a face that only glides stays on its head in the ragdoll.
//
// A point is upright, 1, where its parent is the root or an upright point. Its bone in the first frame also goes up
// more than it goes across. The upright points are the line of the body from the root to the head.
//
// `marks` holds the PHYSICS_MARK_* bits of each point (physics.h). The point at the end of each bone that a `physics`
// constraint turns is loose. The strength of the body
// does not hold such a point, and it swings from the body. `swing` is the stiffness of its drive, from the `strength`
// and the `mass` of the constraint. `drag` is the share of its speed that a step takes, from the `damping`. Each is in
// 16.16.
//
// A loose point whose bone moves a part of a mesh has the mark PHYSICS_MARK_HELD. The mesh joins it to the body, as it
// joins hair to a head. Thus its joint has a range, and the joint of a scarf has none.
//
// The point at the root of such a chain on the body has the mark PHYSICS_MARK_PINNED. It rides on the bone of the body
// from its parent to the point `pin_tip` (physics.h).
//
// Then come its reaches, one for each `ik` constraint of 1 or 2 bones whose bones have their own points, in the order
// of the constraints
typedef struct
{
    unsigned int points;
    embed_u16 parent[REDDO2D_LIVE_POINTS];
    unsigned char bone[REDDO2D_LIVE_POINTS];
    unsigned char upright[REDDO2D_LIVE_POINTS];
    embed_i32 local[REDDO2D_LIVE_POINTS][2];
    embed_i32 radius[REDDO2D_LIVE_POINTS];
    unsigned char marks[REDDO2D_LIVE_POINTS];
    embed_u16 pin_tip[REDDO2D_LIVE_POINTS];
    embed_i32 swing[REDDO2D_LIVE_POINTS];
    embed_i32 drag[REDDO2D_LIVE_POINTS];
    unsigned int reaches;
    Reddo2dLiveReach reach[REDDO2D_LIVE_REACHES];
} Reddo2dLiveRig;

// The body of a `slot` in the ragdoll: the point at the origin of its bone, and the point at the end of its bone. Each
// is REDDO2D_LIVE_NO_POINT where the bone has none. The turn from the end in the pose to the end in the ragdoll turns
// the capsules of the slot
typedef struct
{
    embed_u16 origin;
    embed_u16 tip;
} Reddo2dLiveBody;

// A weight of a vertex. `bone` is the place of its bone among the bones of the meshes. Then come its place on that bone
// in the units of the bone, and its share of the vertex, in 16.16
typedef struct
{
    embed_u32 bone;
    embed_i32 x;
    embed_i32 y;
    embed_i32 share;
} Reddo2dLiveWeight;

// A vertex at an end of a capsule: the first of its weights and their count. `bend` is the place of its bend plus 1
// where a deform key can move the mesh, or 0
typedef struct
{
    embed_u32 first;
    embed_u32 count;
    embed_u32 bend;
} Reddo2dLiveVertex;

// The bend of a vertex: the three corners of its triangle, and the part of each at the vertex in 16.16
typedef struct
{
    embed_u32 corner[3];
    embed_i32 part[3];
} Reddo2dLiveBend;

// A corner, which is a vertex of a mesh that a deform key can move: the first of its pulls and their count. Then comes
// the place of its first offset among those of the mesh
typedef struct
{
    embed_u32 first;
    embed_u32 count;
    embed_u32 offset;
} Reddo2dLiveCorner;

// A pull of a corner: the place of its bone among the bones of the meshes, and its weight in 16.16
typedef struct
{
    embed_u32 bone;
    embed_i32 share;
} Reddo2dLivePull;

// A picture: the first of its vertices, of its texels and of its indexes, with the count of the vertices and of the
// indexes. A vertex has one texel, and a triangle has three indexes, which are places among the vertices. Then comes
// the rectangle of its image on the page of the skeleton
typedef struct
{
    embed_u32 vertex;
    embed_u32 texel;
    embed_u32 vertices;
    embed_u32 index;
    embed_u32 indexes;
    embed_u32 x;
    embed_u32 y;
    embed_u32 width;
    embed_u32 height;
} Reddo2dLivePicture;

// A clip: the first of its vertices and their count, and the `slot` after which it ends, REDDO2D_SLOTS for none.
// `flags` has the bits of its `convex` and its `inverse` (scene_clip.c)
typedef struct
{
    embed_u32 vertex;
    embed_u32 vertices;
    embed_u32 end_slot;
    embed_u32 flags;
} Reddo2dLiveClip;
#define REDDO2D_LIVE_CLIP_CONVEX 1u
#define REDDO2D_LIVE_CLIP_INVERSE 2u

// the place of a vertex of a picture in its rectangle, in texels in 16.16
typedef struct
{
    embed_i32 x;
    embed_i32 y;
} Reddo2dLiveTexel;

// A bone that a weight names: its place among the bones of the skeleton, and its body in the ragdoll. `meshed` is 1
// where a mesh names it, and 0 where the picture of a region alone does
typedef struct
{
    embed_u32 bone;
    Reddo2dLiveBody body;
    embed_u32 meshed;
} Reddo2dLiveBone;

// The counts of the records of each table. `alone` is 1 for a skeleton with no stroke, whose images are all
// pictures. `offsets` is the count of the pairs of numbers of the offsets in each frame. `points` is the count of the
// points of the rig, or the most that the skeleton can have before the bake makes the rig
typedef struct
{
    embed_u32 capsules;
    embed_u32 frames;
    embed_u32 slots;
    embed_u32 vertices;
    embed_u32 weights;
    embed_u32 bones;
    embed_u32 points;
    embed_u32 bends;
    embed_u32 corners;
    embed_u32 pulls;
    embed_u32 offsets;
    embed_u32 pictures;
    embed_u32 texels;
    embed_u32 indexes;
    embed_u32 clips;
    embed_u32 alone;
} Reddo2dLiveCounts;

// The live limbs of a skeleton: its capsules, and the joints and the draw order of each frame, `slots` of each. A
// count of 0 frames is a skeleton that does not play live.
//
// Then come the rig of its ragdoll and the body of each `slot`. Each frame then holds the place of each point from
// the root of the frame, across and down. It also holds the length of the link of each point to its parent. Each frame
// holds the points of the rig, in 16.16.
//
// `ranges` has the range of each joint of the ragdoll over the frames, which each play of the same skeleton shares. It
// is EMBED_NULL where nobody worked them out, and a ragdoll then reads the frames.
//
// Then come the vertices, the weights, and the bones that the weights name. `matrices` has the matrix of each of those
// bones in each frame, six numbers each as a joint holds them.
//
// Last come the bends, the corners and the pulls of the meshes that a deform key can move. `offset_place` has the place
// of each `slot` with such a mesh in the offsets of a frame plus 1, or 0. There the pair of the `slot` has the mesh
// that the frame shows plus 1, or 0. Then come the offsets of that mesh in 16.16, across and down. Last are the
// pictures, their texels and their indexes, and then the clips. A clip has vertices as a mesh has them, and a deform
// key can move them too
typedef struct
{
    Reddo2dLiveCounts counts;
    Reddo2dLiveCapsule *capsules;
    Reddo2dLiveJoint *joints;
    unsigned char *order;
    unsigned int slots;
    unsigned int frames;
    Reddo2dLiveRig *rig;
    Reddo2dLiveBody *bodies;
    embed_i32 *targets;
    embed_i32 *rests;
    const PhysicsRange *ranges;
    Reddo2dLiveVertex *vertices;
    Reddo2dLiveWeight *weights;
    Reddo2dLiveBone *bones;
    embed_i32 *matrices;
    Reddo2dLiveBend *bends;
    Reddo2dLiveCorner *corners;
    Reddo2dLivePull *pulls;
    embed_u32 *offset_place;
    embed_i32 *offsets;
    Reddo2dLivePicture *pictures;
    Reddo2dLiveTexel *texels;
    embed_u32 *indexes;
    Reddo2dLiveClip *clips;
} Reddo2dLive;

// Whether `skeleton_read` plays live. Its counts go into `counts_out`, with its slots and no frames. The answer is 1
// for a skeleton of strokes and images, and 0 for one that bakes its frames. The images are the `parts_count`
// parts at `parts_read`, with the raster of each file at `rasters`. Without them, a region with an image does not play
// live. With `strokes` of 1 the answer is 0 for a skeleton with no stroke, whose frames the caller wants as pixels
unsigned int reddo2d_live_counted(const Reddo2dLiveCfg *args);
// the bytes of the tables of a live skeleton of the counts `counts_read`
unsigned long long reddo2d_live_bytes(const Reddo2dLiveCfg *args);
// The tables of `live` laid in `cell` of reddo2d_live_bytes, with its counts. The capsules stay for the bake to fill
void reddo2d_live_laid(const Reddo2dLiveCfg *args);

struct Reddo2dLiveCfg
{
    const Reddo2dSkeleton *skeleton_read;
    const Reddo2dPngPart *parts_read;
    unsigned int parts_count;
    const Raster *const *rasters;
    unsigned int strokes;
    Reddo2dLiveCounts *counts_out;
    const Reddo2dLiveCounts *counts_read;
    Reddo2dLive *live;
    void *cell;
};

typedef struct
{
    unsigned int (*counted)(const Reddo2dLiveCfg *args);
    unsigned long long (*bytes)(const Reddo2dLiveCfg *args);
    void (*laid)(const Reddo2dLiveCfg *args);
} Reddo2dLiveNs;
EMBED_TABLE_LAYOUT(Reddo2dLiveNs, counted, bytes, laid);
EMBED_TABLE_STORAGE Reddo2dLiveNs reddo2d_live EMBED_UNUSED = {
    .counted = reddo2d_live_counted,
    .bytes = reddo2d_live_bytes,
    .laid = reddo2d_live_laid,
};

#endif
