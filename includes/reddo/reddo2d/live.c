// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// live.c: whether a skeleton plays live, and the tables of its live limbs. The count reads each attachment and each
// shape once, and each `slot` once. The tables lie in one cell, which the caller takes at the count
#include "bake_internal.h"
#include "base/arith/arith.h"

// the bytes of `count` records of `size` bytes, aligned to 8
static unsigned long long live_part_bytes(unsigned long long count, unsigned long long size)
{
    return ((count * size) + 7ULL) & ~7ULL;
}

// The capsules of `shape` into `capsules`. The answer is 1, or 0 for a shape that is no stroke. A line with no pen
// draws nothing, and has no capsule
static unsigned int live_shape_counted(const Reddo2dShape *shape, unsigned int *capsules)
{
    const int pen = shape->stroke > 0.0f;
    switch (shape->kind)
    {
    case REDDO2D_SHAPE_LINE:
        *capsules += pen ? 1u : 0u;
        return 1u;
    case REDDO2D_SHAPE_QUAD:
    case REDDO2D_SHAPE_CUBIC:
        *capsules += REDDO2D_LIVE_STEPS;
        return pen ? 1u : 0u;
    case REDDO2D_SHAPE_DOT:
        *capsules += 1u;
        return 1u;
    case REDDO2D_SHAPE_CIRCLE:
        *capsules += 1u;
        return pen ? 0u : 1u;
    default:
        return 0u;
    }
}

// The marked bones, and the bones above them, have a scale across that differs from their scale down, or they have a
// shear. The setup pose or a key gives them
void bake_live_uneven_marked(const Reddo2dSkeleton *skeleton, unsigned char *uneven)
{
    for (unsigned int at = 0u; at < skeleton->count.bones; at += 1u)
    {
        const double *const value = skeleton->bones[at].value;
        // a comparison gives 0 or 1
        uneven[at] =
            (unsigned char)((arith_abs(value[REDDO2D_BONE_SCALE_X]) != arith_abs(value[REDDO2D_BONE_SCALE_Y])) ||
                            (value[REDDO2D_BONE_SHEAR_X] != 0.0) || (value[REDDO2D_BONE_SHEAR_Y] != 0.0));
    }
    for (unsigned int at = 0u; at < skeleton->count.keys; at += 1u)
    {
        const Reddo2dKey *const key = &skeleton->keys[at];
        if ((key->timeline < REDDO2D_TIMELINE_SCALE) || (key->timeline > REDDO2D_TIMELINE_SHEAR_Y))
        {
            continue;
        }
        // a key of both scales keeps a circle where the two are the same, and a key of one axis does not
        const int even =
            (key->timeline == REDDO2D_TIMELINE_SCALE) && (arith_abs(key->value[0]) == arith_abs(key->value[1]));
        uneven[REDDO2D_SKELETON_INDEX(key->target)] |= even ? 0u : 1u;
    }
    // a bone comes after its parent
    for (unsigned int at = 0u; at < skeleton->count.bones; at += 1u)
    {
        const unsigned int parent = skeleton->bones[at].parent;
        uneven[at] |= (parent == REDDO2D_NONE) ? 0u : uneven[parent];
    }
}

int bake_live_pictured(const Reddo2dSkeleton *skeleton, const unsigned char *uneven,
                       const Reddo2dAttachment *attachment, const Raster *image, unsigned int alone)
{
    const int large = (image->width > REDDO2D_LIVE_SIDE) || (image->height > REDDO2D_LIVE_SIDE);
    // two capsules side by side overlap, and a blend that is not normal would show the overlap
    const int blends = skeleton->slots[attachment->slot].value[REDDO2D_SLOT_BLEND] != 0.0;
    if ((alone != 0u) || large || blends || bake_mesh_is(attachment))
    {
        return (alone != 0u) || large || blends;
    }
    const double *const value = attachment->value;
    float size[2];
    bake_image_size(attachment, image, size);
    // a side of a small image is a small whole number, and its products with the other size are close to exact
    const float across = size[0] * (float)image->height;
    const float down = size[1] * (float)image->width;
    return (uneven[skeleton->slots[attachment->slot].bone] != 0u) ||
           (arith_abs(value[REDDO2D_ATTACHMENT_SCALE_X]) != arith_abs(value[REDDO2D_ATTACHMENT_SCALE_Y])) ||
           (arith_abs_f32(across - down) > (0.001f * down));
}

// A count of the live limbs of a skeleton. It has the call and the marks of the uneven bones. It has the marks of
// the slots with a deform key and of the bones that a weight names. Then come the counts and the pixels of the pictures
typedef struct
{
    const Reddo2dLiveCfg *args;
    unsigned char uneven[REDDO2D_BONES];
    unsigned char deformed[REDDO2D_SLOTS];
    unsigned char weighed[REDDO2D_BONES];
    Reddo2dLiveCounts counts;
    unsigned long long pixels;
} LiveCount;

// The capsules and the pictures of the images of the region or the mesh `attachment` added to `count`: its image, and
// each image of its sequence. A linked mesh takes the mesh of its parent. The answer is 1, or 0 for an image that is
// not a PNG file or that no page holds
static unsigned int live_images_counted(LiveCount *count, const Reddo2dAttachment *attachment)
{
    const Reddo2dLiveCfg *const args = count->args;
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    const Reddo2dBakeCfg art = {.parts_read = args->parts_read, .parts_count = args->parts_count};
    const VectorTransform upright = {.scale_x = 1.0f, .scale_y = 1.0f};
    const unsigned int images = bake_sequence_images(attachment);
    const int mesh = bake_mesh_is(attachment);
    // the place 0 is the image that the setup pose shows, and the images of the sequence come after it
    for (unsigned int at = 0u; at <= images; at += 1u)
    {
        // the read keeps the setup frame below the count of the images
        const unsigned int setup =
            (images != 0u) ? (unsigned int)attachment->value[REDDO2D_ATTACHMENT_SEQUENCE_SETUP] : 0u;
        unsigned int source = REDDO2D_NONE;
        if ((args->parts_read == EMBED_NULL) ||
            (bake_image_found(&art, attachment, (at == 0u) ? setup : (at - 1u), "", &source) != BAKE_PART))
        {
            return 0u;
        }
        const Raster *const image = args->rasters[args->parts_read[source].file];
        const int pictured = bake_live_pictured(skeleton, count->uneven, attachment, image, count->counts.alone);
        count->pixels += pictured ? ((unsigned long long)image->width * image->height) : 0ULL;
        if ((image->width > REDDO2D_LIVE_PICTURE_SIDE) || (image->height > REDDO2D_LIVE_PICTURE_SIDE) ||
            (count->pixels > REDDO2D_LIVE_PICTURE_PIXELS))
        {
            return 0u;
        }
        float size[2];
        bake_image_size(attachment, image, size);
        const BakeWarp warp = {.skeleton = skeleton,
                               .mesh = mesh ? bake_mesh_held(skeleton, attachment) : attachment,
                               .bone = skeleton->slots[attachment->slot].bone,
                               .image = image,
                               .bends = mesh && bake_live_bends(skeleton, count->deformed, attachment),
                               .pictured = pictured,
                               .mark = BAKE_WEIGHED_MESH,
                               .counts = &count->counts,
                               .weighed = count->weighed};
        if (mesh)
        {
            bake_live_warped(&warp);
        }
        else if (pictured)
        {
            bake_live_region_put(&warp, size, &upright);
        }
        else
        {
            count->counts.capsules += bake_live_image(EMBED_NULL, image, size, &upright);
        }
    }
    return 1u;
}

// whether a region of `skeleton` draws strokes
static int live_stroked(const Reddo2dSkeleton *skeleton)
{
    unsigned int strokes = 0u;
    for (unsigned int at = 0u; at < skeleton->count.attachments; at += 1u)
    {
        const Reddo2dAttachment *const attachment = &skeleton->attachments[at];
        strokes += ((attachment->type == REDDO2D_ATTACHMENT_REGION) && (attachment->shapes > 0u)) ? 1u : 0u;
    }
    return strokes != 0u;
}

// The capsules of the strokes of the region `attachment` added to `count`. The answer is 1, or 0 for a shape that is no
// stroke and for a round shape on an uneven bone. It is 0 too for strokes whose overlap a blend would show
static unsigned int live_strokes_counted(LiveCount *count, const Reddo2dAttachment *attachment)
{
    const Reddo2dSkeleton *const skeleton = count->args->skeleton_read;
    for (unsigned int shape = 0u; shape < attachment->shapes; shape += 1u)
    {
        const Reddo2dShape *const drawn = &skeleton->shapes[attachment->first_shape + shape];
        const int round = (drawn->kind == REDDO2D_SHAPE_CIRCLE) || (drawn->kind == REDDO2D_SHAPE_DOT);
        const int stretched = round && (count->uneven[skeleton->slots[attachment->slot].bone] != 0u);
        const int blends = skeleton->slots[attachment->slot].value[REDDO2D_SLOT_BLEND] != 0.0;
        if (stretched || blends || (live_shape_counted(drawn, &count->counts.capsules) == 0u))
        {
            return 0u;
        }
    }
    return 1u;
}

// The clip `attachment` added to `count`. The answer is 1, or 0 for a polygon past REDDO2D_PATH_VERTICES and for a clip
// in a skeleton with strokes, as a capsule takes no cut
static unsigned int live_clip_counted(LiveCount *count, const Reddo2dAttachment *attachment)
{
    const Reddo2dSkeleton *const skeleton = count->args->skeleton_read;
    if ((attachment->vertices > REDDO2D_PATH_VERTICES) || (count->counts.alone == 0u))
    {
        return 0u;
    }
    const BakeWarp warp = {.skeleton = skeleton,
                           .mesh = attachment,
                           .bone = skeleton->slots[attachment->slot].bone,
                           .bends = bake_live_bends(skeleton, count->deformed, attachment),
                           .mark = BAKE_WEIGHED_REGION,
                           .counts = &count->counts,
                           .weighed = count->weighed};
    bake_live_clip_put(&warp);
    return 1u;
}

unsigned int reddo2d_live_counted(const Reddo2dLiveCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    LiveCount count = {.args = args,
                       .counts = {.slots = skeleton->count.slots,
                                  .points = 2u * skeleton->count.bones,
                                  .alone = live_stroked(skeleton) ? 0u : 1u}};
    bake_live_uneven_marked(skeleton, count.uneven);
    bake_live_deformed(skeleton, count.deformed);
    count.counts.offsets = bake_live_offsets(skeleton, count.deformed, EMBED_NULL);
    unsigned int drawn = 0u;
    *args->counts_out = (Reddo2dLiveCounts){0};
    for (unsigned int at = 0u; at < skeleton->count.attachments; at += 1u)
    {
        const Reddo2dAttachment *const attachment = &skeleton->attachments[at];
        const unsigned int type = attachment->type;
        // no game draws a path or a placeholder, and the pose already has what a path moves
        const int kept = (type == REDDO2D_ATTACHMENT_BOUNDINGBOX) || (type == REDDO2D_ATTACHMENT_POINT) ||
                         (type == REDDO2D_ATTACHMENT_PATH) || (type == REDDO2D_ATTACHMENT_PLACEHOLDER);
        const int region = type == REDDO2D_ATTACHMENT_REGION;
        const int strokes = region && (attachment->shapes > 0u);
        const int image = (region && !strokes) || bake_mesh_is(attachment);
        const int clip = type == REDDO2D_ATTACHMENT_CLIPPING;
        unsigned int counted = kept ? 1u : 0u;
        counted = strokes ? live_strokes_counted(&count, attachment) : counted;
        counted = image ? live_images_counted(&count, attachment) : counted;
        counted = clip ? live_clip_counted(&count, attachment) : counted;
        if (counted == 0u)
        {
            return 0u;
        }
        drawn += kept ? 0u : 1u;
    }
    const Reddo2dBakeCfg art = {
        .skeleton_read = skeleton, .parts_read = args->parts_read, .parts_count = args->parts_count};
    // a picture has no normal map and no mask, and art that has them bakes its frames
    if ((count.counts.pictures != 0u) && bake_companions_named(&art))
    {
        return 0u;
    }
    // a skeleton that draws nothing has nothing to play live, and neither has one whose call wants its pixels
    if ((count.counts.alone != 0u) && ((drawn == 0u) || (args->strokes != 0u)))
    {
        return 0u;
    }
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        count.counts.bones += (count.weighed[bone] != 0u) ? 1u : 0u;
    }
    *args->counts_out = count.counts;
    return 1u;
}

// the parts of the tables in their cell
#define LIVE_PARTS 20u

// The bytes of each part of the tables, in the order of the cell. The parts are the capsules, the joints, the draw
// orders, the rig and the bodies. Then come the vertices, the weights, the bones and their matrices. Then come the
// bends, the corners, the pulls, the place of the offsets of each `slot`, and the offsets. The pictures, their texels,
// their indexes and the clips follow.
//
// Last are the places of the points and the lengths of the links. Thus the bake can lay the cell again at the points of
// its rig, and no part with records in it moves. The answer is the sum
static unsigned long long live_parts_counted(const Reddo2dLiveCounts *counts, unsigned long long *parts)
{
    const unsigned long long cells = (unsigned long long)counts->frames * counts->slots;
    const unsigned long long points = (unsigned long long)counts->frames * counts->points;
    const unsigned long long matrices = (unsigned long long)counts->frames * counts->bones * 6ULL;
    parts[0] = live_part_bytes(counts->capsules, EMBED_SIZEOF(Reddo2dLiveCapsule));
    parts[1] = live_part_bytes(cells, EMBED_SIZEOF(Reddo2dLiveJoint));
    parts[2] = live_part_bytes(cells, 1ULL);
    parts[3] = live_part_bytes(1ULL, EMBED_SIZEOF(Reddo2dLiveRig));
    parts[4] = live_part_bytes(counts->slots, EMBED_SIZEOF(Reddo2dLiveBody));
    parts[5] = live_part_bytes(counts->vertices, EMBED_SIZEOF(Reddo2dLiveVertex));
    parts[6] = live_part_bytes(counts->weights, EMBED_SIZEOF(Reddo2dLiveWeight));
    parts[7] = live_part_bytes(counts->bones, EMBED_SIZEOF(Reddo2dLiveBone));
    parts[8] = live_part_bytes(matrices, EMBED_SIZEOF(embed_i32));
    parts[9] = live_part_bytes(counts->bends, EMBED_SIZEOF(Reddo2dLiveBend));
    parts[10] = live_part_bytes(counts->corners, EMBED_SIZEOF(Reddo2dLiveCorner));
    parts[11] = live_part_bytes(counts->pulls, EMBED_SIZEOF(Reddo2dLivePull));
    parts[12] = live_part_bytes(counts->slots, EMBED_SIZEOF(embed_u32));
    parts[13] = live_part_bytes((unsigned long long)counts->frames * counts->offsets * 2ULL, EMBED_SIZEOF(embed_i32));
    parts[14] = live_part_bytes(counts->pictures, EMBED_SIZEOF(Reddo2dLivePicture));
    parts[15] = live_part_bytes(counts->texels, EMBED_SIZEOF(Reddo2dLiveTexel));
    parts[16] = live_part_bytes(counts->indexes, EMBED_SIZEOF(embed_u32));
    parts[17] = live_part_bytes(counts->clips, EMBED_SIZEOF(Reddo2dLiveClip));
    parts[18] = live_part_bytes(points * 2ULL, EMBED_SIZEOF(embed_i32));
    parts[19] = live_part_bytes(points, EMBED_SIZEOF(embed_i32));
    unsigned long long bytes = 0ULL;
    for (unsigned int at = 0u; at < LIVE_PARTS; at += 1u)
    {
        bytes += parts[at];
    }
    return bytes;
}

unsigned long long reddo2d_live_bytes(const Reddo2dLiveCfg *args)
{
    unsigned long long parts[LIVE_PARTS];
    return live_parts_counted(args->counts_read, parts);
}

void reddo2d_live_laid(const Reddo2dLiveCfg *args)
{
    unsigned char *next = (unsigned char *)args->cell;
    unsigned long long parts[LIVE_PARTS];
    unsigned char *place[LIVE_PARTS];
    (void)live_parts_counted(args->counts_read, parts);
    for (unsigned int at = 0u; at < LIVE_PARTS; at += 1u)
    {
        place[at] = next;
        next += parts[at];
    }
    *args->live = (Reddo2dLive){.counts = *args->counts_read,
                                .capsules = (Reddo2dLiveCapsule *)(void *)place[0],
                                .joints = (Reddo2dLiveJoint *)(void *)place[1],
                                .order = place[2],
                                .slots = args->counts_read->slots,
                                .frames = args->counts_read->frames,
                                .rig = (Reddo2dLiveRig *)(void *)place[3],
                                .bodies = (Reddo2dLiveBody *)(void *)place[4],
                                .targets = (embed_i32 *)(void *)place[18],
                                .rests = (embed_i32 *)(void *)place[19],
                                .vertices = (Reddo2dLiveVertex *)(void *)place[5],
                                .weights = (Reddo2dLiveWeight *)(void *)place[6],
                                .bones = (Reddo2dLiveBone *)(void *)place[7],
                                .matrices = (embed_i32 *)(void *)place[8],
                                .bends = (Reddo2dLiveBend *)(void *)place[9],
                                .corners = (Reddo2dLiveCorner *)(void *)place[10],
                                .pulls = (Reddo2dLivePull *)(void *)place[11],
                                .offset_place = (embed_u32 *)(void *)place[12],
                                .offsets = (embed_i32 *)(void *)place[13],
                                .pictures = (Reddo2dLivePicture *)(void *)place[14],
                                .texels = (Reddo2dLiveTexel *)(void *)place[15],
                                .indexes = (embed_u32 *)(void *)place[16],
                                .clips = (Reddo2dLiveClip *)(void *)place[17]};
}
