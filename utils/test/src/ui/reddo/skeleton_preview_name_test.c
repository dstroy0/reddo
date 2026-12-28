// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_preview_name_test.c: the check of the names of the animations of the tracks. An animation goes to another
// place in a new text, and a second one has no place there
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/reddo_text.h"
#include "../../../../../ui/reddo/skeleton/skeleton_preview_name.h"
#include "../../../../../ui/reddo/skeleton/skeleton_run.h"
#include "../../check/check.h"
#include "base/pool/pool.h"
#include "platform/platform.h"

#include "cellularum_laboro/cellularum_laboro.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

static const char s_before[] = "skeleton o\nfps 10\nbone root\n"
                               "animation walk\ntime 0\nroot.rotate(deg 1)\nend\n"
                               "animation run\ntime 0\nroot.rotate(deg 2)\nend\n";
// a bone has the name of an animation that this text does not have
static const char s_after[] = "skeleton o\nfps 10\nbone root\nbone walk\n"
                              "animation idle\ntime 0\nroot.rotate(deg 3)\nend\n"
                              "animation run\ntime 0\nroot.rotate(deg 2)\nend\n";

static Reddo2dState s_state;
static ReddoSkeletonPreviewNames s_names[REDDO2D_TRACKS];

static void kept_checked(const Reddo2dSkeleton *skeleton, void *context)
{
    (void)context;
    s_state.tracks[0].count = 2u;
    s_state.tracks[0].entries[0].play.animation = 0u;
    s_state.tracks[0].entries[1].play.animation = 1u;
    s_state.tracks[3].count = 1u;
    s_state.tracks[3].entries[0].play.animation = REDDO2D_NONE;
    EMBED_CALL(reddo_skeleton_preview_name.kept, ReddoSkeletonPreviewNameCfg, .state_read = &s_state,
               .skeleton_read = skeleton, .names = s_names);
    check_that(EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_names[0][0], .other = "walk", .cap = 8u) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_names[0][1], .other = "run", .cap = 8u) &&
                   (s_names[3][0][0] == '\0'),
               "each entry keeps the name of its animation, and an empty one keeps none");
}

static void found_checked(const Reddo2dSkeleton *skeleton, void *context)
{
    (void)context;
    // the new text has other places for its animations
    s_state.tracks[0].entries[1].play.animation = 0u;
    EMBED_CALL(reddo_skeleton_preview_name.found, ReddoSkeletonPreviewNameCfg, .state = &s_state,
               .skeleton_read = skeleton, .names_read = s_names);
    check_that(s_state.tracks[0].entries[1].play.animation == 1u, "an entry finds its animation in the new text");
    check_that((s_state.tracks[0].entries[0].play.animation == REDDO2D_NONE) &&
                   (s_state.tracks[3].entries[0].play.animation == REDDO2D_NONE),
               "an entry whose animation is gone plays none, also where a bone has the name");
    EMBED_CALL(reddo_skeleton_preview_name.kept, ReddoSkeletonPreviewNameCfg, .state_read = &s_state, .names = s_names);
    check_that(s_names[0][1][0] == '\0', "with no skeleton, each name is empty");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(1u << 26u);
    check_that(EMBED_CALL(reddo_skeleton_run.read, ReddoSkeletonRunCfg, .text = s_before,
                          .length = EMBED_SIZEOF(s_before) - 1u, .use = kept_checked, .owner = g_view_owner),
               "the first text of the check reads as a skeleton");
    check_that(EMBED_CALL(reddo_skeleton_run.read, ReddoSkeletonRunCfg, .text = s_after,
                          .length = EMBED_SIZEOF(s_after) - 1u, .use = found_checked, .owner = g_view_owner),
               "the second text of the check reads as a skeleton");
    return check_ended();
}
