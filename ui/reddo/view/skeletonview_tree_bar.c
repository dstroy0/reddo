// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_tree_bar.c: the buttons at the top of the tree, as in Spine. They stand at the right end of the row of
// the tab Hierarchy. First are Bones, Slots and Attachments, and then the button of the filters. Expand, Collapse and
// Auto scroll come last.
//
// A press on Bones, Slots or Attachments shows or hides those nodes. The button of the filters has a red ground while a
// filter takes a type out. A press on it opens the menu, and a right press turns the filters on or off.
//
// Expand and Collapse open and close the selected nodes with each row under them. With no selection, and at a double
// press, they take the whole tree. While Auto scroll is on, a selection in the viewport opens and scrolls the tree to
// its row. A right press on the button scrolls to the selection at once.
//
// Alt with Left collapses and Alt with Right expands. Alt with Up and Alt with Down select the row before and the row
// after
#include "skeletonview_internal.h"

#include "../../../includes/reddo/window/key.h"

#include "cellularum_laboro/cellularum_laboro.h"

// the buttons from the left: their icons, and the place of each
#define TREE_BAR_EXPAND 0u
#define TREE_BAR_COLLAPSE 1u
#define TREE_BAR_SCROLL 2u
#define TREE_BAR_TYPE_COUNT 3u
// the width of a button in pixels of the page
#define TREE_BAR_WIDTH 20
static const char *const s_bar_icons[REDDO_SKELETONVIEW_TREE_BAR_PARTS] = {
    "expand", "collapse", "scroll", "filter", "bone_bone", "slot", "paperclip"};
// the parts from the right, and the types that each of the last three shows
static const unsigned int s_bar_order[REDDO_SKELETONVIEW_TREE_BAR_PARTS] = {TREE_BAR_SCROLL,
                                                                            TREE_BAR_COLLAPSE,
                                                                            TREE_BAR_EXPAND,
                                                                            REDDO_SKELETONVIEW_TREE_BAR_FILTER,
                                                                            REDDO_SKELETONVIEW_TREE_BAR_TYPES + 2u,
                                                                            REDDO_SKELETONVIEW_TREE_BAR_TYPES + 1u,
                                                                            REDDO_SKELETONVIEW_TREE_BAR_TYPES};
static const unsigned int s_bar_types[TREE_BAR_TYPE_COUNT] = {1u << REDDO_SKELETON_TREE_FILTER_BONES,
                                                              1u << REDDO_SKELETON_TREE_FILTER_SLOTS,
                                                              REDDO_SKELETON_TREE_FILTER_ATTACHMENTS};
_Static_assert((REDDO_SKELETONVIEW_TREE_BAR_TYPES + TREE_BAR_TYPE_COUNT) == REDDO_SKELETONVIEW_TREE_BAR_PARTS,
               "skeletonview_tree_bar.c: the buttons of the types are the last ones");

void skeletonview_tree_bar_laid(const SkeletonviewCtx *args)
{
    SkeletonviewLaid *const laid = args->laid_out;
    const Rect head = laid->panels.head[REDDO_PANEL_HIERARCHY];
    const Rect tab = laid->panels.tab[REDDO_PANEL_HIERARCHY];
    const int pad =
        EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = args->work, .pixels = REDDO_SKELETONVIEW_PAD);
    const int side = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = args->work, .pixels = TREE_BAR_WIDTH);
    int right = head.x + head.width - pad;
    for (unsigned int at = 0u; at < REDDO_SKELETONVIEW_TREE_BAR_PARTS; at += 1u)
    {
        right -= side;
        // a narrow Hierarchy keeps its tab, and the buttons that have no room go
        const int fits = (head.height > 0) && (right >= (tab.x + tab.width));
        laid->tree_bar[s_bar_order[at]] = fits ? (Rect){right, head.y, side, head.height} : (Rect){0, 0, 0, 0};
    }
}

int skeletonview_tree_bar_hit(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    for (unsigned int at = 0u; at < REDDO_SKELETONVIEW_TREE_BAR_PARTS; at += 1u)
    {
        if (EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = args->laid->tree_bar[at], .x = work->x,
                       .y = work->y))
        {
            *work->index_out = REDDO_SKELETONVIEW_TREE_BAR + at;
            return 1;
        }
    }
    return 0;
}

unsigned int skeletonview_tree_bar_press(const SkeletonviewCtx *args)
{
    const unsigned int index = args->work->index;
    if ((index < REDDO_SKELETONVIEW_TREE_BAR) ||
        (index >= (REDDO_SKELETONVIEW_TREE_BAR + REDDO_SKELETONVIEW_TREE_BAR_PARTS)))
    {
        return WORK_PASSED;
    }
    const unsigned int part = index - REDDO_SKELETONVIEW_TREE_BAR;
    if (part == TREE_BAR_SCROLL)
    {
        EMBED_CALL(reddo_skeleton_sheet.setting_turned, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_SCROLL);
        return WORK_TAKEN;
    }
    if (part == REDDO_SKELETONVIEW_TREE_BAR_FILTER)
    {
        EMBED_CALL(reddo_skeleton_tree_filter.opened, ReddoSkeletonEditorCfg, .on = !args->shown->tree_filter_open);
        return WORK_TAKEN;
    }
    if (part >= REDDO_SKELETONVIEW_TREE_BAR_TYPES)
    {
        EMBED_CALL(reddo_skeleton_tree_filter.pressed, ReddoSkeletonEditorCfg,
                   .at = s_bar_types[part - REDDO_SKELETONVIEW_TREE_BAR_TYPES]);
        EMBED_CALL(skeletonview_tree_filtered, SkeletonviewCtx, .work = args->work);
        return WORK_TAKEN;
    }
    EMBED_CALL(reddo_skeleton_fold.put, ReddoSkeletonEditorCfg, .on = (part == TREE_BAR_COLLAPSE),
               .every = (args->work->clicks >= 2u));
    return WORK_TAKEN;
}

unsigned int skeletonview_tree_bar_right_press(const SkeletonviewCtx *args)
{
    const unsigned int index = args->work->index;
    if (index == (REDDO_SKELETONVIEW_TREE_BAR + TREE_BAR_SCROLL))
    {
        EMBED_CALL(skeletonview_row_revealed, SkeletonviewCtx, .work = args->work, .key = args->shown->key,
                   .laid = args->laid);
        return WORK_TAKEN;
    }
    if (index == (REDDO_SKELETONVIEW_TREE_BAR + REDDO_SKELETONVIEW_TREE_BAR_FILTER))
    {
        EMBED_CALL(reddo_skeleton_tree_filter.turned, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
        EMBED_CALL(skeletonview_tree_filtered, SkeletonviewCtx, .work = args->work);
        return WORK_TAKEN;
    }
    // a right press on a row opens or closes it with each row under it
    const int arrow = (index >= REDDO_SKELETONVIEW_ROW_ARROWS) &&
                      (index < (REDDO_SKELETONVIEW_ROW_ARROWS + REDDO_SKELETON_EDITOR_TREE_ROWS));
    const int row = (index >= REDDO_SKELETONVIEW_ROWS) && (index < REDDO_SKELETONVIEW_SHEET);
    if (!arrow && !row)
    {
        return WORK_PASSED;
    }
    EMBED_CALL(reddo_skeleton_fold.turned, ReddoSkeletonEditorCfg,
               .at = index - (arrow ? REDDO_SKELETONVIEW_ROW_ARROWS : REDDO_SKELETONVIEW_ROWS), .every = 1);
    return WORK_TAKEN;
}

void skeletonview_row_followed(const SkeletonviewCtx *args)
{
    if (args->shown->view_settings[REDDO_SKELETON_SETTING_SCROLL])
    {
        EMBED_CALL(skeletonview_row_revealed, SkeletonviewCtx, .work = args->work, .key = args->shown->key,
                   .laid = args->laid);
    }
}

// The tree scrolled as far as the row `at` needs to come into view
static void tree_bar_row_viewed(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const unsigned int place = EMBED_CALL(skeletonview_row_place, SkeletonviewCtx, .shown = shown, .at = args->at);
    const int row = (args->laid->row > 0) ? args->laid->row : 1;
    // the height of the tree is not negative
    const unsigned int held = (unsigned int)(args->laid->tree.height / row);
    const unsigned int first = args->laid->first;
    const int over = place < first;
    const int under = (held != 0u) && (place >= (first + held));
    args->work->work->scroll = over ? place : (under ? (place - held + 1u) : first);
}

unsigned int skeletonview_row_taken(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    ReddoSkeletonEditorShown shown;
    SkeletonviewLaid laid;
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .shown_out = &shown);
    // a mode that waits for a press on a row takes no key
    if ((args->at >= shown.rows) || ((shown.parenting | shown.choosing | shown.skin_adding) != 0u))
    {
        return WORK_TAKEN;
    }
    (void)EMBED_CALL(reddo_skeleton_fold.revealed, ReddoSkeletonEditorCfg, .line = shown.tree[args->at].line);
    EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = work, .shown_out = &shown, .laid_out = &laid);
    WorkCfg press = *work;
    press.mods = 0u;
    press.clicks = 1u;
    const unsigned int answer = EMBED_CALL(skeletonview_row_press, SkeletonviewCtx, .work = &press, .shown = &shown,
                                           .laid = &laid, .at = args->at);
    // no drag follows a key
    skeletonview_parent_dropped();
    skeletonview_drawn_dropped();
    EMBED_CALL(tree_bar_row_viewed, SkeletonviewCtx, .work = work, .shown = &shown, .laid = &laid, .at = args->at);
    return answer;
}

unsigned int skeletonview_tree_bar_key(const SkeletonviewCtx *args)
{
    static const unsigned int s_keys[4] = {REDDO_KEY_ROW_BEFORE, REDDO_KEY_ROW_AFTER, REDDO_KEY_COLLAPSE,
                                           REDDO_KEY_EXPAND};
    const WorkCfg *const work = args->work;
    unsigned int key = 0u;
    while ((key < 4u) && !reddo_key_is(work->name, s_keys[key]))
    {
        key += 1u;
    }
    if (key >= 4u)
    {
        return WORK_PASSED;
    }
    if (key >= 2u)
    {
        EMBED_CALL(reddo_skeleton_fold.put, ReddoSkeletonEditorCfg, .on = (key == 2u));
        return WORK_TAKEN;
    }
    return EMBED_CALL(skeletonview_row_taken, SkeletonviewCtx, .work = work,
                      .at = EMBED_CALL(reddo_skeleton_fold.stepped, ReddoSkeletonEditorCfg, .on = (key == 1u)));
}

void skeletonview_tree_bar_draw(const SkeletonviewCtx *args)
{
    for (unsigned int at = 0u; at < REDDO_SKELETONVIEW_TREE_BAR_PARTS; at += 1u)
    {
        const ReddoSkeletonEditorShown *const shown = args->shown;
        const unsigned int type =
            (at >= REDDO_SKELETONVIEW_TREE_BAR_TYPES) ? (at - REDDO_SKELETONVIEW_TREE_BAR_TYPES) : 0u;
        const int typed = (at >= REDDO_SKELETONVIEW_TREE_BAR_TYPES) && shown->tree_filtering &&
                          ((shown->tree_filter & s_bar_types[type]) == s_bar_types[type]);
        const int menu = (at == REDDO_SKELETONVIEW_TREE_BAR_FILTER) && shown->tree_filter_open;
        const int lit =
            ((at == TREE_BAR_SCROLL) && shown->view_settings[REDDO_SKELETON_SETTING_SCROLL]) || typed || menu;
        if ((at == REDDO_SKELETONVIEW_TREE_BAR_FILTER) &&
            ((shown->tree_filter != REDDO_SKELETON_TREE_FILTER_ALL) || shown->search_filters))
        {
            EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = args->work, .rect = args->laid->tree_bar[at],
                       .color = args->work->palette->error);
        }
        EMBED_CALL(skeletonview_control_draw, SkeletonviewCtx, .work = args->work, .rect = args->laid->tree_bar[at],
                   .text = s_bar_icons[at], .lit = lit ? 1ULL : 0ULL);
    }
}
