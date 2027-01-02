// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert.c: a JSON atlas as an atlas of regions. The read of the text gives the tree of the file. The write goes
// over the pages, over the images of each, and then over the tags.
//
// The atlas goes through its own read before the call ends, as that read finds two regions of one name and one index.
// The write then starts again with whole names, and after that with no tag
#include "atlas_convert.h"
#include "armature_convert_internal.h"
#include "atlas.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform_pool.h"

// how the write names the images: with an index from the number of a name, with whole names, and with no tag
#define CONVERT_INDEXED 0u
#define CONVERT_WHOLE 1u
#define CONVERT_UNTAGGED 2u
#define CONVERT_WAYS 3u

// the digits of an index at most, whose number is inside 32 bits
#define CONVERT_DIGITS 9u

// the digits that Adobe Animate puts at the end of the name of each frame
#define CONVERT_ANIMATE 4u

// A name of a region: its text, and the digits of its index, none for a region that is no frame
typedef struct
{
    StatementWord text;
    StatementWord index;
} ConvertName;

// the member `key` of the object at `at` of `tree` as a number, `other` where the object or the member is not there
static double convert_number(const JsonTree *tree, unsigned int at, const char *key, double other)
{
    return (at != REDDO2D_NONE) ? armature_number(tree, at, key, other) : other;
}

// the name of the file of the image `item`, the name of the item in a hash and its `filename` in an array
static StatementWord convert_file_name(const JsonTree *tree, unsigned int item)
{
    const StatementWord named = armature_text(tree, item, "filename");
    return (named.length != 0u) ? named : tree->nodes[item].key;
}

// `name` with no end of an image file
static StatementWord convert_stem(StatementWord name)
{
    static const char *const s_ends[] = {"png", "jpg", "jpeg", "webp", "ase", "aseprite",
                                         "gif", "bmp", "tga",  "svg",  "psd", "PNG"};
    const char *const dot =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = name.text, .cap = name.length, .byte = '.');
    if ((dot == EMBED_NULL) || (dot == name.text))
    {
        return name;
    }
    // the dot is inside the name, whose length is an unsigned int
    const unsigned int stem = (unsigned int)(dot - name.text);
    const StatementWord end = {dot + 1u, name.length - stem - 1u};
    int image = 0;
    for (unsigned int at = 0u; !image && (at < (EMBED_SIZEOF(s_ends) / EMBED_SIZEOF(s_ends[0]))); at += 1u)
    {
        image = json_word_is(end, s_ends[at]);
    }
    return image ? (StatementWord){name.text, stem} : name;
}

// The name `stem` parted at the last `mark`, where digits alone come after it. The parts are the name of an animation
// and the index of its frame
static ConvertName convert_parted(StatementWord stem, embed_u8 mark)
{
    const char *const last =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = stem.text, .cap = stem.length, .byte = mark);
    const ConvertName whole = {stem, {"", 0u}};
    if ((last == EMBED_NULL) || (last == stem.text))
    {
        return whole;
    }
    // the mark is inside the name, whose length is an unsigned int
    const unsigned int front = (unsigned int)(last - stem.text);
    const unsigned int digits = stem.length - front - 1u;
    const int number =
        (digits != 0u) && (digits <= CONVERT_DIGITS) &&
        (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = last + 1u, .cap = digits, .other = "0123456789") == digits);
    return number ? (ConvertName){{stem.text, front}, {last + 1u, digits}} : whole;
}

// The name `stem` parted before its last four digits, as Adobe Animate names its frames. The digits before those are a
// part of the name
static ConvertName convert_animated(StatementWord stem)
{
    const unsigned int front = (stem.length > CONVERT_ANIMATE) ? (stem.length - CONVERT_ANIMATE) : 0u;
    const int number = (front != 0u) && (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = stem.text + front,
                                                    .cap = CONVERT_ANIMATE, .other = "0123456789") == CONVERT_ANIMATE);
    return number ? (ConvertName){{stem.text, front}, {stem.text + front, CONVERT_ANIMATE}}
                  : (ConvertName){stem, {"", 0u}};
}

// the name of the region of the image `item` in the way `way`
static ConvertName convert_named(const JsonTree *tree, unsigned int item, unsigned int way)
{
    const StatementWord name = convert_file_name(tree, item);
    const ConvertName whole = {(way == CONVERT_INDEXED) ? convert_stem(name) : name, {"", 0u}};
    if (way != CONVERT_INDEXED)
    {
        return whole;
    }
    const ConvertName parted = convert_parted(whole.text, '_');
    const int timed = json_child(tree, item, "duration") != REDDO2D_NONE;
    const ConvertName named = ((parted.index.length == 0u) && timed) ? convert_parted(whole.text, ' ') : parted;
    return (named.index.length == 0u) ? convert_animated(whole.text) : named;
}

// a line of the numbers `one` and `other` under the key `key`
static void convert_pair_put(VerbaLinea *out, const char *key, double one, double other)
{
    mmgr_line_put(out, key);
    mmgr_line_general(out, one, 9u, 0u, EMBED_FALSE);
    mmgr_line_put(out, ", ");
    mmgr_line_general(out, other, 9u, 0u, EMBED_FALSE);
}

// The place in `path` after its last `mark`, 0 for none
static unsigned int convert_after(StatementWord path, embed_u8 mark)
{
    const char *const last =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path.text, .cap = path.length, .byte = mark);
    // the mark is inside the path, whose length is an unsigned int
    return (last != EMBED_NULL) ? ((unsigned int)(last - path.text) + 1u) : 0u;
}

// The name of the page of the image file `path`. Aseprite gives the whole path of the sheet that it wrote, on the
// machine that wrote it. Such a path has a drive or starts at a slash, and the page has the name of its file alone
static StatementWord convert_page_name(StatementWord path)
{
    const unsigned int drive = convert_after(path, ':');
    const unsigned int slash = convert_after(path, '/');
    const unsigned int back = convert_after(path, '\\');
    const int whole = (path.length != 0u) && ((drive != 0u) || (path.text[0] == '/') || (path.text[0] == '\\'));
    unsigned int start = (slash > back) ? slash : back;
    start = (drive > start) ? drive : start;
    return whole ? (StatementWord){path.text + start, path.length - start} : path;
}

// The keys of the image `item` of `tree` onto `out`, after the line of the name of its region
static void convert_image_put(VerbaLinea *out, const JsonTree *tree, unsigned int item)
{
    const unsigned int frame = json_child(tree, item, "frame");
    const unsigned int kept = json_child(tree, item, "spriteSourceSize");
    const unsigned int source = json_child(tree, item, "sourceSize");
    const double width = convert_number(tree, frame, "w", 0.0);
    const double height = convert_number(tree, frame, "h", 0.0);
    const double left = convert_number(tree, kept, "x", 0.0);
    const double top = convert_number(tree, kept, "y", 0.0);
    const double wide = convert_number(tree, source, "w", width);
    const double tall = convert_number(tree, source, "h", height);
    convert_pair_put(out, "  bounds: ", convert_number(tree, frame, "x", 0.0), convert_number(tree, frame, "y", 0.0));
    convert_pair_put(out, ", ", width, height);
    if ((left != 0.0) || (top != 0.0) || (wide != width) || (tall != height))
    {
        // the offset of an atlas goes from the bottom of the image
        convert_pair_put(out, "\n  offsets: ", left, tall - top - height);
        convert_pair_put(out, ", ", wide, tall);
    }
    mmgr_line_put(out, armature_truth(tree, item, "rotated", 0) ? "\n  rotate: 270\n" : "\n");
    const unsigned int pivot = json_child(tree, item, "pivot");
    const unsigned int origin = (pivot != REDDO2D_NONE) ? pivot : json_child(tree, item, "anchor");
    if (origin != REDDO2D_NONE)
    {
        // the file gives the origin as a part of the whole image, and a region takes it in pixels from its own corner
        convert_pair_put(out, "  pivot: ", (convert_number(tree, origin, "x", 0.0) * wide) - left,
                         (convert_number(tree, origin, "y", 0.0) * tall) - top);
        mmgr_line_ch(out, '\n');
    }
    const double time = armature_number(tree, item, "duration", 0.0);
    if (time > 0.0)
    {
        mmgr_line_put(out, "  duration: ");
        mmgr_line_general(out, time, 9u, 0u, EMBED_FALSE);
        mmgr_line_ch(out, '\n');
    }
}

// the image at the place `at` of the list or the hash of the page `page`, REDDO2D_NONE past its end
static unsigned int convert_image_at(const JsonTree *tree, unsigned int page, unsigned int at)
{
    unsigned int end = 0u;
    unsigned int item = armature_first(tree, page, "frames", &end);
    for (unsigned int walked = 0u; (walked < at) && (item < end); walked += 1u)
    {
        item = tree->nodes[item].next;
    }
    return (item < end) ? item : REDDO2D_NONE;
}

// The frames of the tag `tag` as regions of its name. A tag goes from its first frame to its last, or back with
// `reverse`. With `pingpong` it goes to its last frame and back, and each end comes once. The answer is the count of
// its regions
static unsigned int convert_tag_put(VerbaLinea *out, const JsonTree *tree, unsigned int page, unsigned int tag)
{
    unsigned int regions = 0u;
    const StatementWord direction = armature_text(tree, tag, "direction");
    const double from = armature_number(tree, tag, "from", 0.0);
    const double to = armature_number(tree, tag, "to", from);
    if ((from < 0.0) || (to < from) || (to >= (double)REDDO2D_REGIONS))
    {
        return regions;
    }
    // each place is from 0 to below REDDO2D_REGIONS, as the check above gives
    const unsigned int first = (unsigned int)from;
    const unsigned int count = ((unsigned int)to - first) + 1u;
    const int back = json_word_is(direction, "reverse") || json_word_is(direction, "pingpong_reverse");
    const int both = json_word_is(direction, "pingpong") || json_word_is(direction, "pingpong_reverse");
    const unsigned int frames = (both && (count > 2u)) ? ((2u * count) - 2u) : count;
    for (unsigned int index = 0u; index < frames; index += 1u)
    {
        const unsigned int along = (index < count) ? index : (frames - index);
        const unsigned int item = convert_image_at(tree, page, first + (back ? (count - 1u - along) : along));
        if (item == REDDO2D_NONE)
        {
            continue;
        }
        json_string_put(out, armature_text(tree, tag, "name"), tree->entities);
        mmgr_line_put(out, "\n  index: ");
        mmgr_line_decimal(out, index, 1u);
        mmgr_line_ch(out, '\n');
        convert_image_put(out, tree, item);
        regions += 1u;
    }
    return regions;
}

// the page `page` of `tree` onto `out`, its images named in the way `way`. `meta` has its size where the page has none.
// The answer is the count of its regions
static unsigned int convert_page_put(const Reddo2dAtlasConvertCfg *args, const JsonTree *tree, unsigned int page,
                                     unsigned int meta, unsigned int way)
{
    VerbaLinea *const out = &args->text_out->line;
    unsigned int regions = 0u;
    const unsigned int about = (json_child(tree, page, "image") != REDDO2D_NONE) ? page : meta;
    const StatementWord image =
        (about != REDDO2D_NONE) ? convert_page_name(armature_text(tree, about, "image")) : (StatementWord){"", 0u};
    if (image.length != 0u)
    {
        json_string_put(out, image, tree->entities);
    }
    else
    {
        mmgr_line_put(out, args->image);
    }
    const unsigned int size = (about != REDDO2D_NONE) ? json_child(tree, about, "size") : REDDO2D_NONE;
    convert_pair_put(out, "\nsize: ", convert_number(tree, size, "w", 0.0), convert_number(tree, size, "h", 0.0));
    mmgr_line_ch(out, '\n');
    unsigned int end = 0u;
    for (unsigned int item = armature_first(tree, page, "frames", &end); item < end; item = tree->nodes[item].next)
    {
        const ConvertName name = convert_named(tree, item, way);
        json_string_put(out, name.text, tree->entities);
        mmgr_line_ch(out, '\n');
        if (name.index.length != 0u)
        {
            mmgr_line_put(out, "  index: ");
            (void)mmgr_line_put_n(out, name.index.text, name.index.length);
            mmgr_line_ch(out, '\n');
        }
        convert_image_put(out, tree, item);
        regions += 1u;
    }
    unsigned int last = 0u;
    for (unsigned int tag = ((meta != REDDO2D_NONE) && (way != CONVERT_UNTAGGED))
                                ? armature_first(tree, meta, "frameTags", &last)
                                : 0u;
         tag < last; tag = tree->nodes[tag].next)
    {
        regions += convert_tag_put(out, tree, page, tag);
    }
    return regions;
}

// The atlas on the text of `args` read once, with the `made` regions that the write gave it. The answer is that of the
// read, or REDDO2D_UNKNOWN for another count. A name with a colon reads as a key and not as a region
static unsigned int convert_read(const Reddo2dAtlasConvertCfg *args, unsigned int made)
{
    const char *const text = reddo2d_shadow_bytes(args->text_out);
    if (text == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the bound of the text of an atlas is far inside 32 bits
    const unsigned int length = (unsigned int)reddo2d_shadow_size(args->text_out);
    unsigned int pages = 0u;
    unsigned int regions = 0u;
    unsigned int answer = EMBED_CALL(reddo2d_atlas.counted, Reddo2dAtlasCfg, .text = text, .length = length,
                                     .pages_out = &pages, .regions_out = &regions);
    if ((answer != REDDO2D_READ) || (regions != made))
    {
        return (answer != REDDO2D_READ) ? answer : REDDO2D_UNKNOWN;
    }
    // the counts are inside the bounds of a read, and so the bytes of both tables fit a size
    const embed_word regions_bytes = (embed_word)regions * EMBED_SIZEOF(Reddo2dAtlasRegion);
    unsigned char *const cell = (unsigned char *)g_platform_guard->temporary_buf_alloc(
        regions_bytes + ((embed_word)pages * EMBED_SIZEOF(Reddo2dAtlasPage)) + 8u, args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // a page and a region hold numbers of 32 bits at most, and so the pages follow the regions in line
    Reddo2dAtlas atlas = {.pages = (Reddo2dAtlasPage *)(void *)(cell + regions_bytes),
                          .pages_room = pages,
                          .regions = (Reddo2dAtlasRegion *)(void *)cell,
                          .regions_room = regions};
    unsigned int line = 0u;
    answer = EMBED_CALL(reddo2d_atlas.read, Reddo2dAtlasCfg, .text = text, .length = length, .atlas = &atlas,
                        .owner = args->owner, .line_out = &line);
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}

unsigned int reddo2d_atlas_converted(const Reddo2dAtlasConvertCfg *args)
{
    JsonBuilt built;
    unsigned int root = 0u;
    unsigned int answer = json_text_built(&(Reddo2dJsonTextCfg){.text = args->text,
                                                                .length = args->length,
                                                                .program = REDDO2D_JSON_TEXTUREPACKER,
                                                                .owner = args->owner,
                                                                .root_out = &root,
                                                                .line_out = args->line_out},
                                          &built);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const JsonTree *const tree = &built.tree;
    const unsigned int meta = json_child(tree, 0u, "meta");
    answer = REDDO2D_TWICE;
    for (unsigned int way = CONVERT_INDEXED; (answer == REDDO2D_TWICE) && (way < CONVERT_WAYS); way += 1u)
    {
        reddo2d_shadow_reset(args->text_out);
        unsigned int end = 0u;
        unsigned int made = 0u;
        unsigned int page = armature_first(tree, 0u, "textures", &end);
        if (page >= end)
        {
            made = convert_page_put(args, tree, 0u, meta, way);
        }
        for (; page < end; page = tree->nodes[page].next)
        {
            // an empty line parts two pages
            mmgr_line_put(&args->text_out->line, (reddo2d_shadow_size(args->text_out) != 0ULL) ? "\n" : "");
            made += convert_page_put(args, tree, page, meta, way);
        }
        answer = mmgr_line_ok(&args->text_out->line) ? convert_read(args, made) : REDDO2D_TOO_LARGE;
    }
    json_text_built_ended(&built, args->owner);
    return answer;
}
