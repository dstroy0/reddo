// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_tree_search_test.c: the check of the text search of the tree, over rows with no editor
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_tree_search.h"
#include "../../check/check.h"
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

#define CHECK_ROWS 6u
// the bits of the rows with a match where the text does not read
#define CHECK_REFUSED 0xffffffffu
static ReddoSkeletonTreeRow s_rows[CHECK_ROWS];
static const char *const s_names[CHECK_ROWS] = {"Arms", "arm.left", "arm.right", "left*leg", "hat", "arm.left"};

// a bit for each row that the text `text` matches, CHECK_REFUSED where the text does not read
static unsigned int matches_of(const char *text)
{
    unsigned int matched[CHECK_ROWS] = {0u};
    const int reads = EMBED_CALL(reddo_skeleton_tree_search.matched, ReddoSkeletonTreeSearchCfg, .rows_read = s_rows,
                                 .rows = CHECK_ROWS, .text = text,
                                 .length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 1024ULL),
                                 .matched_out = matched, .owner = g_view_owner);
    unsigned int bits = 0u;
    for (unsigned int at = 0u; at < CHECK_ROWS; at += 1u)
    {
        bits |= matched[at] << at;
    }
    return reads ? bits : CHECK_REFUSED;
}

// the row that a step from the row `at` takes
static unsigned int step_from(unsigned int at, int forward)
{
    return EMBED_CALL(reddo_skeleton_tree_search.stepped, ReddoSkeletonTreeSearchCfg, .rows_read = s_rows,
                      .rows = CHECK_ROWS, .at = at, .forward = forward);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(1u << 26u);
    for (unsigned int at = 0u; at < CHECK_ROWS; at += 1u)
    {
        s_rows[at].kind = REDDO2D_TREE_BONE;
        EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_rows[at].name, .src = s_names[at],
                   .cap = REDDO2D_CHAIN_BYTES);
    }
    // the first row is a group, and the last one is a row of Draw Order
    s_rows[0].kind = REDDO2D_TREE_GROUP;
    s_rows[5].kind = REDDO2D_TREE_DRAWN;
    check_that(matches_of("") == 0u, "no text matches no row");
    check_that(matches_of("ARM") == 6u,
               "a text matches a part of a name without case, and no group or row of Draw Order");
    check_that((matches_of("a*t") == 0x16u) && (matches_of("h?t") == 0x10u),
               "`*` is any characters, and `?` is any one character");
    check_that(matches_of("left\\*") == 8u, "`\\` before `*` takes the character itself");
    check_that(matches_of("m.l") == 2u, "a point is a point");
    check_that(matches_of("/^(hat|arm.r)/") == 0x14u, "a text with `/` at both ends is a regular expression");
    check_that(matches_of("/(/") == CHECK_REFUSED, "a regular expression that does not read says it");
    s_rows[1].matched = 1u;
    s_rows[2].matched = 1u;
    s_rows[4].matched = 1u;
    s_rows[2].out = 1u;
    check_that((step_from(1u, 1) == 4u) && (step_from(4u, 1) == 1u) && (step_from(1u, 0) == 4u),
               "a step goes round the tree and passes a row that a filter leaves out");
    check_that((step_from(REDDO2D_NONE, 1) == 1u) && (step_from(REDDO2D_NONE, 0) == 4u),
               "from no row, a step begins at an end of the tree");
    return check_ended();
}
