// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_edit_commands.c: the commands of the menu Edit. They are the history, the clipboard, the fills, the turns of
// the picture, and the filters. A filter works on each cel of the range
#include "pixel_command.h"

// the most weights of a convolution matrix, 9 by 9 of them, and the most points of a color curve
#define MATRIX_MOST 81u
#define CURVE_MOST 32u
// the outline of a circle, and the size of the words that the median reads
#define OUTLINE_CIRCLE 170
#define MEDIAN_SIDE 3

// a run that changes the canvas `to` of one cel, whose pixels are `from`
typedef int (*CanvasRun)(const PixelCommandCfg *args, const PixelFilter *filter, unsigned int layer);

// each cel of the range that takes pixels changed by `run`, as one state of the history
static int canvases_run(const PixelCommandCfg *args, CanvasRun run)
{
    Studio *const studio = args->studio;
    const StudioRange range = studio_range(studio);
    if (!pixel_words_good(args) || ((range.kind == STUDIO_RANGE_NONE) && !studio_paintable(studio)))
    {
        return 0;
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    int done = sprite != EMBED_NULL;
    for (unsigned int layer = range.layer_from; done && (layer <= range.layer_to); layer += 1u)
    {
        if ((pixel_layer(sprite, layer).type == PIXEL_LAYER_GROUP) || !pixel_layer_has(sprite, layer, PIXEL_EDITABLE))
        {
            continue;
        }
        for (unsigned int frame = range.frame_from; done && (frame <= range.frame_to); frame += 1u)
        {
            if (studio_linked_before(sprite, &range, layer, frame))
            {
                continue;
            }
            PixelImage *const from = pixel_cel_canvas(sprite, layer, frame);
            PixelImage *const to = (from != EMBED_NULL) ? pixel_image_copied(from) : EMBED_NULL;
            const PixelFilter filter = {
                sprite, from, to, PIXEL_CHANNEL_RED | PIXEL_CHANNEL_GREEN | PIXEL_CHANNEL_BLUE | PIXEL_CHANNEL_ALPHA};
            if ((to != EMBED_NULL) && !run(args, &filter, layer))
            {
                pixel_image_free(to);
                pixel_image_free(from);
                return 0;
            }
            done = studio_canvas_put(studio, sprite, layer, frame, to);
            pixel_image_free(from);
        }
    }
    return done;
}

// ---- the history ----

static int walked(const PixelCommandCfg *args)
{
    return studio_walked(args->studio, (args->what != 0u) ? 1 : -1);
}

static int state_gone(const PixelCommandCfg *args)
{
    const int at = pixel_word_number(args, 0u, 0);
    if (pixel_words_good(args) && (at >= 0))
    {
        studio_goto_state(args->studio, (unsigned int)at);
    }
    return pixel_words_good(args);
}

// ---- the clipboard ----

static int cleared_canvas(const PixelCommandCfg *args, const PixelFilter *filter, unsigned int layer)
{
    const PixelSprite *const sprite = filter->sprite;
    const embed_u32 empty = studio_empty_word(args->studio, sprite, layer);
    pixel_mask_put(sprite->mask, filter->to, empty);
    return 1;
}

static int cleared(const PixelCommandCfg *args)
{
    return canvases_run(args, cleared_canvas);
}

static int copied(const PixelCommandCfg *args)
{
    return studio_copied(args->studio, (int)args->what);
}

static int cut(const PixelCommandCfg *args)
{
    return studio_copied(args->studio, 0) && cleared(args);
}

// the cels of the clipboard put over those from the active cel on
static int range_pasted(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const PixelSprite *const from = studio->clip.sprite;
    const StudioRange range = studio->clip.range;
    const StudioDoc *const doc = studio_doc(studio);
    PixelSprite *const sprite = pixel_command_edit(args);
    int done = sprite != EMBED_NULL;
    const unsigned int frames = (range.frame_to - range.frame_from) + 1u;
    const unsigned int first = doc->frame;
    if (done && ((first + frames) > sprite->frames))
    {
        done = pixel_frames_opened(sprite, sprite->frames, (first + frames) - sprite->frames);
    }
    for (unsigned int at = range.layer_from; done && (at <= range.layer_to); at += 1u)
    {
        const unsigned int layer = doc->layer + (at - range.layer_from);
        if ((layer >= sprite->layers) || (pixel_layer(sprite, layer).type != PIXEL_LAYER_IMAGE) ||
            (pixel_layer(from, at).type == PIXEL_LAYER_GROUP))
        {
            continue;
        }
        for (unsigned int frame = 0u; done && (frame < frames); frame += 1u)
        {
            PixelImage *const canvas = pixel_cel_canvas(from, at, range.frame_from + frame);
            const Rect whole = {0, 0, (int)sprite->width, (int)sprite->height};
            PixelImage *const put =
                (canvas != EMBED_NULL) ? pixel_image_part(canvas, whole, pixel_clear_word(from)) : EMBED_NULL;
            if (put != EMBED_NULL)
            {
                pixel_words_colored(from, put);
                pixel_colors_worded(sprite, put);
            }
            pixel_image_free(canvas);
            PixelCel cel = pixel_cel(sprite, layer, first + frame);
            cel.link = 0u;
            pixel_cel_changed(sprite, layer, first + frame, &cel);
            done = pixel_canvas_filed(sprite, layer, first + frame, put);
        }
    }
    return done;
}

static int pasted(const PixelCommandCfg *args)
{
    const int x = pixel_word_number(args, 0u, 0);
    const int y = pixel_word_number(args, 1u, 0);
    if (!pixel_words_good(args))
    {
        return 0;
    }
    return (args->studio->clip.kind == STUDIO_CLIP_RANGE) ? range_pasted(args)
                                                          : studio_pasted(args->studio, x, y, args->count >= 2u);
}

static int pasted_layer(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    if (studio->clip.kind != STUDIO_CLIP_IMAGE)
    {
        return studio_refused(studio, STUDIO_SAY_CLIPBOARD_EMPTY, EMBED_NULL);
    }
    StudioDoc *const doc = studio_doc(studio);
    PixelSprite *const sprite = pixel_command_edit(args);
    if ((sprite == EMBED_NULL) || !pixel_layer_made(studio, sprite, PIXEL_LAYER_IMAGE, EMBED_NULL))
    {
        return 0;
    }
    PixelImage *image = pixel_image_copied(studio->clip.image);
    if (image != EMBED_NULL)
    {
        pixel_colors_worded(sprite, image);
        pixel_unmasked_put(studio->clip.mask, image, pixel_clear_word(sprite));
        image = pixel_image_whole(image);
    }
    if (image == EMBED_NULL)
    {
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    pixel_cel_put(sprite, doc->layer, doc->frame, image, studio->clip.x, studio->clip.y);
    return 1;
}

static int pasted_sprite(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    if (studio->clip.kind != STUDIO_CLIP_IMAGE)
    {
        return studio_refused(studio, STUDIO_SAY_CLIPBOARD_EMPTY, EMBED_NULL);
    }
    const PixelImage *const image = studio->clip.image;
    PixelSprite *const sprite = pixel_sprite_plain(image->width, image->height, PIXEL_RGB, 1u);
    if (sprite != EMBED_NULL)
    {
        pixel_preset(sprite, PIXEL_PRESET_DB32);
        pixel_cel_put(sprite, 0u, 0u, pixel_image_copied(image), 0, 0);
    }
    return pixel_sprite_shown(studio, sprite);
}

static int selection_sprite(const PixelCommandCfg *args)
{
    return studio_copied(args->studio, 1) && pasted_sprite(args);
}

// ---- the fills ----

// the pixels of the selection, or of the whole canvas; for a stroke, those at its edge alone
static int filled_canvas(const PixelCommandCfg *args, const PixelFilter *filter, unsigned int layer)
{
    const PixelSprite *const sprite = filter->sprite;
    const embed_u32 word = studio_word(sprite, layer, args->studio->fore);
    const int width = (int)filter->to->width;
    const int height = (int)filter->to->height;
    if (args->what == 0u)
    {
        pixel_mask_put(sprite->mask, filter->to, word);
        return 1;
    }
    if (sprite->mask == EMBED_NULL)
    {
        pixel_image_filled(filter->to, (Rect){0, 0, width, 1}, word);
        pixel_image_filled(filter->to, (Rect){0, height - 1, width, 1}, word);
        pixel_image_filled(filter->to, (Rect){0, 0, 1, height}, word);
        pixel_image_filled(filter->to, (Rect){width - 1, 0, 1, height}, word);
        return 1;
    }
    const unsigned int blocks = pixel_image_blocks(sprite->mask);
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        Rect place;
        (void)pixel_image_block(sprite->mask, at, &place);
        const int foot = pixel_mask_edged(sprite->mask, place) ? (place.y + place.height) : place.y;
        for (int y = place.y; y < foot; y += 1)
        {
            for (int x = place.x; x < (place.x + place.width); x += 1)
            {
                const int inside = pixel_masked(sprite, x - 1, y) && pixel_masked(sprite, x + 1, y) &&
                                   pixel_masked(sprite, x, y - 1) && pixel_masked(sprite, x, y + 1);
                if (pixel_masked(sprite, x, y) && !inside)
                {
                    pixel_image_put(filter->to, x, y, word);
                }
            }
        }
    }
    return 1;
}

static int filled(const PixelCommandCfg *args)
{
    return canvases_run(args, filled_canvas);
}

// ---- the turns ----

// the picture of the selection or of the cel turned about its middle, by the quarters of `what`, or flipped
static int turned(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    if (!studio_lifted(studio, 0))
    {
        return 0;
    }
    PixelTurn *const turn = &studio->floating.turn;
    const int quarters = args->what < PIXEL_RESHAPE_RIGHT ? 0 : (int)((args->what - PIXEL_RESHAPE_RIGHT) + 1u);
    turn->angle = 90.0f * (float)quarters;
    turn->flip_x = (args->what == PIXEL_RESHAPE_FLIP_X) ? 1u : 0u;
    turn->flip_y = (args->what == PIXEL_RESHAPE_FLIP_Y) ? 1u : 0u;
    turn->method = PIXEL_NEAREST;
    studio_float_drawn(studio);
    studio_float_landed(studio);
    return 1;
}

// the floating pixels with a new box and an angle, as a drag of their corners gives them
static int transformed(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const int x = pixel_word_number(args, 0u, 0);
    const int y = pixel_word_number(args, 1u, 0);
    const int width = pixel_word_number(args, 2u, 0);
    const int height = pixel_word_number(args, 3u, 0);
    const int angle = pixel_word_number(args, 4u, 0);
    if (!pixel_words_good(args))
    {
        return 0;
    }
    // the pixels that float already, as those of a paste, take the box in place of the selected ones
    if (studio->floating.active == 0u)
    {
        pixel_work_ended(studio);
    }
    if ((studio->floating.active == 0u) && !studio_lifted(studio, args->what != 0u))
    {
        return 0;
    }
    if (args->count == 0u)
    {
        return 1;
    }
    PixelTurn *const turn = &studio->floating.turn;
    turn->x = (float)x;
    turn->y = (float)y;
    turn->width = (width > 0) ? (float)width : turn->width;
    turn->height = (height > 0) ? (float)height : turn->height;
    turn->angle = (float)angle;
    studio_float_drawn(studio);
    studio_float_landed(studio);
    return 1;
}

#define MOVE_WORDS 0u
#define MOVE_LEFT 1u
#define MOVE_RIGHT 2u
#define MOVE_UP 3u
#define MOVE_DOWN 4u
// added to a way for a step of one cell of the grid
#define MOVE_GRID 8u

// The selected pixels moved by the words or by a step of `what`. They float after it, and thus the next step moves the
// same pixels and leaves those under them
static int mask_moved(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const Rect grid = studio_sprite(studio)->grid;
    const unsigned int way = args->what & ~MOVE_GRID;
    const int gridded = (args->what & MOVE_GRID) != 0u;
    const int wide = gridded ? ((grid.width > 0) ? grid.width : GRID_SIDE) : 1;
    const int high = gridded ? ((grid.height > 0) ? grid.height : GRID_SIDE) : 1;
    const int across = (way == MOVE_WORDS) ? pixel_word_number(args, 0u, 0)
                                           : (((way == MOVE_RIGHT) ? wide : 0) - ((way == MOVE_LEFT) ? wide : 0));
    const int down = (way == MOVE_WORDS) ? pixel_word_number(args, 1u, 0)
                                         : (((way == MOVE_DOWN) ? high : 0) - ((way == MOVE_UP) ? high : 0));
    if (!pixel_words_good(args))
    {
        return 0;
    }
    if (studio->floating.active == 0u)
    {
        pixel_work_ended(studio);
    }
    if ((studio->floating.active == 0u) && !studio_lifted(studio, 0))
    {
        return 0;
    }
    studio->floating.turn.x += (float)across;
    studio->floating.turn.y += (float)down;
    studio_float_drawn(studio);
    return 1;
}

// the picture moved round the sides of the canvas
static int shifted_canvas(const PixelCommandCfg *args, const PixelFilter *filter, unsigned int layer)
{
    (void)layer;
    const int width = (int)filter->to->width;
    const int height = (int)filter->to->height;
    const int across = ((pixel_word_number(args, 0u, 0) % width) + width) % width;
    const int down = ((pixel_word_number(args, 1u, 0) % height) + height) % height;
    // the four parts that the sides cut the picture into
    pixel_image_laid(filter->to, across, down, filter->from);
    pixel_image_laid(filter->to, across - width, down, filter->from);
    pixel_image_laid(filter->to, across, down - height, filter->from);
    pixel_image_laid(filter->to, across - width, down - height, filter->from);
    return 1;
}

static int shifted(const PixelCommandCfg *args)
{
    return canvases_run(args, shifted_canvas);
}

// ---- the filters ----

static int replaced_canvas(const PixelCommandCfg *args, const PixelFilter *filter, unsigned int layer)
{
    (void)layer;
    const Color from = pixel_word_color_read(args, 0u, args->studio->fore);
    const Color to = pixel_word_color_read(args, 1u, args->studio->back);
    const int tolerance = pixel_word_number(args, 2u, 0);
    pixel_filter_replaced(filter, from, to, (tolerance > 0) ? (unsigned int)tolerance : 0u);
    return pixel_words_good(args);
}

static int inverted_canvas(const PixelCommandCfg *args, const PixelFilter *filter, unsigned int layer)
{
    (void)args;
    (void)layer;
    PixelFilter colors = *filter;
    colors.channels = PIXEL_CHANNEL_RED | PIXEL_CHANNEL_GREEN | PIXEL_CHANNEL_BLUE;
    pixel_filter_inverted(&colors);
    return 1;
}

static int bright_canvas(const PixelCommandCfg *args, const PixelFilter *filter, unsigned int layer)
{
    (void)layer;
    pixel_filter_bright(filter, pixel_word_number(args, 0u, 0), pixel_word_number(args, 1u, 0));
    return pixel_words_good(args);
}

static int hue_canvas(const PixelCommandCfg *args, const PixelFilter *filter, unsigned int layer)
{
    (void)layer;
    pixel_filter_hue(filter, pixel_word_number(args, 0u, 0), pixel_word_number(args, 1u, 0),
                     pixel_word_number(args, 2u, 0), pixel_word_number(args, 3u, 0), 0u);
    return pixel_words_good(args);
}

static int curve_canvas(const PixelCommandCfg *args, const PixelFilter *filter, unsigned int layer)
{
    (void)layer;
    int points[2u * CURVE_MOST];
    const unsigned int count = (args->count < (2u * CURVE_MOST)) ? args->count : (2u * CURVE_MOST);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        points[at] = pixel_word_number(args, at, 0);
    }
    PixelFilter colors = *filter;
    colors.channels = PIXEL_CHANNEL_RED | PIXEL_CHANNEL_GREEN | PIXEL_CHANNEL_BLUE;
    pixel_filter_curve(&colors, points, count / 2u);
    return pixel_words_good(args);
}

static int outline_canvas(const PixelCommandCfg *args, const PixelFilter *filter, unsigned int layer)
{
    (void)layer;
    const Color color = pixel_word_color_read(args, 0u, args->studio->fore);
    const int inside = pixel_word_number(args, 1u, 0);
    const int matrix = pixel_word_number(args, 2u, OUTLINE_CIRCLE);
    // the matrix has 9 bits
    pixel_filter_outline(filter, color, (inside != 0) ? PIXEL_OUTLINE_INSIDE : PIXEL_OUTLINE_OUTSIDE,
                         (unsigned int)matrix & 511u);
    return pixel_words_good(args);
}

// the weights of a square matrix, row by row. The words after a whole square are the divisor and the bias
static int matrix_canvas(const PixelCommandCfg *args, const PixelFilter *filter, unsigned int layer)
{
    (void)layer;
    unsigned int side = 1u;
    while (((side + 2u) * (side + 2u) <= args->count) && ((side + 2u) * (side + 2u) <= MATRIX_MOST))
    {
        side += 2u;
    }
    int weights[MATRIX_MOST];
    for (unsigned int at = 0u; at < (side * side); at += 1u)
    {
        weights[at] = pixel_word_number(args, at, 0);
    }
    PixelFilter colors = *filter;
    colors.channels = PIXEL_CHANNEL_RED | PIXEL_CHANNEL_GREEN | PIXEL_CHANNEL_BLUE;
    pixel_filter_matrix(&colors, weights, side, pixel_word_number(args, side * side, 0),
                        pixel_word_number(args, (side * side) + 1u, 0));
    return pixel_words_good(args);
}

static int despeckled_canvas(const PixelCommandCfg *args, const PixelFilter *filter, unsigned int layer)
{
    (void)layer;
    const int width = pixel_word_number(args, 0u, MEDIAN_SIDE);
    const int height = pixel_word_number(args, 1u, width);
    pixel_filter_despeckled(filter, (width > 0) ? (unsigned int)width : 1u, (height > 0) ? (unsigned int)height : 1u);
    return pixel_words_good(args);
}

// the filters by the number of their command
static const CanvasRun s_filters[] = {replaced_canvas, inverted_canvas, bright_canvas, hue_canvas,
                                      curve_canvas,    outline_canvas,  matrix_canvas, despeckled_canvas};

static int filtered(const PixelCommandCfg *args)
{
    return canvases_run(args, s_filters[args->what]);
}

static const PixelCommand s_commands[] = {
    {"undo", 0u, 0u, walked, 0u},
    {"redo", 0u, 0u, walked, 1u},
    {"go-to-state", 1u, 0u, state_gone, 0u},
    {"cut", 0u, 0u, cut, 0u},
    {"copy", 0u, 0u, copied, 0u},
    {"copy-merged", 0u, 0u, copied, 1u},
    {"paste", 0u, 0u, pasted, 0u},
    {"paste-as-new-layer", 0u, 0u, pasted_layer, 0u},
    {"paste-as-new-sprite", 0u, PIXEL_COMMAND_FREE, pasted_sprite, 0u},
    {"new-sprite-from-selection", 0u, 0u, selection_sprite, 0u},
    {"delete", 0u, 0u, cleared, 0u},
    {"fill", 0u, 0u, filled, 0u},
    {"stroke", 0u, 0u, filled, 1u},
    {"rotate-180", 0u, 0u, turned, PIXEL_RESHAPE_HALF},
    {"rotate-90-cw", 0u, 0u, turned, PIXEL_RESHAPE_RIGHT},
    {"rotate-90-ccw", 0u, 0u, turned, PIXEL_RESHAPE_LEFT},
    {"flip-horizontal", 0u, 0u, turned, PIXEL_RESHAPE_FLIP_X},
    {"flip-vertical", 0u, 0u, turned, PIXEL_RESHAPE_FLIP_Y},
    {"transform", 0u, PIXEL_COMMAND_KEEPS, transformed, 0u},
    {"transform-copy", 0u, PIXEL_COMMAND_KEEPS, transformed, 1u},
    {"move-mask", 2u, PIXEL_COMMAND_KEEPS, mask_moved, MOVE_WORDS},
    {"move-mask-left", 0u, PIXEL_COMMAND_KEEPS | PIXEL_COMMAND_SELECTED, mask_moved, MOVE_LEFT},
    {"move-mask-left-grid", 0u, PIXEL_COMMAND_KEEPS | PIXEL_COMMAND_SELECTED, mask_moved, MOVE_LEFT | MOVE_GRID},
    {"move-mask-right", 0u, PIXEL_COMMAND_KEEPS | PIXEL_COMMAND_SELECTED, mask_moved, MOVE_RIGHT},
    {"move-mask-right-grid", 0u, PIXEL_COMMAND_KEEPS | PIXEL_COMMAND_SELECTED, mask_moved, MOVE_RIGHT | MOVE_GRID},
    {"move-mask-up", 0u, PIXEL_COMMAND_KEEPS | PIXEL_COMMAND_SELECTED, mask_moved, MOVE_UP},
    {"move-mask-up-grid", 0u, PIXEL_COMMAND_KEEPS | PIXEL_COMMAND_SELECTED, mask_moved, MOVE_UP | MOVE_GRID},
    {"move-mask-down", 0u, PIXEL_COMMAND_KEEPS | PIXEL_COMMAND_SELECTED, mask_moved, MOVE_DOWN},
    {"move-mask-down-grid", 0u, PIXEL_COMMAND_KEEPS | PIXEL_COMMAND_SELECTED, mask_moved, MOVE_DOWN | MOVE_GRID},
    {"shift", 2u, 0u, shifted, 0u},
    {"replace-color", 0u, 0u, filtered, 0u},
    {"invert-color", 0u, 0u, filtered, 1u},
    {"brightness-contrast", 2u, 0u, filtered, 2u},
    {"hue-saturation", 3u, 0u, filtered, 3u},
    {"color-curve", 4u, 0u, filtered, 4u},
    {"outline", 0u, 0u, filtered, 5u},
    {"convolution-matrix", 1u, 0u, filtered, 6u},
    {"despeckle", 0u, 0u, filtered, 7u},
};

const PixelCommandTable g_pixel_edit_commands = PIXEL_COMMANDS(s_commands);
