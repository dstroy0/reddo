// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_properties_test.c: the check of the properties that a selection shows, with no editor
#include "../../../../../includes/reddo/reddo2d/skeleton.h"
#include "../../../../../includes/reddo/reddo2d/tree.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_properties.h"
#include "../../check/check.h"
#include "platform/platform.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// the properties of a selection with no group
#define SHOWN(...)                                                                                                     \
    EMBED_CALL(reddo_skeleton_properties.shown, ReddoSkeletonPropertiesCfg, .group = REDDO2D_NONE, __VA_ARGS__)

static void firsts_checked(void)
{
    check_that(
        (SHOWN(.shaped = 1, .shape_type = REDDO2D_ATTACHMENT_PATH, .slot = 1) == REDDO_SKELETON_PROPERTIES_PATH) &&
            (SHOWN(.shaped = 1, .shape_type = REDDO2D_ATTACHMENT_CLIPPING) == REDDO_SKELETON_PROPERTIES_CLIPPING) &&
            (SHOWN(.shaped = 1, .shape_type = REDDO2D_ATTACHMENT_BOUNDINGBOX) == REDDO_SKELETON_PROPERTIES_BOUNDINGBOX),
        "an attachment with vertices comes before each pick of the tree");
    check_that((SHOWN(.foldered = 1, .records = REDDO2D_TREE_EVENT) == REDDO_SKELETON_PROPERTIES_EVENTS) &&
                   (SHOWN(.foldered = 1, .records = REDDO2D_TREE_SLOT) == REDDO_SKELETON_PROPERTIES_NONE) &&
                   (SHOWN(.foldered = 1, .records = REDDO2D_TREE_CONSTRAINT) == REDDO_SKELETON_PROPERTIES_NONE) &&
                   (SHOWN(.foldered = 1, .records = REDDO2D_TREE_CONSTRAINT, .setup = 1) ==
                    REDDO_SKELETON_PROPERTIES_CONSTRAINTS),
               "a folder shows those of its group, and a folder of constraints in setup mode alone");
    check_that((EMBED_CALL(reddo_skeleton_properties.shown, ReddoSkeletonPropertiesCfg, .group = REDDO2D_TREE_SKINS) ==
                REDDO_SKELETON_PROPERTIES_SKINS) &&
                   (EMBED_CALL(reddo_skeleton_properties.shown, ReddoSkeletonPropertiesCfg,
                               .group = REDDO2D_TREE_CONSTRAINTS, .bone = 1) == REDDO_SKELETON_PROPERTIES_NONE) &&
                   (EMBED_CALL(reddo_skeleton_properties.shown, ReddoSkeletonPropertiesCfg,
                               .group = REDDO2D_TREE_DRAW_ORDER, .bone = 1) == REDDO_SKELETON_PROPERTIES_BONE),
               "a group shows its own, and a group with none leaves the rest of the selection");
    check_that((SHOWN(.files = 1, .filed = 1) == REDDO_SKELETON_PROPERTIES_FILES) &&
                   (SHOWN(.filed = 1, .sound = 1, .parents_image = 1) == REDDO_SKELETON_PROPERTIES_SOUND) &&
                   (SHOWN(.filed = 1, .parents_image = 1) == REDDO_SKELETON_PROPERTIES_IMAGE) &&
                   (SHOWN(.filed = 1, .bone = 1) == REDDO_SKELETON_PROPERTIES_NONE),
               "a file shows those of a sound or of an image");
}

static void picks_checked(void)
{
    check_that((SHOWN(.event = 1, .slot = 1) == REDDO_SKELETON_PROPERTIES_NONE) &&
                   (SHOWN(.slot = 1, .skin = 1) == REDDO_SKELETON_PROPERTIES_SLOT),
               "an event has its own fields, and a `slot` comes next");
    check_that((SHOWN(.animation = 1, .skin = 1) == REDDO_SKELETON_PROPERTIES_ANIMATION) &&
                   (SHOWN(.skin = 1, .parents = 1) == REDDO_SKELETON_PROPERTIES_SKIN) &&
                   (SHOWN(.parents = 1, .meshed = 1) == REDDO_SKELETON_PROPERTIES_ATTACHMENT) &&
                   (SHOWN(.meshed = 1, .bone = 1) == REDDO_SKELETON_PROPERTIES_MESH),
               "the picks of the tree show in their order");
    check_that(SHOWN(.adding = 1, .animation = 1, .skin = 1, .parents = 1, .meshed = 1, .skinned = 1) ==
                   REDDO_SKELETON_PROPERTIES_LINK,
               "Add to Skin stays over each other pick while its mode is on");
    check_that((SHOWN(.linked = 1, .skinned = 1, .bone = 1) == REDDO_SKELETON_PROPERTIES_LINK) &&
                   (SHOWN(.linked = 1, .under = 1, .skinned = 1, .bone = 1) == REDDO_SKELETON_PROPERTIES_UNLINK) &&
                   (SHOWN(.linked = 1, .bone = 1) == REDDO_SKELETON_PROPERTIES_BONE) &&
                   (SHOWN(.bone = 0) == REDDO_SKELETON_PROPERTIES_NONE),
               "a bone goes into the active skin, and one under a skin goes out of it");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    firsts_checked();
    picks_checked();
    return check_ended();
}
