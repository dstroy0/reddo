// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_plot.c: the edits of the keys in the plot of the Graph, as Spine does them. A press on a key of a curve
// on show selects it, and Ctrl adds it to the selection or takes it out. A press without Ctrl also holds the selected
// keys for a drag. A drag moves them in time and in value with the pointer, and Shift frees the time from whole frames.
// A press in empty room of the plot begins a box, and Ctrl keeps the selection that it adds to. A drag of a handle of a
// bezier moves the handle, and its key takes a bezier of its own.
//
// Shift and Alt together flip key snapping. A box stands round the selected keys, and a drag of its left or right edge
// scales them in time, as in Spine
#include "skeletonview_internal.h"

#include "base/arith/arith.h"
#include "window/input_event.h"

// the bytes of the word of a curve in its name, with the marks between its parts
#define PLOT_WORD_BYTES 32u

// whether the square of `reach` pixels each side of the frame and the value `at` of the plot holds the place of `work`
static int plot_square_holds(const SkeletonviewCtx *args, const float *at, int reach)
{
    const WorkCfg *const work = args->work;
    const int x =
        EMBED_CALL(skeletonview_plot_x, SkeletonviewCtx, .shown = args->shown, .laid = args->laid, .place = at[0]);
    const int y =
        EMBED_CALL(skeletonview_plot_y, SkeletonviewCtx, .shown = args->shown, .laid = args->laid, .place = at[1]);
    const int across = (work->x > x) ? (work->x - x) : (x - work->x);
    const int down = (work->y > y) ? (work->y - y) : (y - work->y);
    return (across <= reach) && (down <= reach);
}

// The box of the selected keys of the curves on show into `bounds`: its first and last frame, then its least and
// greatest value. 1 where the keys stand at more than one frame, else 0
static int plot_bounds_found(const ReddoSkeletonEditorShown *shown, float *bounds)
{
    float found[4] = {3.0e38f, -3.0e38f, 3.0e38f, -3.0e38f};
    for (unsigned int row = 0u; row < shown->graph_rows; row += 1u)
    {
        const ReddoSkeletonGraphRow *const curve = &shown->graph[row];
        const int drawn = (curve->kind == REDDO2D_DOPESHEET_TIMELINE) && (curve->shown != 0u);
        for (unsigned int at = 0u; drawn && (at < curve->keys); at += 1u)
        {
            const ReddoSkeletonGraphKey *const key = &shown->graph_keys[curve->first_key + at];
            const int selected = key->selected != 0u;
            found[0] = (selected && (key->frame < found[0])) ? key->frame : found[0];
            found[1] = (selected && (key->frame > found[1])) ? key->frame : found[1];
            found[2] = (selected && (key->value < found[2])) ? key->value : found[2];
            found[3] = (selected && (key->value > found[3])) ? key->value : found[3];
        }
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = bounds, .src = found, .bytes = EMBED_SIZEOF(found));
    return found[1] > found[0];
}

// The edge of the box of the selected keys within `reach` pixels of the place of `work`. The answer is
// REDDO_SKELETONVIEW_PLOT_EDGES for its left, the number after it for its right, and 0 for none. A drag of a box shows
// no box of the selection
static unsigned int plot_edge_found(const SkeletonviewCtx *args, int reach)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    float bounds[4];
    if (shown->plot_boxing || !plot_bounds_found(shown, bounds))
    {
        return 0u;
    }
    const int left =
        EMBED_CALL(skeletonview_plot_x, SkeletonviewCtx, .shown = shown, .laid = args->laid, .place = bounds[0]);
    const int right =
        EMBED_CALL(skeletonview_plot_x, SkeletonviewCtx, .shown = shown, .laid = args->laid, .place = bounds[1]);
    const int top =
        EMBED_CALL(skeletonview_plot_y, SkeletonviewCtx, .shown = shown, .laid = args->laid, .place = bounds[3]);
    const int foot =
        EMBED_CALL(skeletonview_plot_y, SkeletonviewCtx, .shown = shown, .laid = args->laid, .place = bounds[2]);
    const int beside = (work->y >= top - reach) && (work->y <= foot + reach);
    const int to_left = (work->x > left) ? (work->x - left) : (left - work->x);
    const int to_right = (work->x > right) ? (work->x - right) : (right - work->x);
    return (beside && (to_left <= reach))    ? REDDO_SKELETONVIEW_PLOT_EDGES
           : (beside && (to_right <= reach)) ? (REDDO_SKELETONVIEW_PLOT_EDGES + 1u)
                                             : 0u;
}

// The key of a curve on show whose square holds the place x, y of `work`, into its `index_out`. Else the handle of a
// bezier whose square holds it, and else an edge of the box of the selected keys. Where squares overlap, the last one
// drawn wins. 1, or 0 where no square and no edge holds the place
int skeletonview_plot_hit(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const int side = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_KEY);
    const int reach = (side / 2) + 1;
    const unsigned int none = 0u;
    unsigned int found = none;
    unsigned int handle = none;
    for (unsigned int row = 0u; row < shown->graph_rows; row += 1u)
    {
        const ReddoSkeletonGraphRow *const curve = &shown->graph[row];
        const int drawn = (curve->kind == REDDO2D_DOPESHEET_TIMELINE) && (curve->shown != 0u);
        for (unsigned int at = 0u; drawn && (at < curve->keys); at += 1u)
        {
            const unsigned int key = curve->first_key + at;
            const ReddoSkeletonGraphKey *const held = &shown->graph_keys[key];
            const float place[2] = {held->frame, held->value};
            const int handled = held->handled != 0u;
            const unsigned int handles = REDDO_SKELETONVIEW_PLOT_HANDLES + (2u * key);
            handle = (handled && plot_square_holds(args, &held->handles[0], reach / 2)) ? handles : handle;
            handle = (handled && plot_square_holds(args, &held->handles[2], reach / 2)) ? (handles + 1u) : handle;
            found = plot_square_holds(args, place, reach) ? (REDDO_SKELETONVIEW_PLOT_KEYS + key) : found;
        }
    }
    found = (found != none) ? found : handle;
    const int before = EMBED_CALL(
        glass_raster_rect.rect_holds, RasterRectCfg,
        .rect = EMBED_CALL(skeletonview_before_rect, SkeletonviewCtx, .work = work, .shown = shown, .laid = args->laid),
        .x = work->x, .y = work->y);
    found = ((found == none) && before) ? REDDO_SKELETONVIEW_PLOT_BEFORE : found;
    found = (found != none) ? found : plot_edge_found(args, reach);
    if (found == none)
    {
        return 0;
    }
    *work->index_out = found;
    return 1;
}

unsigned int skeletonview_plot_press(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const unsigned int index = work->index;
    // Ctrl and Shift at the press copy the selected keys, and Ctrl alone turns the key in the selection
    const int copies = (work->mods & (MOD_CONTROL | MOD_SHIFT)) == (MOD_CONTROL | MOD_SHIFT);
    const int control = ((work->mods & MOD_CONTROL) != 0u) && !copies;
    const SkeletonviewPlotPlace place = EMBED_CALL(skeletonview_plot_place, SkeletonviewCtx, .shown = shown,
                                                   .laid = args->laid, .x = work->x, .y = work->y);
    if ((index >= REDDO_SKELETONVIEW_PLOT_KEYS) && (index < REDDO_SKELETONVIEW_PLOT_KEYS + shown->graph_key_count))
    {
        if (work->clicks >= 2u)
        {
            return EMBED_CALL(reddo_skeleton_graph.deleted, ReddoSkeletonEditorCfg,
                              .at = index - REDDO_SKELETONVIEW_PLOT_KEYS)
                       ? WORK_EDITED
                       : WORK_TAKEN;
        }
        (void)EMBED_CALL(reddo_skeleton_graph.keyed, ReddoSkeletonEditorCfg, .at = index - REDDO_SKELETONVIEW_PLOT_KEYS,
                         .adds = control);
        if (!control)
        {
            (void)EMBED_CALL(reddo_skeleton_graph.grabbed, ReddoSkeletonEditorCfg,
                             .at = index - REDDO_SKELETONVIEW_PLOT_KEYS, .x = place.frame, .y = place.value,
                             .copies = copies);
        }
        return WORK_TAKEN;
    }
    if ((index >= REDDO_SKELETONVIEW_PLOT_HANDLES) &&
        (index < REDDO_SKELETONVIEW_PLOT_HANDLES + (2u * shown->graph_key_count)))
    {
        (void)EMBED_CALL(reddo_skeleton_graph.handled, ReddoSkeletonEditorCfg,
                         .at = (index - REDDO_SKELETONVIEW_PLOT_HANDLES) / 2u,
                         .handle = (index - REDDO_SKELETONVIEW_PLOT_HANDLES) % 2u, .x = place.frame, .y = place.value,
                         .separates = (work->mods & MOD_ALT) != 0u);
        return WORK_TAKEN;
    }
    if (index == REDDO_SKELETONVIEW_PLOT_BEFORE)
    {
        EMBED_CALL(reddo_skeleton_graph.before, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
        return WORK_TAKEN;
    }
    if ((index == REDDO_SKELETONVIEW_PLOT_EDGES) || (index == REDDO_SKELETONVIEW_PLOT_EDGES + 1u))
    {
        (void)EMBED_CALL(reddo_skeleton_graph.edged, ReddoSkeletonEditorCfg,
                         .at = index - REDDO_SKELETONVIEW_PLOT_EDGES, .x = place.frame, .y = place.value);
        return WORK_TAKEN;
    }
    if (index != REDDO_SKELETONVIEW_PLOT)
    {
        return WORK_PASSED;
    }
    // With Drag to edit, a drag in empty room moves the selected keys, and a click ends their selection. A drag with no
    // selected key on show draws a box
    const int edits = !control && shown->view_settings[REDDO_SKELETON_SETTING_GRAPH_DRAG] &&
                      EMBED_CALL(reddo_skeleton_graph.grabbed, ReddoSkeletonEditorCfg, .at = REDDO2D_NONE,
                                 .x = place.frame, .y = place.value, .copies = copies);
    const int jumps = !control && shown->view_settings[REDDO_SKELETON_SETTING_GRAPH_FRAME];
    if (!edits)
    {
        EMBED_CALL(reddo_skeleton_graph.boxed, ReddoSkeletonEditorCfg, .x = place.frame, .y = place.value,
                   .adds = control);
    }
    skeletonview_click_held(&(SkeletonviewCtx){.work = work},
                            (edits ? SKELETONVIEW_CLICK_DROPS : 0u) | (jumps ? SKELETONVIEW_CLICK_PLOT : 0u));
    return WORK_TAKEN;
}

unsigned int skeletonview_plot_moved(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const SkeletonviewPlotPlace place = EMBED_CALL(skeletonview_plot_place, SkeletonviewCtx, .shown = shown,
                                                   .laid = args->laid, .x = work->x, .y = work->y);
    // a snap reaches as far as a press on a key, in the values of the plot
    const int side = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_KEY);
    const int height = (args->laid->keys.height > 0) ? args->laid->keys.height : 1;
    // a reach and a height of a few hundred pixels are far inside a float
    const float snap = shown->plot[3] * (float)((side / 2) + 1) / (float)height;
    const unsigned int both = MOD_SHIFT | MOD_ALT;
    const int shift = (work->mods & MOD_SHIFT) != 0u;
    // Shift holds the length of a handle alone, and Ctrl with Shift the lengths of both handles of its key. Alt alone
    // carries the keys after the moved keys, and Ctrl with Alt is Offset
    const unsigned int lengths = shift ? (((work->mods & MOD_CONTROL) != 0u) ? 2u : 1u) : 0u;
    const int written = EMBED_CALL(reddo_skeleton_graph.moved, ReddoSkeletonEditorCfg, .x = place.frame,
                                   .y = place.value, .free = shift, .snap = snap, .flips = (work->mods & both) == both,
                                   .separates = (work->mods & MOD_ALT) != 0u, .lengths = lengths,
                                   .carries = (work->mods & (MOD_ALT | MOD_SHIFT | MOD_CONTROL)) == MOD_ALT,
                                   .offsets = (work->mods & (MOD_ALT | MOD_CONTROL)) == (MOD_ALT | MOD_CONTROL));
    // the window takes the view anew after a move of a box. Thus it draws the box again
    return written ? WORK_EDITED : (shown->plot_boxing ? WORK_CURSOR : WORK_PASSED);
}

// the outline of the link color between the corners of `box`, each a frame and a value of the plot, inside the plot
static void plot_outline_draw(const SkeletonviewCtx *args, const float *box)
{
    const WorkCfg *const work = args->work;
    const SkeletonviewLaid *const laid = args->laid;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const int one_x = EMBED_CALL(skeletonview_plot_x, SkeletonviewCtx, .shown = shown, .laid = laid, .place = box[0]);
    const int other_x = EMBED_CALL(skeletonview_plot_x, SkeletonviewCtx, .shown = shown, .laid = laid, .place = box[2]);
    const int one_y = EMBED_CALL(skeletonview_plot_y, SkeletonviewCtx, .shown = shown, .laid = laid, .place = box[1]);
    const int other_y = EMBED_CALL(skeletonview_plot_y, SkeletonviewCtx, .shown = shown, .laid = laid, .place = box[3]);
    const int left = (one_x < other_x) ? one_x : other_x;
    const int top = (one_y < other_y) ? one_y : other_y;
    const int width = ((one_x < other_x) ? (other_x - one_x) : (one_x - other_x)) + 1;
    const int height = ((one_y < other_y) ? (other_y - one_y) : (one_y - other_y)) + 1;
    const Rect sides[4] = {{left, top, width, 1},
                           {left, top + height - 1, width, 1},
                           {left, top, 1, height},
                           {left + width - 1, top, 1, height}};
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        EMBED_CALL(raster_rect_color.fill, RasterRectColorCfg, .raster = work->raster,
                   .rect = EMBED_CALL(raster_one.rect_intersect, RasterOneCfg, .one = sides[at], .other = laid->keys),
                   .color = work->palette->link);
    }
}

void skeletonview_plot_box_draw(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    float bounds[4];
    if (shown->plot_boxing)
    {
        plot_outline_draw(args, shown->plot_box);
    }
    else if (plot_bounds_found(shown, bounds))
    {
        // the corners of the box of the selection: its first frame and least value, then its last frame and greatest
        const float corners[4] = {bounds[0], bounds[2], bounds[1], bounds[3]};
        plot_outline_draw(args, corners);
    }
    // the white line of Spine stands across the plot at the value of a snap
    const Rect plot = args->laid->keys;
    const int y =
        EMBED_CALL(skeletonview_plot_y, SkeletonviewCtx, .shown = shown, .laid = args->laid, .place = shown->plot_snap);
    if (shown->plot_snapped && (y >= plot.y) && (y < plot.y + plot.height))
    {
        EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = args->work, .rect = (Rect){plot.x, y, plot.width, 1},
                   .color = args->work->palette->text);
    }
}

// the place of the point `point` of the plot in pixels, into the 2 numbers at `place_out`
static void plot_point_placed(const SkeletonviewCtx *args, const ReddoSkeletonGraphPoint *point, float *place_out)
{
    // a place stops SKELETONVIEW_PLOT_FAR pixels from the plot, which a float holds
    place_out[0] = (float)EMBED_CALL(skeletonview_plot_x, SkeletonviewCtx, .shown = args->shown, .laid = args->laid,
                                     .place = point->frame);
    place_out[1] = (float)EMBED_CALL(skeletonview_plot_y, SkeletonviewCtx, .shown = args->shown, .laid = args->laid,
                                     .place = point->value);
}

// the square of the distance in pixels from the pointer of `work` to the line between the places `from` and `to`
static float plot_line_far(const WorkCfg *work, const float *from, const float *to)
{
    const float across = to[0] - from[0];
    const float down = to[1] - from[1];
    // a place of the pointer is a few thousand pixels, which a float holds
    const float over_x = (float)work->x - from[0];
    const float over_y = (float)work->y - from[1];
    const float length = (across * across) + (down * down);
    const float share =
        arith_clamp_f32(((over_x * across) + (over_y * down)) / ((length > 0.0f) ? length : 1.0f), 0.0f, 1.0f);
    const float far_x = over_x - (share * across);
    const float far_y = over_y - (share * down);
    return (far_x * far_x) + (far_y * far_y);
}

void skeletonview_plot_pointed(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const WorkCfg *const work = args->work;
    const int side = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_KEY);
    // a reach of a few pixels is far inside a float
    const float reach = (float)((side / 2) + 1);
    float least = reach * reach;
    unsigned int found = REDDO2D_NONE;
    for (unsigned int row = 0u; (args->at != 0u) && (row < shown->graph_rows); row += 1u)
    {
        const ReddoSkeletonGraphRow *const curve = &shown->graph[row];
        if ((curve->kind != REDDO2D_DOPESHEET_TIMELINE) || (curve->shown == 0u) || (curve->points == 0u))
        {
            continue;
        }
        const ReddoSkeletonGraphPoint *const points = &shown->graph_points[curve->first_point];
        float places[2][2];
        plot_point_placed(args, &points[0], places[0]);
        for (unsigned int at = 1u; at < curve->points; at += 1u)
        {
            // the two places take turns, and each point goes to pixels one time
            plot_point_placed(args, &points[at], places[at % 2u]);
            const float away = plot_line_far(work, places[(at + 1u) % 2u], places[at % 2u]);
            // where two curves are as near, the last one drawn wins
            found = (away <= least) ? row : found;
            least = arith_min_f32(away, least);
        }
    }
    const SkeletonviewPlotPlace place = EMBED_CALL(skeletonview_plot_place, SkeletonviewCtx, .shown = shown,
                                                   .laid = args->laid, .x = work->x, .y = work->y);
    EMBED_CALL(reddo_skeleton_rows.hovered, ReddoSkeletonEditorCfg, .at = found, .x = place.frame, .y = place.value);
}

// the name of the curve `row` beside the pointer: its record, its property and its word, on the ground of a pane
static void plot_name_draw(const SkeletonviewCtx *args, const ReddoSkeletonGraphRow *row)
{
    const WorkCfg *const work = args->work;
    const Rect plot = args->laid->keys;
    char name[(2u * REDDO2D_CHAIN_BYTES) + PLOT_WORD_BYTES];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    mmgr_line_put(&line, row->record);
    mmgr_line_put(&line, ": ");
    mmgr_line_put(&line, row->name);
    if (row->word[0] != '\0')
    {
        mmgr_line_ch(&line, ' ');
        mmgr_line_put(&line, row->word);
    }
    (void)mmgr_line_finish(&line);
    const int pad = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_PAD);
    const int width = EMBED_CALL(skeletonview_word_width, SkeletonviewCtx, .work = work, .text = name);
    const int x = EMBED_CALL(skeletonview_plot_x, SkeletonviewCtx, .shown = args->shown, .laid = args->laid,
                             .place = args->shown->graph_hover_at[0]);
    const int y = EMBED_CALL(skeletonview_plot_y, SkeletonviewCtx, .shown = args->shown, .laid = args->laid,
                             .place = args->shown->graph_hover_at[1]);
    // the name stands over the pointer at its right, and it stays inside the plot
    const int most = (plot.x + plot.width) - width;
    const int left = ((x + pad) < most) ? (x + pad) : most;
    const int above = (y - args->laid->row) - pad;
    const Rect rect = {(left > plot.x) ? left : plot.x, (above > plot.y) ? above : (y + pad), width, args->laid->row};
    EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work, .rect = rect, .color = work->palette->surface);
    EMBED_CALL(skeletonview_text, SkeletonviewCtx, .work = work, .rect = rect, .x = rect.x + pad, .text = name,
               .length = line.at, .color = work->palette->text);
}

void skeletonview_plot_marks_draw(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const WorkCfg *const work = args->work;
    if (shown->graph_moving)
    {
        const int side =
            EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_KEY);
        EMBED_CALL(skeletonview_plot_square_draw, SkeletonviewCtx, .work = work, .shown = shown, .laid = args->laid,
                   .color = work->palette->text_2, .to = shown->graph_origin, .pixels = side);
        EMBED_CALL(skeletonview_plot_square_draw, SkeletonviewCtx, .work = work, .shown = shown, .laid = args->laid,
                   .color = work->palette->well, .to = shown->graph_origin, .pixels = side - 2);
        return;
    }
    if ((shown->graph_hover >= shown->graph_rows) || shown->plot_boxing)
    {
        return;
    }
    const ReddoSkeletonGraphRow *const row = &shown->graph[shown->graph_hover];
    if ((row->kind == REDDO2D_DOPESHEET_TIMELINE) && (row->shown != 0u) && (row->points != 0u))
    {
        plot_name_draw(args, row);
    }
}
