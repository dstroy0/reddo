// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert_xml.c: the text of an XML atlas of Starling as the text of a JSON atlas. The conversion of
// atlas_convert.c then makes the atlas for a game from it.
//
// The class `TextureAtlas` of Starling gives what each attribute means. A turned image has its size as it lies on the
// page, and a JSON atlas has the upright size. The place of a frame counts from the image, and thus it is below 0 for
// an image with cut edges. A frame with no size is no frame.
//
// A pivot counts from the corner of the frame in pixels. Adobe Animate writes it for the first image of an animation
// alone. Each image after it with the same name before its digits has that pivot too
#include "atlas_convert_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "xml.h"

// the bytes of a name at most, its end among them
#define XML_NAME 1024u

// The numbers of an image, in the order of their keys
#define XML_X 0u
#define XML_Y 1u
#define XML_WIDTH 2u
#define XML_HEIGHT 3u
#define XML_FRAME_X 4u
#define XML_FRAME_Y 5u
#define XML_FRAME_WIDTH 6u
#define XML_FRAME_HEIGHT 7u
#define XML_PIVOT_X 8u
#define XML_PIVOT_Y 9u
#define XML_NUMBERS 10u

// An atlas on its way: the text of the JSON atlas, and the last pivot. `pivoted` is the name of the animation of that
// pivot, with no digits at its end
typedef struct
{
    VerbaLinea *out;
    StatementWord pivoted;
    double pivot[2];
} XmlAtlas;

// the word `word` as a string of the text of a JSON atlas. The answer is REDDO2D_READ, or REDDO2D_TEXT_LONG
static unsigned int xml_string_put(VerbaLinea *out, StatementWord word)
{
    char name[XML_NAME];
    const Reddo2dXml text = {.text = word.text, .length = word.length};
    const unsigned int length =
        EMBED_CALL(reddo2d_xml.unescaped, Reddo2dXmlCfg, .xml_read = &text,
                   .piece = {.at = 0u, .end_at = word.length, .length = word.length}, .out = name, .room = XML_NAME);
    if (length == REDDO2D_NONE)
    {
        return REDDO2D_TEXT_LONG;
    }
    unsigned int from = 0u;
    mmgr_line_ch(out, '"');
    while (from < length)
    {
        // the span lies inside the name
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = name + from,
                                                            .cap = length - from, .other = "&\"");
        (void)mmgr_line_put_n(out, name + from, plain);
        from += plain;
        mmgr_line_put(out, (from < length) ? ((name[from] == '&') ? "&amp;" : "&quot;") : "");
        from += 1u;
    }
    mmgr_line_ch(out, '"');
    return REDDO2D_READ;
}

// the numbers `one` and `other` under the keys `key` and `key_other`
static void xml_pair_put(VerbaLinea *out, const char *key, double one, const char *key_other, double other)
{
    mmgr_line_put(out, key);
    mmgr_line_general(out, one, 17u, 0u, EMBED_FALSE);
    mmgr_line_put(out, key_other);
    mmgr_line_general(out, other, 17u, 0u, EMBED_FALSE);
}

unsigned int atlas_image_put(VerbaLinea *out, const AtlasImage *image)
{
    mmgr_line_put(out, "  sprite ");
    const unsigned int answer = xml_string_put(out, image->name);
    xml_pair_put(out, " frame.x ", image->x, " frame.y ", image->y);
    xml_pair_put(out, " frame.w ", image->width, " frame.h ", image->height);
    mmgr_line_put(out, image->turned ? " rotated true" : " rotated false");
    xml_pair_put(out, " spriteSourceSize.x ", image->left, " spriteSourceSize.y ", image->top);
    xml_pair_put(out, " spriteSourceSize.w ", image->width, " spriteSourceSize.h ", image->height);
    xml_pair_put(out, " sourceSize.w ", image->wide, " sourceSize.h ", image->tall);
    if (image->pivoted && (image->wide > 0.0) && (image->tall > 0.0))
    {
        // a JSON atlas gives a pivot as a part of the whole image
        xml_pair_put(out, " pivot.x ", image->pivot_x / image->wide, " pivot.y ", image->pivot_y / image->tall);
    }
    if (image->time > 0.0)
    {
        mmgr_line_put(out, " duration ");
        mmgr_line_general(out, image->time, 17u, 0u, EMBED_FALSE);
    }
    mmgr_line_ch(out, '\n');
    return answer;
}

unsigned int atlas_page_put(VerbaLinea *out, StatementWord image, double width, double height)
{
    unsigned int answer = REDDO2D_READ;
    mmgr_line_put(out, "  meta");
    if (image.length != 0u)
    {
        mmgr_line_put(out, " image ");
        answer = xml_string_put(out, image);
    }
    xml_pair_put(out, " size.w ", width, " size.h ", height);
    mmgr_line_ch(out, '\n');
    return answer;
}

unsigned int atlas_texture_begun(VerbaLinea *out, StatementWord image, double width, double height)
{
    mmgr_line_put(out, "  texture image ");
    const unsigned int answer = xml_string_put(out, image);
    xml_pair_put(out, " size.w ", width, " size.h ", height);
    mmgr_line_put(out, " :\n");
    return answer;
}

void atlas_images_begun(const Reddo2dAtlasConvertCfg *args, PlatformText *text)
{
    platform_text_begun(text, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    mmgr_line_put(&text->line, "format texturepacker tail 1\natlas :\n");
}

unsigned int atlas_images_ended(const Reddo2dAtlasConvertCfg *args, PlatformText *text, unsigned int answer)
{
    mmgr_line_put(&text->line, "end\n");
    const char *const made = platform_text_bytes(text);
    unsigned int given = ((answer == REDDO2D_READ) && (made == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
    if (given == REDDO2D_READ)
    {
        Reddo2dAtlasConvertCfg json = *args;
        json.text = made;
        // the text is below REDDO2D_FILE_BYTES, its bound
        json.length = (unsigned int)platform_text_size(text);
        given = reddo2d_atlas_converted(&json);
    }
    platform_text_ended(text);
    return given;
}

// the name `name` with no digits at its end
static StatementWord xml_stem(StatementWord name)
{
    unsigned int length = name.length;
    // a digit is a step from the end of the name
    while ((length != 0u) &&
           (EMBED_CALL(cellul.digit, CatenaFinitaCfg, .src = name.text, .at = length - 1u) != EMBED_FALSE))
    {
        length -= 1u;
    }
    return (StatementWord){name.text, length};
}

// The pivot of the image `name` into `numbers`, from the image before it where it has none. The answer is 1 for a pivot
static int xml_pivoted(XmlAtlas *atlas, StatementWord name, double *numbers)
{
    const StatementWord stem = xml_stem(name);
    if ((numbers[XML_PIVOT_X] != 0.0) || (numbers[XML_PIVOT_Y] != 0.0))
    {
        // a name with no digits is no animation
        atlas->pivoted = (StatementWord){stem.text, (stem.length != name.length) ? stem.length : 0u};
        atlas->pivot[0] = numbers[XML_PIVOT_X];
        atlas->pivot[1] = numbers[XML_PIVOT_Y];
        return 1;
    }
    const int same = (atlas->pivoted.length != 0u) && (atlas->pivoted.length <= name.length) &&
                     (EMBED_CALL(memor.cmp, MemoriaCfg, .src = atlas->pivoted.text, .other = name.text,
                                 .bytes = atlas->pivoted.length) == 0);
    numbers[XML_PIVOT_X] = same ? atlas->pivot[0] : 0.0;
    numbers[XML_PIVOT_Y] = same ? atlas->pivot[1] : 0.0;
    return same;
}

// The image of the `count` words `words`. The answer is REDDO2D_READ, or a refusal of a name or of a number
static unsigned int xml_sprite_put(XmlAtlas *atlas, const StatementWord *words, unsigned int count)
{
    static const char *const s_keys[XML_NUMBERS] = {"x",      "y",          "width",       "height", "frameX",
                                                    "frameY", "frameWidth", "frameHeight", "pivotX", "pivotY"};
    static const StatementWords s_words = {s_keys, XML_NUMBERS};
    double numbers[XML_NUMBERS] = {0.0};
    AtlasImage image = {.name = {"", 0u}};
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 1u; (answer == REDDO2D_READ) && ((at + 1u) < count); at += 2u)
    {
        unsigned int code = 0u;
        const StatementWord value = words[at + 1u];
        const int number = statement_code(words[at], &s_words, &code) == REDDO2D_READ;
        answer = number ? statement_number(value, &numbers[code]) : REDDO2D_READ;
        image.name = statement_word_is(words[at], "name") ? value : image.name;
        image.turned = statement_word_is(words[at], "rotated") ? statement_word_is(value, "true") : image.turned;
    }
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const int framed = (numbers[XML_FRAME_WIDTH] > 0.0) && (numbers[XML_FRAME_HEIGHT] > 0.0);
    image.x = numbers[XML_X];
    image.y = numbers[XML_Y];
    image.width = numbers[image.turned ? XML_HEIGHT : XML_WIDTH];
    image.height = numbers[image.turned ? XML_WIDTH : XML_HEIGHT];
    // a 0 less a number gives no sign to a 0
    image.left = framed ? (0.0 - numbers[XML_FRAME_X]) : 0.0;
    image.top = framed ? (0.0 - numbers[XML_FRAME_Y]) : 0.0;
    image.wide = framed ? numbers[XML_FRAME_WIDTH] : image.width;
    image.tall = framed ? numbers[XML_FRAME_HEIGHT] : image.height;
    image.pivoted = xml_pivoted(atlas, image.name, numbers);
    image.pivot_x = numbers[XML_PIVOT_X];
    image.pivot_y = numbers[XML_PIVOT_Y];
    return atlas_image_put(atlas->out, &image);
}

// the page of the atlas of the `count` words `words`. The answer is as for an image
static unsigned int xml_meta_put(const XmlAtlas *atlas, const StatementWord *words, unsigned int count)
{
    double size[2] = {0.0, 0.0};
    StatementWord image = {"", 0u};
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 1u; (answer == REDDO2D_READ) && ((at + 1u) < count); at += 2u)
    {
        const StatementWord value = words[at + 1u];
        const int width = statement_word_is(words[at], "width");
        const int height = statement_word_is(words[at], "height");
        answer = (width || height) ? statement_number(value, &size[height]) : REDDO2D_READ;
        image = statement_word_is(words[at], "image") ? value : image;
    }
    return (answer == REDDO2D_READ) ? atlas_page_put(atlas->out, image, size[0], size[1]) : answer;
}

unsigned int reddo2d_atlas_xml_converted(const Reddo2dAtlasConvertCfg *args)
{
    PlatformText text;
    atlas_images_begun(args, &text);
    XmlAtlas atlas = {.out = &text.line, .pivoted = {"", 0u}};
    unsigned int answer = REDDO2D_READ;
    unsigned int at = 0u;
    unsigned int number = 0u;
    while ((answer == REDDO2D_READ) && (at < args->length))
    {
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        const StatementLine line = statement_line(args->text, args->length, at);
        at = line.next;
        number += 1u;
        answer = statement_words_split(line.text, line.length, words, &count);
        if ((answer == REDDO2D_READ) && (count != 0u) && statement_word_is(words[0], "atlas"))
        {
            answer = xml_meta_put(&atlas, words, count);
        }
        else if ((answer == REDDO2D_READ) && (count != 0u) && statement_word_is(words[0], "sprite"))
        {
            answer = xml_sprite_put(&atlas, words, count);
        }
    }
    *args->line_out = (answer != REDDO2D_READ) ? number : 0u;
    return atlas_images_ended(args, &text, answer);
}
