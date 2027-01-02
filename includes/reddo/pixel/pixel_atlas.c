// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_atlas.c: the atlas of a sprite (pixel_atlas.h). The pack draws each frame and puts its trim on a page. Then
// each animation takes a region for each of its frames from the places of the pack. The write of an atlas puts the text
// out
#include "pixel_atlas.h"

#include "../reddo2d/art_pack.h"
#include "../reddo2d/atlas.h"
#include "cellularum_laboro/cellularum_laboro.h"

// The atlas on its way: the places of the frames, and the tables of the atlas in one cell
typedef struct
{
    const PixelAtlasCfg *args;
    Reddo2dArtImage *images;
    Reddo2dAtlas atlas;
    unsigned int pages;
} PixelAtlas;

// the frame `at` of the sprite onto the raster of the pack
static unsigned int atlas_frame_drawn(void *context, unsigned int at, Raster *raster)
{
    // Explicit cast reads the context as the atlas that the pack got
    const PixelAtlas *const made = (const PixelAtlas *)context;
    const PixelSprite *const sprite = made->args->sprite;
    // the sides of a sprite are PIXEL_SIDE at most, and an int holds them
    pixel_render(sprite, at, EMBED_NULL, PIXEL_NONE, raster, (Rect){0, 0, (int)sprite->width, (int)sprite->height});
    return REDDO2D_READ;
}

// the page `page` to the caller, with its record in the table
static unsigned int atlas_page_given(void *context, unsigned int page, const Raster *raster)
{
    // Explicit cast reads the context as the atlas that the pack got
    PixelAtlas *const made = (PixelAtlas *)context;
    if (made->atlas.pages == EMBED_NULL)
    {
        // the pack has the count of the pages before the first one goes
        const embed_word bytes = (embed_word)made->pages * EMBED_SIZEOF(Reddo2dAtlasPage);
        made->atlas.pages = (Reddo2dAtlasPage *)g_platform_guard->temporary_buf_alloc(bytes, made->args->owner);
        made->atlas.pages_room = made->pages;
    }
    if (made->atlas.pages == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    Reddo2dAtlasPage *const put = &made->atlas.pages[page];
    *put = (Reddo2dAtlasPage){.width = raster->width,
                              .height = raster->height,
                              .format = REDDO2D_ATLAS_RGBA8888,
                              .filter_min = REDDO2D_ATLAS_NEAREST,
                              .filter_mag = REDDO2D_ATLAS_NEAREST};
    made->atlas.pages_count = page + 1u;
    return made->args->page_put(made->args->context, page, made->pages, raster, put->name);
}

// the frames that the tag `tag` plays, each place of them in turn. A tag that goes there and back has its two ends once
static unsigned int atlas_tag_frames(const PixelTag *tag)
{
    const unsigned int count = (tag->to >= tag->from) ? ((tag->to - tag->from) + 1u) : 0u;
    const int both = (tag->direction == PIXEL_PING_PONG) || (tag->direction == PIXEL_PING_PONG_REVERSE);
    return (both && (count > 2u)) ? ((2u * count) - 2u) : count;
}

// the frame of the sprite at the place `index` of the tag `tag`
static unsigned int atlas_tag_frame(const PixelTag *tag, unsigned int index)
{
    const unsigned int count = (tag->to - tag->from) + 1u;
    const unsigned int along = (index < count) ? index : (atlas_tag_frames(tag) - index);
    const int back = (tag->direction == PIXEL_REVERSE) || (tag->direction == PIXEL_PING_PONG_REVERSE);
    return back ? (tag->to - along) : (tag->from + along);
}

// The origin at the frame `frame` into `pivot`, from the first slice with one. The last key of that slice at the frame
// or before it gives it. The answer is 1, or 0 for a sprite with none
static int atlas_pivot(const PixelSprite *sprite, unsigned int frame, int *pivot)
{
    int found = 0;
    unsigned int group = 0u;
    for (unsigned int at = 0u; at < sprite->slices; at += 1u)
    {
        const PixelSlice slice = pixel_slice(sprite, at);
        const int is =
            ((slice.flags & PIXEL_SLICE_PIVOT) != 0u) && (slice.frame <= frame) && (!found || (slice.group == group));
        group = is ? slice.group : group;
        pivot[0] = is ? (slice.box.x + slice.pivot_x) : pivot[0];
        pivot[1] = is ? (slice.box.y + slice.pivot_y) : pivot[1];
        found = found || is;
    }
    return found;
}

// the region of the frame `frame` as the frame `index` of the animation `name`
static void atlas_region_put(PixelAtlas *made, const char *name, unsigned int index, unsigned int frame)
{
    const PixelSprite *const sprite = made->args->sprite;
    const Reddo2dArtImage *const image = &made->images[frame];
    Reddo2dAtlasRegion *const put = &made->atlas.regions[made->atlas.regions_count];
    int pivot[2] = {0, 0};
    const int pivoted = atlas_pivot(sprite, frame, pivot);
    // the sides of a sprite and of a page are far below 2^31
    *put = (Reddo2dAtlasRegion){.page = image->page,
                                .index = (embed_i32)index,
                                .x = image->x,
                                .y = image->y,
                                .width = image->width,
                                .height = image->height,
                                .offset_x = (embed_i32)image->left,
                                .offset_y = (embed_i32)(sprite->height - image->top - image->height),
                                .original_width = sprite->width,
                                .original_height = sprite->height,
                                .duration = pixel_duration(sprite, frame),
                                .has_pivot = pivoted ? 1u : 0u,
                                .pivot_x = pivot[0] - (int)image->left,
                                .pivot_y = pivot[1] - (int)image->top};
    // a name of an animation is below REDDO2D_CHAIN_BYTES, as atlas_named gives it
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = put->name, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    made->atlas.regions_count += 1u;
}

// whether an animation of the table has the name `name`. The first frame of each one has the index 0
static int atlas_has(const PixelAtlas *made, const char *name)
{
    int has = 0;
    for (unsigned int at = 0u; !has && (at < made->atlas.regions_count); at += 1u)
    {
        const Reddo2dAtlasRegion *const region = &made->atlas.regions[at];
        has = (region->index == 0) &&
              EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = region->name, .other = name, .cap = REDDO2D_CHAIN_BYTES);
    }
    return has;
}

// `name` as the name of a new animation into `out`, with a number after it where the atlas has that name. 1, or 0 past
// its bound
static int atlas_named(const PixelAtlas *made, const char *name, char *out)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    int whole = 1;
    int has = 1;
    for (unsigned int number = 1u; whole && has; number += 1u)
    {
        VerbaLinea line = mmgr_line_over(out, REDDO2D_CHAIN_BYTES);
        embed_word at = 0u;
        while (at < length)
        {
            const embed_word plain =
                EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = name + at, .cap = length - at, .other = ":\r\n");
            (void)mmgr_line_put_n(&line, name + at, plain);
            at += plain;
            mmgr_line_put(&line, (at < length) ? "_" : "");
            at += (at < length) ? 1u : 0u;
        }
        if (number > 1u)
        {
            mmgr_line_ch(&line, '_');
            mmgr_line_decimal(&line, number, 1u);
        }
        whole = mmgr_line_finish(&line) != 0u;
        has = whole && atlas_has(made, out);
    }
    return whole;
}

// each animation of the sprite into the table of the regions: the answer
static unsigned int atlas_animations_put(PixelAtlas *made)
{
    const PixelSprite *const sprite = made->args->sprite;
    char name[REDDO2D_CHAIN_BYTES];
    if (!atlas_named(made, made->args->name, name))
    {
        return REDDO2D_TEXT_LONG;
    }
    for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
    {
        atlas_region_put(made, name, frame, frame);
    }
    for (unsigned int at = 0u; at < sprite->tags; at += 1u)
    {
        const PixelTag tag = pixel_tag(sprite, at);
        const unsigned int frames = (tag.to < sprite->frames) ? atlas_tag_frames(&tag) : 0u;
        if ((tag.name[0] == '\0') || (frames == 0u))
        {
            continue;
        }
        if (!atlas_named(made, tag.name, name))
        {
            return REDDO2D_TEXT_LONG;
        }
        for (unsigned int index = 0u; index < frames; index += 1u)
        {
            atlas_region_put(made, name, index, atlas_tag_frame(&tag, index));
        }
    }
    return REDDO2D_READ;
}

unsigned int pixel_atlas_made(const PixelAtlasCfg *args)
{
    const PixelSprite *const sprite = args->sprite;
    PixelAtlas made = {.args = args};
    unsigned long long regions = sprite->frames;
    for (unsigned int at = 0u; at < sprite->tags; at += 1u)
    {
        const PixelTag tag = pixel_tag(sprite, at);
        regions += atlas_tag_frames(&tag);
    }
    if (regions > REDDO2D_REGIONS)
    {
        return REDDO2D_TOO_LARGE;
    }
    // the frames and the regions are at most REDDO2D_REGIONS, and so the bytes of both tables fit a size
    const embed_word regions_bytes = (embed_word)regions * EMBED_SIZEOF(Reddo2dAtlasRegion);
    unsigned char *const cell = (unsigned char *)g_platform_guard->temporary_buf_alloc(
        regions_bytes + ((embed_word)sprite->frames * EMBED_SIZEOF(Reddo2dArtImage)), args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // both records hold numbers of 32 bits at most, and so the second table follows the first one in line
    made.atlas.regions = (Reddo2dAtlasRegion *)(void *)cell;
    made.atlas.regions_room = (unsigned int)regions;
    made.images = (Reddo2dArtImage *)(void *)(cell + regions_bytes);
    unsigned int answer =
        EMBED_CALL(reddo2d_art_pack.packed, Reddo2dArtPackCfg, .width = sprite->width, .height = sprite->height,
                   .images = made.images, .count = sprite->frames, .draw = atlas_frame_drawn,
                   .page_put = atlas_page_given, .context = &made, .pages_out = &made.pages, .owner = args->owner);
    answer = (answer == REDDO2D_READ) ? atlas_animations_put(&made) : answer;
    if (answer == REDDO2D_READ)
    {
        answer = EMBED_CALL(reddo2d_atlas.sorted, Reddo2dAtlasCfg, .atlas = &made.atlas, .owner = args->owner);
    }
    if (answer == REDDO2D_READ)
    {
        EMBED_CALL(reddo2d_atlas.written, Reddo2dAtlasCfg, .atlas_read = &made.atlas, .out = &args->text_out->line,
                   .form = REDDO2D_ATLAS_PRETTY);
        answer = mmgr_line_ok(&args->text_out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
    }
    if (made.atlas.pages != EMBED_NULL)
    {
        g_platform_guard->buf_release(made.atlas.pages, args->owner);
    }
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}
