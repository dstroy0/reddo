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

// The capsules of the images of `attachment` added to `capsules`: its image, and each image of its sequence. The answer
// is 1, or 0 for an image that is not among the parts, that is too large, or whose pixels are not square
static unsigned int live_images_counted(const Reddo2dLiveCfg *args, const Reddo2dAttachment *attachment,
                                        unsigned int *capsules)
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
        *capsules += bake_live_image(EMBED_NULL, image, size, &upright);
    }
    return 1u;
}

unsigned int reddo2d_live_counted(const Reddo2dLiveCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    unsigned char uneven[REDDO2D_BONES] = {0u};
    live_uneven_marked(skeleton, uneven);
    unsigned int capsules = 0u;
    unsigned int images = 0u;
    unsigned int strokes = 0u;
    *args->capsules_out = 0u;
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
        if (!kept && !region && !image)
        {
            return 0u;
        }
        if (image && (live_images_counted(args, attachment, &capsules) == 0u))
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
            if (stretched || (live_shape_counted(drawn, &capsules) == 0u))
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
    *args->capsules_out = capsules;
    return 1u;
}

// The bytes of each part of the tables, in the order of the cell. The parts are the capsules, the joints, the draw
// orders, the rig, the bodies, the places of the points and the lengths of the links
static void live_parts_counted(const Reddo2dLiveCfg *args, unsigned long long *parts)
{
    const unsigned long long cells = (unsigned long long)args->frames * args->slots;
    const unsigned long long points = (unsigned long long)args->frames * REDDO2D_LIVE_POINTS;
    parts[0] = live_part_bytes(args->capsules, EMBED_SIZEOF(Reddo2dLiveCapsule));
    parts[1] = live_part_bytes(cells, EMBED_SIZEOF(Reddo2dLiveJoint));
    parts[2] = live_part_bytes(cells, 1ULL);
    parts[3] = live_part_bytes(1ULL, EMBED_SIZEOF(Reddo2dLiveRig));
    parts[4] = live_part_bytes(args->slots, EMBED_SIZEOF(Reddo2dLiveBody));
    parts[5] = live_part_bytes(points * 2ULL, EMBED_SIZEOF(embed_i32));
    parts[6] = live_part_bytes(points, EMBED_SIZEOF(embed_i32));
}

unsigned long long reddo2d_live_bytes(const Reddo2dLiveCfg *args)
{
    unsigned long long parts[7];
    live_parts_counted(args, parts);
    return parts[0] + parts[1] + parts[2] + parts[3] + parts[4] + parts[5] + parts[6];
}

void reddo2d_live_laid(const Reddo2dLiveCfg *args)
{
    unsigned char *const cell = (unsigned char *)args->cell;
    unsigned long long parts[7];
    live_parts_counted(args, parts);
    unsigned long long place[7] = {0ULL};
    for (unsigned int at = 1u; at < 7u; at += 1u)
    {
        place[at] = place[at - 1u] + parts[at - 1u];
    }
    *args->live = (Reddo2dLive){.capsules = (Reddo2dLiveCapsule *)(void *)cell,
                                .capsules_count = args->capsules,
                                .joints = (Reddo2dLiveJoint *)(void *)(cell + place[1]),
                                .order = cell + place[2],
                                .slots = args->slots,
                                .frames = args->frames,
                                .rig = (Reddo2dLiveRig *)(void *)(cell + place[3]),
                                .bodies = (Reddo2dLiveBody *)(void *)(cell + place[4]),
                                .targets = (embed_i32 *)(void *)(cell + place[5]),
                                .rests = (embed_i32 *)(void *)(cell + place[6])};
}
