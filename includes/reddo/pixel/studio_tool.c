// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_tool.c: the strokes of the tools. A stroke collects its pixels in a cover and shows them on a canvas of its
// own. The history takes one state for the whole stroke, at its end
#include "studio.h"

#include "base/arith/arith.h"

#define LEFT 0u
#define RIGHT 2u

// the parts of a slice that a drag moves
#define SLICE_NEW 0u
#define SLICE_WHOLE 1u
#define SLICE_LEFT 4u
#define SLICE_RIGHT 8u
#define SLICE_TOP 16u
#define SLICE_BOTTOM 32u

void studio_tool_begun(Studio *studio)
{
    for (unsigned int at = 0u; at < STUDIO_TOOLS; at += 1u)
    {
        studio->option[at] = (StudioOptions){.brush = {.type = PIXEL_BRUSH_CIRCLE, .size = 1u},
                                             .opacity = 255u,
                                             .contiguous = 1u,
                                             .spray_width = 16u,
                                             .spray_speed = 8u,
                                             .dynamic_least = 1u,
                                             .sample_all = 1u};
    }
    studio->option[STUDIO_ERASER].brush.size = 4u;
    studio->option[STUDIO_ERASER].brush.type = PIXEL_BRUSH_SQUARE;
    studio->option[STUDIO_BLUR].brush.size = 8u;
    studio->option[STUDIO_JUMBLE].brush.size = 8u;
    studio->stroke.point = (int *)pixel_cell(2ULL * STUDIO_POINTS * EMBED_SIZEOF(int));
}

static int tool_selects(unsigned int tool)
{
    return tool <= STUDIO_WAND;
}

static PixelRepeat repeat_of(const Studio *studio, const PixelSprite *sprite)
{
    const StudioDoc *const doc = studio_doc(studio);
    return (PixelRepeat){.symmetry = doc->symmetry,
                         .axis_x = doc->axis_x,
                         .axis_y = doc->axis_y,
                         .tiled = doc->tiled,
                         .clear = pixel_clear_word(sprite)};
}

static int floored(int value, int side)
{
    return (value >= 0) ? (value / side) : -((side - 1 - value) / side);
}

// the cell of the grid that holds x, y
static Rect grid_cell(const PixelSprite *sprite, int x, int y)
{
    const Rect grid = sprite->grid;
    const int width = (grid.width > 0) ? grid.width : 16;
    const int height = (grid.height > 0) ? grid.height : 16;
    return (Rect){(floored(x - grid.x, width) * width) + grid.x, (floored(y - grid.y, height) * height) + grid.y, width,
                  height};
}

// ---- the end of a stroke ----

static void stroke_free(Studio *studio)
{
    StudioStroke *const stroke = &studio->stroke;
    pixel_image_free(stroke->base);
    pixel_image_free(stroke->live);
    pixel_image_free(stroke->map);
    pixel_image_free(stroke->map_live);
    // the cover goes back to the bench clean for the next stroke
    pixel_cover_cleared(&stroke->cover);
    if (stroke->cover.count != EMBED_NULL)
    {
        studio->bench.cover = stroke->cover;
    }
    int *const point = stroke->point;
    // the last point stays, for the line that Shift draws from it
    const int last_x = stroke->last_x;
    const int last_y = stroke->last_y;
    *stroke = (StudioStroke){.point = point, .last_x = last_x, .last_y = last_y};
}

void studio_stroke_dropped(Studio *studio)
{
    if (studio->stroke.active == 0u)
    {
        return;
    }
    const unsigned int edited = studio->stroke.edited;
    stroke_free(studio);
    if (edited != 0u)
    {
        studio_dropped(studio, studio_doc(studio)->count - 1u);
    }
}

static void stroke_kept(Studio *studio)
{
    StudioStroke *const stroke = &studio->stroke;
    const StudioDoc *const doc = studio_doc(studio);
    if (stroke->active == 0u)
    {
        return;
    }
    const int covers = (stroke->cover.count != EMBED_NULL) && (stroke->cover.box.width != 0);
    if (tool_selects(stroke->tool))
    {
        const PixelSprite *const before = studio_sprite(studio);
        // a click with no drag takes the selection away
        const int click = (stroke->tool <= STUDIO_LASSO) && (stroke->count <= 2u) &&
                          (stroke->point[0] == stroke->point[2]) && (stroke->point[1] == stroke->point[3]);
        if (click && (stroke->how == PIXEL_SELECT_REPLACE) && (before->mask == EMBED_NULL))
        {
            stroke_free(studio);
            return;
        }
        PixelSprite *const sprite = studio_edit(
            studio, (click && (stroke->how == PIXEL_SELECT_REPLACE)) ? STUDIO_EDIT_DESELECT : STUDIO_EDIT_SELECT);
        if ((sprite != EMBED_NULL) && click && (stroke->how == PIXEL_SELECT_REPLACE))
        {
            pixel_select_put(sprite, EMBED_NULL);
        }
        else if ((sprite != EMBED_NULL) && covers)
        {
            pixel_select_cover(sprite, &stroke->cover, stroke->how);
        }
    }
    else if ((stroke->edited == 0u) && covers && (stroke->live != EMBED_NULL))
    {
        PixelSprite *const sprite = studio_edit(studio, STUDIO_EDIT_TOOL + stroke->tool);
        if ((sprite != EMBED_NULL) && (stroke->tiles != 0u))
        {
            (void)pixel_tilemap_put(sprite, doc->layer, doc->frame, stroke->map_live);
        }
        else if (sprite != EMBED_NULL)
        {
            (void)studio_canvas_put(studio, sprite, doc->layer, doc->frame, stroke->live);
            stroke->live = EMBED_NULL;
        }
    }
    stroke_free(studio);
}

// ---- the look of a stroke ----

static void rows_copied(PixelImage *to, const PixelImage *from, Rect box)
{
    for (int y = box.y; y < (box.y + box.height); y += 1)
    {
        const embed_word at = ((embed_word)y * to->width) + (embed_word)box.x;
        pixel_copy(&to->pixels[at], &from->pixels[at], (embed_word)box.width * EMBED_SIZEOF(embed_u32));
    }
}

static PixelInk ink_of(Studio *studio, const PixelSprite *sprite)
{
    const StudioStroke *const stroke = &studio->stroke;
    const StudioOptions *const option = &studio->option[stroke->tool];
    const StudioDoc *const doc = studio_doc(studio);
    const int right = stroke->button == RIGHT;
    const unsigned int layer = doc->layer;
    PixelInk ink = {.ink = option->ink,
                    .word = studio_word(sprite, layer, right ? studio->back : studio->fore),
                    .back = studio_empty_word(studio, sprite, layer),
                    .background = ((sprite->layer[layer].flags & PIXEL_BACKGROUND) != 0u) ? 1u : 0u,
                    .opacity = option->opacity,
                    .step = right ? -1 : 1,
                    .gradient = option->gradient,
                    .dither = option->dither,
                    .seed = &studio->seed};
    switch (stroke->tool)
    {
    case STUDIO_ERASER:
        ink.ink = PIXEL_INK_ERASE;
        break;
    case STUDIO_BLUR:
        ink.ink = PIXEL_INK_BLUR;
        break;
    case STUDIO_JUMBLE:
        ink.ink = PIXEL_INK_JUMBLE;
        break;
    case STUDIO_GRADIENT:
        ink.ink = PIXEL_INK_GRADIENT;
        ink.back = studio_word(sprite, layer, right ? studio->fore : studio->back);
        for (unsigned int at = 0u; at < 4u; at += 1u)
        {
            ink.ends[at] = stroke->point[at];
        }
        break;
    default:
        break;
    }
    // a color with no alpha erases with the simple ink, as an eraser does
    if ((ink.ink == PIXEL_INK_SIMPLE) && (ALPHA_OF(right ? studio->back : studio->fore) == 0u))
    {
        ink.ink = PIXEL_INK_ERASE;
    }
    if (ink.ink == PIXEL_INK_SHADE)
    {
        const int ranged = (studio->color_from != PIXEL_NONE) && (studio->color_to < sprite->colors);
        const unsigned int from = ranged ? studio->color_from : 0u;
        ink.ramp = &sprite->palette[from];
        ink.ramp_count = ranged ? (studio->color_to - from + 1u) : sprite->colors;
    }
    return ink;
}

// the pixels of the foreground under the cover made those of the background, as the right button of the eraser does
static void stroke_replaced(Studio *studio, const PixelSprite *sprite)
{
    StudioStroke *const stroke = &studio->stroke;
    const unsigned int layer = studio_doc(studio)->layer;
    const embed_u32 from = studio_word(sprite, layer, studio->fore);
    const embed_u32 to = studio_word(sprite, layer, studio->back);
    const embed_word count = (embed_word)stroke->live->width * stroke->live->height;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        const int put = (stroke->cover.count[at] != 0u) && (stroke->base->pixels[at] == from) &&
                        ((sprite->mask == EMBED_NULL) || (sprite->mask->pixels[at] != 0u));
        stroke->live->pixels[at] = put ? to : stroke->live->pixels[at];
    }
}

// the tiles under the cover drawn into the map, and the map drawn on the canvas
static void stroke_tiled(Studio *studio, const PixelSprite *sprite)
{
    StudioStroke *const stroke = &studio->stroke;
    const StudioDoc *const doc = studio_doc(studio);
    const embed_u32 tile = ((stroke->button == RIGHT) || (stroke->tool == STUDIO_ERASER)) ? 0u : doc->tile;
    const embed_word count = (embed_word)stroke->map->width * stroke->map->height;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        stroke->map_live->pixels[at] = (stroke->cover.count[at] != 0u) ? tile : stroke->map->pixels[at];
    }
    PixelSprite *const shown = pixel_sprite_copied(sprite);
    if (shown == EMBED_NULL)
    {
        return;
    }
    if (pixel_tilemap_put(shown, doc->layer, doc->frame, stroke->map_live))
    {
        pixel_cel_canvas_put(shown, doc->layer, doc->frame, stroke->live);
    }
    pixel_sprite_free(shown);
}

static void stroke_shown(Studio *studio, Rect before)
{
    StudioStroke *const stroke = &studio->stroke;
    const PixelSprite *const sprite = studio_sprite(studio);
    if (tool_selects(stroke->tool) || (stroke->base == EMBED_NULL) || (stroke->live == EMBED_NULL))
    {
        return;
    }
    if (stroke->tiles != 0u)
    {
        stroke_tiled(studio, sprite);
        return;
    }
    if ((stroke->tool == STUDIO_BLUR) || (stroke->tool == STUDIO_JUMBLE))
    {
        // these work on their own result, a piece at a time
        PixelImage *const from = pixel_image_work_copied(stroke->live);
        if (from != EMBED_NULL)
        {
            const PixelInk ink = ink_of(studio, sprite);
            pixel_ink(sprite, &stroke->cover, &ink, from, stroke->live);
            pixel_image_free(from);
        }
        return;
    }
    rows_copied(stroke->live, stroke->base, pixel_rect_joined(before, stroke->cover.box));
    if ((stroke->tool == STUDIO_ERASER) && (stroke->button == RIGHT))
    {
        stroke_replaced(studio, sprite);
        return;
    }
    const PixelInk ink = ink_of(studio, sprite);
    pixel_ink(sprite, &stroke->cover, &ink, stroke->base, stroke->live);
}

// ---- freehand ----

// a point of a pixel-perfect line. The corner of an L between the last two points goes away
static void perfect_dot(StudioStroke *stroke, const PixelBrush *brush, const PixelRepeat *repeat, int x, int y)
{
    int *const point = stroke->point;
    if ((stroke->count != 0u) && (point[(2u * (stroke->count - 1u))] == x) &&
        (point[(2u * (stroke->count - 1u)) + 1u] == y))
    {
        return;
    }
    pixel_cover_stamp(&stroke->cover, brush, repeat, x, y);
    if (stroke->count == 2u)
    {
        const int across = x - point[0];
        const int down = y - point[1];
        const int corner = (across * across == 1) && (down * down == 1) && ((point[2] == x) != (point[3] == y)) &&
                           ((point[2] == point[0]) != (point[3] == point[1]));
        if (corner)
        {
            pixel_cover_undot(&stroke->cover, repeat, point[2], point[3]);
        }
        else
        {
            point[0] = point[2];
            point[1] = point[3];
        }
        point[2] = x;
        point[3] = y;
        return;
    }
    point[2u * stroke->count] = x;
    point[(2u * stroke->count) + 1u] = y;
    stroke->count += 1u;
}

static void freehand_line(Studio *studio, int x, int y)
{
    StudioStroke *const stroke = &studio->stroke;
    const StudioOptions *const option = &studio->option[stroke->tool];
    const PixelSprite *const sprite = studio_sprite(studio);
    PixelRepeat repeat = repeat_of(studio, sprite);
    PixelBrush brush = option->brush;
    if (stroke->tiles != 0u)
    {
        repeat = (PixelRepeat){0};
        brush = (PixelBrush){.type = PIXEL_BRUSH_CIRCLE, .size = 1u};
    }
    const int across = x - stroke->last_x;
    const int down = y - stroke->last_y;
    if ((option->dynamics & STUDIO_DYNAMIC_SIZE) != 0u)
    {
        const float speed = arith_root_f32((float)((across * across) + (down * down)));
        stroke->speed += (speed - stroke->speed) * 0.35f;
        const float share = arith_clamp_f32(1.0f - (stroke->speed / 24.0f), 0.0f, 1.0f);
        const float size = (float)option->dynamic_least + (((float)brush.size - (float)option->dynamic_least) * share);
        brush.size = (size > 1.0f) ? (unsigned int)(size + 0.5f) : 1u;
    }
    if (((option->dynamics & STUDIO_DYNAMIC_ANGLE) != 0u) && ((across != 0) || (down != 0)))
    {
        brush.angle = (int)(arith_atan2((double)down, (double)across) * 180.0 / 3.14159265358979323846);
    }
    const int perfect = (option->pixel_perfect != 0u) && (brush.size <= 1u) && (brush.type != PIXEL_BRUSH_IMAGE) &&
                        (stroke->tiles == 0u);
    if (!perfect)
    {
        const int ends[4] = {stroke->last_x, stroke->last_y, x, y};
        pixel_cover_line(&stroke->cover, &brush, &repeat, ends);
        return;
    }
    const int steps = (int)arith_max(arith_abs((double)across), arith_abs((double)down));
    for (int step = 0; step <= steps; step += 1)
    {
        const double share = (steps != 0) ? ((double)step / steps) : 0.0;
        perfect_dot(stroke, &brush, &repeat, stroke->last_x + (int)arith_floor((across * share) + 0.5),
                    stroke->last_y + (int)arith_floor((down * share) + 0.5));
    }
}

static void spray_put(Studio *studio, int x, int y)
{
    StudioStroke *const stroke = &studio->stroke;
    const StudioOptions *const option = &studio->option[stroke->tool];
    const PixelRepeat repeat = repeat_of(studio, studio_sprite(studio));
    const float radius = (float)option->spray_width / 2.0f;
    for (unsigned int put = 0u; put < option->spray_speed; put += 1u)
    {
        const float turn = (float)(pixel_random(&studio->seed) % 36000u) * (3.14159265f / 18000.0f);
        const float far = arith_root_f32((float)(pixel_random(&studio->seed) % 10000u) / 10000.0f) * radius;
        pixel_cover_stamp(&stroke->cover, &option->brush, &repeat,
                          x + (int)arith_floor((double)(far * arith_cos_f32(turn)) + 0.5),
                          y + (int)arith_floor((double)(far * arith_sin_f32(turn)) + 0.5));
    }
}

// ---- the shapes ----

// the end x, y of a line from `from` moved to the nearest of the angles that give even steps
static void angle_held(const int *from, int *x, int *y)
{
    static const int s_ways[5][2] = {{1, 0}, {2, 1}, {1, 1}, {1, 2}, {0, 1}};
    const int across = *x - from[0];
    const int down = *y - from[1];
    const double wide = arith_abs((double)across);
    const double tall = arith_abs((double)down);
    unsigned int best = 0u;
    double most = -1.0;
    for (unsigned int at = 0u; at < 5u; at += 1u)
    {
        const double length = arith_root((double)((s_ways[at][0] * s_ways[at][0]) + (s_ways[at][1] * s_ways[at][1])));
        const double along = ((wide * s_ways[at][0]) + (tall * s_ways[at][1])) / length;
        if (along > most)
        {
            most = along;
            best = at;
        }
    }
    const int longest = (int)arith_max(wide, tall);
    const int side = (s_ways[best][0] > s_ways[best][1]) ? s_ways[best][0] : s_ways[best][1];
    // each run of the line has the same length where the last one is whole
    const int steps = (((longest + 1) / side) * side) - 1;
    const int held = (steps > 0) ? steps : longest;
    const int to_x = (held * s_ways[best][0]) / side;
    const int to_y = (held * s_ways[best][1]) / side;
    *x = from[0] + ((across < 0) ? -to_x : to_x);
    *y = from[1] + ((down < 0) ? -to_y : to_y);
}

// the rectangle of the two ends of the stroke, as the keys change it
static Rect ends_rect(const Studio *studio, unsigned int mods)
{
    const int *const point = studio->stroke.point;
    int across = point[2] - point[0];
    int down = point[3] - point[1];
    if ((mods & STUDIO_MOD_SHIFT) != 0u)
    {
        const int side = (int)arith_max(arith_abs((double)across), arith_abs((double)down));
        across = (across < 0) ? -side : side;
        down = (down < 0) ? -side : side;
    }
    int left = point[0];
    int top = point[1];
    int right = point[0] + across;
    int bottom = point[1] + down;
    if ((mods & STUDIO_MOD_CONTROL) != 0u)
    {
        left -= across;
        top -= down;
    }
    if (left > right)
    {
        const int held = left;
        left = right;
        right = held;
    }
    if (top > bottom)
    {
        const int held = top;
        top = bottom;
        bottom = held;
    }
    if ((studio->show & STUDIO_SHOW_SNAP) != 0u)
    {
        const PixelSprite *const sprite = studio_sprite(studio);
        const Rect first = grid_cell(sprite, left, top);
        const Rect last = grid_cell(sprite, right, bottom);
        return pixel_rect_joined(first, last);
    }
    return (Rect){left, top, right - left + 1, bottom - top + 1};
}

// The pixels at the side of the filled cover `filled` put into the cover of the stroke with the brush
static void outline_put(Studio *studio, const PixelCover *filled, const PixelRepeat *repeat)
{
    StudioStroke *const stroke = &studio->stroke;
    const PixelBrush *const brush = &studio->option[stroke->tool].brush;
    const int width = (int)filled->width;
    const int height = (int)filled->height;
    const Rect box = filled->box;
    for (int y = box.y; y < (box.y + box.height); y += 1)
    {
        for (int x = box.x; x < (box.x + box.width); x += 1)
        {
            const embed_u32 *const at = &filled->count[((embed_word)y * filled->width) + (embed_word)x];
            if (*at == 0u)
            {
                continue;
            }
            const int side = (x == 0) || (y == 0) || (x == (width - 1)) || (y == (height - 1)) || (at[-1] == 0u) ||
                             (at[1] == 0u) || (at[-width] == 0u) || (at[width] == 0u);
            if (side)
            {
                pixel_cover_stamp(&stroke->cover, brush, repeat, x, y);
            }
        }
    }
}

// a rectangle with round corners put into `cover`, filled
static void round_put(PixelCover *cover, const PixelRepeat *repeat, Rect rect, int radius)
{
    const PixelBrush dot = {.type = PIXEL_BRUSH_CIRCLE, .size = 1u};
    const int most = ((rect.width < rect.height) ? rect.width : rect.height) / 2;
    const int round = (radius < most) ? radius : most;
    const int far = 2 * round;
    pixel_cover_rect(cover, &dot, repeat, (Rect){rect.x + round, rect.y, rect.width - far, rect.height}, 1);
    pixel_cover_rect(cover, &dot, repeat, (Rect){rect.x, rect.y + round, rect.width, rect.height - far}, 1);
    for (unsigned int corner = 0u; (round > 0) && (corner < 4u); corner += 1u)
    {
        const int x = rect.x + (((corner & 1u) != 0u) ? (rect.width - far) : 0);
        const int y = rect.y + (((corner & 2u) != 0u) ? (rect.height - far) : 0);
        pixel_cover_ellipse(cover, &dot, repeat, (Rect){x, y, far, far}, 1);
    }
}

// the turned rectangle or ellipse as a polygon
static void turned_put(PixelCover *cover, const PixelRepeat *repeat, Rect rect, float angle, int ellipse)
{
    int point[128];
    const unsigned int count = ellipse ? 64u : 4u;
    const float half_x = (float)(rect.width - 1) / 2.0f;
    const float half_y = (float)(rect.height - 1) / 2.0f;
    const float cosine = arith_cos_f32(angle);
    const float sine = arith_sin_f32(angle);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const float turn = (float)at * (6.28318531f / 64.0f);
        const float x = ellipse ? (half_x * arith_cos_f32(turn)) : (((at == 1u) || (at == 2u)) ? half_x : -half_x);
        const float y = ellipse ? (half_y * arith_sin_f32(turn)) : ((at >= 2u) ? half_y : -half_y);
        point[2u * at] = (int)arith_floor((double)((float)rect.x + half_x + (x * cosine) - (y * sine)) + 0.5);
        point[(2u * at) + 1u] = (int)arith_floor((double)((float)rect.y + half_y + (x * sine) + (y * cosine)) + 0.5);
    }
    pixel_cover_polygon(cover, repeat, point, count);
}

// the rectangle or the ellipse of the stroke put into its cover
static void box_put(Studio *studio, const PixelRepeat *repeat, unsigned int mods)
{
    StudioStroke *const stroke = &studio->stroke;
    const StudioOptions *const option = &studio->option[stroke->tool];
    const unsigned int tool = stroke->tool;
    const int ellipse = (tool == STUDIO_ELLIPSE) || (tool == STUDIO_ELLIPSE_FILLED) || (tool == STUDIO_MARQUEE_ELLIPSE);
    const int filled = (tool == STUDIO_MARQUEE) || (tool == STUDIO_MARQUEE_ELLIPSE) ||
                       (tool == STUDIO_RECTANGLE_FILLED) || (tool == STUDIO_ELLIPSE_FILLED);
    const Rect rect = ends_rect(studio, mods);
    const PixelBrush dot = {.type = PIXEL_BRUSH_CIRCLE, .size = 1u};
    const int turned = stroke->angle != 0.0f;
    const int round = !ellipse && (option->radius != 0u);
    if (!turned && !round)
    {
        const PixelBrush *const brush = filled ? &dot : &option->brush;
        if (ellipse)
        {
            pixel_cover_ellipse(&stroke->cover, brush, repeat, rect, filled);
        }
        else
        {
            pixel_cover_rect(&stroke->cover, brush, repeat, rect, filled);
        }
        return;
    }
    PixelCover whole;
    if (!pixel_cover_work(&whole, stroke->cover.width, stroke->cover.height, 0))
    {
        pixel_cover_free(&whole);
        return;
    }
    PixelCover *const to = filled ? &stroke->cover : &whole;
    // the side of a shape goes into the cover with its mirrors, and the fill of the outline has none
    const PixelRepeat plain = {0};
    if (turned)
    {
        turned_put(to, filled ? repeat : &plain, rect, stroke->angle, ellipse);
    }
    else
    {
        round_put(to, filled ? repeat : &plain, rect, (int)option->radius);
    }
    if (!filled)
    {
        outline_put(studio, &whole, repeat);
    }
    pixel_cover_free(&whole);
}

// the pixels of one color put into the cover, from the pixel x, y
static void flood_put(Studio *studio, int x, int y)
{
    StudioStroke *const stroke = &studio->stroke;
    const StudioOptions *const option = &studio->option[stroke->tool];
    const StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const sprite = studio_sprite(studio);
    if ((x < 0) || (y < 0) || (x >= (int)stroke->cover.width) || (y >= (int)stroke->cover.height))
    {
        return;
    }
    const Rect stop = (option->stop_grid != 0u) ? grid_cell(sprite, x, y) : (Rect){0, 0, 0, 0};
    if (stroke->tiles != 0u)
    {
        PixelSprite plain = *sprite;
        plain.mode = PIXEL_RGB;
        plain.mask = EMBED_NULL;
        pixel_cover_flood(&stroke->cover, &plain, stroke->map, x, y, 0u, option->contiguous, 0u, (Rect){0, 0, 0, 0});
        return;
    }
    if (option->refer_all != 0u)
    {
        PixelImage *const flat = pixel_flat(sprite, doc->frame);
        PixelSprite plain = *sprite;
        plain.mode = PIXEL_RGB;
        if (flat != EMBED_NULL)
        {
            pixel_cover_flood(&stroke->cover, &plain, flat, x, y, option->tolerance, option->contiguous,
                              option->diagonal, stop);
        }
        pixel_image_free(flat);
        return;
    }
    PixelImage *const canvas = (stroke->base != EMBED_NULL) ? pixel_image_held(stroke->base)
                                                            : pixel_cel_canvas(sprite, doc->layer, doc->frame);
    if (canvas != EMBED_NULL)
    {
        pixel_cover_flood(&stroke->cover, sprite, canvas, x, y, option->tolerance, option->contiguous, option->diagonal,
                          stop);
    }
    pixel_image_free(canvas);
}

// the shape of the stroke put into its empty cover from the points of the stroke
static void shape_put(Studio *studio, unsigned int mods)
{
    StudioStroke *const stroke = &studio->stroke;
    const PixelSprite *const sprite = studio_sprite(studio);
    const PixelBrush *brush = &studio->option[stroke->tool].brush;
    PixelRepeat repeat = repeat_of(studio, sprite);
    static const PixelBrush s_dot = {.type = PIXEL_BRUSH_CIRCLE, .size = 1u};
    if (tool_selects(stroke->tool) || (stroke->tiles != 0u))
    {
        repeat = (PixelRepeat){0};
        brush = &s_dot;
    }
    int *const point = stroke->point;
    switch (stroke->tool)
    {
    case STUDIO_LINE:
        pixel_cover_line(&stroke->cover, brush, &repeat, point);
        break;
    case STUDIO_CURVE: {
        const int *const first = point;
        const int *const last = point + 2;
        const int *const one = (stroke->stage >= 1u) ? (point + 4) : first;
        const int *const two = (stroke->stage >= 2u) ? (point + 6) : ((stroke->stage == 1u) ? one : last);
        const int whole[8] = {first[0], first[1], one[0], one[1], two[0], two[1], last[0], last[1]};
        pixel_cover_curve(&stroke->cover, brush, &repeat, whole);
        break;
    }
    case STUDIO_LASSO:
    case STUDIO_LASSO_POLYGON:
    case STUDIO_CONTOUR:
    case STUDIO_POLYGON:
        pixel_cover_polygon(&stroke->cover, &repeat, point, stroke->count);
        for (unsigned int at = 0u; (stroke->tool >= STUDIO_CONTOUR) && (brush->size > 1u) && (at < stroke->count);
             at += 1u)
        {
            const unsigned int next = (at + 1u) % stroke->count;
            const int ends[4] = {point[2u * at], point[(2u * at) + 1u], point[2u * next], point[(2u * next) + 1u]};
            pixel_cover_line(&stroke->cover, brush, &repeat, ends);
        }
        break;
    case STUDIO_GRADIENT:
        break;
    default:
        box_put(studio, &repeat, mods);
        break;
    }
}

// ---- the other tools ----

static void color_picked(Studio *studio, int x, int y)
{
    StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const sprite = studio_sprite(studio);
    if ((x < 0) || (y < 0) || (x >= (int)sprite->width) || (y >= (int)sprite->height) || (sprite->layers == 0u))
    {
        return;
    }
    if ((doc->tile_edit != 0u) && (sprite->layer[doc->layer].type == PIXEL_LAYER_TILEMAP))
    {
        PixelImage *const map = pixel_tilemap(sprite, doc->layer, doc->frame);
        const PixelTileset *const set = &sprite->tileset[sprite->layer[doc->layer].tileset];
        doc->tile =
            (map != EMBED_NULL) ? pixel_image_at(map, x / (int)set->width, y / (int)set->height, 0u) : doc->tile;
        pixel_image_free(map);
        return;
    }
    const int all = studio->option[STUDIO_EYEDROPPER].sample_all != 0u;
    PixelImage *const image = all ? pixel_flat(sprite, doc->frame) : pixel_cel_canvas(sprite, doc->layer, doc->frame);
    if (image != EMBED_NULL)
    {
        const embed_u32 word = pixel_image_at(image, x, y, 0u);
        const Color color = all ? word : pixel_word_color(sprite, word);
        *((studio->stroke.button == RIGHT) ? &studio->back : &studio->fore) = color;
    }
    pixel_image_free(image);
}

// the highest layer that shows a pixel at x, y
static unsigned int layer_under(const PixelSprite *sprite, unsigned int frame, int x, int y)
{
    for (unsigned int layer = sprite->layers; layer > 0u; layer -= 1u)
    {
        const PixelLayer *const at = &sprite->layer[layer - 1u];
        const PixelCel *const cel = pixel_cel(sprite, layer - 1u, frame);
        if ((at->type != PIXEL_LAYER_IMAGE) || (cel->image == EMBED_NULL) ||
            !pixel_layer_has(sprite, layer - 1u, PIXEL_VISIBLE))
        {
            continue;
        }
        const embed_u32 word = pixel_image_at(cel->image, x - cel->x, y - cel->y, pixel_clear_word(sprite));
        if (((at->flags & PIXEL_BACKGROUND) != 0u) || (ALPHA_OF(pixel_word_color(sprite, word)) != 0u))
        {
            return layer - 1u;
        }
    }
    return PIXEL_NONE;
}

static void cels_moved(Studio *studio, int across, int down)
{
    StudioStroke *const stroke = &studio->stroke;
    StudioDoc *const doc = studio_doc(studio);
    if ((stroke->edited == 0u) && (across == 0) && (down == 0))
    {
        return;
    }
    if (stroke->edited == 0u)
    {
        stroke->edited = (studio_edit(studio, STUDIO_EDIT_MOVE_CEL) != EMBED_NULL) ? 1u : 0u;
    }
    if (stroke->edited == 0u)
    {
        return;
    }
    const PixelSprite *const from = doc->state[doc->at - 1u].sprite;
    PixelSprite *const sprite = studio_sprite(studio);
    const StudioRange range = studio_range(studio);
    for (unsigned int layer = range.layer_from; layer <= range.layer_to; layer += 1u)
    {
        const PixelLayer *const at = &sprite->layer[layer];
        if ((at->type == PIXEL_LAYER_GROUP) || !pixel_layer_has(sprite, layer, PIXEL_EDITABLE) ||
            ((at->flags & (PIXEL_BACKGROUND | PIXEL_LOCK_MOVE)) != 0u))
        {
            continue;
        }
        int step_x = across;
        int step_y = down;
        if (at->type == PIXEL_LAYER_TILEMAP)
        {
            const PixelTileset *const set = &sprite->tileset[at->tileset];
            step_x = (across / (int)set->width) * (int)set->width;
            step_y = (down / (int)set->height) * (int)set->height;
        }
        for (unsigned int frame = range.frame_from; frame <= range.frame_to; frame += 1u)
        {
            const PixelCel *const cel = pixel_cel(from, layer, frame);
            if ((cel->image != EMBED_NULL) && !studio_linked_before(from, &range, layer, frame))
            {
                pixel_cel_put(sprite, layer, frame, pixel_image_held(cel->image), cel->x + step_x, cel->y + step_y);
            }
        }
    }
}

unsigned int studio_slice_at(const PixelSprite *sprite, unsigned int frame, int x, int y)
{
    unsigned int found = PIXEL_NONE;
    for (unsigned int at = 0u; at < sprite->slices; at += 1u)
    {
        const PixelSlice *const slice = &sprite->slice[at];
        const int later = ((at + 1u) < sprite->slices) && (sprite->slice[at + 1u].group == slice->group) &&
                          (sprite->slice[at + 1u].frame <= frame);
        const int inside = (x >= slice->box.x) && (y >= slice->box.y) && (x < (slice->box.x + slice->box.width)) &&
                           (y < (slice->box.y + slice->box.height));
        found = (inside && !later && (slice->frame <= frame)) ? at : found;
    }
    return found;
}

static void slice_pressed(Studio *studio, int x, int y)
{
    StudioStroke *const stroke = &studio->stroke;
    const PixelSprite *const sprite = studio_sprite(studio);
    stroke->slice = studio_slice_at(sprite, studio_doc(studio)->frame, x, y);
    stroke->slice_part = SLICE_NEW;
    if (stroke->slice == PIXEL_NONE)
    {
        return;
    }
    const Rect box = sprite->slice[stroke->slice].box;
    stroke->slice_box = box;
    // a side of a small slice leaves room for its middle
    const int near_x = (box.width > 6) ? 1 : 0;
    const int near_y = (box.height > 6) ? 1 : 0;
    unsigned int part = 0u;
    part |= ((near_x != 0) && ((x - box.x) <= near_x)) ? SLICE_LEFT : 0u;
    part |= ((near_x != 0) && ((box.x + box.width - 1 - x) <= near_x)) ? SLICE_RIGHT : 0u;
    part |= ((near_y != 0) && ((y - box.y) <= near_y)) ? SLICE_TOP : 0u;
    part |= ((near_y != 0) && ((box.y + box.height - 1 - y) <= near_y)) ? SLICE_BOTTOM : 0u;
    stroke->slice_part = (part != 0u) ? part : SLICE_WHOLE;
}

static void slice_moved(Studio *studio, unsigned int mods)
{
    StudioStroke *const stroke = &studio->stroke;
    const int across = stroke->point[2] - stroke->point[0];
    const int down = stroke->point[3] - stroke->point[1];
    if ((stroke->slice_part == SLICE_NEW) || ((stroke->edited == 0u) && (across == 0) && (down == 0)))
    {
        stroke->slice_box = (stroke->slice_part == SLICE_NEW) ? ends_rect(studio, mods) : stroke->slice_box;
        return;
    }
    if (stroke->edited == 0u)
    {
        stroke->edited = (studio_edit(studio, STUDIO_EDIT_MOVE_SLICE) != EMBED_NULL) ? 1u : 0u;
    }
    if (stroke->edited == 0u)
    {
        return;
    }
    Rect box = stroke->slice_box;
    const unsigned int part = stroke->slice_part;
    box.x += ((part & (SLICE_WHOLE | SLICE_LEFT)) != 0u) ? across : 0;
    box.y += ((part & (SLICE_WHOLE | SLICE_TOP)) != 0u) ? down : 0;
    box.width += ((part & SLICE_RIGHT) != 0u) ? across : (((part & SLICE_LEFT) != 0u) ? -across : 0);
    box.height += ((part & SLICE_BOTTOM) != 0u) ? down : (((part & SLICE_TOP) != 0u) ? -down : 0);
    box.width = (box.width > 1) ? box.width : 1;
    box.height = (box.height > 1) ? box.height : 1;
    studio_sprite(studio)->slice[stroke->slice].box = box;
}

static void slice_kept(Studio *studio)
{
    const StudioStroke *const stroke = &studio->stroke;
    const Rect box = pixel_rect_met(
        stroke->slice_box, (Rect){0, 0, (int)studio_sprite(studio)->width, (int)studio_sprite(studio)->height});
    if ((stroke->slice_part != SLICE_NEW) || (box.width <= 0) || ((box.width * box.height) <= 1))
    {
        return;
    }
    PixelSprite *const sprite = studio_edit(studio, STUDIO_EDIT_NEW_SLICE);
    PixelSlice *const slice = (sprite != EMBED_NULL) ? pixel_slice_added(sprite, sprite->slices) : EMBED_NULL;
    if (slice == EMBED_NULL)
    {
        return;
    }
    slice->box = box;
    slice->note.color = 0xff0000ffu;
}

// ---- the presses ----

static unsigned int select_how(const Studio *studio, unsigned int button, unsigned int mods)
{
    const unsigned int option = studio->option[studio->tool].select_how;
    if ((mods & STUDIO_MOD_SHIFT) != 0u)
    {
        return ((mods & STUDIO_MOD_ALT) != 0u)       ? PIXEL_SELECT_SUBTRACT
               : ((mods & STUDIO_MOD_CONTROL) != 0u) ? PIXEL_SELECT_MEET
                                                     : PIXEL_SELECT_ADD;
    }
    return (button == RIGHT) ? PIXEL_SELECT_SUBTRACT : option;
}

// the image in `place` with the size of the sprite, which stays for the next stroke
static PixelImage *bench_image(PixelImage **place, const PixelSprite *sprite)
{
    if ((*place == EMBED_NULL) || ((*place)->width != sprite->width) || ((*place)->height != sprite->height))
    {
        pixel_image_free(*place);
        *place = pixel_image_made(sprite->width, sprite->height, 0u);
    }
    return pixel_image_held(*place);
}

// the clean cover of the bench, or a new one where the size or the paint of the stroke is another
static int bench_cover(Studio *studio, unsigned int width, unsigned int height, int paint)
{
    PixelCover *const cover = &studio->stroke.cover;
    *cover = studio->bench.cover;
    studio->bench.cover = (PixelCover){0};
    if ((cover->count != EMBED_NULL) && (cover->width == width) && (cover->height == height) &&
        ((cover->paint != EMBED_NULL) == (paint != 0)))
    {
        return 1;
    }
    pixel_cover_free(cover);
    return pixel_cover_begun(cover, width, height, paint);
}

// the canvas, the map and the cover of a stroke that draws. The answer is 0 where one of them has no cell
static int stroke_ready(Studio *studio)
{
    StudioStroke *const stroke = &studio->stroke;
    const StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const sprite = studio_sprite(studio);
    unsigned int width = sprite->width;
    unsigned int height = sprite->height;
    if (!tool_selects(stroke->tool))
    {
        stroke->base = bench_image(&studio->bench.base, sprite);
        stroke->live = bench_image(&studio->bench.live, sprite);
        if ((stroke->base == EMBED_NULL) || (stroke->live == EMBED_NULL))
        {
            return 0;
        }
        pixel_cel_canvas_put(sprite, doc->layer, doc->frame, stroke->base);
        pixel_copy(stroke->live->pixels, stroke->base->pixels,
                   (embed_word)sprite->width * sprite->height * EMBED_SIZEOF(embed_u32));
        stroke->tiles = ((doc->tile_edit != 0u) && (sprite->layer[doc->layer].type == PIXEL_LAYER_TILEMAP)) ? 1u : 0u;
        if (stroke->tiles != 0u)
        {
            stroke->map = pixel_tilemap(sprite, doc->layer, doc->frame);
            stroke->map_live = (stroke->map != EMBED_NULL) ? pixel_image_copied(stroke->map) : EMBED_NULL;
            if (stroke->map_live == EMBED_NULL)
            {
                return 0;
            }
            width = stroke->map->width;
            height = stroke->map->height;
        }
    }
    const int painted = studio->option[stroke->tool].brush.type == PIXEL_BRUSH_IMAGE;
    return bench_cover(studio, width, height, painted && !tool_selects(stroke->tool) && (stroke->tiles == 0u));
}

// the place of a pixel in the stroke, which counts tiles where the stroke draws tiles
static void place_scaled(const Studio *studio, int *x, int *y)
{
    if (studio->stroke.tiles == 0u)
    {
        return;
    }
    const PixelSprite *const sprite = studio_sprite(studio);
    const PixelTileset *const set = &sprite->tileset[sprite->layer[studio_doc(studio)->layer].tileset];
    *x = floored(*x, (int)set->width);
    *y = floored(*y, (int)set->height);
}

static void point_put(StudioStroke *stroke, int x, int y)
{
    if (stroke->count < STUDIO_POINTS)
    {
        stroke->point[2u * stroke->count] = x;
        stroke->point[(2u * stroke->count) + 1u] = y;
        stroke->count += 1u;
    }
}

// one more press of a stroke that goes on over its presses. The answer is 1 where the stroke ends with it
static int press_added(Studio *studio, int x, int y)
{
    StudioStroke *const stroke = &studio->stroke;
    if (stroke->tool == STUDIO_CURVE)
    {
        stroke->stage += 1u;
        stroke->point[(2u * stroke->stage) + 2u] = x;
        stroke->point[(2u * stroke->stage) + 3u] = y;
        return stroke->stage >= 3u;
    }
    const int *const first = stroke->point;
    const int near =
        (stroke->count > 3u) && ((x - first[0]) * (x - first[0]) <= 4) && ((y - first[1]) * (y - first[1]) <= 4);
    const int *const before = &stroke->point[2u * ((stroke->count > 1u) ? (stroke->count - 2u) : 0u)];
    const int twice = (stroke->count > 2u) && (before[0] == x) && (before[1] == y);
    if (near || twice)
    {
        stroke->count -= 1u;
        return 1;
    }
    point_put(stroke, x, y);
    return 0;
}

void studio_pressed(Studio *studio, unsigned int button, int x, int y, unsigned int mods)
{
    StudioStroke *const stroke = &studio->stroke;
    StudioDoc *const doc = studio_doc(studio);
    if (doc == EMBED_NULL)
    {
        return;
    }
    if (stroke->active != 0u)
    {
        place_scaled(studio, &x, &y);
        if (press_added(studio, x, y))
        {
            studio_stroke_ended(studio);
        }
        return;
    }
    studio_float_landed(studio);
    const unsigned int tool = studio->tool;
    const int draws =
        !tool_selects(tool) && (tool != STUDIO_EYEDROPPER) && (tool != STUDIO_MOVE) && (tool != STUDIO_SLICE);
    if ((tool == STUDIO_ZOOM) || (tool == STUDIO_HAND) || (tool == STUDIO_TEXT) || (draws && !studio_paintable(studio)))
    {
        return;
    }
    stroke->active = 1u;
    stroke->tool = tool;
    stroke->button = button;
    stroke->how = select_how(studio, button, mods);
    // the keys that chose how a selection joins do not hold its shape, until the user lets go of them
    stroke->mods_used = tool_selects(tool) ? mods : 0u;
    stroke->count = 0u;
    stroke->stage = 0u;
    if (tool == STUDIO_EYEDROPPER)
    {
        color_picked(studio, x, y);
        return;
    }
    if (tool == STUDIO_MOVE)
    {
        const unsigned int under =
            ((mods & STUDIO_MOD_CONTROL) != 0u) ? layer_under(studio_sprite(studio), doc->frame, x, y) : PIXEL_NONE;
        if (under != PIXEL_NONE)
        {
            doc->layer = under;
            doc->range = (StudioRange){0};
        }
    }
    if ((tool != STUDIO_MOVE) && (tool != STUDIO_SLICE) && !stroke_ready(studio))
    {
        stroke_free(studio);
        (void)studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
        return;
    }
    place_scaled(studio, &x, &y);
    const int line =
        (tool == STUDIO_PENCIL) || (tool == STUDIO_ERASER) || (tool == STUDIO_BLUR) || (tool == STUDIO_JUMBLE);
    if (line)
    {
        // Shift draws a line from the end of the last stroke, and Ctrl holds its angle
        const int joined = (mods & STUDIO_MOD_SHIFT) != 0u;
        if (joined && ((mods & STUDIO_MOD_CONTROL) != 0u))
        {
            const int from[2] = {stroke->last_x, stroke->last_y};
            angle_held(from, &x, &y);
        }
        stroke->last_x = joined ? stroke->last_x : x;
        stroke->last_y = joined ? stroke->last_y : y;
        stroke->smooth_x = (float)x;
        stroke->smooth_y = (float)y;
        freehand_line(studio, x, y);
        stroke->last_x = x;
        stroke->last_y = y;
        stroke_shown(studio, (Rect){0, 0, 0, 0});
        return;
    }
    point_put(stroke, x, y);
    point_put(stroke, x, y);
    if ((tool == STUDIO_SLICE) || (tool == STUDIO_MOVE))
    {
        stroke->slice_box = (Rect){0, 0, 0, 0};
        if (tool == STUDIO_SLICE)
        {
            slice_pressed(studio, x, y);
        }
        return;
    }
    if (tool == STUDIO_SPRAY)
    {
        spray_put(studio, x, y);
    }
    else if ((tool == STUDIO_BUCKET) || (tool == STUDIO_WAND) || (tool == STUDIO_GRADIENT))
    {
        flood_put(studio, x, y);
    }
    else
    {
        shape_put(studio, 0u);
    }
    stroke_shown(studio, (Rect){0, 0, 0, 0});
    if ((tool == STUDIO_BUCKET) || (tool == STUDIO_WAND))
    {
        stroke_kept(studio);
    }
}

static void freehand_moved(Studio *studio, int x, int y)
{
    StudioStroke *const stroke = &studio->stroke;
    const unsigned int steady = studio->option[stroke->tool].stabilizer;
    if (steady != 0u)
    {
        const float share = 1.0f / (float)(steady + 1u);
        stroke->smooth_x += ((float)x - stroke->smooth_x) * share;
        stroke->smooth_y += ((float)y - stroke->smooth_y) * share;
        x = (int)arith_floor((double)stroke->smooth_x + 0.5);
        y = (int)arith_floor((double)stroke->smooth_y + 0.5);
    }
    if ((x == stroke->last_x) && (y == stroke->last_y))
    {
        return;
    }
    const Rect before = stroke->cover.box;
    if ((stroke->tool == STUDIO_BLUR) || (stroke->tool == STUDIO_JUMBLE))
    {
        pixel_cover_cleared(&stroke->cover);
    }
    freehand_line(studio, x, y);
    stroke->last_x = x;
    stroke->last_y = y;
    stroke_shown(studio, before);
}

// the last point of the stroke moved to x, y, with the keys that hold it
static void point_moved(StudioStroke *stroke, int x, int y, unsigned int mods)
{
    int *const last = &stroke->point[2u * (stroke->count - 1u)];
    if (((mods & STUDIO_MOD_SPACE) != 0u) && (stroke->count == 2u))
    {
        stroke->point[0] += x - last[0];
        stroke->point[1] += y - last[1];
    }
    else if (((mods & STUDIO_MOD_ALT) != 0u) && (stroke->tool >= STUDIO_RECTANGLE) &&
             (stroke->tool <= STUDIO_ELLIPSE_FILLED))
    {
        const double middle_x = (double)(stroke->point[0] + last[0]) / 2.0;
        const double middle_y = (double)(stroke->point[1] + last[1]) / 2.0;
        const float angle = (float)arith_atan2((double)y - middle_y, (double)x - middle_x);
        const float corner = (float)arith_atan2((double)last[1] - middle_y, (double)last[0] - middle_x);
        stroke->angle = angle - corner;
        return;
    }
    const int line = (stroke->tool == STUDIO_LINE) || (stroke->tool == STUDIO_GRADIENT) ||
                     (stroke->tool == STUDIO_CURVE) || (stroke->tool == STUDIO_POLYGON) ||
                     (stroke->tool == STUDIO_LASSO_POLYGON);
    if (line && ((mods & STUDIO_MOD_SHIFT) != 0u))
    {
        angle_held(last - 2, &x, &y);
    }
    last[0] = x;
    last[1] = y;
}

void studio_moved(Studio *studio, int x, int y, unsigned int mods)
{
    StudioStroke *const stroke = &studio->stroke;
    if (stroke->active == 0u)
    {
        return;
    }
    stroke->mods_used &= mods;
    mods &= ~stroke->mods_used;
    place_scaled(studio, &x, &y);
    const unsigned int tool = stroke->tool;
    if (tool == STUDIO_EYEDROPPER)
    {
        color_picked(studio, x, y);
        return;
    }
    if ((tool == STUDIO_PENCIL) || (tool == STUDIO_ERASER) || (tool == STUDIO_BLUR) || (tool == STUDIO_JUMBLE))
    {
        freehand_moved(studio, x, y);
        return;
    }
    const Rect before = stroke->cover.box;
    if (tool == STUDIO_SPRAY)
    {
        spray_put(studio, x, y);
        stroke_shown(studio, before);
        return;
    }
    if ((tool == STUDIO_CURVE) && (stroke->stage != 0u))
    {
        stroke->point[(2u * stroke->stage) + 2u] = x;
        stroke->point[(2u * stroke->stage) + 3u] = y;
    }
    else if ((tool == STUDIO_LASSO) || (tool == STUDIO_CONTOUR))
    {
        const int *const last = &stroke->point[2u * (stroke->count - 1u)];
        if ((last[0] != x) || (last[1] != y))
        {
            point_put(stroke, x, y);
        }
    }
    else
    {
        point_moved(stroke, x, y, mods);
    }
    if (tool == STUDIO_MOVE)
    {
        int across = stroke->point[2] - stroke->point[0];
        int down = stroke->point[3] - stroke->point[1];
        if ((mods & STUDIO_MOD_SHIFT) != 0u)
        {
            const int wide = (across * across) >= (down * down);
            across = wide ? across : 0;
            down = wide ? 0 : down;
        }
        cels_moved(studio, across, down);
        return;
    }
    if (tool == STUDIO_SLICE)
    {
        slice_moved(studio, mods);
        return;
    }
    if (tool != STUDIO_GRADIENT)
    {
        pixel_cover_cleared(&stroke->cover);
        shape_put(studio, mods);
    }
    stroke_shown(studio, before);
}

void studio_released(Studio *studio, int x, int y, unsigned int mods)
{
    StudioStroke *const stroke = &studio->stroke;
    if (stroke->active == 0u)
    {
        return;
    }
    const unsigned int tool = stroke->tool;
    if ((tool != STUDIO_SPRAY) && (tool != STUDIO_BLUR) && (tool != STUDIO_JUMBLE))
    {
        studio_moved(studio, x, y, mods);
    }
    if ((tool == STUDIO_CURVE) && (stroke->stage == 0u))
    {
        stroke->stage = 1u;
        stroke->point[4] = x;
        stroke->point[5] = y;
        return;
    }
    if ((tool == STUDIO_CURVE) || (tool == STUDIO_POLYGON) || (tool == STUDIO_LASSO_POLYGON))
    {
        return;
    }
    if (tool == STUDIO_SLICE)
    {
        slice_kept(studio);
    }
    stroke_kept(studio);
}

void studio_stroke_ended(Studio *studio)
{
    StudioStroke *const stroke = &studio->stroke;
    if (stroke->active == 0u)
    {
        return;
    }
    if ((stroke->tool == STUDIO_POLYGON) || (stroke->tool == STUDIO_LASSO_POLYGON))
    {
        const Rect before = stroke->cover.box;
        pixel_cover_cleared(&stroke->cover);
        shape_put(studio, 0u);
        stroke_shown(studio, before);
    }
    stroke_kept(studio);
}

int studio_brush_cover(const Studio *studio, PixelCover *cover, int x, int y)
{
    const PixelSprite *const sprite = studio_sprite(studio);
    const PixelBrush *const brush = &studio->option[studio->tool].brush;
    if ((sprite == EMBED_NULL) ||
        !pixel_cover_work(cover, sprite->width, sprite->height, brush->type == PIXEL_BRUSH_IMAGE))
    {
        return 0;
    }
    const PixelRepeat repeat = repeat_of(studio, sprite);
    pixel_cover_stamp(cover, brush, &repeat, x, y);
    return 1;
}
