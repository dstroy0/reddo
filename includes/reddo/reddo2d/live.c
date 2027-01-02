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

// Each bone of `skeleton` marked in `uneven` where a circle on it can become an ellipse. Such a bone, or a bone above
// it, has a scale across that differs from its scale down, or it has a shear. The setup pose or a key gives them
static void live_uneven_marked(const Reddo2dSkeleton *skeleton, unsigned char *uneven)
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

// The capsules of the images of `attachment` added to `counts`: its image, and each image of its
// sequence. The answer is 1, or 0 for an image that is not among the parts, that is too large, or whose pixels are not
// square
static unsigned int live_images_counted(const Reddo2dLiveCfg *args, const Reddo2dAttachment *attachment,
                                        Reddo2dLiveCounts *counts)
{
    const Reddo2dBakeCfg art = {.parts_read = args->parts_read, .parts_count = args->parts_count};
    const unsigned int images = bake_sequence_images(attachment);
    const double *const value = attachment->value;
    if (arith_abs(value[REDDO2D_ATTACHMENT_SCALE_X]) != arith_abs(value[REDDO2D_ATTACHMENT_SCALE_Y]))
    {
        return 0u;
    }
    // the place 0 is the image that the setup pose shows, and the images of the sequence come after it
    for (unsigned int at = 0u; at <= images; at += 1u)
    {
        // the read keeps the setup frame below the count of the images
        const unsigned int setup = (images != 0u) ? (unsigned int)value[REDDO2D_ATTACHMENT_SEQUENCE_SETUP] : 0u;
        unsigned int source = REDDO2D_NONE;
        if (bake_image_found(&art, attachment, (at == 0u) ? setup : (at - 1u), "", &source) != BAKE_PART)
        {
            return 0u;
        }
        const Raster *const image = args->rasters[args->parts_read[source].file];
        float size[2];
        bake_image_size(attachment, image, size);
        const int small = (image->width <= REDDO2D_LIVE_SIDE) && (image->height <= REDDO2D_LIVE_SIDE);
        // a side of a small image is a small whole number, and its products with the other size are close to exact
        const float across = size[0] * (float)image->height;
        const float down = size[1] * (float)image->width;
        if (!small || (arith_abs_f32(across - down) > (0.001f * down)))
        {
            return 0u;
        }
        const VectorTransform upright = {.scale_x = 1.0f, .scale_y = 1.0f};
        counts->capsules += bake_live_image(EMBED_NULL, image, size, &upright);
    }
    return 1u;
}

// The capsules of the images of the mesh `attachment` added to `counts`, and its bones marked in `weighed`. `deformed`
// has the marks of bake_live_deformed. A linked
// mesh has the vertices of its parent, and a mesh with a sequence has each of its images. The answer is 1, or 0 for an
// image that is not among the parts. It is also 0 for an image past the sides or the pixels of a picture. `pixels`
// counts the pixels of the pictures
static unsigned int live_mesh_counted(const Reddo2dLiveCfg *args, const Reddo2dAttachment *attachment,
                                      const unsigned char *deformed, Reddo2dLiveCounts *counts, unsigned char *weighed,
                                      unsigned long long *pixels)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    const Reddo2dBakeCfg art = {.parts_read = args->parts_read, .parts_count = args->parts_count};
    const unsigned int images = bake_sequence_images(attachment);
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
        *pixels += bake_live_large(image) ? ((unsigned long long)image->width * image->height) : 0ULL;
        if ((image->width > REDDO2D_LIVE_PICTURE_SIDE) || (image->height > REDDO2D_LIVE_PICTURE_SIDE) ||
            (*pixels > REDDO2D_LIVE_PICTURE_PIXELS))
        {
            return 0u;
        }
        const BakeWarp warp = {.skeleton = skeleton,
                               .mesh = bake_mesh_held(skeleton, attachment),
                               .bone = skeleton->slots[attachment->slot].bone,
                               .image = image,
                               .bends = bake_live_bends(skeleton, deformed, attachment),
                               .counts = counts,
                               .weighed = weighed};
        bake_live_warped(&warp);
    }
    return 1u;
}

unsigned int reddo2d_live_counted(const Reddo2dLiveCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    unsigned char uneven[REDDO2D_BONES] = {0u};
    live_uneven_marked(skeleton, uneven);
    Reddo2dLiveCounts counts = {.slots = skeleton->count.slots, .points = 2u * skeleton->count.bones};
    unsigned char weighed[REDDO2D_BONES] = {0u};
    unsigned char deformed[REDDO2D_SLOTS] = {0u};
    bake_live_deformed(skeleton, deformed);
    counts.offsets = bake_live_offsets(skeleton, deformed, EMBED_NULL);
    unsigned long long pixels = 0ULL;
    unsigned int images = 0u;
    unsigned int strokes = 0u;
    *args->counts_out = (Reddo2dLiveCounts){0};
    for (unsigned int at = 0u; at < skeleton->count.slots; at += 1u)
    {
        const Reddo2dSlot *const slot = &skeleton->slots[at];
        if (((slot->given & (1u << REDDO2D_SLOT_DARK)) != 0u) || (slot->value[REDDO2D_SLOT_BLEND] != 0.0))
        {
            return 0u;
        }
    }
    for (unsigned int at = 0u; at < skeleton->count.attachments; at += 1u)
    {
        const Reddo2dAttachment *const attachment = &skeleton->attachments[at];
        const unsigned int type = attachment->type;
        const int kept = (type == REDDO2D_ATTACHMENT_BOUNDINGBOX) || (type == REDDO2D_ATTACHMENT_POINT);
        const int region = (type == REDDO2D_ATTACHMENT_REGION) && (attachment->shapes > 0u);
        const int image = (type == REDDO2D_ATTACHMENT_REGION) && !region && (args->parts_read != EMBED_NULL) &&
                          (uneven[skeleton->slots[attachment->slot].bone] == 0u);
        const int mesh = bake_mesh_is(attachment);
        if (!kept && !region && !image && !mesh)
        {
            return 0u;
        }
        if (mesh && (live_mesh_counted(args, attachment, deformed, &counts, weighed, &pixels) == 0u))
        {
            return 0u;
        }
        images += mesh ? 1u : 0u;
        if (image && (live_images_counted(args, attachment, &counts) == 0u))
        {
            return 0u;
        }
        images += image ? 1u : 0u;
        strokes += region ? 1u : 0u;
        for (unsigned int shape = 0u; region && (shape < attachment->shapes); shape += 1u)
        {
            const Reddo2dShape *const drawn = &skeleton->shapes[attachment->first_shape + shape];
            const int round = (drawn->kind == REDDO2D_SHAPE_CIRCLE) || (drawn->kind == REDDO2D_SHAPE_DOT);
            const int stretched = round && (uneven[skeleton->slots[attachment->slot].bone] != 0u);
            if (stretched || (live_shape_counted(drawn, &counts.capsules) == 0u))
            {
                return 0u;
            }
        }
    }
    // a skeleton of images alone keeps its pixels as they are, on the pages of its atlas
    if ((images != 0u) && (strokes == 0u))
    {
        return 0u;
    }
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        counts.bones += weighed[bone];
    }
    *args->counts_out = counts;
    return 1u;
}

// the parts of the tables in their cell
#define LIVE_PARTS 19u

// The bytes of each part of the tables, in the order of the cell. The parts are the capsules, the joints, the draw
// orders, the rig and the bodies. Then come the vertices, the weights, the bones and their matrices. Then come the
// bends, the corners, the pulls, the place of the offsets of each `slot`, and the offsets. The pictures, their texels
// and their indexes follow.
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
    parts[17] = live_part_bytes(points * 2ULL, EMBED_SIZEOF(embed_i32));
    parts[18] = live_part_bytes(points, EMBED_SIZEOF(embed_i32));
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
                                .targets = (embed_i32 *)(void *)place[17],
                                .rests = (embed_i32 *)(void *)place[18],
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
                                .indexes = (embed_u32 *)(void *)place[16]};
}
