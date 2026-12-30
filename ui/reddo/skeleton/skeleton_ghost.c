// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_ghost.c: the list of the ghosts, their images and their lines
#include "skeleton_ghost.h"

#include "../../../includes/reddo/reddo2d/mesh_source.h"
#include "base/arith/arith.h"
#include "graphics/compositor/compositor_internal.h"

#include "memoria_operor/memoria_operor.h"

// the least number that a field of a slider of frames takes, as a step of 0 has no end
#define GHOST_STEP_LEAST 0.1f

// The corners of the shape of a bone. Then come the most units from its origin to its sides, and from its middle line
// to a side. A short bone has each as a share of its length
#define GHOST_BONE_CORNERS REDDO_SKELETON_GHOST_BONE_LINES
#define GHOST_BONE_AHEAD 12.0f
#define GHOST_BONE_SIDE 5.0f
#define GHOST_BONE_AHEAD_SHARE 0.2f
#define GHOST_BONE_SIDE_SHARE 0.12f
// the reach of the mark of a bone with no length, in units
#define GHOST_BONE_MARK 1.5f

int reddo_skeleton_ghost_checked(const ReddoSkeletonGhostCfg *args)
{
    return ((args->settings->checks[args->section] >> args->check) & 1u) != 0u;
}

// 1 where the check `check` of the section `section` is on
static int ghost_checks(const ReddoSkeletonGhostSettings *settings, unsigned int section, unsigned int check)
{
    return EMBED_CALL(reddo_skeleton_ghost.checked, ReddoSkeletonGhostCfg, .settings = settings, .section = section,
                      .check = check);
}

// The ghost `distance` frames from the frame on show, put in the list as its `count` entry. The ghost has the color
// `color` and the ways of the section `section`. A frame past an end of the animation wraps where `loops` is 1. The
// answer is the count of the list after it
static unsigned int ghost_added(const ReddoSkeletonGhostCfg *args, unsigned int count, unsigned int section,
                                float distance, unsigned int color, int loops)
{
    // a count of frames is far inside a float
    const float frames = (float)args->frames;
    const float past = args->at + distance;
    const float frame =
        (loops && ((past < 0.0f) || (past >= frames))) ? (past - (arith_floor_f32(past / frames) * frames)) : past;
    if ((frame < 0.0f) || (frame > frames) || (count == args->room))
    {
        return count;
    }
    ReddoSkeletonGhost *const ghost = &args->ghosts_out[count];
    *ghost = (ReddoSkeletonGhost){.frame = frame,
                                  .distance = distance,
                                  .color = args->settings->colors[color],
                                  .images = args->settings->looks[2u * section],
                                  .outline = args->settings->looks[(2u * section) + 1u]};
    // a ghost with nothing to show stays out
    const unsigned int bones = (args->settings->options >> REDDO_SKELETON_GHOST_BONED) & 1u;
    return count + (((ghost->images | ghost->outline | bones) != 0u) ? 1u : 0u);
}

// The ghosts of Frames in the list from the entry `count` on. Anchor counts the steps from the frame 0
static unsigned int ghost_frames_listed(const ReddoSkeletonGhostCfg *args, unsigned int count)
{
    const float *const sliders = args->settings->sliders;
    const float step = sliders[2];
    const float at = args->at;
    const int anchored = ((args->settings->options >> REDDO_SKELETON_GHOST_ANCHOR) & 1u) != 0u;
    // how far the last step is before the frame on show, and the next step after it
    const float late = anchored ? (at - (arith_floor_f32(at / step) * step)) : 0.0f;
    const float before = (late > 0.0f) ? late : step;
    // the last frame of an animation stands before its end
    const float last = (float)args->frames - 1.0f;
    const int loops = args->loops;
    // each step comes from its number, and thus no error of a sum grows with the steps
    float far = before;
    for (unsigned int turn = 1u;
         ghost_checks(args->settings, REDDO_SKELETON_GHOST_FRAMES, REDDO_SKELETON_GHOST_BEFORE) && (far <= sliders[0]);
         turn += 1u)
    {
        count = (loops || (far <= at)) ? ghost_added(args, count, REDDO_SKELETON_GHOST_FRAMES, -far, 0u, loops) : count;
        // the steps on show are a few hundred at most, which a float holds whole
        far = before + ((float)turn * step);
    }
    far = step - late;
    for (unsigned int turn = 1u;
         ghost_checks(args->settings, REDDO_SKELETON_GHOST_FRAMES, REDDO_SKELETON_GHOST_AFTER) && (far <= sliders[1]);
         turn += 1u)
    {
        count = (loops || ((at + far) <= last)) ? ghost_added(args, count, REDDO_SKELETON_GHOST_FRAMES, far, 1u, loops)
                                                : count;
        far = (step - late) + ((float)turn * step);
    }
    return count;
}

// The ghosts of Keys in the list from the entry `count` on. The step counts the frames with a key from the first one
static unsigned int ghost_keys_listed(const ReddoSkeletonGhostCfg *args, unsigned int count)
{
    const float *const sliders = &args->settings->sliders[REDDO_SKELETON_GHOST_SECTION_SLIDERS];
    const int before = ghost_checks(args->settings, REDDO_SKELETON_GHOST_KEYS, REDDO_SKELETON_GHOST_BEFORE);
    const int after = ghost_checks(args->settings, REDDO_SKELETON_GHOST_KEYS, REDDO_SKELETON_GHOST_AFTER);
    const int listed = (before || after) && (args->frames != 0u);
    const int loops = args->loops;
    // The laps of the animation that the most frames of a slider can reach on one side. The number is small
    const int laps = (listed && loops) ? (1 + ((int)REDDO_SKELETON_GHOST_FRAMES_MOST / (int)args->frames)) : 0;
    // the step is a whole number from 1
    const unsigned int step = (unsigned int)sliders[2];
    unsigned int known = 0u;
    unsigned int last = REDDO2D_NONE;
    for (unsigned int at = 0u; listed && (at < args->key_count); at += 1u)
    {
        const ReddoSkeletonSheetKey *const key = &args->keys[at];
        const unsigned int place = (key->frame * REDDO2D_DOPESHEET_PARTS) + key->part;
        const unsigned int end = args->frames * REDDO2D_DOPESHEET_PARTS;
        // while the ghosts go past the ends, the end of the animation is its start
        const int counts = (place != last) && (place <= end) && !(loops && (place == end));
        const int shown = counts && ((known % step) == 0u);
        last = place;
        known += counts ? 1u : 0u;
        for (int lap = -laps; shown && (lap <= laps); lap += 1)
        {
            // the frames of a few laps are far inside a float
            const float distance = (reddo_skeleton_key_frames(key) + ((float)lap * (float)args->frames)) - args->at;
            const int early = before && (distance < 0.0f) && (-distance <= sliders[0]);
            const int late = after && (distance > 0.0f) && (distance <= sliders[1]);
            count = (early || late)
                        ? ghost_added(args, count, REDDO_SKELETON_GHOST_KEYS, distance, late ? 3u : 2u, loops)
                        : count;
        }
    }
    return count;
}

// the order of two ghosts of the list: the farther one from the frame on show first
static int ghost_order(const void *left, const void *right)
{
    const float one = arith_abs_f32(((const ReddoSkeletonGhost *)left)->distance);
    const float other = arith_abs_f32(((const ReddoSkeletonGhost *)right)->distance);
    return (int)(one < other) - (int)(one > other);
}

unsigned int reddo_skeleton_ghost_listed(const ReddoSkeletonGhostCfg *args)
{
    const unsigned int count = ghost_keys_listed(args, ghost_frames_listed(args, 0u));
    if (count > 1u)
    {
        (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = args->ghosts_out, .bytes = EMBED_SIZEOF(ReddoSkeletonGhost),
                         .scratch = args->spare, .count = count, .order = ghost_order);
    }
    // the ghost of the frame on show has the color of Before
    return ghost_checks(args->settings, REDDO_SKELETON_GHOST_FRAMES, REDDO_SKELETON_GHOST_CURRENT)
               ? ghost_added(args, count, REDDO_SKELETON_GHOST_FRAMES, 0.0f, 0u, 0)
               : count;
}

// The moves of the ghost `ghost` by the offsets, in whole pixels. The Y offset goes up, and the y of a frame goes down
static void ghost_moved(const ReddoSkeletonGhostSettings *settings, const ReddoSkeletonGhost *ghost, int *x, int *y)
{
    // an offset times the frames of a slider is a few thousand pixels, far inside an int
    *x = (int)arith_round_f32(ghost->distance * settings->sliders[REDDO_SKELETON_GHOST_OFFSETS]);
    *y = -(int)arith_round_f32(ghost->distance * settings->sliders[REDDO_SKELETON_GHOST_OFFSETS + 1u]);
}

embed_word reddo_skeleton_ghost_laid(const ReddoSkeletonGhostCfg *args)
{
    int box[4] = {0, 0, 0, 0};
    embed_word most = 0u;
    for (unsigned int at = 0u; at < args->count; at += 1u)
    {
        const ReddoSkeletonGhost *const ghost = &args->ghosts[at];
        int x = 0;
        int y = 0;
        ghost_moved(args->settings, ghost, &x, &y);
        // the sides of a frame and its offsets are a few thousand pixels, far inside an int
        const int left = x + ghost->sheet.offset_x;
        const int top = y + ((int)args->height - ghost->sheet.offset_y - (int)ghost->sheet.height);
        const int right = left + (int)ghost->sheet.width;
        const int foot = top + (int)ghost->sheet.height;
        const int pixels =
            (ghost->images != REDDO_SKELETON_GHOST_NONE) || (ghost->outline == REDDO_SKELETON_GHOST_SILHOUETTE);
        const embed_word size = (embed_word)ghost->sheet.width * ghost->sheet.height;
        if (pixels && (size != 0u))
        {
            const int first = most == 0u;
            box[0] = (first || (left < box[0])) ? left : box[0];
            box[1] = (first || (top < box[1])) ? top : box[1];
            box[2] = (first || (right > box[2])) ? right : box[2];
            box[3] = (first || (foot > box[3])) ? foot : box[3];
            most = (size > most) ? size : most;
        }
    }
    // the box goes from the least side to the most one, and thus its sides are not negative
    *args->layer_out = (ReddoSkeletonGhostLayer){
        .x = box[0], .y = box[1], .width = (unsigned int)(box[2] - box[0]), .height = (unsigned int)(box[3] - box[1])};
    return most;
}

// a pixel of the edge of a ghost: `light` where `own` has half its alpha at least and a pixel beside it does not
static Color ghost_edge(Color own, Color beside, Color light)
{
    // the top bit of an alpha is its half. A mask of whole bits takes the light or nothing
    const Color edge = (own & ~beside) >> 31u;
    return light & (0u - edge);
}

// the edge of the row `row` of `pixels` in the color `light` into `out`. `clear` is a row with no cover
static void ghost_edge_row(const ReddoSkeletonGhostPixels *pixels, unsigned int row, const Color *clear, Color light,
                           Color *out)
{
    const Color *const own = pixels->pixels + ((embed_word)row * pixels->pitch);
    const Color *const over = (row != 0u) ? (own - pixels->pitch) : clear;
    const Color *const under = ((row + 1u) < pixels->height) ? (own + pixels->pitch) : clear;
    const unsigned int last = pixels->width - 1u;
    // a pixel at a side of the ghost has no cover beside it
    out[0] = ghost_edge(own[0], 0u, light);
    out[last] = ghost_edge(own[last], 0u, light);
    for (unsigned int at = 1u; at < last; at += 1u)
    {
        out[at] = ghost_edge(own[at], own[at - 1u] & own[at + 1u] & over[at] & under[at], light);
    }
}

void reddo_skeleton_ghost_put(const ReddoSkeletonGhostCfg *args)
{
    const ReddoSkeletonGhost *const ghost = args->ghost;
    const ReddoSkeletonGhostPixels *const pixels = args->pixels;
    const ReddoSkeletonGhostLayer *const layer = args->layer;
    Color *const rows = args->rows;
    int x = 0;
    int y = 0;
    ghost_moved(args->settings, ghost, &x, &y);
    const unsigned int alpha = ghost->color & 0xffu;
    Color light = alpha << 24u;
    for (unsigned int channel = 0u; channel < 3u; channel += 1u)
    {
        // the product of two bytes stays under 2^16
        const unsigned int own = (ghost->color >> (8u * (channel + 1u))) & 0xffu;
        light |= (((own * alpha) + 127u) / 255u) << (8u * channel);
    }
    const Color dark = (ghost->images == REDDO_SKELETON_GHOST_SOLID) ? (ghost->color >> 8u) : COMPOSITOR_DARK_NONE;
    // the box of the layer has room for each ghost, which thus starts inside it
    const embed_word left = (embed_word)(x + pixels->x - layer->x);
    const embed_word top = (embed_word)(y + pixels->y - layer->y);
    for (unsigned int row = 0u; (pixels->width != 0u) && (row < pixels->height); row += 1u)
    {
        Color *const target = layer->pixels + ((top + row) * layer->width) + left;
        if (ghost->images != REDDO_SKELETON_GHOST_NONE)
        {
            EMBED_CALL(compositor_blend.row, CompositorBlendCfg, .target = target,
                       .source = pixels->pixels + ((embed_word)row * pixels->pitch), .count = pixels->width,
                       .light = light, .dark = dark, .mode = COMPOSITOR_NORMAL);
        }
        if (ghost->outline == REDDO_SKELETON_GHOST_SILHOUETTE)
        {
            ghost_edge_row(pixels, row, rows + args->room, light, rows);
            EMBED_CALL(compositor_blend.over, CompositorOverCfg, .target = target, .source = rows,
                       .count = pixels->width);
        }
    }
}

// the color `color` 0xRRGGBBAA as a color of the raster, alpha first
static Color ghost_raster_color(unsigned int color)
{
    return (Color)((color >> 8u) | (color << 24u));
}

// The line `ends` put with the lines of the ghosts, after the first `count` lines. The answer is the new count
static unsigned int ghost_line_put(const ReddoSkeletonGhostCfg *args, unsigned int count, const float *ends,
                                   Color color)
{
    if (count >= args->room)
    {
        return count;
    }
    args->lines_out[count] = (ReddoSkeletonGhostLine){.ends = {ends[0], ends[1], ends[2], ends[3]}, .color = color};
    return count + 1u;
}

// 1 where the outline `outline` is that of an image: a region or a mesh
static int ghost_imaged(const Reddo2dBakeOutline *outline)
{
    return (outline->attachment < REDDO2D_ATTACHMENTS) &&
           ((outline->type == REDDO2D_ATTACHMENT_REGION) || (outline->type == REDDO2D_ATTACHMENT_MESH));
}

unsigned int reddo_skeleton_ghost_rayed(const ReddoSkeletonGhostCfg *args)
{
    const ReddoSkeletonGhostShape *const shape = &args->shape;
    const Color color = ghost_raster_color(args->ghost->color);
    int move_x = 0;
    int move_y = 0;
    ghost_moved(args->settings, args->ghost, &move_x, &move_y);
    // a move is a few thousand pixels, far inside a float
    const float x = (float)move_x;
    const float y = (float)move_y;
    unsigned int count = args->count;
    for (unsigned int at = 0u; at < shape->count; at += 1u)
    {
        const Reddo2dBakeOutline *const outline = &shape->outlines[at];
        const int imaged = ghost_imaged(outline);
        const unsigned int hull = imaged ? args->hulls[outline->attachment] : 0u;
        const unsigned int edge = ((hull != 0u) && (hull < outline->count)) ? hull : outline->count;
        const float *const own = &shape->places[2u * outline->first];
        for (unsigned int from = 0u; imaged && (from < edge); from += 1u)
        {
            const unsigned int next = ((from + 1u) < edge) ? (from + 1u) : 0u;
            const float ends[4] = {own[2u * from] + x, own[(2u * from) + 1u] + y, own[2u * next] + x,
                                   own[(2u * next) + 1u] + y};
            count = ghost_line_put(args, count, ends, color);
        }
    }
    return count;
}

unsigned int reddo_skeleton_ghost_boned(const ReddoSkeletonGhostCfg *args)
{
    const ReddoSkeletonGhostShape *const shape = &args->shape;
    const Color color = ghost_raster_color(args->ghost->color);
    int move_x = 0;
    int move_y = 0;
    ghost_moved(args->settings, args->ghost, &move_x, &move_y);
    unsigned int count = args->count;
    for (unsigned int at = 0u; at < shape->bone_count; at += 1u)
    {
        const Reddo2dBakeBone *const bone = &shape->bones[at];
        const float across = bone->x1 - bone->x0;
        const float down = bone->y1 - bone->y0;
        const float length = arith_hypot_f32(across, down);
        if (length <= 0.0f)
        {
            // a bone with no length has its mark, as in the viewport
            const float level[4] = {bone->x0 + (float)move_x - GHOST_BONE_MARK, bone->y0 + (float)move_y,
                                    bone->x0 + (float)move_x + GHOST_BONE_MARK, bone->y0 + (float)move_y};
            const float upright[4] = {bone->x0 + (float)move_x, bone->y0 + (float)move_y - GHOST_BONE_MARK,
                                      bone->x0 + (float)move_x, bone->y0 + (float)move_y + GHOST_BONE_MARK};
            count = ghost_line_put(args, count, level, color);
            count = ghost_line_put(args, count, upright, color);
            continue;
        }
        // the shape of a bone of the viewport: its sides stand a short way along it (skeletonview_bone_shape.c)
        const float ahead = arith_clamp_f32(GHOST_BONE_AHEAD / length, 0.0f, GHOST_BONE_AHEAD_SHARE);
        const float side = arith_clamp_f32(GHOST_BONE_SIDE / length, 0.0f, GHOST_BONE_SIDE_SHARE);
        // a move is a few thousand pixels, far inside a float
        const float x = bone->x0 + (float)move_x;
        const float y = bone->y0 + (float)move_y;
        const float corners[GHOST_BONE_CORNERS + 1u][2] = {
            {x, y},
            {x + (ahead * across) - (side * down), y + (ahead * down) + (side * across)},
            {x + across, y + down},
            {x + (ahead * across) + (side * down), y + (ahead * down) - (side * across)},
            {x, y}};
        for (unsigned int from = 0u; from < GHOST_BONE_CORNERS; from += 1u)
        {
            const float ends[4] = {corners[from][0], corners[from][1], corners[from + 1u][0], corners[from + 1u][1]};
            count = ghost_line_put(args, count, ends, color);
        }
    }
    return count;
}

float reddo_skeleton_ghost_side(const ReddoSkeletonGhostCfg *args)
{
    const float *const sliders =
        &args->settings->sliders[REDDO_SKELETON_GHOST_MOTION * REDDO_SKELETON_GHOST_SECTION_SLIDERS];
    // a count of frames is far inside a float
    const float frames = (float)args->frames;
    const float past = (args->check == REDDO_SKELETON_GHOST_BEFORE) ? (args->at - sliders[0]) : (args->at + sliders[1]);
    const float wrapped = past - (arith_floor_f32(past / frames) * frames);
    // with no Loop, the motion stops at the ends of the animation
    return args->loops ? wrapped : arith_clamp_f32(past, 0.0f, frames - 1.0f);
}

unsigned int reddo_skeleton_ghost_vectors(const ReddoSkeletonGhostCfg *args)
{
    const ReddoSkeletonGhostShape *const shape = &args->shape;
    const ReddoSkeletonGhostShape *const other = &args->other;
    const float least =
        args->settings->sliders[(REDDO_SKELETON_GHOST_MOTION * REDDO_SKELETON_GHOST_SECTION_SLIDERS) + 2u];
    const Color color = ghost_raster_color(args->settings->colors[(2u * REDDO_SKELETON_GHOST_MOTION) + args->check]);
    const unsigned int outlines = (shape->count == other->count) ? shape->count : 0u;
    unsigned int count = args->count;
    for (unsigned int at = 0u; at < outlines; at += 1u)
    {
        const Reddo2dBakeOutline *const one = &shape->outlines[at];
        const Reddo2dBakeOutline *const two = &other->outlines[at];
        const int same = ghost_imaged(one) && (one->attachment == two->attachment) && (one->count == two->count);
        for (unsigned int vertex = 0u; same && (vertex < one->count); vertex += 1u)
        {
            const float *const from = &shape->places[2u * (one->first + vertex)];
            const float *const to = &other->places[2u * (two->first + vertex)];
            const float ends[4] = {from[0], from[1], to[0], to[1]};
            const float x = to[0] - from[0];
            const float y = to[1] - from[1];
            const float far = (x * x) + (y * y);
            if ((far > 0.0f) && (far >= (least * least)))
            {
                count = ghost_line_put(args, count, ends, color);
            }
        }
    }
    return count;
}

void reddo_skeleton_ghost_hulls(const ReddoSkeletonGhostCfg *args)
{
    for (unsigned int at = 0u; at < args->skeleton->count.attachments; at += 1u)
    {
        args->hulls_out[at] = EMBED_CALL(reddo2d_mesh_source.hull, Reddo2dMeshSourceCfg,
                                         .skeleton_read = args->skeleton, .attachment = at);
    }
}

float reddo_skeleton_ghost_slid(const ReddoSkeletonGhostCfg *args)
{
    const float share = arith_clamp_f32(args->number, 0.0f, 1.0f);
    const int offsets = args->slider >= REDDO_SKELETON_GHOST_OFFSETS;
    // the threshold can be 0, and a drag puts each count of frames at 1 at least
    const int threshold = args->slider == (REDDO_SKELETON_GHOST_OFFSETS - 1u);
    const float least = threshold ? 0.0f : 1.0f;
    return arith_round_f32(offsets ? (((2.0f * share) - 1.0f) * REDDO_SKELETON_GHOST_OFFSET_MOST)
                                   : arith_max_f32(share * REDDO_SKELETON_GHOST_FRAMES_MOST, least));
}

float reddo_skeleton_ghost_ended(const ReddoSkeletonGhostCfg *args)
{
    const int offsets = args->slider >= REDDO_SKELETON_GHOST_OFFSETS;
    // the threshold can be 0
    const int threshold = args->slider == (REDDO_SKELETON_GHOST_OFFSETS - 1u);
    const float above = threshold ? 0.0f : GHOST_STEP_LEAST;
    // the step of Keys counts keys, and thus it is 1 at least
    const int keyed = args->slider == (REDDO_SKELETON_GHOST_SECTION_SLIDERS + 2u);
    const float least = offsets ? -REDDO_SKELETON_GHOST_OFFSET_MOST : (keyed ? 1.0f : above);
    const float most = offsets ? REDDO_SKELETON_GHOST_OFFSET_MOST : REDDO_SKELETON_GHOST_FRAMES_MOST;
    return arith_clamp_f32(args->number, least, most);
}
