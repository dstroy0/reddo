// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_pan.c: the pan of the tree and of the view at the foot with the keys of the camera, as in Spine 4.3. The
// panes Timeline and Audio pan so too. J with a drag of the left button pans the one under the pointer, and Pan Move
// pans it with no button. The viewport has its own pan (skeletonview_camera.c). The views at the foot pan as they do
// for the right button
#include "skeletonview_internal.h"

// what the hold pans: nothing, the rows of the tree, or a view that has a pan of its own
#define PAN_FREE 0
#define PAN_TREE 1
#define PAN_VIEW 2

// The hold: what it pans, the pixel of its start down the window, and the first row of the tree then
typedef struct
{
    int pans;
    int y;
    unsigned int first;
} SkeletonviewPan;

static SkeletonviewPan s_pan;

// 1 where the part `index` of the view is on a row of the tree, or in its empty room
static int pan_on_tree(unsigned int index)
{
    const unsigned int firsts[] = {REDDO_SKELETONVIEW_ROW_BUTTONS, REDDO_SKELETONVIEW_ROW_ARROWS,
                                   REDDO_SKELETONVIEW_ROW_CLIPS};
    int on = (index >= REDDO_SKELETONVIEW_ROWS) && (index < REDDO_SKELETONVIEW_SHEET);
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(firsts) / EMBED_SIZEOF(firsts[0])); at += 1u)
    {
        on = on || ((index >= firsts[at]) && (index < (firsts[at] + REDDO_SKELETON_EDITOR_TREE_ROWS)));
    }
    return on || ((index >= REDDO_SKELETONVIEW_NOTES) &&
                  (index < (REDDO_SKELETONVIEW_NOTES + (REDDO_SKELETON_EDITOR_TREE_ROWS * REDDO_SKELETON_NOTES))));
}

int skeletonview_pan_begun(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    s_pan.pans = PAN_FREE;
    if (pan_on_tree(work->index))
    {
        s_pan = (SkeletonviewPan){.pans = PAN_TREE, .y = work->y, .first = args->laid->first};
        return 1;
    }
    unsigned int answer = WORK_PASSED;
    if ((work->index >= REDDO_SKELETONVIEW_PANE(0u)) && (work->index < REDDO_SKELETONVIEW_PANE(REDDO_SKELETON_PANES)))
    {
        const unsigned int pane = (work->index - REDDO_SKELETONVIEW_PANE(0u)) / REDDO_SKELETONVIEW_PANE_SPAN;
        const int pans = (pane == REDDO_SKELETON_PANE_TIMELINE) || (pane == REDDO_SKELETON_PANE_AUDIO);
        answer = pans ? skeletonview_panes_right_press(args) : WORK_PASSED;
    }
    else if (work->index != REDDO_SKELETONVIEW_VIEWPORT)
    {
        // the foot takes the press as one of the right button in empty room, which pans
        WorkCfg room = *work;
        room.index = REDDO_SKELETONVIEW_SHEET;
        const SkeletonviewCtx foot = {.work = &room, .shown = args->shown, .laid = args->laid};
        answer = (args->shown->tab == REDDO_SKELETON_EDITOR_GRAPH) ? skeletonview_graph_right_press(&foot)
                                                                   : skeletonview_sheet_right_press(&foot);
    }
    s_pan.pans = (answer != WORK_PASSED) ? PAN_VIEW : PAN_FREE;
    return s_pan.pans != PAN_FREE;
}

int skeletonview_pan_moved(const SkeletonviewCtx *args)
{
    if (s_pan.pans == PAN_FREE)
    {
        return 0;
    }
    if (s_pan.pans == PAN_VIEW)
    {
        (void)(skeletonview_panes_dragged(args) || skeletonview_graph_dragged(args) ||
               skeletonview_sheet_dragged(args));
        return 1;
    }
    // the rows follow the pointer, a whole row at a time
    const int row = (args->laid->row > 0) ? args->laid->row : 1;
    WorkCfg turned = *args->work;
    // the rows of the tree are a few thousand, far inside an int
    turned.rows = ((int)s_pan.first - (int)args->laid->first) + ((s_pan.y - args->work->y) / row);
    if (turned.rows != 0)
    {
        EMBED_CALL(skeletonview_tree_scrolled, SkeletonviewCtx, .work = &turned, .shown = args->shown,
                   .laid = args->laid);
    }
    return 1;
}

int skeletonview_pan_released(void)
{
    const int panned = s_pan.pans != PAN_FREE;
    s_pan.pans = PAN_FREE;
    return panned;
}
