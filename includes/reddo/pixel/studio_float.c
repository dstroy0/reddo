// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_float.c: the clipboard, and the pixels that float over a layer. The floating pixels keep their first image,
// and each change of their box or angle draws them from it again. Thus many small turns do not make them worse
#include "studio.h"

void studio_clip_free(StudioClip *clip)
{
    pixel_image_free(clip->image);
    pixel_image_free(clip->mask);
    pixel_sprite_free(clip->sprite);
    *clip = (StudioClip){0};
}

static void float_free(StudioFloat *floating)
{
    pixel_image_free(floating->image);
    pixel_image_free(floating->mask);
    pixel_image_free(floating->base);
    pixel_image_free(floating->live);
    pixel_image_free(floating->mask_live);
    *floating = (StudioFloat){0};
}

// the mask of the selection cut to `box`, or a mask of each pixel
static PixelImage *mask_cut(const PixelSprite *sprite, Rect box)
{
    return (sprite->mask != EMBED_NULL) ? pixel_image_part(sprite->mask, box, 0u)
                                        : pixel_image_made((unsigned int)box.width, (unsigned int)box.height, 1u);
}

static void mask_emptied(const Studio *studio, const PixelSprite *sprite, unsigned int layer, PixelImage *canvas)
{
    const embed_u32 empty = studio_empty_word(studio, sprite, layer);
    const embed_word count = (embed_word)canvas->width * canvas->height;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        const int masked = (sprite->mask == EMBED_NULL) || (sprite->mask->pixels[at] != 0u);
        canvas->pixels[at] = masked ? empty : canvas->pixels[at];
    }
}

void studio_float_drawn(Studio *studio)
{
    StudioFloat *const floating = &studio->floating;
    const PixelSprite *const sprite = studio_sprite(studio);
    if (floating->active == 0u)
    {
        return;
    }
    const embed_word bytes = (embed_word)floating->base->width * floating->base->height * EMBED_SIZEOF(embed_u32);
    pixel_copy(floating->live->pixels, floating->base->pixels, bytes);
    const embed_word count = (embed_word)floating->mask_live->width * floating->mask_live->height;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        floating->mask_live->pixels[at] = 0u;
    }
    pixel_turned(sprite, floating->image, floating->mask, &floating->turn, floating->live, floating->mask_live);
}

static int float_begun(Studio *studio, Rect box)
{
    StudioFloat *const floating = &studio->floating;
    const PixelSprite *const sprite = studio_sprite(studio);
    floating->live = (floating->base != EMBED_NULL) ? pixel_image_copied(floating->base) : EMBED_NULL;
    floating->mask_live = pixel_image_made(sprite->width, sprite->height, 0u);
    if ((floating->image == EMBED_NULL) || (floating->mask == EMBED_NULL) || (floating->live == EMBED_NULL) ||
        (floating->mask_live == EMBED_NULL))
    {
        float_free(floating);
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    floating->turn = (PixelTurn){.x = (float)box.x,
                                 .y = (float)box.y,
                                 .width = (float)box.width,
                                 .height = (float)box.height,
                                 .pivot_x = 0.5f,
                                 .pivot_y = 0.5f,
                                 .method = PIXEL_ROTSPRITE};
    floating->first = floating->turn;
    floating->active = 1u;
    studio_float_drawn(studio);
    return 1;
}

// the canvas of the active cel in a cell that stays while its pixels float
static PixelImage *canvas_kept(const Studio *studio)
{
    const StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const sprite = studio_sprite(studio);
    PixelImage *const canvas = pixel_image_made(sprite->width, sprite->height, 0u);
    if (canvas != EMBED_NULL)
    {
        pixel_cel_canvas_put(sprite, doc->layer, doc->frame, canvas);
    }
    return canvas;
}

int studio_lifted(Studio *studio, int copy)
{
    studio_stroke_ended(studio);
    studio_float_landed(studio);
    if (!studio_paintable(studio))
    {
        return 0;
    }
    StudioFloat *const floating = &studio->floating;
    const StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const sprite = studio_sprite(studio);
    PixelImage *const canvas = canvas_kept(studio);
    if (canvas == EMBED_NULL)
    {
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    Rect box = pixel_select_box(sprite);
    if (sprite->mask == EMBED_NULL)
    {
        box = pixel_image_bounds(canvas, pixel_clear_word(sprite));
    }
    if (box.width == 0)
    {
        pixel_image_free(canvas);
        return studio_refused(studio, STUDIO_SAY_CEL_EMPTY, EMBED_NULL);
    }
    floating->image = pixel_image_part(canvas, box, pixel_clear_word(sprite));
    floating->mask = mask_cut(sprite, box);
    if (!copy)
    {
        mask_emptied(studio, sprite, doc->layer, canvas);
    }
    floating->base = canvas;
    floating->pasted = copy ? 1u : 0u;
    floating->copied = floating->pasted;
    return float_begun(studio, box);
}

// the same turn made for the other cels of the range, each with its own pixels
static void range_turned(Studio *studio, PixelSprite *sprite, const PixelSprite *from, const PixelTurn *turn, Rect box)
{
    const StudioDoc *const doc = studio_doc(studio);
    const StudioRange range = studio_range(studio);
    for (unsigned int layer = range.layer_from; layer <= range.layer_to; layer += 1u)
    {
        if ((sprite->layer[layer].type != PIXEL_LAYER_IMAGE) || !pixel_layer_has(sprite, layer, PIXEL_EDITABLE))
        {
            continue;
        }
        for (unsigned int frame = range.frame_from; frame <= range.frame_to; frame += 1u)
        {
            const PixelCel *const cel = pixel_cel(from, layer, frame);
            const PixelCel *const active = pixel_cel(from, doc->layer, doc->frame);
            const int same =
                (layer == doc->layer) && ((frame == doc->frame) || ((cel->link != 0u) && (cel->link == active->link)));
            if (same || (cel->image == EMBED_NULL) || studio_linked_before(from, &range, layer, frame))
            {
                continue;
            }
            PixelImage *const canvas = pixel_cel_canvas(from, layer, frame);
            PixelImage *const image =
                (canvas != EMBED_NULL) ? pixel_image_part(canvas, box, pixel_clear_word(from)) : EMBED_NULL;
            PixelImage *const mask = mask_cut(from, box);
            if ((image != EMBED_NULL) && (mask != EMBED_NULL))
            {
                mask_emptied(studio, from, layer, canvas);
                pixel_turned(from, image, mask, turn, canvas, EMBED_NULL);
                (void)studio_canvas_put(studio, sprite, layer, frame, canvas);
            }
            else
            {
                pixel_image_free(canvas);
            }
            pixel_image_free(image);
            pixel_image_free(mask);
        }
    }
}

static int turn_same(const PixelTurn *one, const PixelTurn *other)
{
    return (one->x == other->x) && (one->y == other->y) && (one->width == other->width) &&
           (one->height == other->height) && (one->angle == other->angle) && (one->slant == other->slant) &&
           (one->flip_x == other->flip_x) && (one->flip_y == other->flip_y);
}

void studio_float_landed(Studio *studio)
{
    StudioFloat *const floating = &studio->floating;
    const StudioDoc *const doc = studio_doc(studio);
    if (floating->active == 0u)
    {
        return;
    }
    if ((floating->pasted == 0u) && turn_same(&floating->turn, &floating->first))
    {
        float_free(floating);
        return;
    }
    const PixelSprite *const from = studio_sprite(studio);
    const int masked = (from->mask != EMBED_NULL) || (floating->pasted != 0u);
    PixelSprite *const sprite =
        studio_edit(studio, (floating->pasted != 0u) ? STUDIO_EDIT_PASTE : STUDIO_EDIT_TRANSFORM);
    if (sprite != EMBED_NULL)
    {
        if ((floating->pasted == 0u) && (doc->range.kind != STUDIO_RANGE_NONE))
        {
            const PixelTurn *const first = &floating->first;
            range_turned(studio, sprite, from, &floating->turn,
                         (Rect){(int)first->x, (int)first->y, (int)first->width, (int)first->height});
        }
        (void)studio_canvas_put(studio, sprite, doc->layer, doc->frame, floating->live);
        floating->live = EMBED_NULL;
        if (masked)
        {
            pixel_select_put(sprite, pixel_image_held(floating->mask_live));
        }
    }
    float_free(floating);
}

void studio_float_dropped(Studio *studio)
{
    float_free(&studio->floating);
}

int studio_copied(Studio *studio, int merged)
{
    const StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const sprite = studio_sprite(studio);
    StudioClip *const clip = &studio->clip;
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    if ((doc->range.kind != STUDIO_RANGE_NONE) && (sprite->mask == EMBED_NULL) && !merged)
    {
        PixelSprite *const kept = pixel_sprite_copied(sprite);
        if (kept == EMBED_NULL)
        {
            return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
        }
        studio_clip_free(clip);
        clip->kind = STUDIO_CLIP_RANGE;
        clip->sprite = kept;
        clip->range = studio_range(studio);
        clip->range.kind = doc->range.kind;
        return 1;
    }
    if (!merged && ((sprite->layers == 0u) || (sprite->layer[doc->layer].type == PIXEL_LAYER_GROUP)))
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_EMPTY, EMBED_NULL);
    }
    PixelImage *const canvas =
        merged ? pixel_flat(sprite, doc->frame) : pixel_cel_canvas(sprite, doc->layer, doc->frame);
    if (canvas == EMBED_NULL)
    {
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    const embed_word count = (embed_word)canvas->width * canvas->height;
    for (embed_word at = 0u; !merged && (at < count); at += 1u)
    {
        canvas->pixels[at] = pixel_word_color(sprite, canvas->pixels[at]);
    }
    const Rect box = (sprite->mask != EMBED_NULL) ? pixel_select_box(sprite) : pixel_image_bounds(canvas, 0u);
    if (box.width == 0)
    {
        pixel_image_free(canvas);
        return studio_refused(studio, STUDIO_SAY_COPY_NONE, EMBED_NULL);
    }
    studio_clip_free(clip);
    clip->kind = STUDIO_CLIP_IMAGE;
    clip->image = pixel_image_part(canvas, box, 0u);
    clip->mask = mask_cut(sprite, box);
    clip->x = box.x;
    clip->y = box.y;
    pixel_image_free(canvas);
    if ((clip->image == EMBED_NULL) || (clip->mask == EMBED_NULL))
    {
        studio_clip_free(clip);
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    return 1;
}

int studio_pasted(Studio *studio, int x, int y, int placed)
{
    const StudioClip *const clip = &studio->clip;
    studio_stroke_ended(studio);
    studio_float_landed(studio);
    if (clip->kind != STUDIO_CLIP_IMAGE)
    {
        return studio_refused(studio, STUDIO_SAY_CLIPBOARD_EMPTY, EMBED_NULL);
    }
    if (!studio_paintable(studio))
    {
        return 0;
    }
    StudioFloat *const floating = &studio->floating;
    const PixelSprite *const sprite = studio_sprite(studio);
    floating->base = canvas_kept(studio);
    floating->image = pixel_image_copied(clip->image);
    floating->mask = pixel_image_held(clip->mask);
    const embed_word count =
        (floating->image != EMBED_NULL) ? ((embed_word)clip->image->width * clip->image->height) : 0u;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        floating->image->pixels[at] = pixel_color_word(sprite, floating->image->pixels[at]);
    }
    floating->pasted = 1u;
    const Rect box = {placed ? x : clip->x, placed ? y : clip->y, (int)clip->image->width, (int)clip->image->height};
    return float_begun(studio, box);
}
