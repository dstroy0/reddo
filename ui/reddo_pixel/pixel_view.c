// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_view.c: the canvas of the studio, and the pointer on it. A picture has the part of the sprite in sight. It
// shows the checkers, the frames of the onion skin and the layers with the stroke that runs. Below the zoom of 1 it has
// one pixel for a square of the sprite. The picture draws again where the sprite changed or the part in sight leaves
// it. The window stretches it, and draws the lines of the view over it.
//
// A press goes to the tool of the session as a pixel of the sprite. The space bar and the middle button move the canvas
// in place of the tool. The floating pixels take the pointer first. A press inside moves them, a press on a corner or a
// side scales them, and a press outside turns them
#include "pixel_window.h"

#include "../../includes/reddo/reddo2d/blend_mode.h"
#include "base/arith/arith.h"
#include "pixel_macro.h"
#include "program/command_line/commands.h"

// the side of a checker in pixels of the sprite, and the two grays
#define CHECKER 8u
#define CHECKER_LIGHT FORMATS_RGB(0x8cu, 0x8cu, 0x94u)
#define CHECKER_DARK FORMATS_RGB(0x6cu, 0x6cu, 0x74u)
#define TINT_BEFORE FORMATS_RGB(0xe0u, 0x40u, 0x40u)
#define TINT_AFTER FORMATS_RGB(0x40u, 0x60u, 0xe0u)
#define GRID_COLOR RGBA(0x40u, 0x90u, 0xffu, 0xa0u)
#define PIXELS_COLOR RGBA(0x20u, 0x20u, 0x20u, 0x60u)
#define SLICE_COLOR FORMATS_RGB(0x40u, 0x80u, 0xffu)
#define AXIS_COLOR FORMATS_RGB(0xffu, 0x50u, 0x90u)
#define ANT_LIGHT FORMATS_RGB(0xffu, 0xffu, 0xffu)
#define ANT_DARK FORMATS_RGB(0u, 0u, 0u)
// the least zoom that shows a line between two pixels
#define PIXELS_ZOOM 4.0f
#define HANDLE_SIDE 7
// the lines of a band that one worker blends
#define BAND_LINES 64u

static const float s_zooms[] = {0.125f, 0.25f, 0.5f,  1.0f,  2.0f,  3.0f,  4.0f,  5.0f,
                                6.0f,   8.0f,  12.0f, 16.0f, 24.0f, 32.0f, 48.0f, 64.0f};
#define ZOOMS (EMBED_SIZEOF(s_zooms) / EMBED_SIZEOF(s_zooms[0]))

// how the pointer holds the floating pixels: by the sides of the box that follow it, or by the turn
#define FLOAT_LEFT 1u
#define FLOAT_RIGHT 2u
#define FLOAT_TOP 4u
#define FLOAT_BOTTOM 8u
#define FLOAT_MOVE 16u
#define FLOAT_TURN 32u

// The pictures of the canvas at one time: the four parts of a tiled canvas that meet at a corner, and the preview
#define VIEW_PICTURES 5u

// The pictures of the canvas, the one that goes next, and the count of the changes that they show. Then the place of
// the canvas in the window and the last pixel under the pointer. Then the hold of the floating pixels with their turn
// at the press. Last, the sprite of the full preview, EMBED_NULL where none is on, with the zoom and the scroll that it
// had before
typedef struct
{
    ViewPicture picture[VIEW_PICTURES];
    unsigned int next;
    unsigned int state;
    Rect canvas;
    int across;
    int down;
    unsigned int float_held;
    PixelTurn turn;
    double angle_from;
    StudioDoc *full;
    float full_zoom;
    float full_x;
    float full_y;
} PixelView;

static PixelView s_view;

// ---- the pixels that are not square ----

float pixel_ratio_wide(const PixelSprite *sprite)
{
    return (sprite->ratio_x > sprite->ratio_y) ? ((float)sprite->ratio_x / (float)sprite->ratio_y) : 1.0f;
}

float pixel_ratio_high(const PixelSprite *sprite)
{
    return (sprite->ratio_y > sprite->ratio_x) ? ((float)sprite->ratio_y / (float)sprite->ratio_x) : 1.0f;
}

// the width and the height of a pixel of the sprite in the window
static float zoom_x(const StudioDoc *doc)
{
    return doc->zoom * pixel_ratio_wide(doc->state[doc->at].sprite);
}

static float zoom_y(const StudioDoc *doc)
{
    return doc->zoom * pixel_ratio_high(doc->state[doc->at].sprite);
}

// the left and the top of the sprite in the window
static void origin_read(const StudioDoc *doc, int *x, int *y)
{
    *x = s_view.canvas.x + (int)arith_floor_f32(doc->scroll_x);
    *y = s_view.canvas.y + (int)arith_floor_f32(doc->scroll_y);
}

void pixel_canvas_pixel(const PixelWindow *window, int x, int y, int *across, int *down)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    int left = 0;
    int top = 0;
    if (doc == EMBED_NULL)
    {
        *across = -1;
        *down = -1;
        return;
    }
    origin_read(doc, &left, &top);
    *across = (int)arith_floor_f32((float)(x - left) / zoom_x(doc));
    *down = (int)arith_floor_f32((float)(y - top) / zoom_y(doc));
}

void pixel_canvas_point(const PixelWindow *window, int across, int down, int *x, int *y)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    int left = 0;
    int top = 0;
    if (doc == EMBED_NULL)
    {
        return;
    }
    origin_read(doc, &left, &top);
    *x = left + (int)arith_floor_f32(((float)across + 0.5f) * zoom_x(doc));
    *y = top + (int)arith_floor_f32(((float)down + 0.5f) * zoom_y(doc));
}

// ---- the zoom and the scroll ----

void pixel_canvas_centered(PixelWindow *window)
{
    StudioDoc *const doc = studio_doc(window->studio);
    const PixelSprite *const sprite = studio_sprite(window->studio);
    if (doc != EMBED_NULL)
    {
        doc->scroll_x = ((float)s_view.canvas.width - ((float)sprite->width * zoom_x(doc))) * 0.5f;
        doc->scroll_y = ((float)s_view.canvas.height - ((float)sprite->height * zoom_y(doc))) * 0.5f;
    }
}

void pixel_canvas_fitted(PixelWindow *window)
{
    StudioDoc *const doc = studio_doc(window->studio);
    const PixelSprite *const sprite = studio_sprite(window->studio);
    if (doc == EMBED_NULL)
    {
        return;
    }
    const float wide = (float)sprite->width * pixel_ratio_wide(sprite);
    const float high = (float)sprite->height * pixel_ratio_high(sprite);
    unsigned int at = 0u;
    while (((at + 1u) < ZOOMS) && ((wide * s_zooms[at + 1u]) <= (float)s_view.canvas.width) &&
           ((high * s_zooms[at + 1u]) <= (float)s_view.canvas.height))
    {
        at += 1u;
    }
    doc->zoom = s_zooms[at];
    pixel_canvas_centered(window);
}

// the full preview begun or ended where the reader switched it, and the zoom and the scroll of before put back
static void full_switched(PixelWindow *window)
{
    StudioDoc *const doc = studio_doc(window->studio);
    const int on = (window->studio->show & STUDIO_SHOW_FULL) != 0u;
    if (on && (s_view.full == EMBED_NULL) && (doc != EMBED_NULL))
    {
        s_view.full = doc;
        s_view.full_zoom = doc->zoom;
        s_view.full_x = doc->scroll_x;
        s_view.full_y = doc->scroll_y;
        pixel_canvas_fitted(window);
    }
    else if (!on && (s_view.full != EMBED_NULL))
    {
        // another sprite can be the active one by now, and it keeps its own view
        if (s_view.full == doc)
        {
            doc->zoom = s_view.full_zoom;
            doc->scroll_x = s_view.full_x;
            doc->scroll_y = s_view.full_y;
        }
        s_view.full = EMBED_NULL;
    }
}

Rect pixel_canvas_place(PixelWindow *window)
{
    StudioDoc *const doc = studio_doc(window->studio);
    const Rect before = s_view.canvas;
    const Rect canvas = pixel_panes_left(window, window->frame.editor);
    const int turns = ((window->studio->show & STUDIO_SHOW_FULL) != 0u) != (s_view.full != EMBED_NULL);
    // the picture keeps its place about the middle where the panes or the window change
    if (!turns && (doc != EMBED_NULL) && (doc->placed != 0u) && (before.width > 0) && (canvas.width > 0))
    {
        doc->scroll_x += (float)(canvas.width - before.width) * 0.5f;
        doc->scroll_y += (float)(canvas.height - before.height) * 0.5f;
    }
    s_view.canvas = canvas;
    full_switched(window);
    return canvas;
}

float pixel_zoom_stepped(float zoom, int by)
{
    unsigned int at = 0u;
    while ((at < (ZOOMS - 1u)) && (s_zooms[at] < zoom))
    {
        at += 1u;
    }
    // a zoom between two steps goes to the nearer one on its way
    const int between = s_zooms[at] > zoom;
    const int next = (int)at + by - ((between && (by > 0)) ? 1 : 0);
    const int most = (int)ZOOMS - 1;
    return s_zooms[(next < 0) ? 0 : ((next > most) ? most : next)];
}

void pixel_canvas_zoomed(PixelWindow *window, float zoom, int x, int y)
{
    StudioDoc *const doc = studio_doc(window->studio);
    if ((doc == EMBED_NULL) || (zoom <= 0.0f))
    {
        return;
    }
    const float across = (float)(x - s_view.canvas.x);
    const float down = (float)(y - s_view.canvas.y);
    doc->scroll_x = across - (((across - doc->scroll_x) / doc->zoom) * zoom);
    doc->scroll_y = down - (((down - doc->scroll_y) / doc->zoom) * zoom);
    doc->zoom = zoom;
}

// ---- the pictures of the canvas ----

// a frame put over a picture: its opacity, and the color that tints it, 0 for none
typedef struct
{
    unsigned int opacity;
    Color tint;
} CanvasOver;

static void checkers_drawn(void *context, unsigned int from, unsigned int to)
{
    // Explicit cast reads the context as the picture that the call gave
    const ViewPicture *const picture = (const ViewPicture *)context;
    PixelPlain *const shown = picture->shown;
    // a checker is a power of 2 on a side. Thus a pixel of the picture is in one checker or has as much of the two
    const int mixes = (1u << picture->level) > CHECKER;
    const Color middle = pixel_mixed(CHECKER_LIGHT, CHECKER_DARK, 0.5f);
    for (unsigned int y = from; y < to; y += 1u)
    {
        // the box of a picture is inside the sprite, and thus its left top is not below 0
        const unsigned int down = ((unsigned int)picture->box.y + (y << picture->level)) / CHECKER;
        Color *const row = shown->pixels + ((embed_word)y * shown->width);
        for (unsigned int x = 0u; x < shown->width; x += 1u)
        {
            const unsigned int across = ((unsigned int)picture->box.x + (x << picture->level)) / CHECKER;
            const Color checker = (((across ^ down) & 1u) != 0u) ? CHECKER_DARK : CHECKER_LIGHT;
            row[x] = mixes ? middle : checker;
        }
    }
}

// the mean color of the square with `1 << level` pixels on a side at x, y of `from`, or of its part inside
static Color square_mean(const Raster *from, unsigned int x, unsigned int y, unsigned int level)
{
    const unsigned int side = 1u << level;
    unsigned int sum[3] = {0u};
    unsigned int alpha = 0u;
    unsigned int count = 0u;
    for (unsigned int row = y; (row < (y + side)) && (row < from->height); row += 1u)
    {
        for (unsigned int column = x; (column < (x + side)) && (column < from->width); column += 1u)
        {
            const Color color = from->pixels[((embed_word)row * from->width) + column];
            const unsigned int share = ALPHA_OF(color);
            sum[0] += RED_OF(color) * share;
            sum[1] += GREEN_OF(color) * share;
            sum[2] += BLUE_OF(color) * share;
            alpha += share;
            count += 1u;
        }
    }
    // a square is 64 pixels on a side at the most, and thus each sum fits 32 bits
    return (alpha != 0u) ? RGBA(sum[0] / alpha, sum[1] / alpha, sum[2] / alpha, (alpha + (count / 2u)) / count) : 0u;
}

// the pixels of `from`, a block of the sprite at `place`, put over the picture
static void block_blended(const ViewPicture *picture, const Raster *from, Rect place, CanvasOver over)
{
    const unsigned int level = picture->level;
    const unsigned int left = (unsigned int)(place.x - picture->box.x) >> level;
    const unsigned int top = (unsigned int)(place.y - picture->box.y) >> level;
    for (unsigned int y = 0u; (y << level) < from->height; y += 1u)
    {
        const Color *const read = from->pixels + ((embed_word)y * from->width);
        Color *const to = picture->shown->pixels + ((embed_word)(top + y) * picture->shown->width) + left;
        for (unsigned int x = 0u; (x << level) < from->width; x += 1u)
        {
            const Color color = (level == 0u) ? read[x] : square_mean(from, x << level, y << level, level);
            if ((color >= 0xff000000u) && (over.opacity == 255u))
            {
                to[x] = color;
            }
            else if (ALPHA_OF(color) != 0u)
            {
                const Color tinted = (over.tint != 0u)
                                         ? ((pixel_mixed(color, over.tint, 0.5f) & 0xffffffu) | (color & 0xff000000u))
                                         : color;
                to[x] = pixel_over(to[x], tinted, REDDO2D_BLEND_NORMAL, over.opacity);
            }
        }
    }
}

// The frame put over the picture, block by block. A block with no pixel costs nothing, and thus the size of the canvas
// does not count
static int frame_put(const Studio *studio, const ViewPicture *picture, unsigned int frame, const PixelLive *live,
                     CanvasOver over)
{
    const PixelSprite *const sprite = studio_sprite(studio);
    PixelPlain *const block = pixel_plain_work(PIXEL_BLOCK, PIXEL_BLOCK);
    if (block == EMBED_NULL)
    {
        return 0;
    }
    const Rect box = picture->box;
    for (int y = box.y; y < (box.y + box.height); y += (int)PIXEL_BLOCK)
    {
        for (int x = box.x; x < (box.x + box.width); x += (int)PIXEL_BLOCK)
        {
            const Rect place = pixel_rect_met((Rect){x, y, (int)PIXEL_BLOCK, (int)PIXEL_BLOCK}, box);
            if (pixel_frame_occupied(sprite, frame, live, place))
            {
                Raster out = {
                    .width = (unsigned int)place.width, .height = (unsigned int)place.height, .pixels = block->pixels};
                pixel_render(sprite, frame, live, PIXEL_NONE, &out, place);
                block_blended(picture, &out, place, over);
            }
        }
    }
    pixel_cell_free(block);
    return 1;
}

static int picture_drawn(const PixelWindow *window, ViewPicture *picture)
{
    const Studio *const studio = window->studio;
    const StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const sprite = studio_sprite(studio);
    pixel_bands_run(checkers_drawn, picture, picture->shown->height, BAND_LINES);
    // a play shows its frames alone
    const int onion = ((studio->show & STUDIO_SHOW_ONION) != 0u) && !window->play.on;
    int whole = 1;
    for (unsigned int by = onion ? studio->onion_before : 0u; by > 0u; by -= 1u)
    {
        if (doc->frame >= by)
        {
            whole =
                frame_put(studio, picture, doc->frame - by, EMBED_NULL,
                          (CanvasOver){studio->onion_opacity / by, (studio->onion_tint != 0u) ? TINT_BEFORE : 0u}) &&
                whole;
        }
    }
    for (unsigned int by = onion ? studio->onion_after : 0u; by > 0u; by -= 1u)
    {
        if ((doc->frame + by) < sprite->frames)
        {
            whole = frame_put(studio, picture, doc->frame + by, EMBED_NULL,
                              (CanvasOver){studio->onion_opacity / by, (studio->onion_tint != 0u) ? TINT_AFTER : 0u}) &&
                    whole;
        }
    }
    const PixelImage *const live = (studio->stroke.active != 0u) ? studio->stroke.live : studio->floating.live;
    const PixelLive put = {doc->layer, doc->frame, live};
    return frame_put(studio, picture, doc->frame, (live != EMBED_NULL) ? &put : EMBED_NULL, (CanvasOver){255u, 0u}) &&
           whole;
}

const ViewPicture *pixel_view_picture(const PixelWindow *window, Rect part, unsigned int level)
{
    const PixelSprite *const sprite = studio_sprite(window->studio);
    // whole blocks, so that a small scroll stays inside the picture
    const int block = (int)PIXEL_BLOCK;
    const int left = part.x - (part.x % block);
    const int top = part.y - (part.y % block);
    const Rect box = pixel_rect_met((Rect){left, top, ((((part.x + part.width) - left) + block - 1) / block) * block,
                                           (((part.y + part.height) - top + block - 1) / block) * block},
                                    (Rect){0, 0, (int)sprite->width, (int)sprite->height});
    if ((box.width <= 0) || (box.height <= 0))
    {
        return EMBED_NULL;
    }
    for (unsigned int at = 0u; at < VIEW_PICTURES; at += 1u)
    {
        const ViewPicture *const had = &s_view.picture[at];
        const Rect met = pixel_rect_met(had->box, box);
        if ((had->shown != EMBED_NULL) && (had->state == s_view.state) && (had->level == level) &&
            (met.width == box.width) && (met.height == box.height))
        {
            return had;
        }
    }
    ViewPicture *const picture = &s_view.picture[s_view.next];
    s_view.next = (s_view.next + 1u) % VIEW_PICTURES;
    const unsigned int more = (1u << level) - 1u;
    const unsigned int width = ((unsigned int)box.width + more) >> level;
    const unsigned int height = ((unsigned int)box.height + more) >> level;
    if ((picture->shown == EMBED_NULL) || (picture->shown->width != width) || (picture->shown->height != height))
    {
        pixel_cell_free(picture->shown);
        picture->shown = pixel_plain_kept(width, height);
    }
    picture->box = box;
    picture->level = level;
    picture->state = s_view.state;
    if ((picture->shown == EMBED_NULL) || !picture_drawn(window, picture))
    {
        pixel_cell_free(picture->shown);
        picture->shown = EMBED_NULL;
        return EMBED_NULL;
    }
    return picture;
}

void pixel_view_ended(void)
{
    for (unsigned int at = 0u; at < VIEW_PICTURES; at += 1u)
    {
        pixel_cell_free(s_view.picture[at].shown);
        s_view.picture[at] = (ViewPicture){0};
    }
}

// ---- the lines over the canvas ----

// the place in the window of the left edge of the pixel `across`, and of the top edge of the pixel `down`
static int edge_x(const StudioDoc *doc, int left, float across)
{
    return left + (int)arith_floor_f32(across * zoom_x(doc));
}

static int edge_y(const StudioDoc *doc, int top, float down)
{
    return top + (int)arith_floor_f32(down * zoom_y(doc));
}

// a dashed line of two colors along the edge, which shows on each ground
static void ant_drawn(PixelWindow *window, Rect edge)
{
    pixel_box_filled(window, edge, s_view.canvas, ANT_LIGHT);
    const Rect half = {edge.x, edge.y, (edge.width > 1) ? (edge.width / 2) : edge.width,
                       (edge.height > 1) ? (edge.height / 2) : edge.height};
    pixel_box_filled(window, half, s_view.canvas, ANT_DARK);
}

// the edges of the selection `mask` in the pixels `part`
static void part_edges_drawn(PixelWindow *window, const PixelImage *mask, Rect part)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    int left = 0;
    int top = 0;
    origin_read(doc, &left, &top);
    for (int y = part.y; y < (part.y + part.height); y += 1)
    {
        for (int x = part.x; x < (part.x + part.width); x += 1)
        {
            const int on = pixel_image_at(mask, x, y, 0u) != 0u;
            const int before = pixel_image_at(mask, x - 1, y, 0u) != 0u;
            const int over = pixel_image_at(mask, x, y - 1, 0u) != 0u;
            const int from_x = edge_x(doc, left, (float)x);
            const int from_y = edge_y(doc, top, (float)y);
            if (on != before)
            {
                ant_drawn(window, (Rect){from_x, from_y, 1, edge_y(doc, top, (float)y + 1.0f) - from_y});
            }
            if (on != over)
            {
                ant_drawn(window, (Rect){from_x, from_y, edge_x(doc, left, (float)x + 1.0f) - from_x, 1});
            }
        }
    }
}

// the edges of the selection `mask` in the pixels `seen`, past the blocks that have none
static void edges_drawn(PixelWindow *window, const PixelImage *mask, Rect seen)
{
    // the right and the bottom edge of the last pixel are the left and the top edge of the one after it
    const Rect whole = {seen.x, seen.y, seen.width + 1, seen.height + 1};
    const int block = (int)PIXEL_BLOCK;
    for (int y = whole.y - (whole.y % block); y < (whole.y + whole.height); y += block)
    {
        for (int x = whole.x - (whole.x % block); x < (whole.x + whole.width); x += block)
        {
            const Rect part = pixel_rect_met((Rect){x, y, block, block}, whole);
            if ((part.width > 0) && pixel_mask_edged(mask, part))
            {
                part_edges_drawn(window, mask, part);
            }
        }
    }
}

// lines each `step` pixels from `from` over the pixels `seen`
static void grid_drawn(PixelWindow *window, Rect seen, Rect grid, Rect place, Color color)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    int left = 0;
    int top = 0;
    origin_read(doc, &left, &top);
    if ((grid.width <= 0) || (grid.height <= 0) || (((float)grid.width * zoom_x(doc)) < PIXELS_ZOOM) ||
        (((float)grid.height * zoom_y(doc)) < PIXELS_ZOOM))
    {
        return;
    }
    const int first_x = seen.x - ((((seen.x - grid.x) % grid.width) + grid.width) % grid.width);
    const int first_y = seen.y - ((((seen.y - grid.y) % grid.height) + grid.height) % grid.height);
    for (int x = first_x; x <= (seen.x + seen.width); x += grid.width)
    {
        pixel_box_filled(window, (Rect){edge_x(doc, left, (float)x), place.y, 1, place.height}, place, color);
    }
    for (int y = first_y; y <= (seen.y + seen.height); y += grid.height)
    {
        pixel_box_filled(window, (Rect){place.x, edge_y(doc, top, (float)y), place.width, 1}, place, color);
    }
}

static void box_lined(PixelWindow *window, Rect box, Color color)
{
    pixel_box_filled(window, (Rect){box.x, box.y, box.width, 1}, s_view.canvas, color);
    pixel_box_filled(window, (Rect){box.x, box.y + box.height - 1, box.width, 1}, s_view.canvas, color);
    pixel_box_filled(window, (Rect){box.x, box.y, 1, box.height}, s_view.canvas, color);
    pixel_box_filled(window, (Rect){box.x + box.width - 1, box.y, 1, box.height}, s_view.canvas, color);
}

// the rectangle `box` of the sprite in the window
static Rect box_placed(const StudioDoc *doc, Rect box)
{
    int left = 0;
    int top = 0;
    origin_read(doc, &left, &top);
    const int x = edge_x(doc, left, (float)box.x);
    const int y = edge_y(doc, top, (float)box.y);
    return (Rect){x, y, edge_x(doc, left, (float)(box.x + box.width)) - x,
                  edge_y(doc, top, (float)(box.y + box.height)) - y};
}

// the place in the window of the point of the floating box at the shares `across` and `down` of its sides
static void float_point(const StudioDoc *doc, const PixelTurn *turn, float across, float down, int *x, int *y)
{
    int left = 0;
    int top = 0;
    origin_read(doc, &left, &top);
    const double angle = ((double)turn->angle * ARITH_PI) / 180.0;
    const double cosine = arith_cos(angle);
    const double sine = arith_sin(angle);
    const double off_x = (double)((across - turn->pivot_x) * turn->width);
    const double off_y = (double)((down - turn->pivot_y) * turn->height);
    const double at_x = (double)(turn->x + (turn->pivot_x * turn->width)) + (off_x * cosine) - (off_y * sine);
    const double at_y = (double)(turn->y + (turn->pivot_y * turn->height)) + (off_x * sine) + (off_y * cosine);
    *x = left + (int)arith_floor(at_x * (double)zoom_x(doc));
    *y = top + (int)arith_floor(at_y * (double)zoom_y(doc));
}

#define HANDLES 8u
// the handles of the floating box: the shares of its sides, and the sides that follow the pointer
static const struct
{
    float across;
    float down;
    unsigned int sides;
} s_handles[HANDLES] = {{0.0f, 0.0f, FLOAT_LEFT | FLOAT_TOP},     {0.5f, 0.0f, FLOAT_TOP},
                        {1.0f, 0.0f, FLOAT_RIGHT | FLOAT_TOP},    {1.0f, 0.5f, FLOAT_RIGHT},
                        {1.0f, 1.0f, FLOAT_RIGHT | FLOAT_BOTTOM}, {0.5f, 1.0f, FLOAT_BOTTOM},
                        {0.0f, 1.0f, FLOAT_LEFT | FLOAT_BOTTOM},  {0.0f, 0.5f, FLOAT_LEFT}};

static void float_drawn(PixelWindow *window)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    const PixelTurn *const turn = &window->studio->floating.turn;
    const int side = pixel_paged(window, HANDLE_SIDE);
    int x[HANDLES];
    int y[HANDLES];
    for (unsigned int at = 0u; at < HANDLES; at += 1u)
    {
        float_point(doc, turn, s_handles[at].across, s_handles[at].down, &x[at], &y[at]);
    }
    for (unsigned int at = 0u; at < HANDLES; at += 1u)
    {
        const unsigned int next = (at + 1u) % HANDLES;
        EMBED_CALL(raster_color_x_0.line, RasterColorX0Cfg, .raster = window->raster, .color = ANT_LIGHT, .x0 = x[at],
                   .y0 = y[at], .x1 = x[next], .y1 = y[next], .clip = s_view.canvas);
        const Rect box = {x[at] - (side / 2), y[at] - (side / 2), side, side};
        pixel_box_filled(window, box, s_view.canvas, ANT_LIGHT);
        box_lined(window, box, ANT_DARK);
    }
}

static int tool_brushes(unsigned int tool)
{
    return (tool == STUDIO_PENCIL) || (tool == STUDIO_ERASER) || (tool == STUDIO_BLUR) || (tool == STUDIO_JUMBLE) ||
           ((tool >= STUDIO_LINE) && (tool <= STUDIO_POLYGON));
}

// the pixels under the brush in the color that the stroke would put
static void brush_drawn(PixelWindow *window, const PixelSprite *sprite, Rect seen)
{
    const Studio *const studio = window->studio;
    const StudioDoc *const doc = studio_doc(studio);
    PixelCover cover = {0};
    if (!studio_brush_cover(studio, &cover, s_view.across, s_view.down))
    {
        return;
    }
    const Rect box = pixel_rect_met(cover.box, seen);
    const Color color = (studio->tool == STUDIO_ERASER) ? ANT_LIGHT : (studio->fore | 0xff000000u);
    for (int y = box.y; y < (box.y + box.height); y += 1)
    {
        for (int x = box.x; x < (box.x + box.width); x += 1)
        {
            if (pixel_image_at(cover.count, x, y, 0u) != 0u)
            {
                const Color shown = (cover.paint != EMBED_NULL)
                                        ? pixel_word_color(sprite, pixel_image_at(cover.paint, x, y, 0u))
                                        : color;
                pixel_box_filled(window, box_placed(doc, (Rect){x, y, 1, 1}), s_view.canvas, shown);
            }
        }
    }
    pixel_cover_free(&cover);
}

static void axes_drawn(PixelWindow *window, Rect place)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    int left = 0;
    int top = 0;
    origin_read(doc, &left, &top);
    if ((doc->symmetry & PIXEL_SYMMETRY_X) != 0u)
    {
        const int x = edge_x(doc, left, (float)doc->axis_x * 0.5f);
        pixel_box_filled(window, (Rect){x, place.y, 1, place.height}, s_view.canvas, AXIS_COLOR);
    }
    if ((doc->symmetry & PIXEL_SYMMETRY_Y) != 0u)
    {
        const int y = edge_y(doc, top, (float)doc->axis_y * 0.5f);
        pixel_box_filled(window, (Rect){place.x, y, place.width, 1}, s_view.canvas, AXIS_COLOR);
    }
}

static void slices_drawn(PixelWindow *window, const PixelSprite *sprite)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    for (unsigned int at = 0u; at < sprite->slices; at += 1u)
    {
        const PixelSlice slice = pixel_slice(sprite, at);
        const int later = ((at + 1u) < sprite->slices) && (pixel_slice(sprite, at + 1u).group == slice.group) &&
                          (pixel_slice(sprite, at + 1u).frame <= doc->frame);
        if ((slice.frame <= doc->frame) && !later)
        {
            const Rect box = box_placed(doc, slice.box);
            box_lined(window, box, SLICE_COLOR);
            pixel_text_drawn(window, (Rect){box.x + pixel_paged(window, 3), box.y, box.width, pixel_paged(window, 18)},
                             slice.name, SLICE_COLOR, s_view.canvas);
        }
    }
}

static void overs_drawn(PixelWindow *window, const PixelSprite *sprite, Rect place, Rect seen)
{
    const Studio *const studio = window->studio;
    const StudioDoc *const doc = studio_doc(studio);
    if ((studio->show & STUDIO_SHOW_PIXELS) != 0u)
    {
        grid_drawn(window, seen, (Rect){0, 0, 1, 1}, place, PIXELS_COLOR);
    }
    if ((studio->show & STUDIO_SHOW_GRID) != 0u)
    {
        grid_drawn(window, seen, sprite->grid, place, GRID_COLOR);
    }
    axes_drawn(window, place);
    if ((studio->show & STUDIO_SHOW_SLICES) != 0u)
    {
        slices_drawn(window, sprite);
    }
    if ((studio->show & STUDIO_SHOW_LAYER) != 0u)
    {
        const PixelCel cel = pixel_cel(sprite, doc->layer, doc->frame);
        if (cel.image != EMBED_NULL)
        {
            const Rect box = {cel.x, cel.y, (int)cel.image->width, (int)cel.image->height};
            box_lined(window, box_placed(doc, box), ANT_LIGHT);
        }
    }
    const int strokes = (studio->stroke.active != 0u) && studio_tool_selects(studio->stroke.tool);
    if (strokes && (studio->stroke.cover.count != EMBED_NULL))
    {
        edges_drawn(window, studio->stroke.cover.count, seen);
    }
    if (studio->floating.active != 0u)
    {
        float_drawn(window);
    }
    else if (!strokes && (sprite->mask != EMBED_NULL) && ((studio->show & STUDIO_SHOW_SELECTION) != 0u))
    {
        edges_drawn(window, sprite->mask, seen);
    }
}

// the canvas stretched into the window with its left top at `left`, `top`. The answer is its part in sight
static Rect canvas_stretched(PixelWindow *window, int left, int top)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    const PixelSprite *const sprite = studio_sprite(window->studio);
    const Rect whole = {left, top, edge_x(doc, 0, (float)sprite->width), edge_y(doc, 0, (float)sprite->height)};
    const Rect place = pixel_rect_met(whole, s_view.canvas);
    if ((place.width <= 0) || (place.height <= 0))
    {
        return (Rect){0, 0, 0, 0};
    }
    const double wide = (double)zoom_x(doc);
    const double high = (double)zoom_y(doc);
    // the smallest picture that still has a pixel for each one of the window, along the longer side of a pixel
    const float zoom = (float)((wide > high) ? wide : high);
    unsigned int level = 0u;
    while ((level < PIXEL_BLOCK_SHIFT) && ((zoom * (float)(2u << level)) <= 1.0f))
    {
        level += 1u;
    }
    // the pixels in sight, and one more on each side, which a stretch between two pixels reads
    const int from_x = (int)((double)(place.x - left) / wide) - 1;
    const int from_y = (int)((double)(place.y - top) / high) - 1;
    const Rect sight = {from_x, from_y, (int)((double)place.width / wide) + 4, (int)((double)place.height / high) + 4};
    const ViewPicture *const picture =
        pixel_view_picture(window, pixel_rect_met(sight, (Rect){0, 0, (int)sprite->width, (int)sprite->height}), level);
    if (picture == EMBED_NULL)
    {
        return (Rect){0, 0, 0, 0};
    }
    // a place of the picture in 16.16 is its place in the window over the zoom, from the left top of the picture on
    const double each = 65536.0 / (double)(1u << level);
    const double step_x = each / wide;
    const double step_y = each / high;
    PixelPlain *const shown = picture->shown;
    const Raster source = {.width = shown->width, .height = shown->height, .pixels = shown->pixels};
    (void)EMBED_CALL(raster_scale.stretched, RasterStretchedCfg, .target = window->raster, .source = &source,
                     .from_x = (embed_i32)(((double)(place.x - left) * step_x) - ((double)picture->box.x * each)),
                     .from_y = (embed_i32)(((double)(place.y - top) * step_y) - ((double)picture->box.y * each)),
                     .from_width = (embed_i32)((double)place.width * step_x),
                     .from_height = (embed_i32)((double)place.height * step_y), .place = place);
    return place;
}

// the canvas with its copies in the tiled mode, the brush, the lines over them and the preview
static void canvas_drawn(PixelWindow *window, const PixelSprite *sprite)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    const Rect canvas = s_view.canvas;
    int left = 0;
    int top = 0;
    origin_read(doc, &left, &top);
    const int wide = edge_x(doc, 0, (float)sprite->width);
    const int high = edge_y(doc, 0, (float)sprite->height);
    const int turns_x = ((doc->tiled & PIXEL_TILED_X) != 0u) ? 1 : 0;
    const int turns_y = ((doc->tiled & PIXEL_TILED_Y) != 0u) ? 1 : 0;
    for (int down = -turns_y; down <= turns_y; down += 1)
    {
        for (int across = -turns_x; across <= turns_x; across += 1)
        {
            if ((across != 0) || (down != 0))
            {
                (void)canvas_stretched(window, left + (across * wide), top + (down * high));
            }
        }
    }
    const Rect place = canvas_stretched(window, left, top);
    int first_x = 0;
    int first_y = 0;
    int last_x = 0;
    int last_y = 0;
    pixel_canvas_pixel(window, place.x, place.y, &first_x, &first_y);
    pixel_canvas_pixel(window, place.x + place.width - 1, place.y + place.height - 1, &last_x, &last_y);
    const Rect seen = {first_x, first_y, (last_x - first_x) + 1, (last_y - first_y) + 1};
    // the full preview has the picture alone
    if ((window->studio->show & STUDIO_SHOW_FULL) != 0u)
    {
        return;
    }
    const PixelSpot *const spot = pixel_view_spot(window, window->pointer.x, window->pointer.y);
    const int hovers = (spot != EMBED_NULL) && (spot->part == PIXEL_SPOT_CANVAS) && window->pointer.shown &&
                       (window->held == PIXEL_HELD_NONE) && !window->space;
    if (hovers && ((window->studio->show & STUDIO_SHOW_BRUSH) != 0u) && tool_brushes(window->studio->tool) &&
        (window->studio->floating.active == 0u))
    {
        brush_drawn(window, sprite, seen);
    }
    if ((place.width > 0) && ((window->studio->show & STUDIO_SHOW_EXTRAS) != 0u))
    {
        overs_drawn(window, sprite, place, seen);
    }
    if ((window->studio->show & STUDIO_SHOW_PREVIEW) != 0u)
    {
        pixel_preview_drawn(window, canvas);
    }
}

void pixel_view_drawn(PixelWindow *window)
{
    const Rect whole = window->frame.editor;
    pixel_box_filled(window, whole, whole, window->palette->well);
    pixel_panes_drawn(window, whole);
    const Rect canvas = pixel_canvas_place(window);
    StudioDoc *const doc = studio_doc(window->studio);
    const PixelSprite *const sprite = studio_sprite(window->studio);
    pixel_box_filled(window, canvas, canvas, window->palette->deep);
    if ((doc != EMBED_NULL) && (canvas.width > 0) && (canvas.height > 0))
    {
        if (doc->placed == 0u)
        {
            pixel_canvas_fitted(window);
            doc->placed = 1u;
        }
        // the pictures of the state before draw again
        s_view.state += window->stale ? 1u : 0u;
        window->stale = 0;
        pixel_spot_put(window, &(PixelSpot){.rect = canvas, .part = PIXEL_SPOT_CANVAS});
        canvas_drawn(window, sprite);
    }
    pixel_prompt_drawn(window, whole);
}

// ---- the spots ----

void pixel_spot_put(PixelWindow *window, const PixelSpot *spot)
{
    if (window->spots < PIXEL_SPOTS)
    {
        window->spot[window->spots] = *spot;
        window->spots += 1u;
    }
}

const PixelSpot *pixel_view_spot(const PixelWindow *window, int x, int y)
{
    unsigned int at = window->spots;
    while ((at > 0u) &&
           !EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = window->spot[at - 1u].rect, .x = x, .y = y))
    {
        at -= 1u;
    }
    return (at > 0u) ? &window->spot[at - 1u] : EMBED_NULL;
}

// ---- the pointer ----

// The hold of the floating pixels at x, y of the window: a handle, the inside, or the outside with the angle of the
// press
static void float_pressed(const PixelWindow *window, int x, int y)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    const PixelTurn *const turn = &window->studio->floating.turn;
    const int side = pixel_paged(window, HANDLE_SIDE);
    s_view.turn = *turn;
    s_view.float_held = 0u;
    for (unsigned int at = 0u; at < HANDLES; at += 1u)
    {
        int handle_x = 0;
        int handle_y = 0;
        float_point(doc, turn, s_handles[at].across, s_handles[at].down, &handle_x, &handle_y);
        if ((x >= (handle_x - side)) && (x <= (handle_x + side)) && (y >= (handle_y - side)) &&
            (y <= (handle_y + side)))
        {
            s_view.float_held = s_handles[at].sides;
            return;
        }
    }
    int middle_x = 0;
    int middle_y = 0;
    float_point(doc, turn, turn->pivot_x, turn->pivot_y, &middle_x, &middle_y);
    const Rect box = box_placed(doc, (Rect){(int)turn->x, (int)turn->y, (int)turn->width, (int)turn->height});
    const int inside = EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = box, .x = x, .y = y);
    s_view.angle_from =
        arith_atan2((double)(y - middle_y) / (double)zoom_y(doc), (double)(x - middle_x) / (double)zoom_x(doc));
    s_view.float_held = inside ? FLOAT_MOVE : FLOAT_TURN;
}

static void float_moved(PixelWindow *window, const Input *input)
{
    Studio *const studio = window->studio;
    const StudioDoc *const doc = studio_doc(studio);
    PixelTurn turn = s_view.turn;
    // whole pixels alone, and thus the floating pixels keep their shape
    const float across = arith_floor_f32(((float)(input->x - window->held_x) / zoom_x(doc)) + 0.5f);
    const float down = arith_floor_f32(((float)(input->y - window->held_y) / zoom_y(doc)) + 0.5f);
    if (s_view.float_held == FLOAT_TURN)
    {
        int middle_x = 0;
        int middle_y = 0;
        float_point(doc, &turn, turn.pivot_x, turn.pivot_y, &middle_x, &middle_y);
        const double angle = arith_atan2((double)(input->y - middle_y) / (double)zoom_y(doc),
                                         (double)(input->x - middle_x) / (double)zoom_x(doc));
        turn.angle += (float)(((angle - s_view.angle_from) * 180.0) / ARITH_PI);
        // whole degrees, as `transform` takes them, and steps of 15 with Shift
        const float step = ((input->mods & MOD_SHIFT) != 0u) ? 15.0f : 1.0f;
        turn.angle = arith_floor_f32((turn.angle / step) + 0.5f) * step;
    }
    if ((s_view.float_held & (FLOAT_MOVE | FLOAT_LEFT)) != 0u)
    {
        turn.x += across;
    }
    if ((s_view.float_held & (FLOAT_MOVE | FLOAT_TOP)) != 0u)
    {
        turn.y += down;
    }
    turn.width += ((s_view.float_held & FLOAT_RIGHT) != 0u) ? across : 0.0f;
    turn.width -= ((s_view.float_held & FLOAT_LEFT) != 0u) ? across : 0.0f;
    turn.height += ((s_view.float_held & FLOAT_BOTTOM) != 0u) ? down : 0.0f;
    turn.height -= ((s_view.float_held & FLOAT_TOP) != 0u) ? down : 0.0f;
    if ((turn.width >= 1.0f) && (turn.height >= 1.0f))
    {
        studio->floating.turn = turn;
        studio_float_drawn(studio);
    }
}

static unsigned int stroke_mods(const PixelWindow *window, const Input *input)
{
    return (input->mods & (MOD_ALT | MOD_CONTROL | MOD_SHIFT)) | (window->space ? STUDIO_MOD_SPACE : 0u);
}

// 1 where the press at a selected pixel takes the pixels up: with the move tool, or with a selection tool and no key
static int press_lifts(const PixelWindow *window, const PixelSprite *sprite, const Input *input)
{
    const Studio *const studio = window->studio;
    const int picks = (studio->tool == STUDIO_MOVE) ||
                      (studio_tool_selects(studio->tool) && ((input->mods & (MOD_SHIFT | MOD_CONTROL)) == 0u));
    return picks && (input->button == BUTTON_LEFT) && (sprite->mask != EMBED_NULL) &&
           (pixel_image_at(sprite->mask, s_view.across, s_view.down, 0u) != 0u);
}

static void canvas_pressed(PixelWindow *window, const Input *input)
{
    Studio *const studio = window->studio;
    const StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const sprite = studio_sprite(studio);
    window->play.on = 0;
    window->stale = 1;
    window->held_scroll_x = doc->scroll_x;
    window->held_scroll_y = doc->scroll_y;
    if ((input->button == BUTTON_MIDDLE) || window->space || (studio->tool == STUDIO_HAND))
    {
        window->held = PIXEL_HELD_SCROLL;
        return;
    }
    if (studio->tool == STUDIO_ZOOM)
    {
        const int by = (input->button == BUTTON_RIGHT) ? -1 : 1;
        pixel_canvas_zoomed(window, pixel_zoom_stepped(doc->zoom, by), input->x, input->y);
        window->held = PIXEL_HELD_OTHER;
        return;
    }
    pixel_canvas_pixel(window, input->x, input->y, &s_view.across, &s_view.down);
    if ((studio->floating.active == 0u) && press_lifts(window, sprite, input))
    {
        (void)studio_lifted(studio, (input->mods & MOD_ALT) != 0u);
        pixel_window_told(window);
    }
    if (studio->floating.active != 0u)
    {
        window->held = PIXEL_HELD_STROKE;
        float_pressed(window, input->x, input->y);
        return;
    }
    s_view.float_held = 0u;
    if (studio->tool == STUDIO_TEXT)
    {
        // the text goes where the press is, after the person typed it
        window->held = PIXEL_HELD_OTHER;
        pixel_prompt_opened(window, "insert-text");
        window->prompt.placed = 1;
        window->prompt.x = s_view.across;
        window->prompt.y = s_view.down;
        return;
    }
    window->held = PIXEL_HELD_STROKE;
    // Alt picks a color with a tool that paints
    const int picks = ((input->mods & MOD_ALT) != 0u) && tool_brushes(studio->tool);
    const unsigned int tool = studio->tool;
    studio->tool = picks ? STUDIO_EYEDROPPER : tool;
    studio->failed = 0u;
    studio->said = STUDIO_NONE;
    studio_pressed(studio, input->button, s_view.across, s_view.down, picks ? 0u : stroke_mods(window, input));
    studio->tool = tool;
    if (studio->failed == 0u)
    {
        pixel_macro_point(studio, input->button, s_view.across, s_view.down);
    }
    window->held = picks ? PIXEL_HELD_OTHER : PIXEL_HELD_STROKE;
    if (studio->failed != 0u)
    {
        pixel_window_told(window);
    }
}

void pixel_view_pressed(PixelWindow *window, const Input *input)
{
    const PixelSpot *const spot = pixel_view_spot(window, input->x, input->y);
    if ((window->held != PIXEL_HELD_NONE) || (spot == EMBED_NULL))
    {
        return;
    }
    window->button = input->button;
    window->held_x = input->x;
    window->held_y = input->y;
    window->held = PIXEL_HELD_OTHER;
    if (window->prompt.open && (spot->part != PIXEL_SPOT_PROMPT))
    {
        window->prompt.open = 0;
        return;
    }
    if (spot->part == PIXEL_SPOT_CANVAS)
    {
        canvas_pressed(window, input);
        return;
    }
    if (spot->part == PIXEL_SPOT_COMMAND)
    {
        (void)pixel_window_command(spot->command, EMBED_NULL, 0u, 1);
        return;
    }
    // a press can draw the list again, and thus the panes read a copy
    const PixelSpot pressed = *spot;
    pixel_panes_pressed(window, &pressed, input);
}

void pixel_view_moved(PixelWindow *window, const Input *input)
{
    StudioDoc *const doc = studio_doc(window->studio);
    if (doc == EMBED_NULL)
    {
        return;
    }
    const int across = s_view.across;
    const int down = s_view.down;
    pixel_canvas_pixel(window, input->x, input->y, &s_view.across, &s_view.down);
    const int moved = (across != s_view.across) || (down != s_view.down);
    if (window->held == PIXEL_HELD_SCROLL)
    {
        doc->scroll_x = window->held_scroll_x + (float)(input->x - window->held_x);
        doc->scroll_y = window->held_scroll_y + (float)(input->y - window->held_y);
        window->owed = 1;
    }
    else if ((window->held == PIXEL_HELD_CHANNEL) || (window->held == PIXEL_HELD_TIMELINE))
    {
        pixel_panes_moved(window, input);
    }
    else if (window->held == PIXEL_HELD_COLOR)
    {
        const PixelSpot *const spot = pixel_view_spot(window, input->x, input->y);
        if ((spot != EMBED_NULL) && ((spot->part == PIXEL_SPOT_SPECTRUM) || (spot->part == PIXEL_SPOT_COLORS)))
        {
            const PixelSpot pressed = *spot;
            pixel_panes_pressed(window, &pressed, input);
        }
    }
    else if (window->held == PIXEL_HELD_STROKE)
    {
        if (s_view.float_held != 0u)
        {
            float_moved(window, input);
        }
        else if (moved)
        {
            studio_moved(window->studio, s_view.across, s_view.down, stroke_mods(window, input));
            pixel_macro_point(window->studio, window->button, s_view.across, s_view.down);
        }
        window->stale = 1;
        window->owed = 1;
    }
    else if (moved)
    {
        // a stroke of many clicks follows the pointer with no button down
        if (window->studio->stroke.active != 0u)
        {
            studio_moved(window->studio, s_view.across, s_view.down, stroke_mods(window, input));
            window->stale = 1;
        }
        window->owed = 1;
    }
}

void pixel_view_released(PixelWindow *window, const Input *input)
{
    if ((window->held == PIXEL_HELD_NONE) || (input->button != window->button))
    {
        return;
    }
    if ((window->held == PIXEL_HELD_STROKE) && (s_view.float_held == 0u))
    {
        Studio *const studio = window->studio;
        pixel_canvas_pixel(window, input->x, input->y, &s_view.across, &s_view.down);
        studio_released(studio, s_view.across, s_view.down, stroke_mods(window, input));
        if ((studio->stroke.active != 0u) && (window->clicks > 1u))
        {
            studio_stroke_ended(studio);
        }
        // the clicks of a polygon are one stroke, and its line goes into the macro at its end
        if (studio->stroke.active == 0u)
        {
            pixel_macro_stroke(studio);
        }
        studio_settled(studio);
    }
    if ((window->held == PIXEL_HELD_CHANNEL) || (window->held == PIXEL_HELD_TIMELINE))
    {
        pixel_panes_released(window, input);
    }
    s_view.float_held = 0u;
    window->held = PIXEL_HELD_NONE;
    window->stale = 1;
}

void pixel_view_wheeled(PixelWindow *window, const Input *input)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    const PixelSpot *const spot = pixel_view_spot(window, input->x, input->y);
    if (spot == EMBED_NULL)
    {
        return;
    }
    const PixelSpot turned = *spot;
    if (turned.part != PIXEL_SPOT_CANVAS)
    {
        (void)pixel_panes_wheeled(window, &turned, input);
        return;
    }
    if ((doc == EMBED_NULL) || (input->rows == 0))
    {
        return;
    }
    if ((input->mods & MOD_CONTROL) != 0u)
    {
        (void)pixel_window_command((input->rows < 0) ? "brush-larger" : "brush-smaller", EMBED_NULL, 0u, 0);
    }
    else if ((input->mods & MOD_ALT) != 0u)
    {
        const int back = (input->mods & MOD_SHIFT) != 0u;
        const char *const next = back ? "background-next-color" : "foreground-next-color";
        const char *const previous = back ? "background-previous-color" : "foreground-previous-color";
        (void)pixel_window_command((input->rows < 0) ? previous : next, EMBED_NULL, 0u, 0);
    }
    else
    {
        pixel_canvas_zoomed(window, pixel_zoom_stepped(doc->zoom, (input->rows < 0) ? 1 : -1), input->x, input->y);
    }
}
