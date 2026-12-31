// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_canvas.c: the changes of the whole canvas of a sprite, and the layers merged. A change takes the canvas of each
// cel, and puts the changed one back. Thus a tilemap changes as an image does, and its tileset takes the new tiles
#include "pixel.h"

// the box `box` of a canvas of `width` by `height` after the change
static Rect box_changed(const PixelReshape *shape, Rect box, int width, int height)
{
    switch (shape->kind)
    {
    case PIXEL_RESHAPE_PART:
        return (Rect){box.x - shape->part.x, box.y - shape->part.y, box.width, box.height};
    case PIXEL_RESHAPE_FLIP_X:
        return (Rect){width - box.x - box.width, box.y, box.width, box.height};
    case PIXEL_RESHAPE_FLIP_Y:
        return (Rect){box.x, height - box.y - box.height, box.width, box.height};
    case PIXEL_RESHAPE_RIGHT:
        return (Rect){height - box.y - box.height, box.x, box.height, box.width};
    case PIXEL_RESHAPE_HALF:
        return (Rect){width - box.x - box.width, height - box.y - box.height, box.width, box.height};
    case PIXEL_RESHAPE_LEFT:
        return (Rect){box.y, width - box.x - box.width, box.height, box.width};
    default:
        return (Rect){(int)(((embed_i64)box.x * shape->part.width) / width),
                      (int)(((embed_i64)box.y * shape->part.height) / height),
                      (int)(((embed_i64)box.width * shape->part.width) / width),
                      (int)(((embed_i64)box.height * shape->part.height) / height)};
    }
}

static PixelImage *image_changed(const PixelSprite *sprite, const PixelReshape *shape, const PixelImage *image,
                                 embed_u32 outside, unsigned int method)
{
    switch (shape->kind)
    {
    case PIXEL_RESHAPE_PART:
        return pixel_image_part(image, shape->part, outside);
    case PIXEL_RESHAPE_FLIP_X:
        return pixel_image_flipped(image, 1, 0);
    case PIXEL_RESHAPE_FLIP_Y:
        return pixel_image_flipped(image, 0, 1);
    case PIXEL_RESHAPE_RIGHT:
        return pixel_image_turned(image, 1u);
    case PIXEL_RESHAPE_HALF:
        return pixel_image_turned(image, 2u);
    case PIXEL_RESHAPE_LEFT:
        return pixel_image_turned(image, 3u);
    default:
        // the caller gives sides above 0
        return pixel_scaled(sprite, image, (unsigned int)shape->part.width, (unsigned int)shape->part.height, method);
    }
}

static void sides_changed(PixelSprite *sprite, const PixelReshape *shape)
{
    const unsigned int width = sprite->width;
    const unsigned int height = sprite->height;
    const int turned = (shape->kind == PIXEL_RESHAPE_RIGHT) || (shape->kind == PIXEL_RESHAPE_LEFT);
    const int sized = (shape->kind == PIXEL_RESHAPE_PART) || (shape->kind == PIXEL_RESHAPE_SCALE);
    // the caller gives sides above 0
    sprite->width = sized ? (unsigned int)shape->part.width : (turned ? height : width);
    sprite->height = sized ? (unsigned int)shape->part.height : (turned ? width : height);
}

int pixel_canvas_filed(PixelSprite *sprite, unsigned int layer, unsigned int frame, PixelImage *canvas)
{
    canvas = pixel_image_whole(canvas);
    if (canvas == EMBED_NULL)
    {
        return 0;
    }
    if (pixel_layer(sprite, layer).type == PIXEL_LAYER_TILEMAP)
    {
        const int put = pixel_tiles_put(sprite, layer, frame, canvas, PIXEL_TILE_STACK);
        pixel_image_free(canvas);
        return put;
    }
    const embed_u32 clear = pixel_clear_word(sprite);
    const int background = (pixel_layer(sprite, layer).flags & PIXEL_BACKGROUND) != 0u;
    const Rect box =
        background ? (Rect){0, 0, (int)canvas->width, (int)canvas->height} : pixel_image_bounds(canvas, clear);
    PixelImage *const cut = (box.width != 0) ? pixel_image_part(canvas, box, clear) : EMBED_NULL;
    pixel_image_free(canvas);
    pixel_cel_put(sprite, layer, frame, cut, box.x, box.y);
    return (cut != EMBED_NULL) || (box.width == 0);
}

// whether an earlier cel of the layer has the link of this one, and thus its image already
static int link_done(const PixelSprite *sprite, unsigned int layer, unsigned int frame)
{
    const unsigned int link = pixel_cel(sprite, layer, frame).link;
    unsigned int at = 0u;
    while ((at < frame) && ((link == 0u) || (pixel_cel(sprite, layer, at).link != link)))
    {
        at += 1u;
    }
    return at < frame;
}

int pixel_reshaped(PixelSprite *sprite, const PixelReshape *shape)
{
    PixelSprite sides = *sprite;
    sides_changed(&sides, shape);
    if ((sides.width == 0u) || (sides.height == 0u) || (sides.width > PIXEL_SIDE) || (sides.height > PIXEL_SIDE))
    {
        return 0;
    }
    const unsigned int width = sprite->width;
    const unsigned int height = sprite->height;
    int done = 1;
    for (unsigned int layer = 0u; layer < sprite->layers; layer += 1u)
    {
        const int background = (pixel_layer(sprite, layer).flags & PIXEL_BACKGROUND) != 0u;
        for (unsigned int frame = 0u; done && (frame < sprite->frames); frame += 1u)
        {
            if ((pixel_cel(sprite, layer, frame).image == EMBED_NULL) || link_done(sprite, layer, frame))
            {
                continue;
            }
            sprite->width = width;
            sprite->height = height;
            PixelImage *const canvas = pixel_cel_canvas(sprite, layer, frame);
            PixelImage *const made =
                (canvas != EMBED_NULL)
                    ? image_changed(sprite, shape, canvas, background ? shape->back : pixel_clear_word(sprite),
                                    shape->method)
                    : EMBED_NULL;
            pixel_image_free(canvas);
            sprite->width = sides.width;
            sprite->height = sides.height;
            done = pixel_canvas_filed(sprite, layer, frame, made);
        }
    }
    if (done && (sprite->mask != EMBED_NULL))
    {
        PixelImage *const mask = image_changed(sprite, shape, sprite->mask, 0u, PIXEL_NEAREST);
        done = mask != EMBED_NULL;
        pixel_select_put(sprite, mask);
    }
    for (unsigned int at = 0u; at < sprite->slices; at += 1u)
    {
        PixelSlice slice = pixel_slice(sprite, at);
        const Rect box = slice.box;
        const PixelReshape inside = {.kind = shape->kind, .part = {0, 0, shape->part.width, shape->part.height}};
        const Rect pivot = {slice.pivot_x, slice.pivot_y, 1, 1};
        slice.box = box_changed(shape, box, (int)width, (int)height);
        if (shape->kind == PIXEL_RESHAPE_SCALE)
        {
            slice.center = box_changed(shape, slice.center, (int)width, (int)height);
            slice.pivot_x = box_changed(shape, pivot, (int)width, (int)height).x;
            slice.pivot_y = box_changed(shape, pivot, (int)width, (int)height).y;
        }
        else
        {
            slice.center = box_changed(&inside, slice.center, box.width, box.height);
            slice.pivot_x = box_changed(&inside, pivot, box.width, box.height).x;
            slice.pivot_y = box_changed(&inside, pivot, box.width, box.height).y;
        }
        pixel_slice_put(sprite, at, &slice);
    }
    sprite->width = sides.width;
    sprite->height = sides.height;
    for (unsigned int at = 0u; at < sprite->tilesets; at += 1u)
    {
        pixel_tileset_cleaned(sprite, at);
    }
    return done;
}

// ---- the layers merged ----

typedef struct
{
    const PixelSprite *sprite;
    unsigned int blend;
    unsigned int opacity;
} LayerOver;

// the words of the upper layer put over those of the lower one
static void layers_joined(void *context, embed_u32 *words, const embed_u32 *others, unsigned int count)
{
    // Explicit cast reads the context as the layers that the call gave
    const LayerOver *const over = (const LayerOver *)context;
    const embed_u32 clear = pixel_clear_word(over->sprite);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        if (others[at] != clear)
        {
            words[at] = pixel_color_word(over->sprite, pixel_over(pixel_word_color(over->sprite, words[at]),
                                                                  pixel_word_color(over->sprite, others[at]),
                                                                  over->blend, over->opacity));
        }
    }
}

int pixel_layer_merged(PixelSprite *sprite, unsigned int layer)
{
    const PixelLayer over = pixel_layer(sprite, layer);
    int done = 1;
    for (unsigned int frame = 0u; done && (frame < sprite->frames); frame += 1u)
    {
        const PixelCel top = pixel_cel(sprite, layer, frame);
        if (top.image == EMBED_NULL)
        {
            continue;
        }
        const unsigned int opacity = ((over.opacity * top.opacity) + 127u) / 255u;
        PixelImage *const above = pixel_cel_canvas(sprite, layer, frame);
        PixelImage *const below = pixel_cel_canvas(sprite, layer - 1u, frame);
        done = (above != EMBED_NULL) && (below != EMBED_NULL);
        if (done)
        {
            LayerOver put = {sprite, over.blend, opacity};
            pixel_image_joined(below, above, layers_joined, &put);
        }
        pixel_image_free(above);
        // the frames that shared the lower picture can differ from here on
        PixelCel under = pixel_cel(sprite, layer - 1u, frame);
        under.link = 0u;
        pixel_cel_changed(sprite, layer - 1u, frame, &under);
        done = pixel_canvas_filed(sprite, layer - 1u, frame, below) && done;
    }
    pixel_layers_closed(sprite, layer, 1u);
    return done;
}

int pixel_flattened(PixelSprite *sprite, const char *name)
{
    const unsigned int layers = sprite->layers;
    const unsigned int background = (layers != 0u) ? (pixel_layer(sprite, 0).flags & PIXEL_BACKGROUND) : 0u;
    // the new layer goes on top while the frames draw, and hidden until each has its picture
    if (!pixel_layers_opened(sprite, layers, 1u))
    {
        return 0;
    }
    PixelLayer flat = {.type = PIXEL_LAYER_IMAGE, .flags = PIXEL_EDITABLE | background, .opacity = 255u};
    pixel_name_put(flat.name, PIXEL_NAME, name);
    pixel_layer_put(sprite, layers, &flat);
    int done = 1;
    for (unsigned int frame = 0u; done && (frame < sprite->frames); frame += 1u)
    {
        PixelImage *const canvas = pixel_flat(sprite, frame);
        if (canvas != EMBED_NULL)
        {
            pixel_colors_worded(sprite, canvas);
        }
        done = pixel_canvas_filed(sprite, layers, frame, canvas);
    }
    pixel_layer_flagged(sprite, layers, PIXEL_VISIBLE, 0u);
    pixel_layers_closed(sprite, 0u, layers);
    return done;
}
