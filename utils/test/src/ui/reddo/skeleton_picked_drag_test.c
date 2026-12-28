// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_picked_drag_test.c: the check of the change set of the selected bones and attachments, and of the chain of
// the Pose tool, with no editor. The checks of the editor move the bones of a text
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_picked_drag.h"
#include "../../check/check.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

static Reddo2dSkeleton s_skeleton;
// a root with four bones, each under the one before it
static Reddo2dBone s_bones[5];
static ReddoSkeletonBonesSet s_set;
static ReddoSkeletonPickedDrag s_kept;

static void set_checked(void)
{
    const Reddo2dPoseValues from = {.x = 1.0f, .y = 2.0f};
    const Reddo2dPoseValues to = {.x = 3.3f, .y = -0.1f};
    const unsigned int place = REDDO2D_EDIT_BIT(REDDO2D_BONE_X) | REDDO2D_EDIT_BIT(REDDO2D_BONE_Y);
    ReddoSkeletonPickedDragCfg put = {.kept = &s_kept,
                                      .set = &s_set,
                                      .at = 3u,
                                      .from = &from,
                                      .values = &to,
                                      .changed = place | REDDO2D_EDIT_BIT(REDDO2D_BONE_SHEAR_X)};
    reddo_skeleton_picked_drag.bone_put(&put);
    check_that((s_set.count == 1u) && (s_set.bones[0] == 3u) && (s_set.values[0].x == 3.3f) &&
                   (s_set.changed[0] == put.changed),
               "a bone goes into the set with its values");
    put.pixels = 1;
    reddo_skeleton_picked_drag.item_put(&put);
    check_that((s_set.items == 1u) && (s_set.item[0].to.x == 3.3f) && (s_set.item[0].changed == place),
               "an attachment with vertices keeps its place, and takes no shear");
    s_kept.regions[0] = 8ULL;
    reddo_skeleton_picked_drag.item_put(&put);
    check_that((s_set.items == 2u) && (s_set.item[1].to.x == 3.5f) && (s_set.item[1].to.y == 0.0f),
               "with Pixels on, a region goes to a half pixel");
    s_set.count = REDDO2D_BONES;
    reddo_skeleton_picked_drag.bone_put(&put);
    check_that(s_set.count == REDDO2D_BONES, "a full set takes no more");
}

static void chain_checked(void)
{
    s_skeleton.count.bones = 5u;
    s_skeleton.bones = s_bones;
    s_bones[0].parent = REDDO2D_NONE;
    for (unsigned int bone = 1u; bone < 5u; bone += 1u)
    {
        s_bones[bone].parent = bone - 1u;
    }
    static const unsigned long long s_picks[REDDO2D_BONES / 64u] = {0xaULL};
    unsigned int bones[REDDO2D_BONES] = {0u};
    ReddoSkeletonPickedDragCfg read = {
        .skeleton_read = &s_skeleton, .at = 4u, .bone_picks = s_picks, .bones_out = bones};
    check_that((reddo_skeleton_picked_drag.chain(&read) == 3u) && (bones[0] == 1u) && (bones[1] == 3u) &&
                   (bones[2] == 4u),
               "the chain has each selected bone above the bone, from the root down");
    read.bone_picks = EMBED_NULL;
    check_that((reddo_skeleton_picked_drag.chain(&read) == 1u) && (bones[0] == 4u),
               "with no selection the chain is the bone alone");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    set_checked();
    chain_checked();
    return check_ended();
}
