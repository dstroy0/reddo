// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_call_keys.c: the calls of the view on the keys of the Dopesheet and the Graph
#include "skeleton_call.h"
#include "skeleton_held.h"

int skeleton_call_sheet_edged_called(const SkeletonCallCfg *args)
{
    const unsigned int box = args->args_read->at / 2u;
    const unsigned int side = args->args_read->at & 1u;
    args->owns->box_edge->held = 0;
    // a box of one frame has no width to scale
    if ((box >= args->state->dopesheet->sheet_box_count) ||
        !(args->state->dopesheet->sheet_boxes[box][2] > args->state->dopesheet->sheet_boxes[box][0]) ||
        !skeleton_call_keys_held(&(SkeletonCallCfg){.state = args->state, .owns = args->owns}))
    {
        return 0;
    }
    const float *const kept = args->state->dopesheet->sheet_boxes[box];
    (*args->owns->box_edge) = (SheetBoxEdge){1,
                                             args->args_read->at,
                                             (double)kept[(side != 0u) ? 0u : 2u],
                                             (double)kept[(side != 0u) ? 2u : 0u],
                                             args->args_read->place,
                                             1.0,
                                             0};
    return 1;
}

void skeleton_call_camera_placed_called(const SkeletonCallCfg *args)
{
    if (args->args_read->at == REDDO_SKELETON_CAMERA_EXPORT)
    {
        EMBED_CALL(reddo_skeleton_export_preview.zoomed, ReddoSkeletonExportPreviewCfg, .zoom = args->args_read->zoom,
                   .x = args->args_read->x, .y = args->args_read->y);
        return;
    }
    if (args->args_read->now_ms != 0ULL)
    {
        EMBED_CALL(reddo_skeleton_glide.moved, ReddoSkeletonGlideCfg, .glide = args->owns->glide,
                   .at = args->args_read->at, .zoom = args->args_read->zoom, .x = args->args_read->x,
                   .y = args->args_read->y, .now_ms = args->args_read->now_ms);
    }
    else
    {
        EMBED_CALL(reddo_skeleton_glide.ended, ReddoSkeletonGlideCfg, .glide = args->owns->glide);
    }
    skeleton_work_camera_put(&(SkeletonWorkCfg){.state = args->state,
                                                .owns = args->owns,
                                                .at = args->args_read->at,
                                                .zoom = args->args_read->zoom,
                                                .x = args->args_read->x,
                                                .y = args->args_read->y});
}

int skeleton_call_graph_grabbed_called(const SkeletonCallCfg *args)
{
    ReddoSkeletonCurveDrag *const drag = args->owns->curve_drag;
    drag->held = 0;
    drag->handle = REDDO2D_NONE;
    drag->edge = REDDO2D_NONE;
    if (!skeleton_call_keys_taken(&(SkeletonCallCfg){.state = args->state, .owns = args->owns}))
    {
        return 0;
    }
    const ReddoSkeletonTake *const take =
        skeleton_work_keys_take(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns});
    drag->count = EMBED_CALL(reddo_skeleton_curve_drag.kept, ReddoSkeletonCurveDragCfg,
                             .rows = args->state->graph->graph, .rows_count = args->state->graph->graph_rows,
                             .keys = args->state->graph->graph_keys, .take_read = take, .curves_out = drag->curves);
    skeleton_work_curve_drag_begun(
        &(SkeletonWorkCfg){.state = args->state, .owns = args->owns, .take = take, .args = args->args_read});
    drag->copies = args->args_read->copies;
    if ((args->args_read->copies != 0) &&
        !EMBED_CALL(reddo_skeleton_take.twinned, ReddoSkeletonTakeCfg,
                    .take = skeleton_work_keys_take(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns}),
                    .lines_out = args->owns->twins))
    {
        return 0;
    }
    skeleton_work_drag_kept(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns});
    drag->carries = 0;
    drag->offsets = 0;
    EMBED_CALL(reddo_skeleton_curve_drag.anchored, ReddoSkeletonCurveDragCfg, .rows = args->state->graph->graph,
               .rows_count = args->state->graph->graph_rows, .keys = args->state->graph->graph_keys,
               .key_count = args->state->graph->graph_key_count, .at = args->args_read->at, .take_read = take,
               .twins_read = (args->args_read->copies != 0) ? args->owns->twins : EMBED_NULL, .drag_out = drag);
    drag->held = drag->count != 0u;
    return drag->held;
}

int skeleton_call_graph_edged_called(const SkeletonCallCfg *args)
{
    ReddoSkeletonCurveDrag *const drag = args->owns->curve_drag;
    drag->held = 0;
    drag->handle = REDDO2D_NONE;
    drag->edge = REDDO2D_NONE;
    // the box of the selected keys of the curves on show, from its first frame to its last
    float ends[2] = {0.0f, 0.0f};
    const int boxed = EMBED_CALL(reddo_skeleton_plot.ends, ReddoSkeletonPlotCfg, .rows = args->state->graph->graph,
                                 .rows_count = args->state->graph->graph_rows, .keys = args->state->graph->graph_keys,
                                 .box_out = ends);
    if ((args->args_read->at > 1u) || !boxed ||
        !skeleton_call_keys_taken(&(SkeletonCallCfg){.state = args->state, .owns = args->owns}))
    {
        return 0;
    }
    skeleton_work_curve_drag_begun(&(SkeletonWorkCfg){
        .state = args->state,
        .owns = args->owns,
        .take = skeleton_work_keys_take(&(SkeletonWorkCfg){.state = args->state, .owns = args->owns}),
        .args = args->args_read});
    drag->shift = 1.0;
    drag->ends[0] = ends[0];
    drag->ends[1] = ends[1];
    drag->edge = args->args_read->at;
    drag->held = 1;
    return 1;
}

unsigned int skeleton_call_animation_row_led(const SkeletonCallCfg *args)
{
    const unsigned int row = skeleton_call_tree_row_one(args);
    return ((row < args->state->tree->rows) && (args->state->tree->tree[row].kind == REDDO2D_TREE_ANIMATION))
               ? row
               : args->state->tree->rows;
}

int skeleton_call_animation_led(const SkeletonCallCfg *args)
{
    return skeleton_call_animation_row_led(args) < args->state->tree->rows;
}

unsigned int skeleton_call_animation_layered(const SkeletonCallCfg *args)
{
    const unsigned int row = skeleton_call_animation_row_led(args);
    return (row < args->state->tree->rows) ? args->state->tree->tree[row].layered : 0u;
}

int skeleton_call_take_filled(const SkeletonCallCfg *args)
{
    ReddoSkeletonTake *const take = args->owns->keys_take;
    const unsigned int count = EMBED_CALL(reddo_skeleton_held.keys, ReddoSkeletonHeldCfg, .entries_out = take->entries,
                                          .entries_room = REDDO_SKELETON_TAKE_KEYS, .lines_text_out = take->text,
                                          .text_room = REDDO_SKELETON_TAKE_BYTES, .length_out = &take->length);
    take->count = (count != REDDO2D_NONE) ? count : 0u;
    take->wrapped = 0;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = take->carried, .val = 0u, .bytes = EMBED_SIZEOF(take->carried));
    return count != REDDO2D_NONE;
}

int skeleton_call_keys_taken(const SkeletonCallCfg *args)
{
    ReddoSkeletonTake *const take = args->owns->keys_take;
    take->count = 0u;
    take->fps = 0.0;
    return (args->state->play->span.frames != 0u) &&
           (EMBED_CALL(reddo_skeleton_held.taken, ReddoSkeletonHeldCfg, .key = args->state->editor->key,
                       .animation = args->state->play->span.name, .timelines = 1,
                       .lines_read = args->state->key_picks->selection,
                       .lines_count = args->state->key_picks->selections, .fps_out = &take->fps,
                       .least_out = &take->least, .duration_out = &take->duration) != 0u) &&
           skeleton_call_take_filled(args) && (take->count != 0u);
}

int skeleton_call_keys_picked(const SkeletonCallCfg *args)
{
    ReddoSkeletonTake *const take = args->owns->keys_take;
    take->count = 0u;
    take->fps = 0.0;
    return (args->state->play->span.frames != 0u) &&
           EMBED_CALL(reddo_skeleton_held.picked, ReddoSkeletonHeldCfg, .key = args->state->editor->key,
                      .animation = args->state->play->span.name, .timelines = args->every, .kept = args->kept,
                      .context = args->context, .lines_read = args->state->key_picks->selection,
                      .lines_count = args->state->key_picks->selections, .fps_out = &take->fps,
                      .least_out = &take->least, .duration_out = &take->duration) &&
           skeleton_call_take_filled(args);
}

int skeleton_call_keys_held(const SkeletonCallCfg *args)
{
    ReddoSkeletonTake *const take = args->owns->keys_take;
    take->count = 0u;
    take->fps = 0.0;
    take->wrapped = 0;
    return (args->state->play->span.frames != 0u) &&
           (EMBED_CALL(reddo_skeleton_held.taken, ReddoSkeletonHeldCfg, .key = args->state->editor->key,
                       .animation = args->state->play->span.name, .copies = args->copies,
                       .lines_read = args->state->key_picks->selection,
                       .lines_count = args->state->key_picks->selections, .fps_out = &take->fps,
                       .least_out = &take->least) != 0u);
}

int skeleton_call_sheet_held_called(const SkeletonCallCfg *args)
{
    const int copies = args->args_read->copies != 0;
    args->owns->sheet_drag->held = 0;
    if (!skeleton_call_keys_held(&(SkeletonCallCfg){.state = args->state, .owns = args->owns, .copies = copies}))
    {
        return 0;
    }
    (*args->owns->sheet_drag) = (SheetDrag){.place = args->args_read->place, .held = 1, .copies = copies};
    return 1;
}
