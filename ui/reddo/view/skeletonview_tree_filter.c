// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_tree_filter.c: the menu of the filters of the tree, with the words of Spine, and what a filter changes
// in the view. The button of the menu stands at the top of the tree (skeletonview_tree_bar.c).
// The menu is a column of the types of nodes, with Text search filters, Filter and Reset at its foot. A press on a type
// shows that type alone, and with Ctrl or Shift it turns the type. A word is lit while its type shows. A press outside
// the menu closes it, and the press then goes on
#include "skeletonview_internal.h"

#include "text/messages/messages.h"
#include "window/input_event.h"

// the words of the menu, the types in the order of REDDO_SKELETON_TREE_FILTER_*
static const char *const s_filter_words[REDDO_SKELETONVIEW_TREE_FILTER_WORDS] = {
    "skeleton.tree-filter.bones",
    "skeleton.tree-filter.slots",
    "skeleton.tree-filter.skin-placeholders",
    "skeleton.tree-filter.region",
    "skeleton.tree-filter.mesh",
    "skeleton.tree-filter.bounding-box",
    "skeleton.tree-filter.clipping",
    "skeleton.tree-filter.path",
    "skeleton.tree-filter.point",
    "skeleton.tree-filter.text-search-filters",
    "skeleton.tree-filter.filter",
    "skeleton.tree-filter.reset"};
// the places of the last three words
#define TREE_FILTER_SEARCH REDDO_SKELETON_TREE_FILTERS
#define TREE_FILTER_TURN (REDDO_SKELETON_TREE_FILTERS + 1u)
#define TREE_FILTER_RESET (REDDO_SKELETON_TREE_FILTERS + 2u)
_Static_assert(
    REDDO_SKELETONVIEW_TREE_FILTER_WORDS == (TREE_FILTER_RESET + 1u),
    "skeletonview_tree_filter.c: the menu holds each type of node, then Text search filters, Filter and Reset");

void skeletonview_tree_filter_laid(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    SkeletonviewLaid *const laid = args->laid_out;
    laid->tree_menu = (Rect){0, 0, 0, 0};
    int widest = 0;
    for (unsigned int at = 0u; at < REDDO_SKELETONVIEW_TREE_FILTER_WORDS; at += 1u)
    {
        laid->tree_filters[at] = (Rect){0, 0, 0, 0};
        const int width = EMBED_CALL(skeletonview_word_width, SkeletonviewCtx, .work = work,
                                     .text = command_line_message(s_filter_words[at]));
        widest = (width > widest) ? width : widest;
    }
    const Rect tree = laid->tree;
    if (!args->shown->tree_filter_open || (tree.height <= 0))
    {
        return;
    }
    const int pad = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_PAD);
    laid->tree_menu =
        (Rect){tree.x, tree.y, widest + (2 * pad), ((int)REDDO_SKELETONVIEW_TREE_FILTER_WORDS * laid->row) + (2 * pad)};
    for (unsigned int at = 0u; at < REDDO_SKELETONVIEW_TREE_FILTER_WORDS; at += 1u)
    {
        // the menu has a few rows
        laid->tree_filters[at] = (Rect){tree.x + pad, tree.y + pad + ((int)at * laid->row), widest, laid->row};
    }
}

int skeletonview_tree_filter_hit(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    if (!EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = args->laid->tree_menu, .x = work->x,
                    .y = work->y))
    {
        return 0;
    }
    // a place in the menu but on no word takes the part past the last word, which does nothing
    unsigned int part = REDDO_SKELETONVIEW_TREE_FILTER_WORDS;
    for (unsigned int at = 0u; at < REDDO_SKELETONVIEW_TREE_FILTER_WORDS; at += 1u)
    {
        const int holds = EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = args->laid->tree_filters[at],
                                     .x = work->x, .y = work->y);
        part = holds ? at : part;
    }
    *work->index_out = REDDO_SKELETONVIEW_TREE_FILTER + part;
    return 1;
}

void skeletonview_tree_filtered(const SkeletonviewCtx *args)
{
    ReddoSkeletonEditorShown shown;
    SkeletonviewLaid laid;
    EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = args->work, .shown_out = &shown, .laid_out = &laid);
    EMBED_CALL(skeletonview_row_followed, SkeletonviewCtx, .work = args->work, .shown = &shown, .laid = &laid);
}

unsigned int skeletonview_tree_filter_press(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const unsigned int part = work->index - REDDO_SKELETONVIEW_TREE_FILTER;
    if ((work->index < REDDO_SKELETONVIEW_TREE_FILTER) || (part > REDDO_SKELETONVIEW_TREE_FILTER_WORDS))
    {
        // the button of the menu closes it itself
        if (args->shown->tree_filter_open &&
            (work->index != (REDDO_SKELETONVIEW_TREE_BAR + REDDO_SKELETONVIEW_TREE_BAR_FILTER)))
        {
            EMBED_CALL(reddo_skeleton_tree_filter.opened, ReddoSkeletonEditorCfg, .on = 0);
        }
        return WORK_PASSED;
    }
    if (part < REDDO_SKELETON_TREE_FILTERS)
    {
        EMBED_CALL(reddo_skeleton_tree_filter.picked, ReddoSkeletonEditorCfg, .at = 1u << part,
                   .adds = (work->mods & (MOD_SHIFT | MOD_CONTROL)) != 0u);
    }
    else if (part == TREE_FILTER_SEARCH)
    {
        EMBED_CALL(reddo_skeleton_tree_filter.searched, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
    }
    else if (part == TREE_FILTER_TURN)
    {
        EMBED_CALL(reddo_skeleton_tree_filter.turned, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
    }
    else if (part == TREE_FILTER_RESET)
    {
        EMBED_CALL(reddo_skeleton_tree_filter.reset, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
    }
    EMBED_CALL(skeletonview_tree_filtered, SkeletonviewCtx, .work = work);
    return WORK_TAKEN;
}

unsigned int skeletonview_tree_filter_slot(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    unsigned int row = 0u;
    while ((row < shown->rows) && ((shown->tree[row].kind != REDDO2D_TREE_ATTACHMENT) ||
                                   ((unsigned long long)shown->tree[row].line != args->line)))
    {
        row += 1u;
    }
    if ((row >= shown->rows) || (shown->tree[row].out == 0u))
    {
        return REDDO2D_NONE;
    }
    while ((row > 0u) && (shown->tree[row].kind != REDDO2D_TREE_SLOT))
    {
        row -= 1u;
    }
    const int shows = (shown->tree[row].kind == REDDO2D_TREE_SLOT) && (shown->tree[row].out == 0u);
    return shows ? row : REDDO2D_NONE;
}

void skeletonview_tree_filter_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    if (EMBED_CALL(glass_raster_rect.rect_empty, RasterRectCfg, .rect = args->laid->tree_menu))
    {
        return;
    }
    EMBED_CALL(skeletonview_panel_draw, SkeletonviewCtx, .work = work, .rect = args->laid->tree_menu);
    for (unsigned int at = 0u; at < REDDO_SKELETONVIEW_TREE_FILTER_WORDS; at += 1u)
    {
        const int turned = ((at == TREE_FILTER_SEARCH) && shown->search_filters) ||
                           ((at == TREE_FILTER_TURN) && shown->tree_filtering);
        const int lit = (at < REDDO_SKELETON_TREE_FILTERS) ? (((shown->tree_filter >> at) & 1u) != 0u) : turned;
        EMBED_CALL(skeletonview_word_draw, SkeletonviewCtx, .work = work, .rect = args->laid->tree_filters[at],
                   .text = command_line_message(s_filter_words[at]), .lit = lit ? 1ULL : 0ULL);
    }
}
