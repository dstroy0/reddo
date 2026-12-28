// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_curve_drag_test.c: the check of the drag of the keys and of the handles in the plot of the Graph
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_curve_drag.h"
#include "../../check/check.h"

#include "memoria_operor/memoria_operor.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// Three curves: two on show, and one with its dot off. The first has keys at the frames 0, 10 and 20, the second has
// one at 10, and the third has one at 5
static ReddoSkeletonGraphRow s_rows[4];
static ReddoSkeletonGraphKey s_keys[5];

// the curves with the keys at `picks` selected, one bit for each key
static void curves_made(unsigned int picks)
{
    static const float s_places[5][2] = {{0.0f, 1.0f}, {10.0f, 3.0f}, {20.0f, 9.0f}, {10.0f, 5.0f}, {5.0f, 50.0f}};
    static const unsigned int s_firsts[4] = {0u, 0u, 3u, 4u};
    static const unsigned int s_counts[4] = {0u, 3u, 1u, 1u};
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        s_rows[at] = (ReddoSkeletonGraphRow){.kind = (at == 0u) ? REDDO2D_DOPESHEET_RECORD : REDDO2D_DOPESHEET_TIMELINE,
                                             .shown = (at != 3u) ? 1u : 0u,
                                             .timeline = REDDO2D_TIMELINE_ROTATE,
                                             .value = at,
                                             .first_key = s_firsts[at],
                                             .keys = s_counts[at],
                                             .rest = {2.0f, 7.0f}};
    }
    for (unsigned int at = 0u; at < 5u; at += 1u)
    {
        s_keys[at] = (ReddoSkeletonGraphKey){
            .line = 100u + at, .frame = s_places[at][0], .value = s_places[at][1], .selected = (picks >> at) & 1u};
    }
}

static ReddoSkeletonTake s_take;
static ReddoSkeletonCurveDrag s_drag;

static void values_checked(void)
{
    static const char s_text[] = "root.arm.rotate(deg 3)\n";
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_take.text, .src = s_text, .bytes = EMBED_SIZEOF(s_text) - 1u);
    s_take.length = (unsigned int)(EMBED_SIZEOF(s_text) - 1u);
    s_take.count = 1u;
    s_take.entries[0] = (Reddo2dDopesheetEntry){.statement = 101u,
                                                .bytes = (unsigned int)(EMBED_SIZEOF(s_text) - 1u),
                                                .lines = 1u,
                                                .timeline = REDDO2D_TIMELINE_ROTATE,
                                                .curves = 1u,
                                                .values = {3.0f}};
    curves_made(3u);
    s_rows[1].value = 0u;
    s_drag.count = EMBED_CALL(reddo_skeleton_curve_drag.kept, ReddoSkeletonCurveDragCfg, .rows = s_rows,
                              .rows_count = 4u, .keys = s_keys, .take_read = &s_take, .curves_out = s_drag.curves);
    s_drag.length = s_take.length;
    check_that((s_drag.count == 1u) && (s_drag.curves[0].entry == 0u) && (s_drag.curves[0].values[0] == 3.0f),
               "a drag keeps the selected keys that the take has");
    check_that(EMBED_CALL(reddo_skeleton_curve_drag.risen, ReddoSkeletonCurveDragCfg, .take = &s_take, .drag = &s_drag,
                          .rise = 2.0f) &&
                   (s_take.entries[0].values[0] == 5.0f),
               "a drag up adds its rise to the value of the press");
    check_that(
        EMBED_CALL(reddo_skeleton_curve_drag.risen, ReddoSkeletonCurveDragCfg, .take = &s_take, .drag = &s_drag) &&
            (s_take.entries[0].values[0] == 3.0f) && (s_take.length == s_drag.length),
        "a drag back to its press gives the bytes of the press back");
}

static void handles_checked(void)
{
    s_drag = (ReddoSkeletonCurveDrag){.key = {0.0f, 0.0f}, .origin = {4.0f, 0.0f}, .pressed = {4.0f, 0.0f}};
    const float plot[4] = {0.0f, 0.0f, 20.0f, 10.0f};
    float pointer[2] = {8.0f, 5.0f};
    check_that((EMBED_CALL(reddo_skeleton_curve_drag.length, ReddoSkeletonCurveDragCfg, .drag = &s_drag, .plot = plot,
                           .pointer = pointer) == 2.0) &&
                   (pointer[0] == 8.0f) && (pointer[1] == 0.0f),
               "Shift keeps a handle on its line and changes its length");
    pointer[0] = -8.0f;
    check_that((EMBED_CALL(reddo_skeleton_curve_drag.length, ReddoSkeletonCurveDragCfg, .drag = &s_drag, .plot = plot,
                           .pointer = pointer) == 0.0) &&
                   (pointer[0] == 0.0f),
               "a handle stops at its key");
    s_drag.origin[0] = 0.0f;
    pointer[0] = 3.0f;
    check_that((EMBED_CALL(reddo_skeleton_curve_drag.length, ReddoSkeletonCurveDragCfg, .drag = &s_drag, .plot = plot,
                           .pointer = pointer) == 1.0) &&
                   (pointer[0] == 3.0f),
               "a handle with no length has no line");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    values_checked();
    handles_checked();
    return check_ended();
}
