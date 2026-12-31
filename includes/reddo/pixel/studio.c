// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio.c: the open sprites of the studio and their history. A state of the history is a whole sprite, whose images it
// shares with the states beside it
#include "studio.h"

#include "cellularum_laboro/cellularum_laboro.h"

// the most bytes of the states of one sprite, which drops its first states past them
#define STUDIO_HISTORY_BYTES (512ULL << 20u)

void studio_say(Studio *studio, unsigned int say, const char *name)
{
    studio->said = say;
    studio->said_edit = STUDIO_NONE;
    studio->said_name[0] = '\0';
    if (name != EMBED_NULL)
    {
        pixel_name_put(studio->said_name, PIXEL_NAME, name);
    }
}

int studio_refused(Studio *studio, unsigned int say, const char *name)
{
    studio_say(studio, say, name);
    studio->failed = 1u;
    return 0;
}

StudioDoc *studio_doc(const Studio *studio)
{
    return (studio->active < studio->docs) ? studio->doc[studio->active] : EMBED_NULL;
}

PixelSprite *studio_sprite(const Studio *studio)
{
    const StudioDoc *const doc = studio_doc(studio);
    return (doc != EMBED_NULL) ? doc->state[doc->at].sprite : EMBED_NULL;
}

void studio_begun(Studio *studio)
{
    *studio = (Studio){.tool = STUDIO_PENCIL,
                       .fore = 0xff000000u,
                       .back = 0xffffffffu,
                       .color_from = PIXEL_NONE,
                       .color_to = PIXEL_NONE,
                       .onion_before = 1u,
                       .onion_after = 1u,
                       .onion_opacity = 96u,
                       .onion_tint = 1u,
                       .play_speed = 100u,
                       .seed = 0x2545f491u,
                       .show = STUDIO_SHOW_SELECTION | STUDIO_SHOW_BRUSH | STUDIO_SHOW_SLICES | STUDIO_SHOW_TIMELINE |
                               STUDIO_SHOW_GUIDES | STUDIO_SHOW_EXTRAS};
    studio_tool_begun(studio);
}

int studio_colors_ranged(const Studio *studio, unsigned int *from, unsigned int *to)
{
    const PixelSprite *const sprite = studio_sprite(studio);
    // the sprite can have fewer colors than the one of the selection
    if ((sprite == EMBED_NULL) || (studio->color_from == PIXEL_NONE) || (studio->color_to >= sprite->colors))
    {
        return 0;
    }
    *from = studio->color_from;
    *to = studio->color_to;
    return 1;
}

static void doc_free(StudioDoc *doc)
{
    for (unsigned int at = 0u; at < doc->count; at += 1u)
    {
        pixel_sprite_free(doc->state[at].sprite);
    }
    pixel_image_free(doc->mask_before);
    pixel_cell_free(doc->state);
    pixel_cell_free(doc);
}

void studio_ended(Studio *studio)
{
    studio_stroke_dropped(studio);
    studio_float_dropped(studio);
    while (studio->docs != 0u)
    {
        studio_closed(studio, studio->docs - 1u);
    }
    studio_clip_free(&studio->clip);
    for (unsigned int at = 0u; at < STUDIO_BRUSHES; at += 1u)
    {
        pixel_image_free(studio->slot[at].image);
    }
    for (unsigned int at = 0u; at < STUDIO_TOOLS; at += 1u)
    {
        pixel_image_free(studio->option[at].brush.image);
        studio->option[at].brush.image = EMBED_NULL;
    }
    pixel_cell_free(studio->stroke.point);
    studio->stroke.point = EMBED_NULL;
    (void)pixel_spares_released();
}

int studio_opened(Studio *studio, PixelSprite *sprite, const char *path, const char *name)
{
    StudioDoc *const doc = (studio->docs < STUDIO_DOCS) ? (StudioDoc *)pixel_cell(EMBED_SIZEOF(StudioDoc)) : EMBED_NULL;
    StudioState *const state =
        (doc != EMBED_NULL) ? (StudioState *)pixel_cell(STUDIO_STATES * EMBED_SIZEOF(StudioState)) : EMBED_NULL;
    if ((sprite == EMBED_NULL) || (state == EMBED_NULL))
    {
        pixel_sprite_free(sprite);
        pixel_cell_free(doc);
        return studio_refused(studio, STUDIO_SAY_DOCS, EMBED_NULL);
    }
    studio_stroke_ended(studio);
    studio_float_landed(studio);
    doc->state = state;
    doc->state[0].sprite = sprite;
    doc->state[0].label = STUDIO_EDIT_OPEN;
    doc->count = 1u;
    doc->saved = (path[0] != '\0') ? 0u : PIXEL_NONE;
    doc->tile_how = PIXEL_TILE_AUTO;
    doc->tile = 1u;
    doc->axis_x = (int)sprite->width;
    doc->axis_y = (int)sprite->height;
    doc->zoom = 1.0f;
    studio->numbers += 1u;
    doc->number = studio->numbers;
    doc->layer = (sprite->layers != 0u) ? (sprite->layers - 1u) : 0u;
    pixel_name_put(doc->path, STUDIO_PATH, path);
    pixel_name_put(doc->name, PIXEL_TEXT, (path[0] != '\0') ? pixel_path_name(path) : name);
    studio->doc[studio->docs] = doc;
    studio->active = studio->docs;
    studio->docs += 1u;
    return 1;
}

void studio_closed(Studio *studio, unsigned int at)
{
    if (at >= studio->docs)
    {
        return;
    }
    if (at == studio->active)
    {
        studio_stroke_dropped(studio);
        studio_float_dropped(studio);
    }
    doc_free(studio->doc[at]);
    studio->docs -= 1u;
    for (unsigned int next = at; next < studio->docs; next += 1u)
    {
        studio->doc[next] = studio->doc[next + 1u];
    }
    studio->active -= ((studio->active > at) || ((studio->active == studio->docs) && (studio->active != 0u))) ? 1u : 0u;
}

int studio_changed(const StudioDoc *doc)
{
    return (doc->saved != doc->at) && ((doc->saved != PIXEL_NONE) || (doc->count > 1u));
}

// the first states dropped, until the others fit the bounds of a history
static void history_bound(StudioDoc *doc)
{
    unsigned long long bytes = 0ULL;
    for (unsigned int at = 0u; at < doc->count; at += 1u)
    {
        bytes += doc->state[at].bytes;
    }
    unsigned int drop = 0u;
    while (((doc->count - drop) > 2u) && ((bytes > STUDIO_HISTORY_BYTES) || ((doc->count - drop) >= STUDIO_STATES)))
    {
        bytes -= doc->state[drop].bytes;
        pixel_sprite_free(doc->state[drop].sprite);
        drop += 1u;
    }
    if (drop == 0u)
    {
        return;
    }
    doc->count -= drop;
    doc->at -= drop;
    for (unsigned int at = 0u; at < doc->count; at += 1u)
    {
        doc->state[at] = doc->state[at + drop];
    }
    // a sprite with no saved state in its history never looks saved again
    doc->saved = ((doc->saved != PIXEL_NONE) && (doc->saved >= drop)) ? (doc->saved - drop) : PIXEL_NONE;
}

PixelSprite *studio_edit(Studio *studio, unsigned int label)
{
    StudioDoc *const doc = studio_doc(studio);
    if (doc == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    studio_dropped(studio, doc->at + 1u);
    if (doc->at != 0u)
    {
        doc->state[doc->at - 1u].bytes = pixel_sprite_bytes(doc->state[doc->at - 1u].sprite);
    }
    history_bound(doc);
    PixelSprite *const made = pixel_sprite_copied(doc->state[doc->at].sprite);
    if (made == EMBED_NULL)
    {
        (void)studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
        return EMBED_NULL;
    }
    // an undo goes back to the cel that the edit began at
    doc->state[doc->at].layer = doc->layer;
    doc->state[doc->at].frame = doc->frame;
    StudioState *const state = &doc->state[doc->count];
    *state = (StudioState){.sprite = made, .layer = doc->layer, .frame = doc->frame};
    state->label = label;
    doc->at = doc->count;
    doc->count += 1u;
    return made;
}

void studio_dropped(Studio *studio, unsigned int count)
{
    StudioDoc *const doc = studio_doc(studio);
    if ((doc == EMBED_NULL) || (count == 0u))
    {
        return;
    }
    while (doc->count > count)
    {
        doc->count -= 1u;
        pixel_sprite_free(doc->state[doc->count].sprite);
        doc->state[doc->count] = (StudioState){0};
        doc->saved = (doc->saved == doc->count) ? PIXEL_NONE : doc->saved;
    }
    if (doc->at >= doc->count)
    {
        doc->at = doc->count - 1u;
        doc->layer = doc->state[doc->at].layer;
        doc->frame = doc->state[doc->at].frame;
        studio_settled(studio);
    }
}

void studio_goto_state(Studio *studio, unsigned int at)
{
    StudioDoc *const doc = studio_doc(studio);
    if ((doc == EMBED_NULL) || (at >= doc->count) || (at == doc->at))
    {
        return;
    }
    doc->at = at;
    doc->layer = doc->state[at].layer;
    doc->frame = doc->state[at].frame;
    studio_settled(studio);
}

int studio_walked(Studio *studio, int by)
{
    StudioDoc *const doc = studio_doc(studio);
    if ((doc == EMBED_NULL) || ((by < 0) && (doc->at == 0u)) || ((by > 0) && ((doc->at + 1u) >= doc->count)))
    {
        return studio_refused(studio, (by < 0) ? STUDIO_SAY_UNDO_NONE : STUDIO_SAY_REDO_NONE, EMBED_NULL);
    }
    studio_say(studio, (by < 0) ? STUDIO_SAY_UNDO : STUDIO_SAY_REDO, EMBED_NULL);
    studio->said_edit = doc->state[(by < 0) ? doc->at : (doc->at + 1u)].label;
    studio_goto_state(studio, (by < 0) ? (doc->at - 1u) : (doc->at + 1u));
    return 1;
}

void studio_settled(Studio *studio)
{
    StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const sprite = studio_sprite(studio);
    if (doc == EMBED_NULL)
    {
        return;
    }
    const unsigned int layer = (sprite->layers != 0u) ? (sprite->layers - 1u) : 0u;
    const unsigned int frame = sprite->frames - 1u;
    doc->layer = (doc->layer < layer) ? doc->layer : layer;
    doc->frame = (doc->frame < frame) ? doc->frame : frame;
    StudioRange *const range = &doc->range;
    if ((range->layer_from > layer) || (range->frame_from > frame))
    {
        *range = (StudioRange){0};
    }
    range->layer_to = (range->layer_to < layer) ? range->layer_to : layer;
    range->frame_to = (range->frame_to < frame) ? range->frame_to : frame;
}

int studio_paintable(Studio *studio)
{
    const StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const sprite = studio_sprite(studio);
    if ((doc == EMBED_NULL) || (sprite->layers == 0u))
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_NONE, EMBED_NULL);
    }
    const PixelLayer layer = pixel_layer(sprite, doc->layer);
    if (layer.type == PIXEL_LAYER_GROUP)
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_GROUP, layer.name);
    }
    if (!pixel_layer_has(sprite, doc->layer, PIXEL_VISIBLE))
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_HIDDEN, layer.name);
    }
    if (!pixel_layer_has(sprite, doc->layer, PIXEL_EDITABLE))
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_LOCKED, layer.name);
    }
    return 1;
}

StudioRange studio_range(const Studio *studio)
{
    const StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const sprite = studio_sprite(studio);
    StudioRange range = {0};
    if (doc == EMBED_NULL)
    {
        return range;
    }
    range = doc->range;
    if (range.kind == STUDIO_RANGE_NONE)
    {
        return (StudioRange){STUDIO_RANGE_NONE, doc->layer, doc->layer, doc->frame, doc->frame};
    }
    if (range.kind == STUDIO_RANGE_LAYERS)
    {
        range.frame_from = 0u;
        range.frame_to = sprite->frames - 1u;
    }
    if (range.kind == STUDIO_RANGE_FRAMES)
    {
        range.layer_from = 0u;
        range.layer_to = (sprite->layers != 0u) ? (sprite->layers - 1u) : 0u;
    }
    return range;
}

int studio_linked_before(const PixelSprite *sprite, const StudioRange *range, unsigned int layer, unsigned int frame)
{
    const unsigned int link = pixel_cel(sprite, layer, frame).link;
    for (unsigned int at = range->frame_from; (link != 0u) && (at < frame); at += 1u)
    {
        if (pixel_cel(sprite, layer, at).link == link)
        {
            return 1;
        }
    }
    return 0;
}

embed_u32 studio_word(const PixelSprite *sprite, unsigned int layer, Color color)
{
    const int background = (layer < sprite->layers) && ((pixel_layer(sprite, layer).flags & PIXEL_BACKGROUND) != 0u);
    return pixel_color_word(sprite, background ? (color | 0xff000000u) : color);
}

embed_u32 studio_empty_word(const Studio *studio, const PixelSprite *sprite, unsigned int layer)
{
    const int background = (layer < sprite->layers) && ((pixel_layer(sprite, layer).flags & PIXEL_BACKGROUND) != 0u);
    return background ? studio_word(sprite, layer, studio->back) : pixel_clear_word(sprite);
}

int studio_canvas_put(Studio *studio, PixelSprite *sprite, unsigned int layer, unsigned int frame, PixelImage *canvas)
{
    canvas = pixel_image_whole(canvas);
    if (canvas == EMBED_NULL)
    {
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    if (pixel_layer(sprite, layer).type == PIXEL_LAYER_TILEMAP)
    {
        const int put = pixel_tiles_put(sprite, layer, frame, canvas, studio_doc(studio)->tile_how);
        pixel_image_free(canvas);
        return put ? 1 : studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    const embed_u32 clear = pixel_clear_word(sprite);
    const PixelCel cel = pixel_cel(sprite, layer, frame);
    const Rect whole = {0, 0, (int)canvas->width, (int)canvas->height};
    PixelImage *merged = canvas;
    int left = 0;
    int top = 0;
    if (cel.image != EMBED_NULL)
    {
        const Rect old = {cel.x, cel.y, (int)cel.image->width, (int)cel.image->height};
        const Rect joined = pixel_rect_joined(old, whole);
        // the pixels of a cel past the sides of the sprite stay in it
        if ((joined.width != whole.width) || (joined.height != whole.height))
        {
            merged = pixel_image_part(cel.image,
                                      (Rect){joined.x - cel.x, joined.y - cel.y, joined.width, joined.height}, clear);
            left = joined.x;
            top = joined.y;
            if (merged != EMBED_NULL)
            {
                pixel_image_laid(merged, -left, -top, canvas);
                merged = pixel_image_whole(merged);
            }
            pixel_image_free(canvas);
            if (merged == EMBED_NULL)
            {
                return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
            }
        }
    }
    const int background = (pixel_layer(sprite, layer).flags & PIXEL_BACKGROUND) != 0u;
    const Rect box =
        background ? (Rect){0, 0, (int)merged->width, (int)merged->height} : pixel_image_bounds(merged, clear);
    if (box.width == 0)
    {
        pixel_image_free(merged);
        pixel_cel_put(sprite, layer, frame, EMBED_NULL, 0, 0);
        return 1;
    }
    // the canvas is work. Thus the cel takes a copy of its own, and a full canvas too
    PixelImage *const cut = pixel_image_part(merged, box, clear);
    pixel_image_free(merged);
    if (cut == EMBED_NULL)
    {
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    pixel_cel_put(sprite, layer, frame, cut, left + box.x, top + box.y);
    return 1;
}

void studio_recent_put(Studio *studio, const char *path)
{
    unsigned int at = 0u;
    while ((at < studio->recents) &&
           !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = studio->recent[at], .other = path, .cap = STUDIO_PATH))
    {
        at += 1u;
    }
    if (at == studio->recents)
    {
        studio->recents += (studio->recents < STUDIO_RECENT) ? 1u : 0u;
        at = studio->recents - 1u;
    }
    char kept[STUDIO_PATH];
    pixel_name_put(kept, STUDIO_PATH, path);
    for (; at > 0u; at -= 1u)
    {
        pixel_name_put(studio->recent[at], STUDIO_PATH, studio->recent[at - 1u]);
    }
    pixel_name_put(studio->recent[0], STUDIO_PATH, kept);
}

unsigned int studio_tag_at(const PixelSprite *sprite, unsigned int frame)
{
    // the shortest tag is the innermost one
    unsigned int best = PIXEL_NONE;
    for (unsigned int at = 0u; at < sprite->tags; at += 1u)
    {
        const PixelTag tag = pixel_tag(sprite, at);
        const int has = (frame >= tag.from) && (frame <= tag.to);
        if (has && ((best == PIXEL_NONE) ||
                    ((tag.to - tag.from) < (pixel_tag(sprite, best).to - pixel_tag(sprite, best).from))))
        {
            best = at;
        }
    }
    return best;
}

unsigned int studio_frame_next(const PixelSprite *sprite, unsigned int frame, unsigned int tag, int *way)
{
    const int tagged = tag < sprite->tags;
    const unsigned int from = tagged ? pixel_tag(sprite, tag).from : 0u;
    const unsigned int to = tagged ? pixel_tag(sprite, tag).to : (sprite->frames - 1u);
    const unsigned int direction = tagged ? pixel_tag(sprite, tag).direction : PIXEL_FORWARD;
    if (*way == 0)
    {
        *way = ((direction == PIXEL_REVERSE) || (direction == PIXEL_PING_PONG_REVERSE)) ? -1 : 1;
    }
    if ((from == to) || (frame < from) || (frame > to))
    {
        return (*way > 0) ? from : to;
    }
    const int bounces = (direction == PIXEL_PING_PONG) || (direction == PIXEL_PING_PONG_REVERSE);
    if (((*way > 0) && (frame == to)) || ((*way < 0) && (frame == from)))
    {
        if (!bounces)
        {
            return (*way > 0) ? from : to;
        }
        *way = -*way;
    }
    return (*way > 0) ? (frame + 1u) : (frame - 1u);
}
