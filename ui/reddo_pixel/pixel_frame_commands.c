// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_frame_commands.c: the commands of the menu Frame: the frames, their cels, and the tags. The frames count from 1
// in the words of a command, as the timeline shows them
#include "pixel_command.h"

#include "text/messages/messages.h"

#include "cellularum_laboro/cellularum_laboro.h"

// the most milliseconds of a frame in a file of Aseprite
#define DURATION_MOST 65535

// the word `at` as a frame, from 0, or `fallback`. A frame that the sprite does not have refuses the command
static unsigned int word_frame(const PixelCommandCfg *args, unsigned int at, unsigned int fallback)
{
    // a sprite has fewer frames than an int counts
    const int frame = pixel_word_number(args, at, (int)fallback + 1);
    if ((frame < 1) || ((unsigned int)frame > studio_sprite(args->studio)->frames))
    {
        (void)studio_refused(args->studio, STUDIO_SAY_NUMBER, (at < args->count) ? args->words[at] : args->name);
        return 0u;
    }
    return (unsigned int)frame - 1u;
}

// one frame more after the active one, with the pictures of the active one where `what` is 1
static int made(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    StudioDoc *const doc = studio_doc(studio);
    PixelSprite *const sprite = pixel_command_edit(args);
    if ((sprite == EMBED_NULL) || !pixel_frames_opened(sprite, doc->frame + 1u, 1u))
    {
        return 0;
    }
    const unsigned int from = doc->frame;
    pixel_duration_put(sprite, from + 1u, pixel_duration(sprite, from));
    for (unsigned int layer = 0u; layer < sprite->layers; layer += 1u)
    {
        PixelCel cel = pixel_cel(sprite, layer, from);
        const unsigned int flags = pixel_layer(sprite, layer).flags;
        const int linked = (flags & PIXEL_CONTINUOUS) != 0u;
        const int background = (flags & PIXEL_BACKGROUND) != 0u;
        if ((cel.image == EMBED_NULL) || ((args->what == 0u) && !background))
        {
            continue;
        }
        if (linked && (cel.link == 0u))
        {
            sprite->links += 1u;
            cel.link = sprite->links;
            pixel_cel_changed(sprite, layer, from, &cel);
        }
        PixelCel to = cel;
        to.image = pixel_image_held(cel.image);
        to.link = linked ? cel.link : 0u;
        pixel_cel_changed(sprite, layer, from + 1u, &to);
    }
    doc->frame = from + 1u;
    doc->range = (StudioRange){0};
    return 1;
}

// the cels of the range copied to the frame after it. `what` is 1 for a link to them
static int cels_copied(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    StudioDoc *const doc = studio_doc(studio);
    const StudioRange range = studio_range(studio);
    const unsigned int frames = (range.frame_to - range.frame_from) + 1u;
    if (studio_sprite(studio)->layers == 0u)
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_NONE, EMBED_NULL);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if ((sprite == EMBED_NULL) ||
        (((range.frame_to + frames) >= sprite->frames) &&
         !pixel_frames_opened(sprite, sprite->frames, (range.frame_to + frames + 1u) - sprite->frames)))
    {
        return 0;
    }
    for (unsigned int layer = range.layer_from; layer <= range.layer_to; layer += 1u)
    {
        for (unsigned int frame = range.frame_from; frame <= range.frame_to; frame += 1u)
        {
            PixelCel from = pixel_cel(sprite, layer, frame);
            PixelCel to = pixel_cel(sprite, layer, frame + frames);
            if ((args->what != 0u) && (from.image != EMBED_NULL) && (from.link == 0u))
            {
                sprite->links += 1u;
                from.link = sprite->links;
                pixel_cel_changed(sprite, layer, frame, &from);
            }
            pixel_image_free(to.image);
            to = from;
            to.image = (from.image != EMBED_NULL) ? pixel_image_held(from.image) : EMBED_NULL;
            to.link = (args->what != 0u) ? from.link : 0u;
            pixel_cel_changed(sprite, layer, frame + frames, &to);
        }
    }
    doc->frame = range.frame_from + frames;
    doc->range = (StudioRange){0};
    return 1;
}

#define CARRY_MOVE 0u
#define CARRY_COPY 1u
// the frames that one command can put after the last one
#define FRAMES_MORE 999

// whether the cels of the layer `from` can go to the layer `to`: the same kind of cel, and no layer without clear
// pixels
static int cels_fit(const PixelSprite *sprite, unsigned int from, unsigned int to)
{
    const PixelLayer one = pixel_layer(sprite, from);
    const PixelLayer other = pixel_layer(sprite, to);
    return (from == to) || ((one.type == other.type) && (one.tileset == other.tileset) &&
                            (((one.flags | other.flags) & PIXEL_BACKGROUND) == 0u));
}

// a cel put at a place of the table, which takes over the reference of its image
static void cel_replaced(PixelSprite *sprite, unsigned int layer, unsigned int frame, const PixelCel *cel)
{
    pixel_image_free(pixel_cel(sprite, layer, frame).image);
    pixel_cel_changed(sprite, layer, frame, cel);
}

// The cels of the range with their first one at the frame and the layer of the words. Frames past the end are new. A
// copy on a continuous layer has a link to its cel
static int cels_carried(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const before = studio_sprite(studio);
    const StudioRange range = studio_range(studio);
    const unsigned int frames = (range.frame_to - range.frame_from) + 1u;
    const unsigned int layers = (range.layer_to - range.layer_from) + 1u;
    const int frame = pixel_word_number(args, 0u, 0);
    const int layer = pixel_word_number(args, 1u, (int)range.layer_from);
    if (before->layers == 0u)
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_NONE, EMBED_NULL);
    }
    if (!pixel_words_good(args) || (frame < 1) || (frame > ((int)before->frames + FRAMES_MORE)))
    {
        return studio_refused(studio, STUDIO_SAY_NUMBER, args->words[0]);
    }
    if ((layer < 0) || (((unsigned int)layer + layers) > before->layers))
    {
        return studio_refused(studio, STUDIO_SAY_LAYER_UNKNOWN, (args->count > 1u) ? args->words[1] : "");
    }
    const unsigned int first = (unsigned int)frame - 1u;
    const unsigned int row = (unsigned int)layer;
    for (unsigned int at = 0u; at < layers; at += 1u)
    {
        if (!cels_fit(before, range.layer_from + at, row + at))
        {
            return studio_refused(studio, STUDIO_SAY_CELS_UNFIT, EMBED_NULL);
        }
    }
    PixelCel *const cels = (PixelCel *)pixel_work((unsigned long long)frames * layers * EMBED_SIZEOF(PixelCel));
    PixelSprite *const sprite = (cels != EMBED_NULL) ? pixel_command_edit(args) : EMBED_NULL;
    if ((sprite == EMBED_NULL) || (((first + frames) > sprite->frames) &&
                                   !pixel_frames_opened(sprite, sprite->frames, first + frames - sprite->frames)))
    {
        pixel_cell_free(cels);
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    // each cel leaves the table before the first one goes in, as the two places can lie over each other
    for (unsigned int at = 0u; at < (frames * layers); at += 1u)
    {
        const unsigned int from_layer = range.layer_from + (at / frames);
        const unsigned int from_frame = range.frame_from + (at % frames);
        PixelCel cel = pixel_cel(sprite, from_layer, from_frame);
        const int same = from_layer == (row + (at / frames));
        const int linked = same && ((pixel_layer(sprite, from_layer).flags & PIXEL_CONTINUOUS) != 0u);
        cel.image = (cel.image != EMBED_NULL) ? pixel_image_held(cel.image) : EMBED_NULL;
        if (args->what == CARRY_MOVE)
        {
            cel_replaced(sprite, from_layer, from_frame, &(PixelCel){.opacity = 255u});
            cel.link = same ? cel.link : 0u;
        }
        else if (linked && (cel.image != EMBED_NULL) && (cel.link == 0u))
        {
            sprite->links += 1u;
            cel.link = sprite->links;
            // the table keeps its own reference
            pixel_cel_changed(sprite, from_layer, from_frame, &cel);
        }
        else
        {
            cel.link = linked ? cel.link : 0u;
        }
        cels[at] = cel;
    }
    for (unsigned int at = 0u; at < (frames * layers); at += 1u)
    {
        cel_replaced(sprite, row + (at / frames), first + (at % frames), &cels[at]);
    }
    pixel_cell_free(cels);
    doc->layer = row;
    doc->frame = first;
    // the selection goes with its cels
    if (doc->range.kind != STUDIO_RANGE_NONE)
    {
        doc->range = (StudioRange){STUDIO_RANGE_CELS, row, row + layers - 1u, first, first + frames - 1u};
    }
    return 1;
}

// the frames of the range once more, before the frame of the word
static int frames_copied(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    StudioDoc *const doc = studio_doc(studio);
    const StudioRange range = studio_range(studio);
    const unsigned int count = (range.frame_to - range.frame_from) + 1u;
    const int to = pixel_word_number(args, 0u, 0);
    if (!pixel_words_good(args) || (to < 1) || (to > ((int)studio_sprite(studio)->frames + 1)))
    {
        return studio_refused(studio, STUDIO_SAY_NUMBER, args->words[0]);
    }
    const unsigned int place = (unsigned int)to - 1u;
    PixelSprite *const sprite = pixel_command_edit(args);
    if ((sprite == EMBED_NULL) || !pixel_frames_opened(sprite, place, count))
    {
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        // the new frames move those after them
        const unsigned int old = range.frame_from + at;
        const unsigned int from = (old >= place) ? (old + count) : old;
        pixel_duration_put(sprite, place + at, pixel_duration(sprite, from));
        for (unsigned int layer = 0u; layer < sprite->layers; layer += 1u)
        {
            PixelCel cel = pixel_cel(sprite, layer, from);
            const int linked = (pixel_layer(sprite, layer).flags & PIXEL_CONTINUOUS) != 0u;
            if (cel.image == EMBED_NULL)
            {
                continue;
            }
            if (linked && (cel.link == 0u))
            {
                sprite->links += 1u;
                cel.link = sprite->links;
                pixel_cel_changed(sprite, layer, from, &cel);
            }
            cel.image = pixel_image_held(cel.image);
            cel.link = linked ? cel.link : 0u;
            pixel_cel_changed(sprite, layer, place + at, &cel);
        }
    }
    doc->frame = place;
    doc->range = (StudioRange){0};
    return 1;
}

#define CEL_UNLINK 0u
#define CEL_DELETE 1u
#define CEL_OPACITY 2u
#define CEL_PLACE 3u
#define CEL_LINK 4u

// each cel of the range changed
static int cels_changed(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const StudioRange range = studio_range(studio);
    const int first = pixel_word_number(args, 0u, 255);
    const int second = pixel_word_number(args, 1u, 0);
    if (!pixel_words_good(args) || (studio_sprite(studio)->layers == 0u))
    {
        return 0;
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    for (unsigned int layer = range.layer_from; layer <= range.layer_to; layer += 1u)
    {
        for (unsigned int frame = range.frame_from; frame <= range.frame_to; frame += 1u)
        {
            PixelCel cel = pixel_cel(sprite, layer, frame);
            if (args->what == CEL_DELETE)
            {
                pixel_cel_put(sprite, layer, frame, EMBED_NULL, 0, 0);
            }
            else if (args->what == CEL_UNLINK)
            {
                cel.link = 0u;
                pixel_cel_changed(sprite, layer, frame, &cel);
            }
            else if (args->what == CEL_OPACITY)
            {
                cel.opacity = (unsigned int)((first > 255) ? 255 : ((first < 0) ? 0 : first));
                pixel_cel_changed(sprite, layer, frame, &cel);
            }
            else if ((args->what == CEL_PLACE) && (cel.image != EMBED_NULL))
            {
                pixel_cel_put(sprite, layer, frame, pixel_image_held(cel.image), first, second);
            }
            else if ((args->what == CEL_LINK) && (frame != range.frame_from))
            {
                PixelCel from = pixel_cel(sprite, layer, range.frame_from);
                if (from.image == EMBED_NULL)
                {
                    continue;
                }
                sprite->links += (from.link == 0u) ? 1u : 0u;
                from.link = (from.link == 0u) ? sprite->links : from.link;
                pixel_cel_changed(sprite, layer, range.frame_from, &from);
                pixel_image_free(cel.image);
                cel = from;
                cel.image = pixel_image_held(from.image);
                pixel_cel_changed(sprite, layer, frame, &cel);
            }
        }
    }
    return 1;
}

static int deleted(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const StudioRange range = studio_range(studio);
    const unsigned int count = (range.frame_to - range.frame_from) + 1u;
    if (count >= studio_sprite(studio)->frames)
    {
        return studio_refused(studio, STUDIO_SAY_FRAME_LAST, EMBED_NULL);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    pixel_frames_closed(sprite, range.frame_from, count);
    studio_doc(studio)->range = (StudioRange){0};
    return 1;
}

// ---- the way through the frames ----

#define GO_FIRST 0u
#define GO_PREVIOUS 1u
#define GO_NEXT 2u
#define GO_LAST 3u
#define GO_TO 4u

static int gone(const PixelCommandCfg *args)
{
    StudioDoc *const doc = studio_doc(args->studio);
    const unsigned int frames = studio_sprite(args->studio)->frames;
    const unsigned int to[] = {0u, (doc->frame + frames - 1u) % frames, (doc->frame + 1u) % frames, frames - 1u, 0u};
    const unsigned int frame = (args->what == GO_TO) ? word_frame(args, 0u, doc->frame) : to[args->what];
    if (pixel_words_good(args))
    {
        doc->frame = frame;
        doc->range = (StudioRange){0};
    }
    return pixel_words_good(args);
}

// the range of the timeline: the frames, the cels or the layers from the first word to the second
static int ranged(const PixelCommandCfg *args)
{
    StudioDoc *const doc = studio_doc(args->studio);
    const PixelSprite *const sprite = studio_sprite(args->studio);
    StudioRange range = {args->what, doc->layer, doc->layer, doc->frame, doc->frame};
    if (args->what != STUDIO_RANGE_LAYERS)
    {
        range.frame_from = word_frame(args, 0u, doc->frame);
        range.frame_to = word_frame(args, 1u, range.frame_from);
    }
    if (args->what != STUDIO_RANGE_FRAMES)
    {
        const unsigned int at = (args->what == STUDIO_RANGE_LAYERS) ? 0u : 2u;
        const int from = pixel_word_number(args, at, (int)doc->layer);
        const int to = pixel_word_number(args, at + 1u, from);
        if ((from < 0) || (to < from) || ((unsigned int)to >= sprite->layers))
        {
            return studio_refused(args->studio, STUDIO_SAY_LAYER_UNKNOWN, (at < args->count) ? args->words[at] : "");
        }
        range.layer_from = (unsigned int)from;
        range.layer_to = (unsigned int)to;
    }
    if (!pixel_words_good(args))
    {
        return 0;
    }
    if (range.frame_to < range.frame_from)
    {
        return studio_refused(args->studio, STUDIO_SAY_NUMBER, args->words[1]);
    }
    doc->range = range;
    doc->layer = range.layer_from;
    doc->frame = range.frame_from;
    return 1;
}

static int timed(const PixelCommandCfg *args)
{
    const StudioRange range = studio_range(args->studio);
    const int time = pixel_word_number(args, 0u, 100);
    if (!pixel_words_good(args) || (time < 1) || (time > DURATION_MOST))
    {
        return studio_refused(args->studio, STUDIO_SAY_NUMBER, args->words[0]);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    for (unsigned int frame = range.frame_from; (sprite != EMBED_NULL) && (frame <= range.frame_to); frame += 1u)
    {
        pixel_duration_put(sprite, frame, (unsigned int)time);
    }
    return sprite != EMBED_NULL;
}

// ---- the tags ----

static int tag_made(const PixelCommandCfg *args)
{
    const StudioRange range = studio_range(args->studio);
    const unsigned int from = word_frame(args, 1u, range.frame_from);
    const unsigned int to = word_frame(args, 2u, range.frame_to);
    const unsigned int way = (args->count > 3u)
                                 ? pixel_word_code(PIXEL_WORDS_DIRECTION, args->words[3], pixel_length(args->words[3]))
                                 : PIXEL_FORWARD;
    const int repeat = pixel_word_number(args, 4u, 0);
    if (!pixel_words_good(args) || (way == PIXEL_NONE) || (to < from) || (repeat < 0))
    {
        return studio_refused(args->studio, STUDIO_SAY_WORDS, args->name);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    PixelTag tag = {.from = from,
                    .to = to,
                    .direction = way,
                    .repeat = (unsigned int)repeat,
                    .note = {.color = args->studio->fore}};
    pixel_name_put(tag.name, PIXEL_NAME, args->words[0]);
    return (sprite != EMBED_NULL) && pixel_tag_added(sprite, sprite->tags, &tag);
}

// the place of the tag `name`, or the count of the tags for none
static unsigned int tag_named(const PixelSprite *sprite, const char *name)
{
    unsigned int tag = 0u;
    while ((tag < sprite->tags) && !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = pixel_tag(sprite, tag).name,
                                               .other = name, .cap = PIXEL_NAME))
    {
        tag += 1u;
    }
    return tag;
}

// The frames of the selection, or from the first word to the second, as the tag with the name of a loop. Without a
// selection it removes such a tag. Where the tag has these frames already, the window asks for its properties
static int loop_set(const PixelCommandCfg *args)
{
    const PixelSprite *const before = studio_sprite(args->studio);
    const char *const name = command_line_message(PIXEL_LOOP_NAME);
    const StudioRange range = studio_range(args->studio);
    const unsigned int from = word_frame(args, 0u, range.frame_from);
    const unsigned int to = word_frame(args, 1u, (args->count == 1u) ? from : range.frame_to);
    const unsigned int at = tag_named(before, name);
    const int off = (at < before->tags) && (args->count == 0u) && (range.kind == STUDIO_RANGE_NONE);
    if (!pixel_words_good(args) || (to < from))
    {
        return studio_refused(args->studio, STUDIO_SAY_WORDS, args->name);
    }
    PixelTag tag = {.direction = PIXEL_FORWARD, .note = {.color = args->studio->fore}};
    pixel_name_put(tag.name, PIXEL_NAME, name);
    if (at < before->tags)
    {
        tag = pixel_tag(before, at);
        if (!off && (tag.from == from) && (tag.to == to))
        {
            return studio_refused(args->studio, STUDIO_SAY_LOOP_SET, EMBED_NULL);
        }
    }
    tag.from = from;
    tag.to = to;
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    if (off)
    {
        pixel_tag_removed(sprite, at);
        return 1;
    }
    if (at < sprite->tags)
    {
        pixel_tag_put(sprite, at, &tag);
        return 1;
    }
    return pixel_tag_added(sprite, sprite->tags, &tag);
}

// the name, the way and the repeat of a tag. Those with no word stay
static int tag_changed(const PixelCommandCfg *args)
{
    const PixelSprite *const before = studio_sprite(args->studio);
    const unsigned int at = tag_named(before, args->words[0]);
    if (at >= before->tags)
    {
        return studio_refused(args->studio, STUDIO_SAY_TAG_UNKNOWN, args->words[0]);
    }
    PixelTag tag = pixel_tag(before, at);
    if (args->count > 1u)
    {
        pixel_name_put(tag.name, PIXEL_NAME, args->words[1]);
    }
    if (args->count > 2u)
    {
        tag.direction = pixel_word_code(PIXEL_WORDS_DIRECTION, args->words[2], pixel_length(args->words[2]));
    }
    const int repeat = pixel_word_number(args, 3u, (int)tag.repeat);
    if (!pixel_words_good(args) || (tag.direction == PIXEL_NONE) || (repeat < 0))
    {
        return studio_refused(args->studio, STUDIO_SAY_WORDS, args->name);
    }
    tag.repeat = (unsigned int)repeat;
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    pixel_tag_put(sprite, at, &tag);
    return 1;
}

static int tag_deleted(const PixelCommandCfg *args)
{
    const PixelSprite *const before = studio_sprite(args->studio);
    const unsigned int tag = (args->count == 0u) ? studio_tag_at(before, studio_doc(args->studio)->frame)
                                                 : tag_named(before, args->words[0]);
    if (tag >= before->tags)
    {
        return studio_refused(args->studio, STUDIO_SAY_TAG_UNKNOWN, (args->count != 0u) ? args->words[0] : "");
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    pixel_tag_removed(sprite, tag);
    return 1;
}

// ---- the order ----

// the range alone, or the whole sprite where one frame is active
static int reversed(const PixelCommandCfg *args)
{
    StudioRange range = studio_range(args->studio);
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    range.frame_from = (range.kind == STUDIO_RANGE_NONE) ? 0u : range.frame_from;
    range.frame_to = (range.kind == STUDIO_RANGE_NONE) ? (sprite->frames - 1u) : range.frame_to;
    // each frame after the first goes before those that moved already
    for (unsigned int frame = range.frame_from + 1u; (frame <= range.frame_to); frame += 1u)
    {
        pixel_frames_moved(sprite, frame, 1u, range.frame_from);
    }
    return 1;
}

static int moved(const PixelCommandCfg *args)
{
    StudioDoc *const doc = studio_doc(args->studio);
    const StudioRange range = studio_range(args->studio);
    const unsigned int count = (range.frame_to - range.frame_from) + 1u;
    const unsigned int to = word_frame(args, 0u, doc->frame);
    PixelSprite *const sprite = pixel_words_good(args) ? pixel_command_edit(args) : EMBED_NULL;
    // the frames go before the frame that is at that place, or after it on the way up
    const unsigned int place = (to > range.frame_to) ? (to + 1u) : to;
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    pixel_frames_moved(sprite, range.frame_from, count, place);
    doc->frame = (place > range.frame_to) ? (place - count) : ((place < range.frame_from) ? place : range.frame_from);
    doc->range = (StudioRange){0};
    return 1;
}

static const PixelCommand s_commands[] = {
    {"new-frame", 0u, 0u, made, 1u},
    {"new-empty-frame", 0u, 0u, made, 0u},
    {"duplicate-cel", 0u, 0u, cels_copied, 0u},
    {"duplicate-linked-cel", 0u, 0u, cels_copied, 1u},
    {"link-cels", 0u, 0u, cels_changed, CEL_LINK},
    {"unlink-cel", 0u, 0u, cels_changed, CEL_UNLINK},
    {"delete-cel", 0u, 0u, cels_changed, CEL_DELETE},
    {"cel-opacity", 1u, 0u, cels_changed, CEL_OPACITY},
    {"cel-position", 2u, 0u, cels_changed, CEL_PLACE},
    {"delete-frame", 0u, 0u, deleted, 0u},
    {"go-to-frame", 1u, 0u, gone, GO_TO},
    {"first-frame", 0u, 0u, gone, GO_FIRST},
    {"previous-frame", 0u, 0u, gone, GO_PREVIOUS},
    {"next-frame", 0u, 0u, gone, GO_NEXT},
    {"last-frame", 0u, 0u, gone, GO_LAST},
    {"select-frames", 0u, 0u, ranged, STUDIO_RANGE_FRAMES},
    {"select-layers", 0u, 0u, ranged, STUDIO_RANGE_LAYERS},
    {"select-cels", 0u, 0u, ranged, STUDIO_RANGE_CELS},
    {"frame-duration", 1u, 0u, timed, 0u},
    {"new-tag", 1u, 0u, tag_made, 0u},
    {"delete-tag", 0u, 0u, tag_deleted, 0u},
    {"set-loop-section", 0u, 0u, loop_set, 0u},
    {"tag-properties", 2u, 0u, tag_changed, 0u},
    {"reverse-frames", 0u, 0u, reversed, 0u},
    {"move-frame", 1u, 0u, moved, 0u},
    {"copy-frames", 1u, 0u, frames_copied, 0u},
    {"move-cels", 1u, 0u, cels_carried, CARRY_MOVE},
    {"copy-cels", 1u, 0u, cels_carried, CARRY_COPY},
};

const PixelCommandTable g_pixel_frame_commands = PIXEL_COMMANDS(s_commands);
