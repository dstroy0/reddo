// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_split_test.c: the check of the number of bones and of the percentage in the pane of Split, with no
// editor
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
    ReddoSkeletonSplitPane pane = {.number = {REDDO_SKELETON_SPLIT_FIRST, REDDO2D_SPLIT_PERCENT_WHOLE}, .most = 10u};
    ReddoSkeletonSplitCfg read = {.pane = &pane};
    check_that(reddo_skeleton_split_number.shown(&read) == 4u, "the pane shows its number");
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
    pane.number[REDDO_SKELETON_SPLIT_COUNT] = 2u;
    read.up = 0;
    check_that(reddo_skeleton_split_number.stepped(&read) == 2u, "a step down stops at two bones");
    pane.number[REDDO_SKELETON_SPLIT_COUNT] = 12u;
    check_that(reddo_skeleton_split_number.shown(&read) == 10u, "a number past the most shows the most");
    pane.most = 0u;
    check_that((reddo_skeleton_split_number.shown(&read) == 0u) && (reddo_skeleton_split_number.share(&read) == 0.0f),
               "with no room for a split, the pane shows 0");
}

// The percentage has a least and a most of its own, and the bones that fit do not bound it
static void percent_checked(void)
{
    ReddoSkeletonSplitPane pane = {.number = {REDDO_SKELETON_SPLIT_FIRST, REDDO2D_SPLIT_PERCENT_WHOLE}, .most = 0u};
    ReddoSkeletonSplitCfg read = {.pane = &pane, .field = REDDO_SKELETON_SPLIT_PERCENT};
    check_that(reddo_skeleton_split_number.shown(&read) == 100u, "the percentage shows with no room for a split");
    read.share = 0.0f;
    const unsigned int least = reddo_skeleton_split_number.at(&read);
    read.share = 1.0f;
    check_that((least == REDDO2D_SPLIT_PERCENT_LEAST) &&
                   (reddo_skeleton_split_number.at(&read) == REDDO2D_SPLIT_PERCENT_MOST),
               "its slider goes from the least percentage to the most");
    read.asked = 3ULL;
    const unsigned int low = reddo_skeleton_split_number.kept(&read);
    read.asked = 9999999999ULL;
    check_that((low == REDDO2D_SPLIT_PERCENT_LEAST) &&
                   (reddo_skeleton_split_number.kept(&read) == REDDO2D_SPLIT_PERCENT_MOST),
               "a typed percentage stops at both ends");
    read.up = 1;
    check_that((reddo_skeleton_split_number.stepped(&read) == 101u) &&
                   (pane.number[REDDO_SKELETON_SPLIT_COUNT] == REDDO_SKELETON_SPLIT_FIRST),
               "a step adds one percent, and the number of bones stays");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    picked_checked();
    number_checked();
    percent_checked();
    return check_ended();
}
