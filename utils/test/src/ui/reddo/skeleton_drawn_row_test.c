// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_drawn_row_test.c: the check of the rows under Draw Order in the tree, with no editor
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_drawn_row.h"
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

// a row of bones, then Draw Order with a `slot`, a folder of two slots and a `slot`, and then the next group
static const ReddoSkeletonTreeRow s_rows[8] = {
    {.kind = REDDO2D_TREE_BONE, .depth = 1u},  {.kind = REDDO2D_TREE_GROUP, .depth = 1u},
    {.kind = REDDO2D_TREE_DRAWN, .depth = 2u}, {.kind = REDDO2D_TREE_FOLDER, .depth = 2u},
    {.kind = REDDO2D_TREE_DRAWN, .depth = 3u}, {.kind = REDDO2D_TREE_DRAWN, .depth = 3u},
    {.kind = REDDO2D_TREE_DRAWN, .depth = 2u}, {.kind = REDDO2D_TREE_GROUP, .depth = 1u},
};

static void rows_checked(void)
{
    ReddoSkeletonDrawnRowCfg read = {.rows_read = s_rows, .count = 8u, .first = 1u, .row = 6u};
    check_that(reddo_skeleton_drawn_row.end(&read) == 7u, "Draw Order ends at the next group");
    check_that(reddo_skeleton_drawn_row.before(&read) == 3u, "a row has the slots over it before it");
    read.place = 2u;
    check_that(reddo_skeleton_drawn_row.at(&read) == 5u, "a place from the front has its row, past a folder");
    read.place = 4u;
    check_that(reddo_skeleton_drawn_row.at(&read) == 8u, "a place past the last `slot` has no row");
    read.row = 3u;
    const ReddoSkeletonDrawnRun folder = reddo_skeleton_drawn_row.run(&read);
    check_that((folder.from == 1u) && (folder.count == 2u), "a folder has each `slot` under it");
    read.row = 2u;
    const ReddoSkeletonDrawnRun alone = reddo_skeleton_drawn_row.run(&read);
    check_that((alone.from == 0u) && (alone.count == 1u), "a `slot` has itself alone");
    read.first = REDDO2D_NONE;
    check_that(reddo_skeleton_drawn_row.end(&read) == 8u, "a tree with no Draw Order has no rows for it");
}

static void order_checked(void)
{
    // three slots, the last one in front, each with its number as its line
    static ReddoSkeletonTreeRow s_moved[4];
    unsigned int places[4] = {0u, 2u, 1u, 0u};
    for (unsigned int row = 1u; row < 4u; row += 1u)
    {
        s_moved[row] = (ReddoSkeletonTreeRow){.kind = REDDO2D_TREE_DRAWN, .line = places[row]};
    }
    static const unsigned int s_order[3] = {2u, 0u, 1u};
    EMBED_CALL(reddo_skeleton_drawn_row.ordered, ReddoSkeletonDrawnRowCfg, .rows = s_moved, .places = places,
               .first = 0u, .slots = 3u, .order_read = s_order);
    check_that((places[1] == 1u) && (places[2] == 0u) && (places[3] == 2u), "the slots stand in the new order");
    check_that((s_moved[1].line == 1u) && (s_moved[2].line == 0u) && (s_moved[3].line == 2u),
               "each row goes with its `slot`");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    rows_checked();
    order_checked();
    return check_ended();
}
