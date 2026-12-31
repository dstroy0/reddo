// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_layer_commands.c: the commands of the menu Layer. A command works on the layers of the range, or on the active
// one
#include "pixel_command.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "text/messages/messages.h"

// the message `id` with a number into the `room` bytes at `to`
static void name_numbered(char *to, unsigned int room, const char *id, unsigned int number)
{
    VerbaLinea line = mmgr_line_over(to, room);
    command_line_message_put(&(MessageCfg){.id = id,
                                           .out = &line,
                                           .number_names = (const char *const[]){"number"},
                                           .numbers = (const unsigned long long[]){number},
                                           .number_count = 1u});
    (void)mmgr_line_finish(&line);
}

void pixel_layer_first_named(PixelSprite *sprite)
{
    PixelLayer layer = pixel_layer(sprite, 0u);
    if ((sprite->layers == 1u) && (layer.name[0] == 0))
    {
        name_numbered(layer.name, PIXEL_NAME, "studio.name.layer", 1u);
        pixel_layer_put(sprite, 0u, &layer);
    }
}

// a new layer at the place `at`, with the level of the active one. It is the active one after that
static int layer_placed(Studio *studio, PixelSprite *sprite, unsigned int at, unsigned int type, const char *name)
{
    StudioDoc *const doc = studio_doc(studio);
    const unsigned int level = (sprite->layers != 0u) ? pixel_layer(sprite, doc->layer).level : 0u;
    if (!pixel_layers_opened(sprite, at, 1u))
    {
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    PixelLayer layer = pixel_layer(sprite, at);
    layer.type = type;
    layer.level = level;
    if (name != EMBED_NULL)
    {
        pixel_name_put(layer.name, PIXEL_NAME, name);
    }
    else
    {
        name_numbered(layer.name, PIXEL_NAME, "studio.name.layer", sprite->layers);
    }
    pixel_layer_put(sprite, at, &layer);
    doc->layer = at;
    // the new layer moves those that the selection counts
    doc->range = (StudioRange){0};
    return 1;
}

int pixel_layer_made(Studio *studio, PixelSprite *sprite, unsigned int type, const char *name)
{
    const unsigned int at = (sprite->layers != 0u) ? pixel_layer_end(sprite, studio_doc(studio)->layer) : 0u;
    return layer_placed(studio, sprite, at, type, name);
}

// a new layer under the active one
static int made_below(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    PixelSprite *const sprite = pixel_command_edit(args);
    return (sprite != EMBED_NULL) &&
           layer_placed(studio, sprite, (sprite->layers != 0u) ? studio_doc(studio)->layer : 0u, args->what,
                        (args->count != 0u) ? args->words[0] : EMBED_NULL);
}

static int made(const PixelCommandCfg *args)
{
    PixelSprite *const sprite = pixel_command_edit(args);
    return (sprite != EMBED_NULL) &&
           pixel_layer_made(args->studio, sprite, args->what, (args->count != 0u) ? args->words[0] : EMBED_NULL);
}

// a tilemap with its own empty tileset, whose tiles have the size of the words or of the grid
static int tilemap_made(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const Rect grid = studio_sprite(studio)->grid;
    const int width = pixel_word_number(args, 0u, (grid.width > 0) ? grid.width : GRID_SIDE);
    const int height = pixel_word_number(args, 1u, (grid.height > 0) ? grid.height : GRID_SIDE);
    if (!pixel_words_good(args) || (width <= 0) || (height <= 0))
    {
        return 0;
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    return (sprite != EMBED_NULL) && pixel_layer_made(studio, sprite, PIXEL_LAYER_IMAGE, EMBED_NULL) &&
           pixel_layer_tiled(sprite, studio_doc(studio)->layer, (unsigned int)width, (unsigned int)height);
}

// the selected pixels copied or moved to a layer of their own
static int layer_via(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    StudioDoc *const doc = studio_doc(studio);
    if (!studio_paintable(studio))
    {
        return 0;
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    const unsigned int from = doc->layer;
    PixelImage *const canvas = pixel_cel_canvas(sprite, from, doc->frame);
    PixelImage *const rest = (canvas != EMBED_NULL) ? pixel_image_copied(canvas) : EMBED_NULL;
    if (rest == EMBED_NULL)
    {
        pixel_image_free(canvas);
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    const embed_u32 empty = studio_empty_word(studio, sprite, from);
    pixel_mask_put(sprite->mask, rest, empty);
    pixel_unmasked_put(sprite->mask, canvas, pixel_clear_word(sprite));
    if (args->what == 0u)
    {
        pixel_image_free(rest);
    }
    else if (!studio_canvas_put(studio, sprite, from, doc->frame, rest))
    {
        pixel_image_free(canvas);
        return 0;
    }
    if (!pixel_layer_made(studio, sprite, PIXEL_LAYER_IMAGE, EMBED_NULL))
    {
        pixel_image_free(canvas);
        return 0;
    }
    return studio_canvas_put(studio, sprite, doc->layer, doc->frame, canvas);
}

static int layer_gone(const PixelCommandCfg *args, unsigned int layer)
{
    StudioDoc *const doc = studio_doc(args->studio);
    doc->layer = layer;
    doc->range = (StudioRange){0};
    return 1;
}

// the layer with the name of the first word, or its place from 0
static int selected(const PixelCommandCfg *args)
{
    const PixelSprite *const sprite = studio_sprite(args->studio);
    for (unsigned int layer = 0u; layer < sprite->layers; layer += 1u)
    {
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = pixel_layer(sprite, layer).name, .other = args->words[0],
                       .cap = PIXEL_NAME))
        {
            return layer_gone(args, layer);
        }
    }
    const int place = pixel_word_number(args, 0u, -1);
    if ((place < 0) || ((unsigned int)place >= sprite->layers))
    {
        return studio_refused(args->studio, STUDIO_SAY_LAYER_UNKNOWN, args->words[0]);
    }
    return layer_gone(args, (unsigned int)place);
}

static int stepped(const PixelCommandCfg *args)
{
    const unsigned int layers = studio_sprite(args->studio)->layers;
    const unsigned int layer = studio_doc(args->studio)->layer;
    return (layers == 0u) || layer_gone(args, (layer + ((args->what != 0u) ? 1u : (layers - 1u))) % layers);
}

// ---- the properties ----

#define SET_NAME 0u
#define SET_OPACITY 1u
#define SET_BLEND 2u
#define SET_VISIBLE 3u
#define SET_LOCK 4u
#define SET_CONTINUOUS 5u
#define SET_COLLAPSED 6u
// the opacity set to a count of quarters, from the first on
#define SET_QUARTER 7u
// the first of the flags, which can name their layer
#define SET_FLAGS SET_VISIBLE

static int set(const PixelCommandCfg *args)
{
    static const unsigned int s_flags[] = {
        0u, 0u, 0u, PIXEL_VISIBLE, PIXEL_EDITABLE, PIXEL_CONTINUOUS, PIXEL_COLLAPSED};
    Studio *const studio = args->studio;
    const unsigned int quarters = (args->what >= SET_QUARTER) ? ((args->what - SET_QUARTER) + 1u) : 0u;
    const unsigned int what = (quarters != 0u) ? SET_OPACITY : args->what;
    const unsigned int active = studio_doc(studio)->layer;
    const int opacity = (quarters != 0u) ? (int)((quarters * 255u) / 4u)
                                         : ((what == SET_OPACITY) ? pixel_word_number(args, 0u, 255) : 0);
    const unsigned int blend =
        (what == SET_BLEND) ? pixel_word_code(PIXEL_WORDS_BLEND, args->words[0], pixel_length(args->words[0])) : 0u;
    if (blend == PIXEL_NONE)
    {
        return studio_refused(studio, STUDIO_SAY_WORDS, args->words[0]);
    }
    const int place = (what >= SET_FLAGS) ? pixel_word_number(args, 0u, (int)active) : 0;
    if (!pixel_words_good(args) || (place < 0) || ((unsigned int)place >= studio_sprite(studio)->layers))
    {
        return 0;
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    if (what == SET_NAME)
    {
        PixelLayer named = pixel_layer(sprite, active);
        pixel_name_put(named.name, PIXEL_NAME, args->words[0]);
        pixel_layer_put(sprite, active, &named);
        return 1;
    }
    // a flag can name its layer, and the active layer stays as it is
    const int named = (what >= SET_FLAGS) && (args->count != 0u);
    const unsigned int first = named ? (unsigned int)place : active;
    const StudioRange range = named ? (StudioRange){.layer_from = first, .layer_to = first} : studio_range(studio);
    const unsigned int flag = s_flags[what];
    const unsigned int flags = ~pixel_layer(sprite, first).flags & flag;
    for (unsigned int layer = range.layer_from; layer <= range.layer_to; layer += 1u)
    {
        PixelLayer each = pixel_layer(sprite, layer);
        each.opacity = (what == SET_OPACITY) ? (unsigned int)((opacity > 255) ? 255 : ((opacity < 0) ? 0 : opacity))
                                             : each.opacity;
        each.blend = (what == SET_BLEND) ? blend : each.blend;
        each.flags = (each.flags & ~flag) | flags;
        pixel_layer_put(sprite, layer, &each);
    }
    return 1;
}

// ---- the layers changed ----

static int deleted(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const StudioRange range = studio_range(studio);
    PixelSprite *const sprite = pixel_command_edit(args);
    if ((sprite == EMBED_NULL) || (sprite->layers == 0u))
    {
        return (sprite == EMBED_NULL) ? 0 : studio_refused(studio, STUDIO_SAY_LAYER_NONE, EMBED_NULL);
    }
    const unsigned int end = pixel_layer_end(sprite, range.layer_to);
    pixel_layers_closed(sprite, range.layer_from, end - range.layer_from);
    studio_doc(studio)->layer = (range.layer_from != 0u) ? (range.layer_from - 1u) : 0u;
    studio_doc(studio)->range = (StudioRange){0};
    return 1;
}

// the color that goes under the pixels of a layer that becomes the background
typedef struct
{
    const PixelSprite *sprite;
    Color color;
} BackgroundUnder;

static void words_grounded(void *context, embed_u32 *words, unsigned int count)
{
    // Explicit cast reads the context as the color that the call gave
    const BackgroundUnder *const under = (const BackgroundUnder *)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const Color color = pixel_over(under->color, pixel_word_color(under->sprite, words[at]), 0u, 255u);
        words[at] = pixel_color_word(under->sprite, color);
    }
}

static int background_made(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    StudioDoc *const doc = studio_doc(studio);
    if (!studio_paintable(studio))
    {
        return 0;
    }
    const PixelSprite *const before = studio_sprite(studio);
    if ((pixel_layer(before, doc->layer).type != PIXEL_LAYER_IMAGE) ||
        ((pixel_layer(before, 0).flags & PIXEL_BACKGROUND) != 0u))
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_TYPE, pixel_layer(before, doc->layer).name);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if ((sprite == EMBED_NULL) || !pixel_layers_moved(sprite, doc->layer, 0u, 0u))
    {
        return 0;
    }
    doc->layer = 0u;
    int done = 1;
    for (unsigned int frame = 0u; done && (frame < sprite->frames); frame += 1u)
    {
        PixelImage *const canvas = pixel_cel_canvas(sprite, 0u, frame);
        if (canvas != EMBED_NULL)
        {
            BackgroundUnder under = {sprite, studio->back | 0xff000000u};
            pixel_image_mapped(canvas, words_grounded, &under);
        }
        pixel_layer_flagged(sprite, 0u, PIXEL_BACKGROUND, 0u);
        done = pixel_canvas_filed(sprite, 0u, frame, canvas);
    }
    return done;
}

static int background_freed(const PixelCommandCfg *args)
{
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    pixel_layer_flagged(sprite, studio_doc(args->studio)->layer, 0u, PIXEL_BACKGROUND);
    return 1;
}

static int tiled(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const unsigned int layer = studio_doc(studio)->layer;
    const PixelSprite *const before = studio_sprite(studio);
    const int to_tiles = args->what != 0u;
    if ((before->layers == 0u) ||
        (pixel_layer(before, layer).type != (to_tiles ? PIXEL_LAYER_IMAGE : PIXEL_LAYER_TILEMAP)))
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_TYPE,
                              (before->layers != 0u) ? pixel_layer(before, layer).name : "");
    }
    const int width = pixel_word_number(args, 0u, (before->grid.width > 0) ? before->grid.width : 16);
    const int height = pixel_word_number(args, 1u, (before->grid.height > 0) ? before->grid.height : 16);
    if (!pixel_words_good(args) || (width <= 0) || (height <= 0))
    {
        return 0;
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    return (sprite != EMBED_NULL) &&
           (to_tiles ? pixel_layer_tiled(sprite, layer, (unsigned int)width, (unsigned int)height)
                     : pixel_layer_untiled(sprite, layer));
}

// the selected layers, or the active one, with the groups among them whole: the first, and in `end` the one after them
static unsigned int layers_ranged(const Studio *studio, unsigned int *end)
{
    const PixelSprite *const sprite = studio_sprite(studio);
    const StudioDoc *const doc = studio_doc(studio);
    const int ranged = doc->range.kind == STUDIO_RANGE_LAYERS;
    const unsigned int from = ranged ? doc->range.layer_from : doc->layer;
    const unsigned int last = ranged ? doc->range.layer_to : doc->layer;
    unsigned int at = from;
    while (at <= last)
    {
        at = pixel_layer_end(sprite, at);
    }
    *end = at;
    return from;
}

// the level that a layer gets before the layer `place`
static unsigned int layer_level(const PixelSprite *sprite, unsigned int place)
{
    return (place < sprite->layers) ? pixel_layer(sprite, place).level : 0u;
}

// The selected layers, or the active one, once more. With `what` 1 they go to the place of the first word, else over
// themselves
static int duplicated(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const before = studio_sprite(studio);
    if (before->layers == 0u)
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_NONE, EMBED_NULL);
    }
    unsigned int end = 0u;
    const unsigned int from = layers_ranged(studio, &end);
    const unsigned int count = end - from;
    const int to = pixel_word_number(args, 0u, (int)end);
    if (!pixel_words_good(args) || (to < 0) || ((unsigned int)to > before->layers))
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_UNKNOWN, args->words[0]);
    }
    const unsigned int place = (unsigned int)to;
    const unsigned int first = pixel_layer(before, from).level;
    const unsigned int level = (args->what == 0u) ? first : layer_level(before, place);
    PixelSprite *const sprite = pixel_command_edit(args);
    if ((sprite == EMBED_NULL) || !pixel_layers_opened(sprite, place, count))
    {
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        // the new layers move those over them
        const unsigned int old = from + at;
        const unsigned int source = (old >= place) ? (old + count) : old;
        PixelLayer layer = pixel_layer(sprite, source);
        layer.flags &= ~PIXEL_BACKGROUND;
        // no layer of the range lies outside the first one by its level
        layer.level = (layer.level > first) ? (level + (layer.level - first)) : level;
        pixel_layer_put(sprite, place + at, &layer);
        for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
        {
            const PixelCel cel = pixel_cel(sprite, source, frame);
            (void)pixel_image_held(cel.image);
            pixel_cel_changed(sprite, place + at, frame, &cel);
        }
    }
    doc->layer = place;
    doc->range = (StudioRange){0};
    return 1;
}

static int merged(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const before = studio_sprite(studio);
    if ((before->layers < 2u) || (doc->layer == 0u) || (pixel_layer(before, doc->layer).type == PIXEL_LAYER_GROUP) ||
        (pixel_layer(before, doc->layer - 1u).type == PIXEL_LAYER_GROUP))
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_TYPE,
                              (before->layers != 0u) ? pixel_layer(before, doc->layer).name : "");
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    const int done = (sprite != EMBED_NULL) && pixel_layer_merged(sprite, doc->layer);
    doc->layer -= done ? 1u : 0u;
    doc->range = (StudioRange){0};
    return done;
}

static int flattened(const PixelCommandCfg *args)
{
    PixelSprite *const sprite = pixel_command_edit(args);
    char name[PIXEL_NAME];
    name_numbered(name, PIXEL_NAME, "studio.name.layer", 1u);
    studio_doc(args->studio)->layer = 0u;
    studio_doc(args->studio)->range = (StudioRange){0};
    return (sprite != EMBED_NULL) && pixel_flattened(sprite, name);
}

// the selected layers, or the active one, moved to the place of the first word. They go inside the group of the layer
// that was there
static int moved(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    StudioDoc *const doc = studio_doc(studio);
    const int to = pixel_word_number(args, 0u, 0);
    const PixelSprite *const before = studio_sprite(studio);
    if (!pixel_words_good(args) || (to < 0) || ((unsigned int)to > before->layers) || (before->layers == 0u))
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_UNKNOWN, args->words[0]);
    }
    const unsigned int place = (unsigned int)to;
    const unsigned int level = layer_level(before, place);
    unsigned int end = 0u;
    const unsigned int from = layers_ranged(studio, &end);
    // a layer has no place inside itself
    if ((place > from) && (place < end))
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_UNKNOWN, args->words[0]);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    // On the way up each layer goes from the place of the first one, and on the way down each from the next place
    const int up = place > from;
    unsigned int at = from;
    unsigned int down = place;
    int done = sprite != EMBED_NULL;
    for (unsigned int gone = 0u; done && (gone < (end - from));)
    {
        const unsigned int count = pixel_layer_end(sprite, at) - at;
        done = pixel_layers_moved(sprite, at, down, level);
        at += up ? 0u : count;
        down += up ? 0u : count;
        gone += count;
    }
    doc->layer = !done ? doc->layer : (up ? (place - (end - from)) : place);
    if (done && (doc->range.kind == STUDIO_RANGE_LAYERS))
    {
        doc->range.layer_from = doc->layer;
        doc->range.layer_to = doc->layer + (end - from) - 1u;
    }
    return done;
}

static const PixelCommand s_commands[] = {
    {"new-layer", 0u, 0u, made, PIXEL_LAYER_IMAGE},
    {"new-layer-below", 0u, 0u, made_below, PIXEL_LAYER_IMAGE},
    {"new-group", 0u, 0u, made, PIXEL_LAYER_GROUP},
    {"new-tilemap-layer", 0u, 0u, tilemap_made, 0u},
    {"layer-via-copy", 0u, 0u, layer_via, 0u},
    {"layer-via-cut", 0u, 0u, layer_via, 1u},
    {"select-layer", 1u, 0u, selected, 0u},
    {"next-layer", 0u, 0u, stepped, 1u},
    {"previous-layer", 0u, 0u, stepped, 0u},
    {"layer-name", 1u, 0u, set, SET_NAME},
    {"layer-opacity", 1u, 0u, set, SET_OPACITY},
    {"layer-opacity-25", 0u, 0u, set, SET_QUARTER},
    {"layer-opacity-50", 0u, 0u, set, SET_QUARTER + 1u},
    {"layer-opacity-75", 0u, 0u, set, SET_QUARTER + 2u},
    {"layer-opacity-100", 0u, 0u, set, SET_QUARTER + 3u},
    {"layer-blend-mode", 1u, 0u, set, SET_BLEND},
    {"toggle-visibility", 0u, 0u, set, SET_VISIBLE},
    {"toggle-lock", 0u, 0u, set, SET_LOCK},
    {"toggle-continuous", 0u, 0u, set, SET_CONTINUOUS},
    {"toggle-group", 0u, 0u, set, SET_COLLAPSED},
    {"delete-layer", 0u, 0u, deleted, 0u},
    {"background-from-layer", 0u, 0u, background_made, 0u},
    {"layer-from-background", 0u, 0u, background_freed, 0u},
    {"convert-to-tilemap", 0u, 0u, tiled, 1u},
    {"convert-to-layer", 0u, 0u, tiled, 0u},
    {"duplicate-layer", 0u, 0u, duplicated, 0u},
    {"copy-layer", 1u, 0u, duplicated, 1u},
    {"merge-down", 0u, 0u, merged, 0u},
    {"flatten", 0u, 0u, flattened, 0u},
    {"move-layer", 1u, 0u, moved, 0u},
};

const PixelCommandTable g_pixel_layer_commands = PIXEL_COMMANDS(s_commands);
