// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview.c: the skeleton editor over the editor from the CLI's model, its layout and its input. Each hook lays
// the view out once from the rectangle, the zoom and what the model shows. A place of the viewport goes to the model in
// the units of the pose, one unit to a pixel of the frame
#include "skeletonview_internal.h"

#include "window/input_event.h"

#include "../reddo_text.h"
#include "base/arith/arith.h"

// the view laid out from its rectangle, the zoom of the window and what the editor shows
void skeletonview_laid(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    SkeletonviewLaid *const laid = args->laid_out;
    EMBED_CALL(reddo_view_panels.laid, ReddoViewPanelsCfg, .work = work, .laid_out = &laid->panels,
               .shows = REDDO_SKELETONVIEW_PANELS(args->shown->mode));
    const Rect scene = laid->panels.body[REDDO_PANEL_SCENE];
    // the Dopesheet and the Graph have no room while the Console is on show
    const Rect foot =
        (laid->panels.foot_on == REDDO_FOOT_ANIMATION) ? laid->panels.body[REDDO_PANEL_FOOT] : (Rect){0, 0, 0, 0};
    laid->tree = laid->panels.body[REDDO_PANEL_HIERARCHY];
    laid->inspector = laid->panels.body[REDDO_PANEL_INSPECTOR];
    laid->row = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_ROW);
    // Row height is that of the rows of the Dopesheet and the Graph alone, a few pixels
    laid->foot_row = EMBED_CALL(
        skeletonview_scaled, SkeletonviewCtx, .work = work,
        .pixels = (int)EMBED_CALL(reddo_skeleton_size.value, ReddoSkeletonSizeCfg, .at = REDDO_SKELETON_SIZE_ROW));
    EMBED_CALL(skeletonview_search_laid, SkeletonviewCtx, .work = work, .laid_out = laid);
    // the last row of the tree stands at its foot at the most, also after an arrow closes rows. The height is not
    // negative
    const unsigned int held = (unsigned int)(laid->tree.height / ((laid->row > 0) ? laid->row : 1));
    const unsigned int most = (args->shown->seen > held) ? (args->shown->seen - held) : 0u;
    const unsigned int scroll = (work->work != EMBED_NULL) ? work->work->scroll : work->work_read->scroll;
    laid->first = (scroll < most) ? scroll : most;
    // while Sync is on, the Graph takes the top half of the foot and the Dopesheet the half under it
    const int synced = (foot.height != 0) && args->shown->view_settings[REDDO_SKELETON_SETTING_SYNC];
    const int upper = synced ? (foot.height / 2) : foot.height;
    const Rect halves[2] = {{foot.x, foot.y + upper, foot.width, foot.height - upper},
                            {foot.x, foot.y, foot.width, upper}};
    const int graph = args->shown->tab == REDDO_SKELETON_EDITOR_GRAPH;
    laid->sheet = synced ? halves[graph] : foot;
    laid->other = synced ? halves[!graph] : (Rect){0, 0, 0, 0};
    // a Scene lower than the toolbar shows no viewport
    const int toolbar =
        EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_TOOLBAR);
    const int high = (scene.height > toolbar) ? (scene.height - toolbar) : 0;
    laid->bar = (Rect){scene.x, scene.y + high, scene.width, scene.height - high};
    laid->viewport = (Rect){scene.x, scene.y, scene.width, high};
    EMBED_CALL(skeletonview_rulers_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_sheet_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_rows_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_strip_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_filter_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_panes_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_camera_boxed, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_bone_keys_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_slot_keys_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_event_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_constraint_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_bone_pane_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_properties_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_choose_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_paths_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_crumbs_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_duplicate_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_split_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_tree_edit_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_replace_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_tree_bar_laid, SkeletonviewCtx, .work = work, .laid_out = laid);
    EMBED_CALL(skeletonview_tree_filter_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_resize_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_paste_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_options_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
    EMBED_CALL(skeletonview_camera_laid, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = laid);
}

void skeletonview_read(const SkeletonviewCtx *args)
{
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .shown_out = args->shown_out);
    EMBED_CALL(skeletonview_laid, SkeletonviewCtx, .work = args->work, .shown = args->shown_out,
               .laid_out = args->laid_out);
}

// the part of the view `laid` at the place of `work`, into its `index_out`. 1, or 0 for none
static int skeletonview_half_found(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const SkeletonviewLaid *const laid = args->laid;
    // The panes of the paste, of the edits of the tree, of Split and of the image resize stand over each other part.
    // Then come the floating panes and the open menu of the filters
    if (EMBED_CALL(skeletonview_paste_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_duplicate_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_tree_edit_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_replace_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_split_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_resize_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_bone_pane_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_panes_hit, SkeletonviewCtx, .work = work, .shown = shown, .laid = laid) ||
        EMBED_CALL(skeletonview_filter_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_tree_filter_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_search_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_tree_bar_hit, SkeletonviewCtx, .work = work, .laid = laid))
    {
        return 1;
    }
    unsigned int space = 0u;
    if (EMBED_CALL(reddo_view_panels.hit, ReddoViewPanelsCfg, .work = work, .laid = &laid->panels, .at_out = &space))
    {
        *work->index_out = REDDO_PANEL_SPACES + space;
        return 1;
    }
    if (reddo_consoleview_hit(work, &laid->panels))
    {
        return 1;
    }
    // a press on the tree is on the row under it, or past the last row where none is
    if (EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = laid->tree, .x = work->x, .y = work->y))
    {
        // the place is inside the tree, and the row under it is not negative
        const unsigned int down = (unsigned int)((work->y - laid->tree.y) / ((laid->row > 0) ? laid->row : 1));
        const unsigned int place = laid->first + down;
        const unsigned int row = (place < shown->seen) ? shown->tree_seen[place] : shown->rows;
        // the row is on show, and its place is far inside an int
        const Rect rect = {laid->tree.x, laid->tree.y + ((int)down * laid->row), laid->tree.width, laid->row};
        if ((row < shown->rows) && (shown->tree[row].leads != 0u) &&
            EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg,
                       .rect = EMBED_CALL(skeletonview_row_arrow, SkeletonviewCtx, .work = work, .rect = rect,
                                          .at = shown->tree[row].indent),
                       .x = work->x, .y = work->y))
        {
            *work->index_out = REDDO_SKELETONVIEW_ROW_ARROWS + row;
            return 1;
        }
        if ((row < shown->rows) &&
            EMBED_CALL(skeletonview_notes_hit, SkeletonviewCtx, .work = work, .shown = shown, .rect = rect, .at = row))
        {
            return 1;
        }
        const int clipped = (row < shown->rows) && ((shown->tree[row].clip != REDDO_SKELETON_TREE_CLIP_NONE) ||
                                                    (shown->tree[row].viewport != REDDO_SKELETON_TREE_DOT_NONE));
        if (clipped && EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg,
                                  .rect = EMBED_CALL(skeletonview_row_clip, SkeletonviewCtx, .rect = rect),
                                  .x = work->x, .y = work->y))
        {
            *work->index_out = REDDO_SKELETONVIEW_ROW_CLIPS + row;
            return 1;
        }
        const int buttoned = (row < shown->rows) && ((shown->tree[row].key_state != REDDO_SKELETON_EDITOR_KEY_OFF) ||
                                                     (shown->tree[row].dot != REDDO_SKELETON_TREE_DOT_NONE));
        const int keyed =
            buttoned && EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg,
                                   .rect = EMBED_CALL(skeletonview_row_key, SkeletonviewCtx, .rect = rect),
                                   .x = work->x, .y = work->y);
        const unsigned int found = REDDO_SKELETONVIEW_ROWS + ((row < shown->rows) ? row : shown->rows);
        *work->index_out = keyed ? (REDDO_SKELETONVIEW_ROW_BUTTONS + row) : found;
        return 1;
    }
    // the parts that a press finds, with the number of the first of each
    const struct
    {
        const Rect *rects;
        unsigned int count;
        unsigned int first;
    } parts[] = {{laid->path_tools, REDDO_SKELETONVIEW_PATH_TOOL_WORDS, REDDO_SKELETONVIEW_PATH_TOOLS},
                 {laid->mesh_tools, REDDO_SKELETONVIEW_MESH_TOOL_WORDS, REDDO_SKELETONVIEW_MESH_TOOLS},
                 {laid->mesh_traces, REDDO_SKELETONVIEW_TRACE_PARTS, REDDO_SKELETONVIEW_MESH_TRACES},
                 {laid->words, REDDO_SKELETONVIEW_WORDS, REDDO_SKELETONVIEW_WORD},
                 {&laid->posing, 1u, REDDO_SKELETONVIEW_POSING},
                 {&laid->creating, 1u, REDDO_SKELETONVIEW_CREATING},
                 {&laid->weighing, 1u, REDDO_SKELETONVIEW_WEIGHING},
                 {laid->modes, REDDO_SKELETONVIEW_MODES, REDDO_SKELETONVIEW_MODE},
                 {&laid->problems, 1u, REDDO_SKELETONVIEW_PROBLEMS},
                 {laid->keying, REDDO_SKELETONVIEW_TOOLS, REDDO_SKELETONVIEW_KEYING},
                 {&laid->automatic, 1u, REDDO_SKELETONVIEW_AUTO},
                 {laid->compensating, REDDO_SKELETONVIEW_COMPENSATE_WORDS, REDDO_SKELETONVIEW_COMPENSATE},
                 {&laid->pixels, 1u, REDDO_SKELETONVIEW_PIXELS},
                 {laid->controls, REDDO_SKELETONVIEW_CONTROLS, REDDO_SKELETONVIEW_CONTROL},
                 {laid->tabs, REDDO_SKELETONVIEW_TABS, REDDO_SKELETONVIEW_TAB},
                 {laid->plotting, REDDO_SKELETONVIEW_PLOT_WORDS, REDDO_SKELETONVIEW_PLOTTING},
                 {laid->curving, REDDO_SKELETONVIEW_CURVE_WORDS, REDDO_SKELETONVIEW_CURVING},
                 {laid->shaping, REDDO_SKELETONVIEW_PRESET_WORDS, REDDO_SKELETONVIEW_SHAPING},
                 {laid->snapping, REDDO_SKELETONVIEW_SNAP_WORDS, REDDO_SKELETONVIEW_SNAPPING},
                 {laid->handling, REDDO_SKELETONVIEW_HANDLE_WORDS, REDDO_SKELETONVIEW_HANDLING},
                 {laid->storing, REDDO_SKELETONVIEW_STORE_WORDS, REDDO_SKELETONVIEW_STORING},
                 {laid->favoring, 3u, REDDO_SKELETONVIEW_FAVORING},
                 {laid->locking, REDDO_SKELETONVIEW_LOCK_WORDS + 1u, REDDO_SKELETONVIEW_LOCKING},
                 {&laid->filtering, 1u, REDDO_SKELETONVIEW_FILTERING},
                 {laid->shifting, REDDO_SKELETONVIEW_SHIFT_WORDS, REDDO_SKELETONVIEW_SHIFTING},
                 {laid->clipping, REDDO_SKELETONVIEW_CLIP_WORDS, REDDO_SKELETONVIEW_CLIPPING},
                 {&laid->current, 1u, REDDO_SKELETONVIEW_CURRENT},
                 {laid->fields, REDDO_SKELETON_FIELDS, REDDO_SKELETONVIEW_FIELD},
                 {laid->values, REDDO_SKELETON_VALUES, REDDO_SKELETONVIEW_VALUES},
                 {laid->looping, REDDO_SKELETONVIEW_LOOP_WORDS, REDDO_SKELETONVIEW_LOOPING},
                 {laid->properties, REDDO_SKELETONVIEW_PROPERTY_WORDS, REDDO_SKELETONVIEW_PROPERTIES}};
    // the count of the parts is the count of the table, a few dozen
    for (unsigned int part = 0u; part < (unsigned int)(EMBED_SIZEOF(parts) / EMBED_SIZEOF(parts[0])); part += 1u)
    {
        for (unsigned int at = 0u; at < parts[part].count; at += 1u)
        {
            if (EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = parts[part].rects[at], .x = work->x,
                           .y = work->y))
            {
                *work->index_out = parts[part].first + at;
                return 1;
            }
        }
    }
    if (EMBED_CALL(skeletonview_crumbs_hit, SkeletonviewCtx, .work = work, .laid = laid))
    {
        return 1;
    }
    const int graph = shown->tab == REDDO_SKELETON_EDITOR_GRAPH;
    if (graph ? EMBED_CALL(skeletonview_graph_hit, SkeletonviewCtx, .work = work, .shown = shown, .laid = laid)
              : EMBED_CALL(skeletonview_sheet_hit, SkeletonviewCtx, .work = work, .shown = shown, .laid = laid))
    {
        return 1;
    }
    if (EMBED_CALL(skeletonview_bone_keys_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_slot_keys_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_event_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_constraint_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_choose_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_camera_hit, SkeletonviewCtx, .work = work, .laid = laid) ||
        EMBED_CALL(skeletonview_options_hit, SkeletonviewCtx, .work = work, .shown = shown, .laid = laid))
    {
        return 1;
    }
    if (EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = laid->viewport, .x = work->x, .y = work->y))
    {
        *work->index_out = REDDO_SKELETONVIEW_VIEWPORT;
        return 1;
    }
    return 0;
}

// the part at a place where Sync shows the half of the other view, which finds its own parts
static int skeletonview_other_found(const SkeletonviewCtx *args)
{
    ReddoSkeletonEditorShown shown;
    SkeletonviewLaid laid;
    EMBED_CALL(skeletonview_other_read, SkeletonviewCtx, .work = args->work, .shown = args->shown, .shown_out = &shown,
               .laid_out = &laid);
    return EMBED_CALL(skeletonview_half_found, SkeletonviewCtx, .work = args->work, .shown = &shown, .laid = &laid);
}

int skeletonview_found(const SkeletonviewCtx *args)
{
    const int other = EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = args->laid->other,
                                 .x = args->work->x, .y = args->work->y);
    return other ? skeletonview_other_found(args) : skeletonview_half_found(args);
}

static int skeletonview_hit(const WorkCfg *args)
{
    ReddoSkeletonEditorShown shown;
    SkeletonviewLaid laid;
    EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = args, .shown_out = &shown, .laid_out = &laid);
    return EMBED_CALL(skeletonview_found, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
}

// A press on a word of the toolbar picks it, and a press on a word of the mode switch sets the mode. A press on a
// control of the playback uses it. A press on a row of the tree puts the cursor of the text on its statement. The row
// of an animation also makes it the active animation. A press on a bone puts the cursor on its statement too, and in
// setup mode begins its drag. The Dopesheet takes each press on its rows and its ruler
static unsigned int skeletonview_press(const WorkCfg *args)
{
    EMBED_CALL(skeletonview_half_taken, SkeletonviewCtx, .work = args);
    ReddoSkeletonEditorShown shown;
    SkeletonviewLaid laid;
    EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = args, .shown_out = &shown, .laid_out = &laid);
    skeletonview_parent_dropped();
    skeletonview_drawn_dropped();
    // a press takes the image preview away
    EMBED_CALL(reddo_skeleton_picture.pointed, ReddoSkeletonEditorCfg, .at = REDDO2D_NONE, .on = 0);
    // a press off the open field closes it with no change
    if ((args->index < REDDO_SKELETONVIEW_FIELD) || (args->index >= REDDO_SKELETONVIEW_FIELD + REDDO_SKELETON_FIELDS))
    {
        EMBED_CALL(reddo_skeleton_field.closed, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
    }
    const unsigned int paned =
        EMBED_CALL(skeletonview_bone_pane_press, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (paned != WORK_PASSED)
    {
        return paned;
    }
    if (args->index >= REDDO_PANEL_SPACES)
    {
        EMBED_CALL(reddo_view_panels.held, ReddoViewPanelsCfg, .work = args, .laid = &laid.panels,
                   .at = args->index - REDDO_PANEL_SPACES);
        return WORK_TAKEN;
    }
    if (reddo_consoleview_pressed(args) ||
        (skeletonview_camera_pan_key() &&
         EMBED_CALL(skeletonview_pan_begun, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid)))
    {
        return WORK_TAKEN;
    }
    const unsigned int duplicated =
        EMBED_CALL(skeletonview_duplicate_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (duplicated != WORK_PASSED)
    {
        return duplicated;
    }
    const unsigned int edited =
        EMBED_CALL(skeletonview_tree_edit_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (edited != WORK_PASSED)
    {
        return edited;
    }
    const unsigned int picking =
        EMBED_CALL(skeletonview_tree_filter_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (picking != WORK_PASSED)
    {
        return picking;
    }
    const unsigned int replaced =
        EMBED_CALL(skeletonview_replace_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (replaced != WORK_PASSED)
    {
        return replaced;
    }
    const unsigned int sought = EMBED_CALL(skeletonview_search_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (sought != WORK_PASSED)
    {
        return sought;
    }
    const unsigned int barred = EMBED_CALL(skeletonview_tree_bar_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (barred != WORK_PASSED)
    {
        return barred;
    }
    const unsigned int split =
        EMBED_CALL(skeletonview_split_press, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (split != WORK_PASSED)
    {
        return split;
    }
    const unsigned int pasted = EMBED_CALL(skeletonview_paste_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (pasted != WORK_PASSED)
    {
        return pasted;
    }
    const unsigned int optioned =
        EMBED_CALL(skeletonview_options_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (optioned != WORK_PASSED)
    {
        return optioned;
    }
    const unsigned int boned = EMBED_CALL(skeletonview_bone_keys_press, SkeletonviewCtx, .work = args);
    if (boned != WORK_PASSED)
    {
        return boned;
    }
    const unsigned int slotted =
        EMBED_CALL(skeletonview_slot_keys_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (slotted != WORK_PASSED)
    {
        return slotted;
    }
    const unsigned int evented = EMBED_CALL(skeletonview_event_press, SkeletonviewCtx, .work = args);
    if (evented != WORK_PASSED)
    {
        return evented;
    }
    const unsigned int constrained =
        EMBED_CALL(skeletonview_constraint_press, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (constrained != WORK_PASSED)
    {
        return constrained;
    }
    const unsigned int noted = EMBED_CALL(skeletonview_notes_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (noted != WORK_PASSED)
    {
        return noted;
    }
    const unsigned int chosen = EMBED_CALL(skeletonview_choose_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (chosen != WORK_PASSED)
    {
        return chosen;
    }
    const unsigned int zoomed =
        EMBED_CALL(skeletonview_camera_press, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (zoomed != WORK_PASSED)
    {
        return zoomed;
    }
    const unsigned int resized = EMBED_CALL(skeletonview_resize_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (resized != WORK_PASSED)
    {
        return resized;
    }
    const unsigned int floated =
        EMBED_CALL(skeletonview_panes_press, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (floated != WORK_PASSED)
    {
        return floated;
    }
    const unsigned int filtered = EMBED_CALL(skeletonview_filter_press, SkeletonviewCtx, .work = args);
    if (filtered != WORK_PASSED)
    {
        return filtered;
    }
    const unsigned int valued = EMBED_CALL(skeletonview_values_press, SkeletonviewCtx, .work = args);
    if (valued != WORK_PASSED)
    {
        return valued;
    }
    if (args->index == REDDO_SKELETONVIEW_WEIGHING)
    {
        EMBED_CALL(reddo_skeleton_editor.picked, ReddoSkeletonEditorCfg, .tool = REDDO_SKELETON_TOOL_WEIGHTS,
                   .axes = shown.axes);
        return WORK_TAKEN;
    }
    if ((args->index == REDDO_SKELETONVIEW_POSING) || (args->index == REDDO_SKELETONVIEW_CREATING))
    {
        const int posing = args->index == REDDO_SKELETONVIEW_POSING;
        EMBED_CALL(reddo_skeleton_editor.picked, ReddoSkeletonEditorCfg,
                   .tool = posing ? REDDO_SKELETON_TOOL_POSE : REDDO_SKELETON_TOOL_CREATE, .axes = shown.axes);
        return WORK_TAKEN;
    }
    if ((args->index >= REDDO_SKELETONVIEW_WORD) && (args->index < REDDO_SKELETONVIEW_WORD + REDDO_SKELETONVIEW_WORDS))
    {
        const unsigned int word = args->index - REDDO_SKELETONVIEW_WORD;
        const int tool = word < REDDO_SKELETONVIEW_TOOLS;
        EMBED_CALL(reddo_skeleton_editor.picked, ReddoSkeletonEditorCfg, .tool = tool ? word : shown.tool,
                   .axes = tool ? shown.axes : word - REDDO_SKELETONVIEW_TOOLS);
        return WORK_TAKEN;
    }
    if ((args->index >= REDDO_SKELETONVIEW_MODE) && (args->index < REDDO_SKELETONVIEW_MODE + REDDO_SKELETONVIEW_MODES))
    {
        EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg, .mode = args->index - REDDO_SKELETONVIEW_MODE);
        return WORK_TAKEN;
    }
    if (args->index == REDDO_SKELETONVIEW_PROBLEMS)
    {
        EMBED_CALL(reddo_skeleton_panes.turned, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_PANE_PROBLEMS);
        return WORK_TAKEN;
    }
    if ((args->index >= REDDO_SKELETONVIEW_KEYING) &&
        (args->index < REDDO_SKELETONVIEW_KEYING + REDDO_SKELETONVIEW_TOOLS))
    {
        return EMBED_CALL(reddo_skeleton_key.set, ReddoSkeletonEditorCfg,
                          .tool = args->index - REDDO_SKELETONVIEW_KEYING)
                   ? WORK_EDITED
                   : WORK_TAKEN;
    }
    if (args->index == REDDO_SKELETONVIEW_AUTO)
    {
        EMBED_CALL(reddo_skeleton_key.automatic, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
        return WORK_TAKEN;
    }
    if (args->index == REDDO_SKELETONVIEW_PIXELS)
    {
        EMBED_CALL(reddo_skeleton_pixels.turned, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
        return WORK_TAKEN;
    }
    if ((args->index >= REDDO_SKELETONVIEW_COMPENSATE) &&
        (args->index < REDDO_SKELETONVIEW_COMPENSATE + REDDO_SKELETONVIEW_COMPENSATE_WORDS))
    {
        EMBED_CALL(reddo_skeleton_compensate.turned, ReddoSkeletonEditorCfg,
                   .at = 1u << (args->index - REDDO_SKELETONVIEW_COMPENSATE));
        return WORK_TAKEN;
    }
    if ((args->index >= REDDO_SKELETONVIEW_CONTROL) &&
        (args->index < REDDO_SKELETONVIEW_CONTROL + REDDO_SKELETONVIEW_CONTROLS))
    {
        (void)EMBED_CALL(reddo_skeleton_editor.played, ReddoSkeletonEditorCfg,
                         .control = args->index - REDDO_SKELETONVIEW_CONTROL, .now_ms = clock_milliseconds());
        return WORK_TAKEN;
    }
    if ((args->index >= REDDO_SKELETONVIEW_TAB) && (args->index < REDDO_SKELETONVIEW_TAB + REDDO_SKELETONVIEW_TABS))
    {
        EMBED_CALL(reddo_skeleton_graph.tabbed, ReddoSkeletonEditorCfg, .at = args->index - REDDO_SKELETONVIEW_TAB);
        return WORK_TAKEN;
    }
    if (args->index == REDDO_SKELETONVIEW_PLOTTING)
    {
        EMBED_CALL(reddo_skeleton_graph.framed, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
        return WORK_TAKEN;
    }
    if (args->index == REDDO_SKELETONVIEW_PLOTTING + 1u)
    {
        EMBED_CALL(reddo_skeleton_graph.automatic, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
        return WORK_TAKEN;
    }
    const unsigned int strip = EMBED_CALL(skeletonview_strip_press, SkeletonviewCtx, .work = args);
    if (strip != WORK_PASSED)
    {
        return strip;
    }
    const unsigned int property =
        EMBED_CALL(skeletonview_properties_press, SkeletonviewCtx, .work = args, .shown = &shown);
    if (property != WORK_PASSED)
    {
        return property;
    }
    const unsigned int path_tool =
        EMBED_CALL(skeletonview_paths_press, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (path_tool != WORK_PASSED)
    {
        return path_tool;
    }
    const unsigned int sheet =
        (shown.tab == REDDO_SKELETON_EDITOR_GRAPH)
            ? EMBED_CALL(skeletonview_graph_press, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid)
            : EMBED_CALL(skeletonview_sheet_press, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (sheet != WORK_PASSED)
    {
        return sheet;
    }
    if ((args->index >= REDDO_SKELETONVIEW_ROW_BUTTONS) &&
        (args->index < (REDDO_SKELETONVIEW_ROW_BUTTONS + REDDO_SKELETON_EDITOR_TREE_ROWS)))
    {
        return EMBED_CALL(skeletonview_row_button_press, SkeletonviewCtx, .work = args, .shown = &shown,
                          .at = args->index - REDDO_SKELETONVIEW_ROW_BUTTONS);
    }
    if ((args->index >= REDDO_SKELETONVIEW_ROW_CLIPS) &&
        (args->index < (REDDO_SKELETONVIEW_ROW_CLIPS + REDDO_SKELETON_EDITOR_TREE_ROWS)))
    {
        const unsigned int row = args->index - REDDO_SKELETONVIEW_ROW_CLIPS;
        if ((row < shown.rows) && (shown.tree[row].viewport != REDDO_SKELETON_TREE_DOT_NONE))
        {
            EMBED_CALL(reddo_skeleton_hide.turned, ReddoSkeletonEditorCfg, .at = row);
            return WORK_TAKEN;
        }
        return EMBED_CALL(reddo_skeleton_visible.turned, ReddoSkeletonEditorCfg, .key = shown.key,
                          .at = args->index - REDDO_SKELETONVIEW_ROW_CLIPS)
                   ? WORK_EDITED
                   : WORK_TAKEN;
    }
    // an arrow opens and closes the rows under its row, and Alt takes each row under them too, as in Unity
    if ((args->index >= REDDO_SKELETONVIEW_ROW_ARROWS) &&
        (args->index < (REDDO_SKELETONVIEW_ROW_ARROWS + REDDO_SKELETON_EDITOR_TREE_ROWS)))
    {
        EMBED_CALL(reddo_skeleton_fold.turned, ReddoSkeletonEditorCfg,
                   .at = args->index - REDDO_SKELETONVIEW_ROW_ARROWS, .every = (args->mods & MOD_ALT) != 0u);
        return WORK_TAKEN;
    }
    if ((args->index >= REDDO_SKELETONVIEW_ROWS) && (args->index < REDDO_SKELETONVIEW_SHEET))
    {
        return EMBED_CALL(skeletonview_row_press, SkeletonviewCtx, .work = args, .shown = &shown,
                          .at = args->index - REDDO_SKELETONVIEW_ROWS);
    }
    if ((args->index == REDDO_SKELETONVIEW_VIEWPORT) &&
        EMBED_CALL(skeletonview_camera_key_press, SkeletonviewCtx, .work = args, .laid = &laid))
    {
        return WORK_TAKEN;
    }
    if (args->index == REDDO_SKELETONVIEW_VIEWPORT)
    {
        // a press takes the place where the viewport stands, and so the momentum of a pan ends
        EMBED_CALL(reddo_skeleton_camera.released, ReddoSkeletonEditorCfg, .now_ms = 0ULL);
        const unsigned int parented = EMBED_CALL(skeletonview_parent_viewport_press, SkeletonviewCtx, .work = args,
                                                 .shown = &shown, .laid = &laid);
        if (parented != WORK_PASSED)
        {
            return parented;
        }
        const unsigned int taken = EMBED_CALL(skeletonview_choose_viewport_press, SkeletonviewCtx, .work = args,
                                              .shown = &shown, .laid = &laid);
        if (taken != WORK_PASSED)
        {
            return taken;
        }
        if (EMBED_CALL(skeletonview_position_press, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid) !=
            WORK_PASSED)
        {
            return WORK_TAKEN;
        }
    }
    // Edit Path and Edit Mesh take each press in the viewport, a double press too
    if ((args->index == REDDO_SKELETONVIEW_VIEWPORT) && ((shown.path_editing | shown.mesh.editing) != 0u))
    {
        return EMBED_CALL(skeletonview_paths_viewport_press, SkeletonviewCtx, .work = args, .shown = &shown,
                          .laid = &laid);
    }
    // a double press anywhere in the viewport ends the selection of a bone, but with Ctrl on a vertex in animate mode
    if ((args->index == REDDO_SKELETONVIEW_VIEWPORT) && (args->clicks >= 2u))
    {
        return EMBED_CALL(skeletonview_viewport_twice, SkeletonviewCtx, .work = args, .laid = &laid);
    }
    if (args->index != REDDO_SKELETONVIEW_VIEWPORT)
    {
        return WORK_TAKEN;
    }
    const unsigned int picked =
        EMBED_CALL(skeletonview_viewport_press, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (picked == WORK_CURSOR)
    {
        EMBED_CALL(skeletonview_row_followed, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    }
    return picked;
}

// The wheel over a number field of the toolbar changes its number.
// The wheel over the tree scrolls its rows, no further than its last row at its foot. The wheel over the rows of the
// Dopesheet scrolls them. The wheel over the viewport zooms it. The view takes the wheel elsewhere and does nothing
static unsigned int skeletonview_wheel(const WorkCfg *args)
{
    EMBED_CALL(skeletonview_half_taken, SkeletonviewCtx, .work = args);
    ReddoSkeletonEditorShown shown;
    SkeletonviewLaid laid;
    EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = args, .shown_out = &shown, .laid_out = &laid);
    if (EMBED_CALL(skeletonview_replace_wheel, SkeletonviewCtx, .work = args, .laid = &laid) ||
        EMBED_CALL(skeletonview_panes_wheel, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid))
    {
        return WORK_TAKEN;
    }
    const unsigned int valued = EMBED_CALL(skeletonview_values_wheel, SkeletonviewCtx, .work = args, .laid = &laid);
    if (valued != WORK_PASSED)
    {
        return valued;
    }
    const int graph = shown.tab == REDDO_SKELETON_EDITOR_GRAPH;
    if (EMBED_CALL(skeletonview_constraint_wheel, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid) ||
        reddo_consoleview_wheel(args, &laid.panels) ||
        (graph ? EMBED_CALL(skeletonview_graph_wheel, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid)
               : EMBED_CALL(skeletonview_sheet_wheel, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid)) ||
        EMBED_CALL(skeletonview_camera_wheel, SkeletonviewCtx, .work = args, .laid = &laid) ||
        !EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = laid.tree, .x = args->x, .y = args->y))
    {
        return WORK_TAKEN;
    }
    EMBED_CALL(skeletonview_tree_scrolled, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    EMBED_CALL(skeletonview_tree_drag_again, SkeletonviewCtx, .work = args);
    // the wheel puts another row under the pointer
    EMBED_CALL(skeletonview_picture_pointed, SkeletonviewCtx, .work = args, .at = 0u);
    return WORK_TAKEN;
}

// A move of the pointer while a press holds keys or a box goes to the Dopesheet. Where the tab Graph is on show, it
// goes to the Graph. A move while a press holds a bone drags the bone, and its statement takes its new values
static unsigned int skeletonview_moved(const WorkCfg *args)
{
    ReddoSkeletonEditorShown shown;
    SkeletonviewLaid laid;
    EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = args, .shown_out = &shown, .laid_out = &laid);
    const unsigned int stroked =
        EMBED_CALL(skeletonview_weights_stroked, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (stroked != WORK_PASSED)
    {
        return stroked;
    }
    if (EMBED_CALL(skeletonview_pan_moved, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid) ||
        EMBED_CALL(skeletonview_click_still, SkeletonviewCtx, .work = args) ||
        EMBED_CALL(skeletonview_parent_moved, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid) ||
        EMBED_CALL(skeletonview_drawn_moved, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid) ||
        EMBED_CALL(skeletonview_camera_moved, SkeletonviewCtx, .work = args, .laid = &laid) ||
        EMBED_CALL(reddo_view_panels.moved, ReddoViewPanelsCfg, .work = args, .laid = &laid.panels) ||
        EMBED_CALL(skeletonview_panes_dragged, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid) ||
        EMBED_CALL(skeletonview_timeline_scrubbed, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid) ||
        EMBED_CALL(skeletonview_bones_swept, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid) ||
        EMBED_CALL(skeletonview_item_dragged, SkeletonviewCtx, .work = args, .laid = &laid) ||
        EMBED_CALL(skeletonview_graph_dragged, SkeletonviewCtx, .work = args, .laid = &laid) ||
        EMBED_CALL(skeletonview_sheet_dragged, SkeletonviewCtx, .work = args, .laid = &laid))
    {
        return WORK_TAKEN;
    }
    const unsigned int wired =
        EMBED_CALL(skeletonview_grid_moved, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (wired != WORK_PASSED)
    {
        return wired;
    }
    const unsigned int tinted =
        EMBED_CALL(skeletonview_tint_moved, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (tinted != WORK_PASSED)
    {
        return tinted;
    }
    const unsigned int colored =
        EMBED_CALL(skeletonview_bone_pane_moved, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (colored != WORK_PASSED)
    {
        return colored;
    }
    const unsigned int slid = EMBED_CALL(skeletonview_split_moved, SkeletonviewCtx, .work = args, .laid = &laid);
    if (slid != WORK_PASSED)
    {
        return slid;
    }
    const unsigned int valued = EMBED_CALL(skeletonview_values_dragged, SkeletonviewCtx, .work = args);
    if (valued != WORK_PASSED)
    {
        return valued;
    }
    const unsigned int traced =
        EMBED_CALL(skeletonview_trace_dragged, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (traced != WORK_PASSED)
    {
        return traced;
    }
    if (shown.graph_favoring)
    {
        return EMBED_CALL(reddo_skeleton_favor.moved, ReddoSkeletonEditorCfg,
                          .x = EMBED_CALL(skeletonview_favor_place, SkeletonviewCtx, .work = args, .laid = &laid))
                   ? WORK_EDITED
                   : WORK_TAKEN;
    }
    const unsigned int sheet =
        (shown.tab == REDDO_SKELETON_EDITOR_GRAPH)
            ? EMBED_CALL(skeletonview_plot_moved, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid)
            : EMBED_CALL(skeletonview_sheet_swept, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (sheet != WORK_PASSED)
    {
        return sheet;
    }
    return EMBED_CALL(skeletonview_bone_dragged, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
}

// With Double click shortcuts off, the second press of a double press is one more press
static unsigned int skeletonview_press_counted(const WorkCfg *args)
{
    skeletonview_keys_pressed(&(SkeletonviewCtx){.work = args});
    if (args->clicks < 2u)
    {
        return skeletonview_press(args);
    }
    ReddoSkeletonEditorShown shown;
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .shown_out = &shown);
    WorkCfg once = *args;
    once.clicks = shown.view_settings[REDDO_SKELETON_SETTING_DOUBLE] ? args->clicks : 1u;
    return skeletonview_press(&once);
}

// A press of the right button on the plot of the Graph holds the plot for a drag, as Spine pans the Graph. On the
// Dopesheet it holds the columns and the rows for a drag. On the filter button it turns the filters on or off. On the
// visibility dot of a bone it takes each dot under it too. In the viewport it holds the viewport for a pan
// (skeletonview_camera.c). Elsewhere the view passes it
static unsigned int skeletonview_right_press(const WorkCfg *args)
{
    // in a drag of a row, a right press opens and closes rows alone
    if (reddo_skeletonview_drag_held())
    {
        const int rows = ((args->index >= REDDO_SKELETONVIEW_ROWS) && (args->index < REDDO_SKELETONVIEW_SHEET)) ||
                         ((args->index >= REDDO_SKELETONVIEW_ROW_ARROWS) &&
                          (args->index < (REDDO_SKELETONVIEW_ROW_ARROWS + REDDO_SKELETON_EDITOR_TREE_ROWS)));
        if (rows)
        {
            (void)EMBED_CALL(skeletonview_tree_bar_right_press, SkeletonviewCtx, .work = args);
            EMBED_CALL(skeletonview_tree_drag_again, SkeletonviewCtx, .work = args);
        }
        return WORK_TAKEN;
    }
    if (args->index == REDDO_SKELETONVIEW_FILTERING)
    {
        EMBED_CALL(reddo_skeleton_filter.turned, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
        return WORK_TAKEN;
    }
    EMBED_CALL(skeletonview_half_taken, SkeletonviewCtx, .work = args);
    ReddoSkeletonEditorShown shown;
    SkeletonviewLaid laid;
    EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = args, .shown_out = &shown, .laid_out = &laid);
    const unsigned int floated =
        EMBED_CALL(skeletonview_panes_right_press, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (floated != WORK_PASSED)
    {
        return floated;
    }
    const unsigned int barred =
        EMBED_CALL(skeletonview_tree_bar_right_press, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    if (barred != WORK_PASSED)
    {
        return barred;
    }
    // a right press on an annotation selects its node, and the tree stays where it is
    const unsigned int noted =
        EMBED_CALL(skeletonview_notes_press, SkeletonviewCtx, .work = args, .shown = &shown, .lit = 1ULL);
    if (noted != WORK_PASSED)
    {
        return noted;
    }
    if ((args->index >= REDDO_SKELETONVIEW_ROW_CLIPS) &&
        (args->index < (REDDO_SKELETONVIEW_ROW_CLIPS + REDDO_SKELETON_EDITOR_TREE_ROWS)))
    {
        EMBED_CALL(reddo_skeleton_hide.turned, ReddoSkeletonEditorCfg, .at = args->index - REDDO_SKELETONVIEW_ROW_CLIPS,
                   .every = 1);
        return WORK_TAKEN;
    }
    if (args->index == REDDO_SKELETONVIEW_VIEWPORT)
    {
        EMBED_CALL(skeletonview_camera_right_press, SkeletonviewCtx, .work = args, .laid = &laid);
        return WORK_TAKEN;
    }
    return (shown.tab == REDDO_SKELETON_EDITOR_GRAPH)
               ? EMBED_CALL(skeletonview_graph_right_press, SkeletonviewCtx, .work = args, .shown = &shown,
                            .laid = &laid)
               : EMBED_CALL(skeletonview_sheet_right_press, SkeletonviewCtx, .work = args, .laid = &laid);
}

// A click of the right button in the viewport picks the tool before, as in Spine. In Edit Path and Edit Mesh it changes
// the tool of the path or the mesh
static void skeletonview_right_clicked(void)
{
    ReddoSkeletonEditorShown shown;
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .shown_out = &shown);
    if ((shown.path_editing | shown.mesh.editing) != 0u)
    {
        void (*const switched)(const ReddoSkeletonEditorCfg *) =
            (shown.mesh.editing != 0u) ? reddo_skeleton_mesh.switched : reddo_skeleton_paths.switched;
        EMBED_CALL(switched, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
        return;
    }
    EMBED_CALL(reddo_skeleton_editor.picked, ReddoSkeletonEditorCfg, .tool = shown.tool_last, .axes = shown.axes);
}

static void skeletonview_released(const WorkCfg *args)
{
    const int clicked = skeletonview_camera_released();
    (void)skeletonview_pan_released();
    if (EMBED_CALL(reddo_view_panels.released, ReddoViewPanelsCfg, .work = args))
    {
        return;
    }
    if (clicked)
    {
        skeletonview_right_clicked();
    }
    ReddoSkeletonEditorShown shown;
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .shown_out = &shown);
    (void)EMBED_CALL(skeletonview_parent_released, SkeletonviewCtx, .work = args, .shown = &shown);
    (void)skeletonview_drawn_released();
    skeletonview_grid_released(&(SkeletonviewCtx){.work = args, .shown = &shown});
    EMBED_CALL(skeletonview_weights_released, SkeletonviewCtx, .work = args, .shown = &shown);
    EMBED_CALL(skeletonview_weights_clicked, SkeletonviewCtx, .work = args, .shown = &shown);
    (void)EMBED_CALL(reddo_skeleton_playback.released, ReddoSkeletonEditorCfg, .key = shown.key);
    EMBED_CALL(skeletonview_item_released, SkeletonviewCtx, .work = args);
    EMBED_CALL(skeletonview_click_released, SkeletonviewCtx, .work = args);
    EMBED_CALL(reddo_skeleton_editor.released, ReddoSkeletonEditorCfg, .now_ms = clock_milliseconds());
}

// The pointer moved with no press. A circle shows round the crosshair of Rotate and Scale while the pointer is on it. A
// mark shows on the tip of a selected bone in the same way
static void skeletonview_pointed(const WorkCfg *args)
{
    ReddoSkeletonEditorShown shown;
    SkeletonviewLaid laid;
    EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = args, .shown_out = &shown, .laid_out = &laid);
    unsigned int index = WORK_NOTHING;
    WorkCfg under = *args;
    under.index_out = &index;
    const int inside =
        EMBED_CALL(skeletonview_found, SkeletonviewCtx, .work = &under, .shown = &shown, .laid = &laid) &&
        (index == REDDO_SKELETONVIEW_VIEWPORT) &&
        !EMBED_CALL(glass_raster_rect.rect_empty, RasterRectCfg, .rect = laid.box);
    under.index = index;
    skeletonview_camera_pointed(&(SkeletonviewCtx){.work = &under, .shown = &shown, .laid = &laid}, inside);
    const int covers = (index >= REDDO_SKELETONVIEW_TREE_FILTER) && (index < REDDO_SKELETONVIEW_TREE_SEARCH);
    EMBED_CALL(skeletonview_picture_pointed, SkeletonviewCtx, .work = args, .at = covers ? 1u : 0u);
    const SkeletonviewPlace place = EMBED_CALL(skeletonview_place, SkeletonviewCtx, .work = args, .laid = &laid);
    EMBED_CALL(reddo_skeleton_origin.pointed, ReddoSkeletonEditorCfg, .x = place.x, .y = place.y, .grip = place.grip,
               .at = inside ? 1u : 0u);
    const unsigned int handle =
        inside ? EMBED_CALL(skeletonview_handle_found, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid)
               : 0u;
    EMBED_CALL(reddo_skeleton_handle.pointed, ReddoSkeletonEditorCfg, .at = handle);
    // a floating pane over the plot has an index of its own
    const int plotted = (shown.tab == REDDO_SKELETON_EDITOR_GRAPH) && (index >= REDDO_SKELETONVIEW_PLOT) &&
                        (index != REDDO_SKELETONVIEW_PLOT_RULER) &&
                        (index < (REDDO_SKELETONVIEW_PLOT_HANDLES + (2u * REDDO_SKELETON_GRAPH_KEYS)));
    const int on_rows = (index >= REDDO_SKELETONVIEW_CONSTRAINT) &&
                        (index < (REDDO_SKELETONVIEW_CONSTRAINT +
                                  (REDDO_SKELETON_CONSTRAINT_ROWS * REDDO_SKELETONVIEW_CONSTRAINT_PARTS)));
    skeletonview_notes_pointed(&(SkeletonviewCtx){.work = &under, .shown = &shown});
    skeletonview_grid_pointed(&(SkeletonviewCtx){.work = args, .shown = &shown, .laid = &laid}, on_rows);
    EMBED_CALL(skeletonview_plot_pointed, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid,
               .at = plotted ? 1u : 0u);
    EMBED_CALL(reddo_skeleton_bone.pointed, ReddoSkeletonEditorCfg, .x = place.x, .y = place.y, .grip = place.grip,
               .at = inside ? 1u : 0u);
}

// What the view draws at the pointer and no state of the editor holds: the wire of the grid, the constraint of the
// annotations, and the place that the rulers mark
typedef struct
{
    unsigned int wire;
    unsigned int noted;
    SkeletonviewPointer pointer;
} SkeletonviewMarks;

// whether the marks of the view are others than at the last call
static int marks_moved(const ReddoSkeletonEditorShown *shown)
{
    static SkeletonviewMarks s_marks;
    const SkeletonviewPointer pointer = skeletonview_camera_pointer();
    const int ruled = shown->camera.rulers && pointer.inside;
    const SkeletonviewMarks last = s_marks;
    s_marks = (SkeletonviewMarks){.wire = skeletonview_grid_wire_pointed(),
                                  .noted = skeletonview_notes_lit(),
                                  .pointer = ruled ? pointer : (SkeletonviewPointer){.x = 0, .y = 0, .inside = 0}};
    return (last.wire != s_marks.wire) || (last.noted != s_marks.noted) || (last.pointer.x != s_marks.pointer.x) ||
           (last.pointer.y != s_marks.pointer.y) || (last.pointer.inside != s_marks.pointer.inside);
}

int reddo_skeletonview_changed(const ReddoSkeletonEditorShown *drawn)
{
    ReddoSkeletonEditorShown shown;
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .key = EMBED_NULL, .shown_out = &shown);
    const int marked = marks_moved(&shown);
    // The parts of the state that a pointer with no button down writes. The place of the name of a curve counts while a
    // name shows, and the row of the image preview counts while an image shows. The place of the ring of a brush of the
    // weights counts while the ring shows
    const int curve = (shown.graph_hover != REDDO2D_NONE) && ((shown.graph_hover_at[0] != drawn->graph_hover_at[0]) ||
                                                              (shown.graph_hover_at[1] != drawn->graph_hover_at[1]));
    const int pictured = (shown.picture.width != 0u) && (shown.picture_row != drawn->picture_row);
    const int ringed = shown.weights.pointing && (shown.weights.brush != REDDO_SKELETON_WEIGHTS_DIRECT) &&
                       ((shown.weights.pointer[0] != drawn->weights.pointer[0]) ||
                        (shown.weights.pointer[1] != drawn->weights.pointer[1]));
    return marked || curve || pictured || ringed || skeletonview_camera_moves() ||
           (shown.graph_hover != drawn->graph_hover) || (shown.origin_circled != drawn->origin_circled) ||
           (shown.handle_lit != drawn->handle_lit) || (shown.bone_hovered != drawn->bone_hovered) ||
           (shown.pointed != drawn->pointed) || (shown.highlight_paints != drawn->highlight_paints) ||
           (memor.cmp(&(MemoriaCfg){
                .src = &shown.picture, .other = &drawn->picture, .bytes = EMBED_SIZEOF(shown.picture)}) != 0) ||
           (memor.cmp(&(MemoriaCfg){
                .src = &shown.highlight, .other = &drawn->highlight, .bytes = EMBED_SIZEOF(shown.highlight)}) != 0);
}

// The press of the middle button with Middle mouse pans on. It pans the viewport, the view at the foot, or the frame of
// the Outline or of the preview of an export
static unsigned int skeletonview_middle_panned(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    if (work->index == REDDO_SKELETONVIEW_VIEWPORT)
    {
        EMBED_CALL(skeletonview_camera_middle_press, SkeletonviewCtx, .work = work, .laid = args->laid);
        return WORK_TAKEN;
    }
    if ((work->index >= REDDO_SKELETONVIEW_PANE(0u)) && (work->index < REDDO_SKELETONVIEW_PANE(REDDO_SKELETON_PANES)))
    {
        const unsigned int pane = (work->index - REDDO_SKELETONVIEW_PANE(0u)) / REDDO_SKELETONVIEW_PANE_SPAN;
        const int pans = (pane == REDDO_SKELETON_PANE_OUTLINE) || (pane == REDDO_SKELETON_PANE_EXPORT);
        return pans ? EMBED_CALL(skeletonview_panes_right_press, SkeletonviewCtx, .work = work, .shown = args->shown,
                                 .laid = args->laid)
                    : WORK_PASSED;
    }
    // the foot takes the press as one of the right button in empty room, which pans
    WorkCfg room = *work;
    room.index = REDDO_SKELETONVIEW_SHEET;
    return (args->shown->tab == REDDO_SKELETON_EDITOR_GRAPH)
               ? EMBED_CALL(skeletonview_graph_right_press, SkeletonviewCtx, .work = &room, .shown = args->shown,
                            .laid = args->laid)
               : EMBED_CALL(skeletonview_sheet_right_press, SkeletonviewCtx, .work = &room, .laid = args->laid);
}

// A press of the middle button in the viewport begins a box, as in Spine. On a folder of the tree it selects the
// records in it, and a double press on a bone selects each bone under it. The view passes it elsewhere. With Middle
// mouse pans on, it pans
static unsigned int skeletonview_middle_press(const WorkCfg *args)
{
    ReddoSkeletonEditorShown shown;
    SkeletonviewLaid laid;
    EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = args, .shown_out = &shown, .laid_out = &laid);
    if ((args->index >= REDDO_SKELETONVIEW_ROWS) && (args->index < REDDO_SKELETONVIEW_SHEET))
    {
        return EMBED_CALL(skeletonview_row_middle_press, SkeletonviewCtx, .work = args, .shown = &shown,
                          .at = args->index - REDDO_SKELETONVIEW_ROWS);
    }
    const unsigned int previewed = REDDO_SKELETONVIEW_PANE(REDDO_SKELETON_PANE_PREVIEW);
    if ((args->index >= previewed) && (args->index < (previewed + REDDO_SKELETONVIEW_PANE_SPAN)))
    {
        const unsigned int tracked = EMBED_CALL(skeletonview_preview_middle_press, SkeletonviewCtx, .work = args,
                                                .shown = &shown, .at = args->index - previewed);
        if (tracked != WORK_PASSED)
        {
            return tracked;
        }
    }
    if (shown.view_settings[REDDO_SKELETON_SETTING_MIDDLE])
    {
        EMBED_CALL(skeletonview_half_taken, SkeletonviewCtx, .work = args);
        EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = args, .shown_out = &shown, .laid_out = &laid);
        return EMBED_CALL(skeletonview_middle_panned, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
    }
    return EMBED_CALL(skeletonview_viewport_boxed, SkeletonviewCtx, .work = args, .shown = &shown, .laid = &laid);
}

static const WorkTable s_work_table = {
    .name = "skeleton",
    .draw = skeletonview_drawn,
    .hit = skeletonview_hit,
    .press = skeletonview_press_counted,
    .wheel = skeletonview_wheel,
    .key = skeletonview_key,
    .text = skeletonview_text_typed,
    .moved = skeletonview_moved,
    .released = skeletonview_released,
    .right_press = skeletonview_right_press,
    .pointed = skeletonview_pointed,
    .middle_press = skeletonview_middle_press,
};

const WorkTable *reddo_skeletonview_work_table(void)
{
    return &s_work_table;
}
