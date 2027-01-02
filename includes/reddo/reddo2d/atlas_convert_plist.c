// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert_plist.c: the text of a `.plist` atlas of Cocos2d as the text of a JSON atlas. The conversion of
// atlas_convert.c then makes the atlas for a game from it.
//
// The classes `SpriteFrameCache` and `Sprite` of Cocos2d-x give what each member means. An offset goes from the middle
// of the whole image to the middle of the cut one, y up. The size is that of the upright image. A turned image lies on
// the page with the clock. An anchor is a part of the whole image, from its lower left corner.
//
// A packer can write whole numbers alone for an offset, which is then half a pixel off. The box of the cut image, where
// the file has it, gives the exact place. It counts where it is less than a pixel from the offset.
// With no such box a corner at half a pixel goes to the pixel before it, as an atlas has whole pixels.
//
// Each alias of an image is one more image with that name
#include "armature_convert_internal.h"
#include "atlas_convert_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"

// the bytes of a name at most, its end among them, and the numbers of a string at most
#define PLIST_NAME 1024u
#define PLIST_NUMBERS 4u

// The first PLIST_NUMBERS numbers of the member `key` of the object `item`, as `{{x,y},{w,h}}` has them, into
// `numbers`. The answer is 1 for a member with `count` numbers at least
static int plist_numbers(const JsonTree *tree, unsigned int item, const char *key, unsigned int count, double *numbers)
{
    const StatementWord text = armature_text(tree, item, key);
    unsigned int found = 0u;
    unsigned int at = 0u;
    while ((at < text.length) && (found < PLIST_NUMBERS))
    {
        // each span lies inside the text
        at += (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at, .cap = text.length - at,
                                       .other = JSON_NUMBER_BYTES);
        const unsigned int length = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = text.text + at,
                                                             .cap = text.length - at, .other = JSON_NUMBER_BYTES);
        const StatementWord number = {text.text + at, length};
        at += length;
        if (length != 0u)
        {
            found += (statement_number(number, &numbers[found]) == REDDO2D_READ) ? 1u : 0u;
        }
    }
    return found >= count;
}

// The corner of the cut image in the whole one, from the middle of each. `middle` is that corner by the offset, and
// the file gives `box`, where `boxed` is 1
static double plist_corner(double middle, double box, int boxed)
{
    const double away = middle - box;
    // a corner is far inside 32 bits, as the page is, and the cast takes the part of a pixel off
    return (boxed && (away < 1.0) && (away > -1.0)) ? box : (double)(long long)middle;
}

// The numbers of the image `item` into `image`. The answer is REDDO2D_READ, or REDDO2D_NUMBER where the file has no
// place for it
static unsigned int plist_image_read(const JsonTree *tree, unsigned int item, AtlasImage *image)
{
    double rect[PLIST_NUMBERS] = {0.0};
    double size[PLIST_NUMBERS] = {0.0};
    double offset[PLIST_NUMBERS] = {0.0};
    double whole[PLIST_NUMBERS] = {0.0};
    double box[PLIST_NUMBERS] = {0.0};
    double anchor[PLIST_NUMBERS] = {0.0};
    const int third = plist_numbers(tree, item, "textureRect", 4u, rect);
    const int second = !third && plist_numbers(tree, item, "frame", 4u, rect);
    int placed = third || second;
    if (!placed)
    {
        static const char *const s_keys[] = {"x", "y", "width", "height"};
        for (unsigned int at = 0u; at < PLIST_NUMBERS; at += 1u)
        {
            rect[at] = armature_number(tree, item, s_keys[at], 0.0);
        }
        offset[0] = armature_number(tree, item, "offsetX", 0.0);
        offset[1] = armature_number(tree, item, "offsetY", 0.0);
        // the engine takes a size below 0 as the same size above it
        const double wide = armature_number(tree, item, "originalWidth", 0.0);
        const double tall = armature_number(tree, item, "originalHeight", 0.0);
        whole[0] = (wide < 0.0) ? -wide : wide;
        whole[1] = (tall < 0.0) ? -tall : tall;
        placed = json_child(tree, item, "width") != REDDO2D_NONE;
    }
    else
    {
        (void)plist_numbers(tree, item, third ? "spriteOffset" : "offset", 2u, offset);
        (void)plist_numbers(tree, item, third ? "spriteSourceSize" : "sourceSize", 2u, whole);
    }
    const int sized = third && plist_numbers(tree, item, "spriteSize", 2u, size);
    const int boxed = plist_numbers(tree, item, third ? "spriteColorRect" : "sourceColorRect", 4u, box);
    image->x = rect[0];
    image->y = rect[1];
    image->width = sized ? size[0] : rect[2];
    image->height = sized ? size[1] : rect[3];
    const int framed = (whole[0] > 0.0) && (whole[1] > 0.0);
    image->wide = framed ? whole[0] : image->width;
    image->tall = framed ? whole[1] : image->height;
    image->left = framed ? plist_corner(((image->wide - image->width) / 2.0) + offset[0], box[0], boxed) : 0.0;
    image->top = framed ? plist_corner(((image->tall - image->height) / 2.0) - offset[1], box[1], boxed) : 0.0;
    image->turned = armature_truth(tree, item, third ? "textureRotated" : "rotated", 0);
    image->pivoted = plist_numbers(tree, item, "anchor", 2u, anchor);
    image->pivot_x = anchor[0] * image->wide;
    image->pivot_y = (1.0 - anchor[1]) * image->tall;
    return placed ? REDDO2D_READ : REDDO2D_NUMBER;
}

// the string `text` of the tree, as the file has it, into `name` of PLIST_NAME bytes: its word, empty for a long one
static StatementWord plist_name(StatementWord text, char *name)
{
    VerbaLinea line = mmgr_line_over(name, PLIST_NAME);
    json_plist_string_put(&line, text, 1);
    // a name is below PLIST_NAME bytes
    const unsigned int length = (unsigned int)mmgr_line_finish(&line);
    return (StatementWord){name, length};
}

// the image `item`, and one more for each of its aliases. The answer is REDDO2D_READ, or a refusal
static unsigned int plist_images_put(VerbaLinea *out, const JsonTree *tree, unsigned int item)
{
    char name[PLIST_NAME];
    AtlasImage image = {.name = plist_name(tree->nodes[item].key, name)};
    unsigned int answer = plist_image_read(tree, item, &image);
    answer = (answer == REDDO2D_READ) ? atlas_image_put(out, &image) : answer;
    unsigned int end = 0u;
    for (unsigned int alias = armature_first(tree, item, "aliases", &end); (answer == REDDO2D_READ) && (alias < end);
         alias = tree->nodes[alias].next)
    {
        image.name = plist_name(tree->nodes[alias].text, name);
        answer = atlas_image_put(out, &image);
    }
    return answer;
}

unsigned int reddo2d_atlas_plist_converted(const Reddo2dAtlasConvertCfg *args)
{
    JsonBuilt built;
    Reddo2dShadow text;
    unsigned int root = 0u;
    unsigned int answer = json_text_built(&(Reddo2dJsonTextCfg){.text = args->text,
                                                                .length = args->length,
                                                                .program = REDDO2D_JSON_COCOS,
                                                                .owner = args->owner,
                                                                .root_out = &root,
                                                                .line_out = args->line_out},
                                          &built);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const JsonTree *const tree = &built.tree;
    atlas_images_begun(args, &text);
    unsigned int end = 0u;
    for (unsigned int item = armature_first(tree, 0u, "frames", &end); (answer == REDDO2D_READ) && (item < end);
         item = tree->nodes[item].next)
    {
        answer = plist_images_put(&text.line, tree, item);
    }
    const unsigned int meta = json_child(tree, 0u, "metadata");
    const unsigned int texture = json_child(tree, 0u, "texture");
    double size[PLIST_NUMBERS] = {0.0};
    StatementWord image = {"", 0u};
    if (meta != REDDO2D_NONE)
    {
        const StatementWord real = armature_text(tree, meta, "realTextureFileName");
        image = (real.length != 0u) ? real : armature_text(tree, meta, "textureFileName");
        (void)plist_numbers(tree, meta, "size", 2u, size);
    }
    else if (texture != REDDO2D_NONE)
    {
        size[0] = armature_number(tree, texture, "width", 0.0);
        size[1] = armature_number(tree, texture, "height", 0.0);
    }
    char name[PLIST_NAME];
    answer = (answer == REDDO2D_READ) ? atlas_page_put(&text.line, plist_name(image, name), size[0], size[1]) : answer;
    json_text_built_ended(&built, args->owner);
    return atlas_images_ended(args, &text, answer);
}
