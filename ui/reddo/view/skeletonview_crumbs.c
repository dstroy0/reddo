// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_crumbs.c: the breadcrumbs of the viewport, as Spine 4.3 has them. They stand under the mode switch, from
// the parent that is the furthest up to the selected item. A press on one selects it, as a press on its name tag does.
//
// The setting Breadcrumbs is the most parents that they show, and 0 shows none of them. A viewport with less room
// leaves out the parents that are the furthest up
#include "skeletonview_internal.h"

// the kinds of the rows that can be a parent in the breadcrumbs, a bit for each
#define CRUMBS_PARENTS                                                                                                 \
    ((1u << REDDO2D_TREE_BONE) | (1u << REDDO2D_TREE_SLOT) | (1u << REDDO2D_TREE_ATTACHMENT) |                         \
     (1u << REDDO2D_TREE_PLACEHOLDER) | (1u << REDDO2D_TREE_SKIN))

_Static_assert(REDDO2D_TREE_KINDS <= 32u, "a kind of a row has a bit of a word");

// the first selected row of the tree that is an item, or the count of the rows
static unsigned int crumbs_row_found(const ReddoSkeletonEditorShown *shown)
{
    unsigned int at = 0u;
    while ((at < shown->rows) && ((shown->tree[at].selected == 0u) || (shown->tree[at].kind == REDDO2D_TREE_GROUP)))
    {
        at += 1u;
    }
    return at;
}

// the name of the row `at` as the tree shows it, with no name of its skin
static const char *crumbs_name(const ReddoSkeletonEditorShown *shown, unsigned int at)
{
    return &shown->tree[at].name[shown->tree[at].hidden];
}

void skeletonview_crumbs_laid(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    SkeletonviewLaid *const laid = args->laid_out;
    laid->crumb_count = 0u;
    const unsigned int most =
        EMBED_CALL(reddo_skeleton_size.value, ReddoSkeletonSizeCfg, .at = REDDO_SKELETON_SIZE_CRUMBS);
    const unsigned int first = crumbs_row_found(shown);
    if ((most == 0u) || (first >= shown->rows) ||
        EMBED_CALL(glass_raster_rect.rect_empty, RasterRectCfg, .rect = laid->box))
    {
        return;
    }
    const int pad = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_PAD);
    const int gap = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_GAP);
    const Rect mode = laid->modes[0];
    // the second row of the mesh tools stands at the same height, and the breadcrumbs end before it
    int right = laid->viewport.x + laid->viewport.width - pad;
    for (unsigned int at = 0u; at < REDDO_SKELETONVIEW_MESH_TOOL_WORDS; at += 1u)
    {
        const Rect tool = laid->mesh_tools[at];
        const int beside = (tool.width > 0) && (tool.height > 0) && (tool.y > mode.y) && (tool.x < right);
        right = beside ? tool.x : right;
    }
    int room = right - mode.x;
    // the walk goes from the item up, and each parent is the nearest row before it with a smaller depth
    unsigned int depth = shown->tree[first].depth + 1u;
    for (unsigned int up = first + 1u; (up > 0u) && (laid->crumb_count <= most); up -= 1u)
    {
        const ReddoSkeletonTreeRow *const row = &shown->tree[up - 1u];
        const int parent = (up <= first) && (((CRUMBS_PARENTS >> row->kind) & 1u) != 0u);
        if (row->depth >= depth)
        {
            continue;
        }
        depth = row->depth;
        if ((up <= first) && !parent)
        {
            continue;
        }
        const int width =
            EMBED_CALL(skeletonview_word_width, SkeletonviewCtx, .work = work, .text = crumbs_name(shown, up - 1u)) +
            gap;
        if (width > room)
        {
            break;
        }
        room -= width;
        laid->crumbs[laid->crumb_count] = (Rect){0, mode.y + mode.height + gap, width - gap, mode.height};
        laid->crumb_rows[laid->crumb_count] = up - 1u;
        laid->crumb_count += 1u;
    }
    int x = mode.x;
    for (unsigned int at = laid->crumb_count; at > 0u; at -= 1u)
    {
        laid->crumbs[at - 1u].x = x;
        x += laid->crumbs[at - 1u].width + gap;
    }
}

int skeletonview_crumbs_hit(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    for (unsigned int at = 0u; at < args->laid->crumb_count; at += 1u)
    {
        if (EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = args->laid->crumbs[at], .x = work->x,
                       .y = work->y))
        {
            *work->index_out = REDDO_SKELETONVIEW_TAGS + args->laid->crumb_rows[at];
            return 1;
        }
    }
    return 0;
}

void skeletonview_crumbs_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    for (unsigned int at = 0u; at < args->laid->crumb_count; at += 1u)
    {
        EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work, .rect = args->laid->crumbs[at],
                   .color = work->palette->surface);
        // the first is the selected item, and it is lit
        EMBED_CALL(skeletonview_word_draw, SkeletonviewCtx, .work = work, .rect = args->laid->crumbs[at],
                   .text = crumbs_name(args->shown, args->laid->crumb_rows[at]), .lit = (at == 0u) ? 1ULL : 0ULL);
    }
}
