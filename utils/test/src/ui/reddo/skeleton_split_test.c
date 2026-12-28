// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_split_test.c: the check of the number of bones in the pane of Split, with no editor
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_split.h"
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

static void picked_checked(void)
{
    static const ReddoSkeletonBoneFact s_facts[3] = {{.length = 0.0f}, {.length = 20.0f}, {.length = 0.001f}};
    static const unsigned long long s_picks[REDDO2D_POSE_BONE_WORDS] = {4ULL};
    unsigned long long picks[REDDO2D_POSE_BONE_WORDS] = {0ULL};
    ReddoSkeletonSplitCfg read = {
        .facts_read = s_facts, .facts = 3u, .lead = 1u, .picks_read = s_picks, .picks_out = picks};
    check_that(reddo_skeleton_split_number.picked(&read) && (picks[0] == 6ULL),
               "the bone on show and each selected bone go into the split");
    picks[0] = 0ULL;
    read.lead = 2u;
    check_that(!reddo_skeleton_split_number.picked(&read) && (picks[0] == 4ULL), "bones with no length split no bone");
    picks[0] = 0ULL;
    read.lead = REDDO2D_NONE;
    check_that(!reddo_skeleton_split_number.picked(&read) && (picks[0] == 0ULL), "no bone on show gives no bones");
}

static void number_checked(void)
{
    ReddoSkeletonSplitPane pane = {.count = REDDO_SKELETON_SPLIT_FIRST, .most = 10u};
    ReddoSkeletonSplitCfg read = {.pane = &pane};
    check_that(reddo_skeleton_split_number.count(&read) == 4u, "the pane shows its number");
    check_that(reddo_skeleton_split_number.share(&read) == 0.25f, "the number has its place along the slider");
    read.share = 1.5f;
    check_that(reddo_skeleton_split_number.at(&read) == 10u, "the end of the slider is the most bones that fit");
    read.share = 0.0f;
    check_that(reddo_skeleton_split_number.at(&read) == 2u, "its start is two bones");
    read.asked = 0ULL;
    check_that(reddo_skeleton_split_number.kept(&read) == 2u, "a typed 0 is two bones");
    read.asked = 9999999999ULL;
    check_that(reddo_skeleton_split_number.kept(&read) == 10u, "a typed number stops at the most bones that fit");
    read.up = 1;
    check_that(reddo_skeleton_split_number.stepped(&read) == 5u, "a step up adds one bone");
    pane.count = 2u;
    read.up = 0;
    check_that(reddo_skeleton_split_number.stepped(&read) == 2u, "a step down stops at two bones");
    pane.count = 12u;
    check_that(reddo_skeleton_split_number.count(&read) == 10u, "a number past the most shows the most");
    pane.most = 0u;
    check_that((reddo_skeleton_split_number.count(&read) == 0u) && (reddo_skeleton_split_number.share(&read) == 0.0f),
               "with no room for a split, the pane shows 0");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    picked_checked();
    number_checked();
    return check_ended();
}
