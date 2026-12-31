// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert_defold.c: an atlas or a tile source of Defold (defold_text.h) as the atlas of a game. Each image file
// is a page of its own, and thus the images stay as they are.
//
// Each image of the root of an atlas is a region with the name of its file, after the pairs of `rename_patterns`. Each
// animation is a region for each of its frames, with its `id` as the name. The source is `AtlasUtil.java`,
// `TileSetGenerator.java`, `TileSetUtil.java` and `comp_sprite.cpp` of Defold.
//
// `playback` gives the order of the frames. A ping pong goes to the last frame and back to the second one. The value
// PLAYBACK_NONE shows the first frame alone, and that region has no index. The end of each frame rounds to a whole
// millisecond from the start of the animation
#include "atlas.h"
#include "atlas_convert_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "godot_text_internal.h"

// the bytes of a path of an image at most, its end among them
#define DEFOLD_PATH 1024u

// the orders of the frames of an animation
#define DEFOLD_FORWARD 0u
#define DEFOLD_BACKWARD 1u
#define DEFOLD_PINGPONG 2u
#define DEFOLD_STILL 3u

// An image file: its path as the text has it, the line of that, and its page
typedef struct
{
    StatementWord path;
    unsigned int line;
    unsigned int page;
} DefoldImage;

// An animation: its name, its frames, its speed in frames a second, its order, and 1 in `flipped` for a flip. A tile
// source gives its tiles from `start` to `end` where it has no list of them
typedef struct
{
    StatementWord name;
    unsigned int frames;
    double speed;
    unsigned int order;
    unsigned int flipped;
    unsigned int start;
    unsigned int end;
} DefoldAnimation;

// The numbers of a tile source, in the order of their members
#define DEFOLD_TILE_WIDTH 0u
#define DEFOLD_TILE_HEIGHT 1u
#define DEFOLD_TILE_MARGIN 2u
#define DEFOLD_TILE_SPACING 3u
#define DEFOLD_TILE_NUMBERS 4u

// The atlas on its way: the images with their count, the tables of the atlas, and the members of the root. A walk with
// no table counts the records alone. Last are the first refusal and its line
typedef struct
{
    const Reddo2dAtlasConvertCfg *args;
    DefoldImage *images;
    unsigned int images_count;
    Reddo2dAtlas atlas;
    StatementWord patterns;
    StatementWord tiles;
    double tile[DEFOLD_TILE_NUMBERS];
    unsigned int answer;
    unsigned int line;
} DefoldAtlas;

static void defold_refused(DefoldAtlas *atlas, unsigned int answer, unsigned int line)
{
    atlas->line = (atlas->answer == REDDO2D_READ) ? line : atlas->line;
    atlas->answer = (atlas->answer == REDDO2D_READ) ? answer : atlas->answer;
}

// whether the statement of the walk is the member `member` with one value
static int defold_member(const AtlasWalk *walk, const char *member)
{
    return !walk->body && (walk->count == 2u) && statement_word_is(walk->words[0], member);
}

// the value of the walk as a whole number, 0 for one that is none
static unsigned int defold_whole(const AtlasWalk *walk, unsigned int at)
{
    double number = 0.0;
    (void)statement_number(walk->words[at], &number);
    // the check keeps the number inside an unsigned int
    return ((number >= 0.0) && (number < 4294967296.0)) ? (unsigned int)number : 0u;
}

static int defold_image_order(const void *one, const void *other)
{
    // Explicit casts read the two records as the sort gives them
    const DefoldImage *const first = (const DefoldImage *)one;
    const DefoldImage *const second = (const DefoldImage *)other;
    const unsigned int least = (first->path.length < second->path.length) ? first->path.length : second->path.length;
    const embed_iword bytes =
        EMBED_CALL(memor.cmp, MemoriaCfg, .src = first->path.text, .other = second->path.text, .bytes = least);
    const int length = (first->path.length > second->path.length) - (first->path.length < second->path.length);
    return (bytes != 0) ? ((bytes > 0) ? 1 : -1) : length;
}

// the page of the image with the path `path`, by a binary search
static unsigned int defold_page(const DefoldAtlas *atlas, StatementWord path)
{
    const DefoldImage wanted = {.path = path};
    unsigned int low = 0u;
    unsigned int high = atlas->images_count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int before = defold_image_order(&atlas->images[middle], &wanted) < 0;
        low = before ? (middle + 1u) : low;
        high = before ? high : middle;
    }
    const int is = (low < atlas->images_count) && (defold_image_order(&atlas->images[low], &wanted) == 0);
    return is ? atlas->images[low].page : REDDO2D_NONE;
}

// `name` with each `from` in it as `to`, back into `name`. The answer is 1, or 0 past its bound
static int defold_replaced(char *name, StatementWord from, StatementWord to)
{
    char made[REDDO2D_CHAIN_BYTES];
    VerbaLinea line = mmgr_line_over(made, EMBED_SIZEOF(made));
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_CHAIN_BYTES);
    embed_word at = 0u;
    while (at < length)
    {
        const char *const found =
            (from.length <= (length - at))
                ? EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = name + at, .cap = length - at, .other = from.text,
                             .other_len = from.length, .other_cap = from.length)
                : EMBED_NULL;
        const embed_word plain = (found != EMBED_NULL) ? (embed_word)(found - (name + at)) : (length - at);
        (void)mmgr_line_put_n(&line, name + at, plain);
        (void)mmgr_line_put_n(&line, to.text, (found != EMBED_NULL) ? to.length : 0u);
        at += plain + ((found != EMBED_NULL) ? from.length : 0u);
    }
    return (mmgr_line_finish(&line) != 0u) &&
           EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = name, .src = made, .cap = REDDO2D_CHAIN_BYTES);
}

// The bytes of `text` before the first `mark`, or all of them
static unsigned int defold_until(StatementWord text, const char *mark)
{
    // the span lies inside the text
    return (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text, .cap = text.length,
                                    .other = mark);
}

// The name of the image at `path` into `name`: that of its file with no end, after each pair `from=to` of the patterns.
// The answer is 1, or 0 past its bound
static int defold_image_named(const DefoldAtlas *atlas, StatementWord path, char *name)
{
    const char *const slash =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path.text, .cap = path.length, .byte = '/');
    // the mark lies inside the path
    const unsigned int from = (slash != EMBED_NULL) ? ((unsigned int)(slash - path.text) + 1u) : 0u;
    const StatementWord file = {path.text + from, path.length - from};
    const char *const dot =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = file.text, .cap = file.length, .byte = '.');
    // the point lies inside the name of the file
    const unsigned int stem = (dot != EMBED_NULL) ? (unsigned int)(dot - file.text) : file.length;
    VerbaLinea line = mmgr_line_over(name, REDDO2D_CHAIN_BYTES);
    godot_plain_put(&line, (StatementWord){file.text, stem});
    int whole = mmgr_line_finish(&line) != 0u;
    unsigned int at = 0u;
    while (whole && (at < atlas->patterns.length))
    {
        const StatementWord rest = {atlas->patterns.text + at, atlas->patterns.length - at};
        const StatementWord pair = {rest.text, defold_until(rest, ",")};
        const unsigned int own = defold_until(pair, "=");
        if ((own != 0u) && (own < pair.length))
        {
            const StatementWord after = {pair.text + own + 1u, pair.length - own - 1u};
            whole = defold_replaced(name, (StatementWord){pair.text, own},
                                    (StatementWord){after.text, defold_until(after, "=")});
        }
        at += pair.length + 1u;
    }
    return whole;
}

// `time` in milliseconds as a whole number, a half up
static unsigned int defold_time(double time)
{
    // a time past the bound is no time of a frame
    return ((time >= 0.0) && (time < 4e9)) ? (unsigned int)(time + 0.5) : 0u;
}

// A region with the values of `region` onto the table, or its count alone where the walk has no table
static void defold_region_put(DefoldAtlas *atlas, const Reddo2dAtlasRegion *region)
{
    if (atlas->atlas.regions != EMBED_NULL)
    {
        atlas->atlas.regions[atlas->atlas.regions_count] = *region;
    }
    atlas->atlas.regions_count += 1u;
}

// The frame at the place `place` of `animation` with the picture of `region`, once for each time that it shows
static void defold_frame_put(DefoldAtlas *atlas, const DefoldAnimation *animation, unsigned int place,
                             Reddo2dAtlasRegion region)
{
    const unsigned int last = animation->frames - 1u;
    const int still = animation->order == DEFOLD_STILL;
    const int twice = (animation->order == DEFOLD_PINGPONG) && (place != 0u) && (place != last);
    if (still && (place != 0u))
    {
        return;
    }
    VerbaLinea line = mmgr_line_over(region.name, EMBED_SIZEOF(region.name));
    godot_plain_put(&line, animation->name);
    if (mmgr_line_finish(&line) == 0u)
    {
        defold_refused(atlas, REDDO2D_TEXT_LONG, region.line);
        return;
    }
    for (unsigned int time = 0u; time < (twice ? 2u : 1u); time += 1u)
    {
        const unsigned int along = (time == 0u) ? place : ((2u * last) - place);
        const unsigned int index = (animation->order == DEFOLD_BACKWARD) ? (last - place) : along;
        const double each = (animation->speed > 0.0) ? (1000.0 / animation->speed) : 0.0;
        // the count of the frames keeps the index inside an embed_i32
        region.index = still ? REDDO2D_ATLAS_NO_INDEX : (embed_i32)index;
        region.duration = still ? 0u : (defold_time(((double)index + 1.0) * each) - defold_time((double)index * each));
        defold_region_put(atlas, &region);
    }
}

// The animation whose statements begin at the place of `walk`. Its frames count as images, or as tiles
static DefoldAnimation defold_animation(AtlasWalk walk)
{
    static const struct
    {
        const char *word;
        unsigned int order;
    } s_orders[] = {{"PLAYBACK_ONCE_FORWARD", DEFOLD_FORWARD},
                    {"PLAYBACK_LOOP_FORWARD", DEFOLD_FORWARD},
                    {"PLAYBACK_ONCE_BACKWARD", DEFOLD_BACKWARD},
                    {"PLAYBACK_LOOP_BACKWARD", DEFOLD_BACKWARD},
                    {"PLAYBACK_ONCE_PINGPONG", DEFOLD_PINGPONG},
                    {"PLAYBACK_LOOP_PINGPONG", DEFOLD_PINGPONG},
                    {"PLAYBACK_NONE", DEFOLD_STILL}};
    // 30 frames a second is the value of an animation that gives none
    DefoldAnimation animation = {.name = {"", 0u}, .speed = 30.0};
    const unsigned int own = walk.inside;
    while (atlas_walk_next(&walk) && (walk.inside >= own))
    {
        if ((walk.depth != own) || walk.ends)
        {
            continue;
        }
        const int listed = !walk.body && (walk.count > 1u) && statement_word_is(walk.words[0], "frames");
        const int list = listed && statement_word_is(walk.words[1], JSON_WORD_LIST);
        animation.frames += (walk.body && statement_word_is(walk.words[0], "images")) ? 1u : 0u;
        animation.frames += listed ? (walk.count - (list ? 2u : 1u)) : 0u;
        animation.name = defold_member(&walk, "id") ? walk.words[1] : animation.name;
        animation.start = defold_member(&walk, "start_tile") ? defold_whole(&walk, 1u) : animation.start;
        animation.end = defold_member(&walk, "end_tile") ? defold_whole(&walk, 1u) : animation.end;
        if (defold_member(&walk, "fps"))
        {
            (void)statement_number(walk.words[1], &animation.speed);
        }
        if (defold_member(&walk, "flip_horizontal") || defold_member(&walk, "flip_vertical"))
        {
            animation.flipped |= (defold_whole(&walk, 1u) != 0u) ? 1u : 0u;
        }
        for (unsigned int at = 0u;
             defold_member(&walk, "playback") && (at < (EMBED_SIZEOF(s_orders) / EMBED_SIZEOF(s_orders[0]))); at += 1u)
        {
            animation.order =
                statement_word_is(walk.words[1], s_orders[at].word) ? s_orders[at].order : animation.order;
        }
    }
    return animation;
}

// The image whose statements begin at the place of `walk`, up to the end of its body, as the region `region` with its
// path into `path`. The walk with no table has no size of an image, and it puts the path alone
static void defold_image_read(DefoldAtlas *atlas, AtlasWalk *walk, Reddo2dAtlasRegion *region, StatementWord *path)
{
    const unsigned int own = walk->inside;
    double pivot[2] = {0.5, 0.5};
    *region = (Reddo2dAtlasRegion){.index = REDDO2D_ATLAS_NO_INDEX, .line = walk->line};
    *path = (StatementWord){"", 0u};
    while (atlas_walk_next(walk) && (walk->inside >= own))
    {
        *path = defold_member(walk, "image") ? walk->words[1] : *path;
        for (unsigned int axis = 0u; axis < 2u; axis += 1u)
        {
            if (defold_member(walk, (axis == 0u) ? "pivot_x" : "pivot_y"))
            {
                (void)statement_number(walk->words[1], &pivot[axis]);
                region->has_pivot = 1u;
            }
        }
    }
    if ((atlas->atlas.regions == EMBED_NULL) || (path->length == 0u))
    {
        if ((atlas->images != EMBED_NULL) && (atlas->atlas.regions == EMBED_NULL) && (path->length != 0u))
        {
            atlas->images[atlas->images_count] = (DefoldImage){.path = *path, .line = region->line};
        }
        atlas->images_count += ((atlas->atlas.regions == EMBED_NULL) && (path->length != 0u)) ? 1u : 0u;
        return;
    }
    const unsigned int page = defold_page(atlas, *path);
    const Reddo2dAtlasPage *const own_page = &atlas->atlas.pages[(page != REDDO2D_NONE) ? page : 0u];
    region->page = (page != REDDO2D_NONE) ? page : 0u;
    region->width = own_page->width;
    region->height = own_page->height;
    region->original_width = own_page->width;
    region->original_height = own_page->height;
    for (unsigned int axis = 0u; (region->has_pivot != 0u) && (axis < 2u); axis += 1u)
    {
        const double place = pivot[axis] * (double)((axis == 0u) ? own_page->width : own_page->height);
        const int fits = (place > -32768.0) && (place < 32767.0);
        const double fixed = fits ? ((place * 65536.0) + ((place < 0.0) ? -0.5 : 0.5)) : 0.0;
        // the check keeps both numbers inside an embed_i32
        const embed_i32 whole = fits ? ((embed_i32)(place + 32768.5) - 32768) : 0;
        region->pivot_fixed[axis] = (embed_i32)fixed;
        region->pivot_x = (axis == 0u) ? whole : region->pivot_x;
        region->pivot_y = (axis == 1u) ? whole : region->pivot_y;
        if (!fits)
        {
            defold_refused(atlas, REDDO2D_RANGE, region->line);
        }
    }
}

// The tile `number` of a tile source as the frame at `place` of `animation`. The first tile is 1, at the top left
static void defold_tile_put(DefoldAtlas *atlas, const DefoldAnimation *animation, unsigned int place,
                            unsigned int number, unsigned int line)
{
    Reddo2dAtlasRegion region = {.line = line};
    if (atlas->atlas.regions != EMBED_NULL)
    {
        const Reddo2dAtlasPage *const page = &atlas->atlas.pages[0];
        const double margin = atlas->tile[DEFOLD_TILE_MARGIN];
        const double spacing = atlas->tile[DEFOLD_TILE_SPACING];
        const double across = (2.0 * margin) + spacing + atlas->tile[DEFOLD_TILE_WIDTH];
        const double down = (2.0 * margin) + spacing + atlas->tile[DEFOLD_TILE_HEIGHT];
        const int sized = (atlas->tile[DEFOLD_TILE_WIDTH] >= 1.0) && (atlas->tile[DEFOLD_TILE_HEIGHT] >= 1.0) &&
                          (across < 65536.0) && (down < 65536.0);
        // the sides of a page are below 2^31, and a step is at least 1, and so each count fits an unsigned int
        const unsigned int columns = sized ? (unsigned int)(((double)page->width + spacing) / across) : 0u;
        const unsigned int rows = sized ? (unsigned int)(((double)page->height + spacing) / down) : 0u;
        const unsigned long long tiles = (unsigned long long)columns * rows;
        if ((number == 0u) || (number > tiles))
        {
            defold_refused(atlas, REDDO2D_RANGE, line);
            return;
        }
        // the tile lies on the page, whose sides fit an unsigned int
        region.x = (unsigned int)(margin + ((double)((number - 1u) % columns) * across));
        region.y = (unsigned int)(margin + ((double)((number - 1u) / columns) * down));
        region.width = (unsigned int)atlas->tile[DEFOLD_TILE_WIDTH];
        region.height = (unsigned int)atlas->tile[DEFOLD_TILE_HEIGHT];
        region.original_width = region.width;
        region.original_height = region.height;
    }
    defold_frame_put(atlas, animation, place, region);
}

// the note for the animation `animation`, whose flip an atlas does not hold
static void defold_flip_noted(const DefoldAtlas *atlas, const DefoldAnimation *animation)
{
    if ((animation->flipped == 0u) || (atlas->atlas.regions == EMBED_NULL) || (atlas->args->notes_out == EMBED_NULL))
    {
        return;
    }
    VerbaLinea *const out = &atlas->args->notes_out->line;
    mmgr_line_put(out, "0: the animation `");
    (void)mmgr_line_put_n(out, animation->name.text, animation->name.length);
    mmgr_line_put(out, "` has a flip, and its regions in the atlas have none\n");
}

// The animation at the place of `walk`, up to the end of its body, as its regions
static void defold_animation_put(DefoldAtlas *atlas, AtlasWalk *walk)
{
    const DefoldAnimation animation = defold_animation(*walk);
    const unsigned int own = walk->inside;
    const unsigned int first = walk->line;
    unsigned int place = 0u;
    if (animation.frames > REDDO2D_REGIONS)
    {
        defold_refused(atlas, REDDO2D_TOO_LARGE, first);
        return;
    }
    while (atlas_walk_next(walk) && (walk->inside >= own))
    {
        const int member = (walk->depth == own) && !walk->ends && (walk->count != 0u);
        if (member && walk->body && statement_word_is(walk->words[0], "images"))
        {
            Reddo2dAtlasRegion region;
            StatementWord path;
            defold_image_read(atlas, walk, &region, &path);
            defold_frame_put(atlas, &animation, place, region);
            place += 1u;
        }
        else if (member && !walk->body && (walk->count > 1u) && statement_word_is(walk->words[0], "frames"))
        {
            for (unsigned int at = statement_word_is(walk->words[1], JSON_WORD_LIST) ? 2u : 1u; at < walk->count;
                 at += 1u)
            {
                defold_tile_put(atlas, &animation, place, defold_whole(walk, at), walk->line);
                place += 1u;
            }
        }
    }
    if ((animation.frames == 0u) && (animation.start != 0u) && (animation.end >= animation.start))
    {
        DefoldAnimation tiles = animation;
        tiles.frames = (animation.end - animation.start) + 1u;
        if (tiles.frames > REDDO2D_REGIONS)
        {
            defold_refused(atlas, REDDO2D_TOO_LARGE, first);
            return;
        }
        for (unsigned int at = 0u; at < tiles.frames; at += 1u)
        {
            defold_tile_put(atlas, &tiles, at, animation.start + at, first);
        }
    }
    defold_flip_noted(atlas, &animation);
}

// Each region of the text, or their counts with no tables. The first walk also takes the members of the root
static void defold_walked(DefoldAtlas *atlas)
{
    static const char *const s_numbers[DEFOLD_TILE_NUMBERS] = {"tile_width", "tile_height", "tile_margin",
                                                               "tile_spacing"};
    AtlasWalk walk = {.text = {atlas->args->text, atlas->args->length}};
    atlas->images_count = (atlas->atlas.regions == EMBED_NULL) ? 0u : atlas->images_count;
    atlas->atlas.regions_count = 0u;
    while ((atlas->answer == REDDO2D_READ) && atlas_walk_next(&walk))
    {
        if (walk.body && statement_word_is(walk.words[0], "images"))
        {
            Reddo2dAtlasRegion region;
            StatementWord path;
            defold_image_read(atlas, &walk, &region, &path);
            if (path.length != 0u)
            {
                if (!defold_image_named(atlas, path, region.name))
                {
                    defold_refused(atlas, REDDO2D_TEXT_LONG, region.line);
                }
                defold_region_put(atlas, &region);
            }
        }
        else if (walk.body && statement_word_is(walk.words[0], "animations"))
        {
            defold_animation_put(atlas, &walk);
        }
        else if (walk.body)
        {
            // a body of another member has nothing of the atlas
            const unsigned int own = walk.inside;
            while ((walk.inside >= own) && atlas_walk_next(&walk))
            {
            }
        }
        else
        {
            atlas->patterns = defold_member(&walk, "rename_patterns") ? walk.words[1] : atlas->patterns;
            atlas->tiles = defold_member(&walk, "image") ? walk.words[1] : atlas->tiles;
            for (unsigned int at = 0u; at < DEFOLD_TILE_NUMBERS; at += 1u)
            {
                atlas->tile[at] =
                    defold_member(&walk, s_numbers[at]) ? (double)defold_whole(&walk, 1u) : atlas->tile[at];
            }
        }
        if (atlas->atlas.regions_count > REDDO2D_REGIONS)
        {
            defold_refused(atlas, REDDO2D_TOO_LARGE, walk.line);
        }
    }
}

// The page of the image `image`, with its size from the caller. Its name goes from the folder of the atlas
static void defold_page_put(DefoldAtlas *atlas, DefoldImage *image)
{
    char path[DEFOLD_PATH];
    unsigned int up = 0u;
    unsigned int width = 0u;
    unsigned int height = 0u;
    VerbaLinea whole = mmgr_line_over(path, EMBED_SIZEOF(path));
    godot_plain_put(&whole, image->path);
    const int named = mmgr_line_finish(&whole) != 0u;
    if (!named || (atlas->args->sized == EMBED_NULL) ||
        !atlas->args->sized(atlas->args->context, path, &up, &width, &height))
    {
        defold_refused(atlas, named ? REDDO2D_NO_IMAGE : REDDO2D_TEXT_LONG, image->line);
        return;
    }
    image->page = atlas->atlas.pages_count;
    Reddo2dAtlasPage *const page = &atlas->atlas.pages[atlas->atlas.pages_count];
    *page = (Reddo2dAtlasPage){.width = width,
                               .height = height,
                               .format = REDDO2D_ATLAS_RGBA8888,
                               .filter_min = REDDO2D_ATLAS_NEAREST,
                               .filter_mag = REDDO2D_ATLAS_NEAREST};
    VerbaLinea line = mmgr_line_over(page->name, EMBED_SIZEOF(page->name));
    for (unsigned int at = 0u; at < up; at += 1u)
    {
        mmgr_line_put(&line, "../");
    }
    mmgr_line_put(&line, path + ((path[0] == '/') ? 1u : 0u));
    if (mmgr_line_finish(&line) == 0u)
    {
        defold_refused(atlas, REDDO2D_TEXT_LONG, image->line);
    }
    atlas->atlas.pages_count += 1u;
}

// the images sorted, each path once, with a page for each. The tables have their cells
static void defold_pages_put(DefoldAtlas *atlas)
{
    unsigned int kept = 0u;
    if (statement_sorted(atlas->images, atlas->images_count, EMBED_SIZEOF(DefoldImage), defold_image_order,
                         atlas->args->owner) == REDDO2D_NONE)
    {
        defold_refused(atlas, REDDO2D_NO_CELL, 0u);
        return;
    }
    for (unsigned int at = 0u; (atlas->answer == REDDO2D_READ) && (at < atlas->images_count); at += 1u)
    {
        if ((kept == 0u) || (defold_image_order(&atlas->images[kept - 1u], &atlas->images[at]) != 0))
        {
            atlas->images[kept] = atlas->images[at];
            defold_page_put(atlas, &atlas->images[kept]);
            kept += 1u;
        }
    }
    atlas->images_count = kept;
}

unsigned int reddo2d_atlas_defold_converted(const Reddo2dAtlasConvertCfg *args)
{
    DefoldAtlas atlas = {.args = args, .patterns = {"", 0u}, .tiles = {"", 0u}, .answer = REDDO2D_READ};
    *args->line_out = 0u;
    defold_walked(&atlas);
    const unsigned int regions = atlas.atlas.regions_count;
    // a tile source has one image, and it is not in the count of the walk
    const int tiled = (atlas.images_count == 0u) && (atlas.tiles.length != 0u);
    const unsigned int images = tiled ? 1u : atlas.images_count;
    if ((atlas.answer != REDDO2D_READ) || (regions == 0u) || (images == 0u))
    {
        *args->line_out = atlas.line;
        return atlas.answer;
    }
    // each image has a line of the text, and the regions are inside their bound, and so the bytes fit a size
    const embed_word images_bytes = (embed_word)images * EMBED_SIZEOF(DefoldImage);
    const embed_word regions_bytes = (embed_word)regions * EMBED_SIZEOF(Reddo2dAtlasRegion);
    unsigned char *const cell = (unsigned char *)g_platform_guard->temporary_buf_alloc(
        images_bytes + regions_bytes + ((embed_word)images * EMBED_SIZEOF(Reddo2dAtlasPage)), args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the images begin with a pointer, and the two other records hold numbers of 32 bits at most. Thus each is in line
    atlas.images = (DefoldImage *)(void *)cell;
    atlas.atlas.pages = (Reddo2dAtlasPage *)(void *)(cell + images_bytes + regions_bytes);
    atlas.atlas.pages_room = images;
    if (tiled)
    {
        atlas.images[0] = (DefoldImage){.path = atlas.tiles};
        atlas.images_count = 1u;
    }
    else
    {
        defold_walked(&atlas);
    }
    defold_pages_put(&atlas);
    atlas.atlas.regions = (Reddo2dAtlasRegion *)(void *)(cell + images_bytes);
    atlas.atlas.regions_room = regions;
    if (atlas.answer == REDDO2D_READ)
    {
        defold_walked(&atlas);
    }
    if (atlas.answer == REDDO2D_READ)
    {
        const unsigned int sorted = EMBED_CALL(reddo2d_atlas.sorted, Reddo2dAtlasCfg, .atlas = &atlas.atlas,
                                               .owner = args->owner, .line_out = &atlas.line);
        atlas.answer = sorted;
    }
    if (atlas.answer == REDDO2D_READ)
    {
        EMBED_CALL(reddo2d_atlas.written, Reddo2dAtlasCfg, .atlas_read = &atlas.atlas, .text_out = args->text_out,
                   .form = REDDO2D_ATLAS_PRETTY);
        atlas.answer = mmgr_line_ok(&args->text_out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
    }
    *args->line_out = (atlas.answer != REDDO2D_READ) ? atlas.line : 0u;
    g_platform_guard->buf_release(cell, args->owner);
    return atlas.answer;
}
