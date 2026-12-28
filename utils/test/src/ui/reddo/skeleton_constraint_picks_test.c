// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_constraint_picks_test.c: the check of the selected constraints, with no editor
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_constraint_picks.h"
#include "../../check/check.h"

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

static ReddoSkeletonConstraintPicks s_picks;

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    ReddoSkeletonConstraintPicksCfg alone = {.place = 3u, .name = "aim", .picks_out = &s_picks};
    reddo_skeleton_constraint_picks.alone(&alone);
    check_that((s_picks.picks == 8ULL) && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_picks.names[3],
                                                     .other = "aim", .cap = REDDO2D_CHAIN_BYTES),
               "one constraint is the selection, with its name");
    ReddoSkeletonTreeRow rows[4] = {{.kind = REDDO2D_TREE_CONSTRAINT},
                                    {.kind = REDDO2D_TREE_CONSTRAINT},
                                    {.kind = REDDO2D_TREE_BONE},
                                    {.kind = REDDO2D_TREE_BONE, .selected = 1u}};
    static const unsigned int s_places[4] = {3u, 2u, 3u, 0u};
    EMBED_CALL(reddo_skeleton_constraint_picks.lit, ReddoSkeletonConstraintPicksCfg, .rows_out = rows, .count = 4u,
               .places_read = s_places, .picks_read = &s_picks);
    check_that((rows[0].selected == 1u) && (rows[1].selected == 0u) && (rows[2].selected == 0u) &&
                   (rows[3].selected == 1u),
               "the row of the constraint lights, and the other rows stay");
    // two constraints of one name, and the later one is the selection
    static Reddo2dConstraint s_constraints[2] = {{.name = "aim", .kind = REDDO2D_CONSTRAINT_TRANSFORM},
                                                 {.name = "aim", .kind = REDDO2D_CONSTRAINT_PHYSICS}};
    const Reddo2dSkeleton skeleton = {.constraints = s_constraints, .count = {.constraints = 2u}};
    static ReddoSkeletonConstraintPicks s_last;
    alone.place = 1u;
    alone.picks_out = &s_last;
    reddo_skeleton_constraint_picks.alone(&alone);
    EMBED_CALL(reddo_skeleton_constraint_picks.followed, ReddoSkeletonConstraintPicksCfg, .skeleton_read = &skeleton,
               .picks_read = &s_last, .picks_out = &s_picks);
    check_that(s_picks.picks == 2ULL, "the selection stays on its constraint where another kind has the name too");
    alone.picks_out = &s_picks;
    alone.place = REDDO2D_NONE;
    reddo_skeleton_constraint_picks.alone(&alone);
    check_that(s_picks.picks == 0ULL, "no constraint is an empty selection");
    return check_ended();
}
