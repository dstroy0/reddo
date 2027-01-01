// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_grid.c: the grid of a transform constraint in the Inspector, as Spine 4.3 lays it out. A line has a
// property with its least and its most on the target, and then on the bones. The wires go between the two halves, from
// a node of the target to a node of the bones. A drag from a node to one of the other half puts a wire there. The same
// drag takes away a wire that is there. A click on a node puts a wire straight across.
//
// The wire under the pointer shows its scale in percent, and a press on the wire opens the field of the scale
#include "../skeleton/skeleton_key_type.h"
#include "skeletonview_internal.h"

#include "text/messages/messages.h"

// the numbers of a line stand at the parts of its row round the two nodes
#define GRID_NODE_FROM 2u
#define GRID_NODE_TO 3u
// the part of the wires between the two nodes of a row
#define GRID_WIRED 6u
// the parts of a wire, each a straight line
#define GRID_WIRE_PARTS 12u
// the width of the place of the wires, in halves of the height of a line
#define GRID_WIRES 5

// The drag of a wire: 1 while a press holds one, and 1 where the pointer left the node of its start. Then come that
// node and the place of the pointer
typedef struct
{
    int held;
    int left;
    unsigned int side;
    unsigned int property;
    int x;
    int y;
} GridWire;
static GridWire s_wire;
// the place of the wire under the pointer among the fields of the scales, and REDDO2D_NONE for none
static unsigned int s_pointed = REDDO2D_NONE;

// the number of the grid at the part `part` of a row, REDDO_SKELETON_GRID_NUMBERS for a part that has none
static unsigned int grid_number(unsigned int part)
{
    if (part < GRID_NODE_FROM)
    {
        return part;
    }
    return ((part > GRID_NODE_TO) && (part <= (GRID_NODE_TO + 2u))) ? (part - 2u) : REDDO_SKELETON_GRID_NUMBERS;
}

// the row of the property `property` of the grid, the count of the rows for none
static unsigned int grid_row(const ReddoSkeletonConstraintShown *shown, unsigned int property)
{
    unsigned int found = shown->rows;
    for (unsigned int at = 0u; at < shown->rows; at += 1u)
    {
        found =
            ((shown->row[at].type == REDDO_SKELETON_CONSTRAINT_MAP) && (shown->row[at].lit == property)) ? at : found;
    }
    return found;
}

// The ends of the wire from the property `from` to the property `to` into `ends_out`, x and y of each. 1, or 0 where
// the grid has no such wire on show
static int grid_wire_ends(const SkeletonviewCtx *args, unsigned int from, unsigned int to, int *ends_out)
{
    const ReddoSkeletonConstraintShown *const shown = &args->shown->constraint;
    const unsigned int first = grid_row(shown, from);
    const unsigned int last = grid_row(shown, to);
    if ((shown->grid == EMBED_NULL) || (((shown->grid->wires[from] >> to) & 1u) == 0u) || (first >= shown->rows) ||
        (last >= shown->rows))
    {
        return 0;
    }
    const Rect start = args->laid->constraint[(first * REDDO_SKELETONVIEW_CONSTRAINT_PARTS) + GRID_NODE_FROM];
    const Rect end = args->laid->constraint[(last * REDDO_SKELETONVIEW_CONSTRAINT_PARTS) + GRID_NODE_TO];
    ends_out[0] = start.x + start.width;
    ends_out[1] = start.y + (start.height / 2);
    ends_out[2] = end.x;
    ends_out[3] = end.y + (end.height / 2);
    return (start.width > 0) && (end.width > 0);
}

// The place at the part `part` of GRID_WIRE_PARTS of the wire with the ends `ends`, into the 2 numbers at `place_out`.
// A wire is level at both ends
static void grid_wire_placed(const int *ends, unsigned int part, float *place_out)
{
    const float share = (float)part / (float)GRID_WIRE_PARTS;
    const float eased = share * share * (3.0f - (2.0f * share));
    // each place is inside the window, which a float holds
    place_out[0] = (float)ends[0] + arith_round_f32(share * (float)(ends[2] - ends[0]));
    place_out[1] = (float)ends[1] + arith_round_f32(eased * (float)(ends[3] - ends[1]));
}

// the wire within a few pixels of the pointer of `work`, as its place among the scales. REDDO2D_NONE for none
static unsigned int grid_wire_found(const SkeletonviewCtx *args)
{
    const int side =
        EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = args->work, .pixels = REDDO_SKELETONVIEW_KEY);
    // a reach of a few pixels is far inside a float
    const float reach = (float)((side / 2) + 1);
    float least = reach * reach;
    unsigned int found = REDDO2D_NONE;
    for (unsigned int at = 0u; at < (REDDO2D_PROPERTIES * REDDO2D_PROPERTIES); at += 1u)
    {
        int ends[4];
        if (!grid_wire_ends(args, at / REDDO2D_PROPERTIES, at % REDDO2D_PROPERTIES, ends))
        {
            continue;
        }
        float places[2][2];
        grid_wire_placed(ends, 0u, places[0]);
        for (unsigned int part = 1u; part <= GRID_WIRE_PARTS; part += 1u)
        {
            grid_wire_placed(ends, part, places[part % 2u]);
            const float away = skeletonview_line_far(args->work, places[(part + 1u) % 2u], places[part % 2u]);
            found = (away <= least) ? at : found;
            least = arith_min_f32(away, least);
        }
    }
    return found;
}

void skeletonview_grid_pointed(const SkeletonviewCtx *args, int on)
{
    s_pointed = on ? grid_wire_found(args) : REDDO2D_NONE;
}

unsigned int skeletonview_grid_wire_pointed(void)
{
    return s_pointed;
}

void skeletonview_grid_laid(const SkeletonviewCtx *args)
{
    Rect *const parts = &args->laid_out->constraint[args->at * REDDO_SKELETONVIEW_CONSTRAINT_PARTS];
    const int gap =
        EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = args->work, .pixels = REDDO_SKELETONVIEW_GAP);
    const Rect line = args->rect;
    const int wires = (GRID_WIRES * line.height) / 2;
    const int side = line.height / 2;
    // the four numbers share what the wires leave
    const int cell = ((line.x + line.width) - args->start - wires - (2 * gap)) / 4;
    if (cell <= 0)
    {
        return;
    }
    const int middle = args->start + (2 * cell) + gap;
    const int rise = line.y + ((line.height - side) / 2);
    parts[0] = (Rect){args->start, line.y, cell - gap, line.height};
    parts[1] = (Rect){args->start + cell, line.y, cell - gap, line.height};
    parts[GRID_NODE_FROM] = (Rect){middle, rise, side, side};
    parts[GRID_NODE_TO] = (Rect){middle + wires - side, rise, side, side};
    parts[GRID_WIRED] = (Rect){middle + side, line.y, wires - (2 * side), line.height};
    parts[GRID_NODE_TO + 1u] = (Rect){middle + wires + gap, line.y, cell - gap, line.height};
    parts[GRID_NODE_TO + 2u] = (Rect){middle + wires + gap + cell, line.y, cell - gap, line.height};
}

unsigned int skeletonview_grid_press(const SkeletonviewCtx *args, unsigned int part)
{
    const ReddoSkeletonConstraintRow *const row = &args->shown->constraint.row[args->at];
    const unsigned int number = grid_number(part);
    if (row->locked)
    {
        return WORK_TAKEN;
    }
    if (part == GRID_WIRED)
    {
        const unsigned int wire = grid_wire_found(args);
        if (wire != REDDO2D_NONE)
        {
            EMBED_CALL(reddo_skeleton_field.opened, ReddoSkeletonEditorCfg,
                       .at = REDDO_SKELETON_FIELD_GRID + REDDO_SKELETON_GRID_SCALES + wire);
        }
        return WORK_TAKEN;
    }
    if (number < REDDO_SKELETON_GRID_NUMBERS)
    {
        const unsigned int field = (row->lit * REDDO_SKELETON_GRID_NUMBERS) + number;
        EMBED_CALL(reddo_skeleton_field.opened, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_FIELD_GRID + field);
        return WORK_TAKEN;
    }
    if ((part == GRID_NODE_FROM) || (part == GRID_NODE_TO))
    {
        s_wire = (GridWire){
            .held = 1, .left = 0, .side = part, .property = row->lit, .x = args->work->x, .y = args->work->y};
    }
    return WORK_TAKEN;
}

unsigned int skeletonview_grid_moved(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonConstraintShown *const shown = &args->shown->constraint;
    if (!s_wire.held)
    {
        return WORK_PASSED;
    }
    s_wire.x = work->x;
    s_wire.y = work->y;
    const unsigned int start = grid_row(shown, s_wire.property);
    s_wire.left =
        s_wire.left || (start >= shown->rows) ||
        !EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg,
                    .rect = args->laid->constraint[(start * REDDO_SKELETONVIEW_CONSTRAINT_PARTS) + s_wire.side],
                    .x = work->x, .y = work->y);
    const unsigned int other = (s_wire.side == GRID_NODE_FROM) ? GRID_NODE_TO : GRID_NODE_FROM;
    for (unsigned int at = 0u; at < shown->rows; at += 1u)
    {
        const Rect node = args->laid->constraint[(at * REDDO_SKELETONVIEW_CONSTRAINT_PARTS) + other];
        if ((shown->row[at].type == REDDO_SKELETON_CONSTRAINT_MAP) &&
            EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = node, .x = work->x, .y = work->y))
        {
            // the wire ends at the first node of the other half
            s_wire.held = 0;
            const int out = s_wire.side == GRID_NODE_FROM;
            return EMBED_CALL(reddo_skeleton_constraint.mapped, ReddoSkeletonEditorCfg,
                              .at = out ? s_wire.property : shown->row[at].lit,
                              .to = out ? shown->row[at].lit : s_wire.property)
                       ? WORK_EDITED
                       : WORK_TAKEN;
        }
    }
    return WORK_TAKEN;
}

void skeletonview_grid_released(const SkeletonviewCtx *args)
{
    const ReddoSkeletonTransformGrid *const grid = args->shown->constraint.grid;
    const unsigned int property = s_wire.property;
    const int clicks = s_wire.held && !s_wire.left && (grid != EMBED_NULL) && (property < REDDO2D_PROPERTIES);
    s_wire.held = 0;
    // a click on a node takes no wire away
    if (clicks && (((grid->wires[property] >> property) & 1u) == 0u))
    {
        (void)EMBED_CALL(reddo_skeleton_constraint.mapped, ReddoSkeletonEditorCfg, .at = property, .to = property);
    }
}

// the color of the property `property`, that of its keys
static Color grid_color(const Palette *palette, unsigned int property)
{
    static const unsigned int s_types[REDDO2D_PROPERTIES] = {REDDO_SKELETON_KEY_ROTATE,    REDDO_SKELETON_KEY_TRANSLATE,
                                                             REDDO_SKELETON_KEY_TRANSLATE, REDDO_SKELETON_KEY_SCALE,
                                                             REDDO_SKELETON_KEY_SCALE,     REDDO_SKELETON_KEY_SHEAR};
    return skeletonview_key_color(palette, s_types[property % REDDO2D_PROPERTIES]);
}

// the wire with the ends `ends` in the color `color`
static void grid_wire_draw(const SkeletonviewCtx *args, const int *ends, Color color)
{
    int x = ends[0];
    int y = ends[1];
    for (unsigned int part = 1u; part <= GRID_WIRE_PARTS; part += 1u)
    {
        float place[2];
        grid_wire_placed(ends, part, place);
        // each place is a whole number inside the window, far inside an int
        const int next_x = (int)place[0];
        const int next_y = (int)place[1];
        EMBED_CALL(raster_color_x_0.line, RasterColorX0Cfg, .raster = args->work->raster, .x0 = x, .y0 = y,
                   .x1 = next_x, .y1 = next_y, .color = color, .clip = args->laid->inspector);
        x = next_x;
        y = next_y;
    }
}

void skeletonview_grid_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const ReddoSkeletonConstraintRow *const row = &shown->constraint.row[args->at];
    const Rect *const parts = &args->laid->constraint[args->at * REDDO_SKELETONVIEW_CONSTRAINT_PARTS];
    static const char *const s_ends[2] = {"skeleton.grid.min", "skeleton.grid.max"};
    for (unsigned int part = 0u; part <= (GRID_NODE_TO + 2u); part += 1u)
    {
        const unsigned int number = grid_number(part);
        if (number == REDDO_SKELETON_GRID_NUMBERS)
        {
            EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work, .rect = parts[part],
                       .color = grid_color(work->palette, row->lit));
            continue;
        }
        const unsigned int field = (row->lit * REDDO_SKELETON_GRID_NUMBERS) + number;
        const char *const held = shown->constraint.grid_texts[field];
        if ((held[0] == '\0') || row->locked)
        {
            // a number with no wire shows its word, and takes no press
            EMBED_CALL(skeletonview_word_locked_draw, SkeletonviewCtx, .work = work, .rect = parts[part],
                       .text = (held[0] == '\0') ? command_line_message(s_ends[number % 2u]) : held);
            continue;
        }
        const int open = shown->field_open && (shown->field == (REDDO_SKELETON_FIELD_GRID + field));
        const char *const text = open ? shown->field_text : held;
        const unsigned long long length =
            open ? (unsigned long long)shown->field_length
                 : EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO_SKELETON_FIELD_LONG);
        // an open field is 1 or 0
        EMBED_CALL(skeletonview_box_draw, SkeletonviewCtx, .work = work, .shown = shown, .rect = parts[part],
                   .text = text, .length = length, .lit = (unsigned long long)open);
    }
}

// The scale of the wire `wire` in the middle of it. Its field shows there while it is open
static void grid_scale_draw(const SkeletonviewCtx *args, unsigned int wire)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    int ends[4];
    if (!grid_wire_ends(args, wire / REDDO2D_PROPERTIES, wire % REDDO2D_PROPERTIES, ends))
    {
        return;
    }
    const unsigned int field = REDDO_SKELETON_GRID_SCALES + wire;
    const int open = shown->field_open && (shown->field == (REDDO_SKELETON_FIELD_GRID + field));
    char text[REDDO_SKELETON_FIELD_BYTES + 2u];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, shown->constraint.grid_texts[field]);
    mmgr_line_ch(&line, '%');
    (void)mmgr_line_finish(&line);
    const int bar = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_BAR);
    const int gap = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_GAP);
    const int own = EMBED_CALL(skeletonview_word_width, SkeletonviewCtx, .work = work, .text = text);
    // an open field has room for its digits
    const int width = (open && (own < (2 * bar))) ? (2 * bar) : own;
    const int height = bar - (2 * gap);
    const Rect rect = {((ends[0] + ends[2]) - width) / 2, ((ends[1] + ends[3]) - height) / 2, width, height};
    if (open)
    {
        EMBED_CALL(skeletonview_box_draw, SkeletonviewCtx, .work = work, .shown = shown, .rect = rect,
                   .text = shown->field_text, .length = (unsigned long long)shown->field_length, .lit = 1ULL);
        return;
    }
    EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work, .rect = rect, .color = work->palette->surface);
    EMBED_CALL(skeletonview_word_draw, SkeletonviewCtx, .work = work, .rect = rect, .text = text, .lit = 0ULL);
}

void skeletonview_grid_wires_draw(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const editor = args->shown;
    const ReddoSkeletonConstraintShown *const shown = &editor->constraint;
    for (unsigned int at = 0u; at < (REDDO2D_PROPERTIES * REDDO2D_PROPERTIES); at += 1u)
    {
        int ends[4];
        if (grid_wire_ends(args, at / REDDO2D_PROPERTIES, at % REDDO2D_PROPERTIES, ends))
        {
            // a wire has the color of the property that it gives
            grid_wire_draw(args, ends, grid_color(args->work->palette, at % REDDO2D_PROPERTIES));
        }
    }
    const unsigned int held = grid_row(shown, s_wire.property);
    if (s_wire.held && (held < shown->rows))
    {
        const Rect node = args->laid->constraint[(held * REDDO_SKELETONVIEW_CONSTRAINT_PARTS) + s_wire.side];
        const int out = s_wire.side == GRID_NODE_FROM;
        const int ends[4] = {out ? (node.x + node.width) : node.x, node.y + (node.height / 2), s_wire.x, s_wire.y};
        grid_wire_draw(args, ends, args->work->palette->text);
    }
    // the scale shows in setup mode alone, as in Spine
    const unsigned int first = REDDO_SKELETON_FIELD_GRID + REDDO_SKELETON_GRID_SCALES;
    const int opens = editor->field_open && (editor->field >= first) &&
                      (editor->field < (REDDO_SKELETON_FIELD_GRID + REDDO_SKELETON_GRID_FIELDS));
    const unsigned int wire = opens ? (editor->field - first) : s_pointed;
    if ((wire != REDDO2D_NONE) && !s_wire.held && (editor->mode == REDDO_SKELETON_EDITOR_SETUP))
    {
        grid_scale_draw(args, wire);
    }
}
