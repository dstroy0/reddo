// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert_godot.c: the animations of a text of Godot (godot_text.h) as the text of a JSON atlas with a texture
// for each image file. The conversion of atlas_convert.c then makes the atlas for a game from it.
//
// A `SpriteFrames` has a list of animations. Each one has its `name`, its `speed` in frames a second, and its `frames`.
// A frame of Godot 4 has its `duration` in frames, and one of Godot 3 is its texture alone. A texture is an image file,
// or an `AtlasTexture`, which is a `region` of such a file. The `margin` of that has the place of the region in a
// larger image and what the larger image has more. The source is `sprite_frames.cpp` and `atlas_texture.cpp` of Godot.
//
// The times of an animation are whole milliseconds. The end of each frame rounds once from the start of the animation,
// and the sum of the times is that of the animation. A text with more than one `SpriteFrames` has the name
// of a node before the name of each animation
#include "atlas_convert_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "godot_text_internal.h"

// the bytes of a name or a path at most, its end among them
#define SHEET_NAME 1024u
#define SHEET_PROJECT "res://"

// The numbers of a region, in the order of Godot
#define SHEET_X 0u
#define SHEET_Y 1u
#define SHEET_WIDTH 2u
#define SHEET_HEIGHT 3u
#define SHEET_NUMBERS 4u

// A texture: its `id`, and 1 in `cut` for a region of a file. A file has its `path` and its size. A region has the `id`
// of its file in `path`. `used` is 1 for a file that a frame has, and `up` counts the folders from it to the project
typedef struct
{
    StatementWord id;
    unsigned int cut;
    unsigned int used;
    unsigned int up;
    unsigned int line;
    StatementWord path;
    double region[SHEET_NUMBERS];
    double margin[SHEET_NUMBERS];
} SheetTexture;

// a `SpriteFrames`: its `id`, the place of its first statement, and the line before that
typedef struct
{
    StatementWord id;
    unsigned int at;
    unsigned int line;
} SheetFrames;

// The atlas on its way: the two tables with their counts, and the page that goes out. The page is REDDO2D_NONE for the
// look at which files the frames have
typedef struct
{
    const Reddo2dAtlasConvertCfg *args;
    SheetTexture *textures;
    unsigned int textures_count;
    SheetFrames *sheets;
    unsigned int sheets_count;
    unsigned int page;
    unsigned int line;
    unsigned int answer;
    VerbaLinea *out;
} SheetAtlas;

// A walk over the statements of the text. `depth` is the count of the bodies round the statement in `words`, and `body`
// is 1 where that statement begins one
typedef struct
{
    StatementWord text;
    unsigned int at;
    unsigned int line;
    unsigned int depth;
    unsigned int inside;
    unsigned int count;
    int body;
    int ends;
    StatementWord words[REDDO2D_WORDS];
} SheetWalk;

// The next statement into the walk. The answer is 1, or 0 at the end of the text
static int sheet_next(SheetWalk *walk)
{
    walk->count = 0u;
    walk->depth = walk->inside;
    while ((walk->count == 0u) && (walk->at < walk->text.length))
    {
        const StatementLine line = statement_line(walk->text.text, walk->text.length, walk->at);
        walk->at = line.next;
        walk->line += 1u;
        const int read = statement_words_split(line.text, line.length, walk->words, &walk->count) == REDDO2D_READ;
        // a comment is no statement
        walk->count = (read && (walk->count != 0u) && (walk->words[0].text[0] != ';')) ? walk->count : 0u;
    }
    walk->body = (walk->count > 1u) && statement_word_is(walk->words[walk->count - 1u], JSON_BODY) &&
                 (walk->words[walk->count - 1u].text[-1] != '"');
    walk->ends = (walk->count == 1u) && statement_word_is(walk->words[0], JSON_END);
    walk->inside += walk->body ? 1u : 0u;
    walk->inside -= (walk->ends && (walk->inside != 0u)) ? 1u : 0u;
    walk->depth = walk->ends ? walk->inside : walk->depth;
    return walk->count != 0u;
}

// the value of the key `key` in the head of the section of the walk, a string, empty for none
static StatementWord sheet_key(const SheetWalk *walk, const char *key)
{
    StatementWord value = {"", 0u};
    for (unsigned int at = 1u; (at + 1u) < walk->count; at += 1u)
    {
        const int is = (walk->words[at].text[-1] != '"') && statement_word_is(walk->words[at], key);
        value = (is && (value.length == 0u)) ? walk->words[at + 1u] : value;
    }
    return value;
}

// `number` in whole pixels, with `more` added before the part below 1 goes. Godot takes a size with no such part. A
// place takes the nearest pixel, as an atlas has whole pixels
static double sheet_pixel(double number, double more)
{
    const double moved = number + more;
    const int fits = (moved > -2147483648.0) && (moved < 2147483647.0);
    const double whole = fits ? (double)(int)moved : 0.0;
    return (whole > moved) ? (whole - 1.0) : whole;
}

// the numbers of the `Rect2` of the walk into `numbers`, in whole pixels
static void sheet_rect(const SheetWalk *walk, double *numbers)
{
    for (unsigned int at = 0u; (at < SHEET_NUMBERS) && ((at + 2u) < walk->count); at += 1u)
    {
        double number = 0.0;
        (void)statement_number(walk->words[at + 2u], &number);
        numbers[at] = sheet_pixel(number, (at < SHEET_WIDTH) ? 0.5 : 0.0);
    }
}

// The order of two textures: the files before the regions, and then by the bytes of the `id`
static int sheet_order(const void *one, const void *other)
{
    // Explicit casts read the two records as the sort gives them
    const SheetTexture *const first = (const SheetTexture *)one;
    const SheetTexture *const second = (const SheetTexture *)other;
    const unsigned int least = (first->id.length < second->id.length) ? first->id.length : second->id.length;
    const embed_iword bytes =
        EMBED_CALL(memor.cmp, MemoriaCfg, .src = first->id.text, .other = second->id.text, .bytes = least);
    const int cut = (first->cut > second->cut) - (first->cut < second->cut);
    const int order = (cut != 0) ? cut : ((bytes > 0) - (bytes < 0));
    const int length = (first->id.length < second->id.length) ? -1 : (first->id.length > second->id.length);
    return (order != 0) ? order : length;
}

// the texture of the `id`, a region with `cut`, by a binary search, EMBED_NULL for none
static SheetTexture *sheet_found(const SheetAtlas *atlas, StatementWord id, unsigned int cut)
{
    const SheetTexture wanted = {.id = id, .cut = cut};
    unsigned int low = 0u;
    unsigned int high = atlas->textures_count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        const int order = sheet_order(&atlas->textures[middle], &wanted);
        low = (order < 0) ? (middle + 1u) : low;
        high = (order < 0) ? high : middle;
    }
    const int is = (low < atlas->textures_count) && (sheet_order(&atlas->textures[low], &wanted) == 0);
    return is ? &atlas->textures[low] : EMBED_NULL;
}

// The texture of the value at the word `at` of the walk, `ExtResource` or `SubResource` with an id. EMBED_NULL is for
// another value
static SheetTexture *sheet_texture(const SheetAtlas *atlas, const SheetWalk *walk, unsigned int at)
{
    const int named = (at + 1u) < walk->count;
    const int file = named && statement_word_is(walk->words[at], "ExtResource");
    const int cut = named && statement_word_is(walk->words[at], "SubResource");
    return (file || cut) ? sheet_found(atlas, walk->words[at + 1u], cut ? 1u : 0u) : EMBED_NULL;
}

// The tables of the text, or with no tables their counts alone. A table has room for each record that the first call
// counted
static void sheet_tables(SheetAtlas *atlas)
{
    SheetWalk walk = {.text = {atlas->args->text, atlas->args->length}};
    SheetTexture *cut = EMBED_NULL;
    int main_frames = 0;
    atlas->textures_count = 0u;
    atlas->sheets_count = 0u;
    while (sheet_next(&walk))
    {
        if (walk.depth == 0u)
        {
            const StatementWord type = sheet_key(&walk, "type");
            const int external = statement_word_is(walk.words[0], "ext_resource");
            const int inner = statement_word_is(walk.words[0], "sub_resource");
            const int region = inner && statement_word_is(type, "AtlasTexture");
            main_frames = main_frames ||
                          (statement_word_is(walk.words[0], GODOT_RESOURCE) && statement_word_is(type, "SpriteFrames"));
            const int frames = (inner && statement_word_is(type, "SpriteFrames")) ||
                               (main_frames && statement_word_is(walk.words[0], "resource"));
            cut = EMBED_NULL;
            if ((external || region) && (atlas->textures != EMBED_NULL))
            {
                SheetTexture *const texture = &atlas->textures[atlas->textures_count];
                *texture = (SheetTexture){.id = sheet_key(&walk, "id"),
                                          .cut = region ? 1u : 0u,
                                          .line = walk.line,
                                          .path = external ? sheet_key(&walk, "path") : (StatementWord){"", 0u}};
                cut = region ? texture : cut;
            }
            if (frames && walk.body && (atlas->sheets != EMBED_NULL))
            {
                atlas->sheets[atlas->sheets_count] =
                    (SheetFrames){.id = sheet_key(&walk, "id"), .at = walk.at, .line = walk.line};
            }
            atlas->textures_count += (external || region) ? 1u : 0u;
            atlas->sheets_count += (frames && walk.body) ? 1u : 0u;
        }
        else if ((cut != EMBED_NULL) && (walk.depth == 1u))
        {
            const int file = (walk.count == 3u) && statement_word_is(walk.words[0], "atlas") &&
                             statement_word_is(walk.words[1], "ExtResource");
            cut->path = file ? walk.words[2] : cut->path;
            if (statement_word_is(walk.words[0], "region"))
            {
                sheet_rect(&walk, cut->region);
            }
            if (statement_word_is(walk.words[0], "margin"))
            {
                sheet_rect(&walk, cut->margin);
            }
        }
    }
}

// The name of the first node with the `SpriteFrames` of the `id`, or the `id` where no node has it
static StatementWord sheet_node(const SheetAtlas *atlas, StatementWord id)
{
    SheetWalk walk = {.text = {atlas->args->text, atlas->args->length}};
    StatementWord node = {"", 0u};
    StatementWord found = id;
    int more = 1;
    while (more && sheet_next(&walk))
    {
        const int is =
            (walk.depth == 1u) && (walk.count == 3u) && (node.length != 0u) &&
            (statement_word_is(walk.words[0], "sprite_frames") || statement_word_is(walk.words[0], "frames")) &&
            statement_word_is(walk.words[1], "SubResource") && (walk.words[2].length == id.length) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = walk.words[2].text, .other = id.text, .bytes = id.length) == 0);
        if (walk.depth == 0u)
        {
            node = statement_word_is(walk.words[0], "node") ? sheet_key(&walk, "name") : (StatementWord){"", 0u};
        }
        found = is ? node : found;
        more = !is;
    }
    return found;
}

// An animation: the name of its node, empty where the text has one `SpriteFrames` alone, its own name, and its speed.
// `time` is the time of its frames so far in milliseconds, and `index` counts them
typedef struct
{
    StatementWord node;
    StatementWord name;
    double speed;
    double time;
    unsigned int index;
} SheetAnimation;

// `time` as whole milliseconds
static double sheet_whole(double time)
{
    // a time past the bound of a frame is no time of an animation
    return ((time >= 0.0) && (time < 4e9)) ? (double)(unsigned int)(time + 0.5) : 0.0;
}

// The frame with the texture `texture`, which shows for `duration` frames of `animation`. A frame with no image takes
// its time and gives no region
static void sheet_frame_put(SheetAtlas *atlas, SheetAnimation *animation, const SheetTexture *texture, double duration)
{
    const double before = sheet_whole(animation->time);
    animation->time += (animation->speed > 0.0) ? ((1000.0 * duration) / animation->speed) : 0.0;
    const unsigned int index = animation->index;
    animation->index += 1u;
    SheetTexture *const file =
        ((texture != EMBED_NULL) && (texture->cut != 0u)) ? sheet_found(atlas, texture->path, 0u) : EMBED_NULL;
    const SheetTexture *const page = ((texture != EMBED_NULL) && (texture->cut == 0u)) ? texture : file;
    if (page == EMBED_NULL)
    {
        return;
    }
    // the page is a record of the table, whose count is an unsigned int
    const unsigned int place = (unsigned int)(page - atlas->textures);
    if (atlas->page != place)
    {
        atlas->textures[place].used = (atlas->page == REDDO2D_NONE) ? 1u : atlas->textures[place].used;
        return;
    }
    char name[SHEET_NAME];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    (void)mmgr_line_put_n(&line, animation->node.text, animation->node.length);
    mmgr_line_put(&line, (animation->node.length != 0u) ? "/" : "");
    (void)mmgr_line_put_n(&line, animation->name.text, animation->name.length);
    mmgr_line_ch(&line, '_');
    mmgr_line_decimal(&line, index, 2u);
    mmgr_line_put(&line, ".png");
    // a name is below SHEET_NAME, its bound
    const unsigned int length = (unsigned int)mmgr_line_finish(&line);
    // a region with no size is the whole file
    const double *const region = texture->region;
    const double width = (region[SHEET_WIDTH] > 0.0) ? region[SHEET_WIDTH] : page->region[SHEET_WIDTH];
    const double height = (region[SHEET_HEIGHT] > 0.0) ? region[SHEET_HEIGHT] : page->region[SHEET_HEIGHT];
    const AtlasImage image = {.name = {name, length},
                              .x = region[SHEET_X],
                              .y = region[SHEET_Y],
                              .width = width,
                              .height = height,
                              .left = texture->margin[SHEET_X],
                              .top = texture->margin[SHEET_Y],
                              .wide = width + texture->margin[SHEET_WIDTH],
                              .tall = height + texture->margin[SHEET_HEIGHT],
                              .time = sheet_whole(animation->time) - before};
    const unsigned int answer = (length != 0u) ? atlas_image_put(atlas->out, &image) : REDDO2D_TEXT_LONG;
    atlas->answer = (atlas->answer == REDDO2D_READ) ? answer : atlas->answer;
}

// The animation whose statements begin at the place of `walk`, up to the end of its body. The first look finds its name
// and its speed, which come after its frames, and the second one gives the frames
static void sheet_animation_put(SheetAtlas *atlas, SheetWalk *walk, StatementWord node)
{
    SheetWalk look = *walk;
    SheetAnimation animation = {.node = node, .speed = 5.0};
    const unsigned int own = walk->inside;
    int frames = 0;
    while (sheet_next(&look) && (look.inside >= own))
    {
        const int member = (look.depth == own) && (look.count > 1u);
        const StatementWord value = member ? look.words[look.count - 1u] : (StatementWord){"", 0u};
        animation.name = (member && statement_word_is(look.words[0], "name")) ? value : animation.name;
        if (member && statement_word_is(look.words[0], "speed"))
        {
            (void)statement_number(value, &animation.speed);
        }
    }
    SheetTexture *texture = EMBED_NULL;
    double duration = 1.0;
    while (sheet_next(walk) && (walk->inside >= own))
    {
        const unsigned int depth = walk->depth - own;
        if ((depth == 0u) && !walk->ends)
        {
            frames = walk->body && statement_word_is(walk->words[0], "frames");
        }
        else if (frames && (depth == 1u) && !walk->body)
        {
            // a frame of Godot 3 is its texture, and the end of a frame of Godot 4 comes after its members
            texture = walk->ends ? texture : sheet_texture(atlas, walk, 1u);
            atlas->line = walk->line;
            sheet_frame_put(atlas, &animation, texture, duration);
        }
        else if (frames && (depth == 1u))
        {
            texture = EMBED_NULL;
            duration = 1.0;
        }
        else if (frames && (depth == 2u) && (walk->count > 1u))
        {
            texture = statement_word_is(walk->words[0], "texture") ? sheet_texture(atlas, walk, 1u) : texture;
            if (statement_word_is(walk->words[0], "duration"))
            {
                (void)statement_number(walk->words[1], &duration);
            }
        }
    }
}

// each frame of each `SpriteFrames` whose image is on the page of `atlas`
static void sheet_frames_put(SheetAtlas *atlas)
{
    for (unsigned int at = 0u; at < atlas->sheets_count; at += 1u)
    {
        const SheetFrames *const sheet = &atlas->sheets[at];
        const StatementWord node = (atlas->sheets_count > 1u) ? sheet_node(atlas, sheet->id) : (StatementWord){"", 0u};
        SheetWalk walk = {
            .text = {atlas->args->text, atlas->args->length}, .at = sheet->at, .line = sheet->line, .inside = 1u};
        int animations = 0;
        while (sheet_next(&walk) && (walk.inside != 0u))
        {
            if ((walk.depth == 1u) && !walk.ends)
            {
                animations = walk.body && statement_word_is(walk.words[0], "animations");
            }
            else if (animations && (walk.depth == 2u) && walk.body)
            {
                sheet_animation_put(atlas, &walk, node);
            }
        }
    }
}

// The sizes of the files that the frames have, from the caller. The answer is REDDO2D_READ, or REDDO2D_NO_IMAGE for a
// file that the caller does not find
static unsigned int sheet_sizes(SheetAtlas *atlas)
{
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < atlas->textures_count); at += 1u)
    {
        SheetTexture *const texture = &atlas->textures[at];
        char path[SHEET_NAME];
        unsigned int width = 0u;
        unsigned int height = 0u;
        const Reddo2dXml text = {.text = texture->path.text, .length = texture->path.length};
        const int named =
            (texture->used != 0u) && (atlas->args->sized != EMBED_NULL) &&
            (EMBED_CALL(reddo2d_xml.unescaped, Reddo2dXmlCfg, .xml_read = &text,
                        .piece = {.at = 0u, .end_at = texture->path.length, .length = texture->path.length},
                        .out = path, .room = SHEET_NAME) != REDDO2D_NONE);
        const int found = named && atlas->args->sized(atlas->args->context, path, &texture->up, &width, &height);
        texture->region[SHEET_WIDTH] = found ? (double)width : texture->region[SHEET_WIDTH];
        texture->region[SHEET_HEIGHT] = found ? (double)height : texture->region[SHEET_HEIGHT];
        answer = ((texture->used != 0u) && !found) ? REDDO2D_NO_IMAGE : answer;
        atlas->line = (answer != REDDO2D_READ) ? texture->line : 0u;
    }
    return answer;
}

// The page of the file `texture` onto the text, with its images. Its name goes from the folder of the atlas
static unsigned int sheet_page_put(SheetAtlas *atlas, const SheetTexture *texture)
{
    char name[SHEET_NAME];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    const unsigned int scheme = (unsigned int)(EMBED_SIZEOF(SHEET_PROJECT) - 1u);
    const int whole =
        (texture->path.length > scheme) && (EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = texture->path.text,
                                                       .cap = texture->path.length, .other = SHEET_PROJECT) != 0);
    const unsigned int from = whole ? scheme : 0u;
    for (unsigned int at = 0u; at < texture->up; at += 1u)
    {
        mmgr_line_put(&line, "../");
    }
    (void)mmgr_line_put_n(&line, texture->path.text + from, texture->path.length - from);
    // a name is below SHEET_NAME, its bound
    const unsigned int length = (unsigned int)mmgr_line_finish(&line);
    unsigned int answer = (length != 0u)
                              ? atlas_texture_begun(atlas->out, (StatementWord){name, length},
                                                    texture->region[SHEET_WIDTH], texture->region[SHEET_HEIGHT])
                              : REDDO2D_TEXT_LONG;
    if (answer == REDDO2D_READ)
    {
        sheet_frames_put(atlas);
        answer = atlas->answer;
    }
    mmgr_line_put(atlas->out, "  end\n");
    return answer;
}

unsigned int reddo2d_atlas_godot_converted(const Reddo2dAtlasConvertCfg *args)
{
    SheetAtlas atlas = {.args = args, .page = REDDO2D_NONE};
    *args->line_out = 0u;
    sheet_tables(&atlas);
    if (atlas.sheets_count == 0u)
    {
        return REDDO2D_READ;
    }
    // the text has a line for each record, and its bound keeps the bytes of both tables inside a size
    const embed_word textures = (embed_word)atlas.textures_count * EMBED_SIZEOF(SheetTexture);
    unsigned char *const cell = (unsigned char *)g_platform_guard->temporary_buf_alloc(
        textures + ((embed_word)atlas.sheets_count * EMBED_SIZEOF(SheetFrames)), args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // both records begin with a pointer, and so the second table follows the first one in line
    atlas.textures = (SheetTexture *)(void *)cell;
    atlas.sheets = (SheetFrames *)(void *)(cell + textures);
    sheet_tables(&atlas);
    unsigned int used = 0u;
    // two textures of one id are no file of Godot
    unsigned int answer = (statement_sorted(atlas.textures, atlas.textures_count, EMBED_SIZEOF(SheetTexture),
                                            sheet_order, args->owner) == REDDO2D_NONE)
                              ? REDDO2D_NO_CELL
                              : REDDO2D_READ;
    if (answer == REDDO2D_READ)
    {
        sheet_frames_put(&atlas);
        answer = sheet_sizes(&atlas);
    }
    PlatformText text;
    atlas_images_begun(args, &text);
    atlas.out = &text.line;
    for (unsigned int page = 0u; (answer == REDDO2D_READ) && (page < atlas.textures_count); page += 1u)
    {
        if (atlas.textures[page].used != 0u)
        {
            atlas.page = page;
            used += 1u;
            answer = sheet_page_put(&atlas, &atlas.textures[page]);
        }
    }
    const unsigned int refused = (answer != REDDO2D_READ) ? atlas.line : 0u;
    if ((answer == REDDO2D_READ) && (used == 0u))
    {
        // the animations have no image, and there is no atlas
        platform_text_ended(&text);
    }
    else
    {
        answer = atlas_images_ended(args, &text, answer);
        *args->line_out = refused;
    }
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}
