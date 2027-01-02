// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert_internal.h: what the conversions of an XML atlas and of a `.plist` atlas share. Each puts its images
// into the text of a JSON atlas, and the conversion of that text makes the atlas for a game (atlas_convert.h). The
// conversions of a text of Godot and of Defold share a walk over its statements
#ifndef REDDO2D_ATLAS_CONVERT_INTERNAL_H
#define REDDO2D_ATLAS_CONVERT_INTERNAL_H
#include "atlas.h"
#include "atlas_convert.h"
#include "statement.h"

// An image: its name with the entities of XML, its corner on the page, and its upright size there. `wide` and `tall`
// are the whole image, and `left` and `top` are the corner of the image in it. The pivot counts from the corner of the
// whole image, y down. `turned` is 1 for an image that the packer turned. `time` is how long the image shows in
// milliseconds, 0 for an image with no time
typedef struct
{
    StatementWord name;
    double x;
    double y;
    double width;
    double height;
    double left;
    double top;
    double wide;
    double tall;
    double pivot_x;
    double pivot_y;
    double time;
    int turned;
    int pivoted;
} AtlasImage;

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
} AtlasWalk;

// An image file: its path as the text has it, the line of that, and its page in the atlas
typedef struct
{
    StatementWord path;
    unsigned int line;
    unsigned int page;
} AtlasFile;

// the start of a path that `sized` of atlas_convert.h looks for in the folder of the text and then in each one above it
#define ATLAS_UPWARD "upward://"
// How a conversion finds the files of a text: the starts that go before a path, one after the other. With `missing` a
// file that is not there has the page REDDO2D_NONE, and it is no refusal
typedef struct
{
    const Reddo2dAtlasConvertCfg *args;
    const char *const *folders;
    unsigned int folders_count;
    int missing;
} AtlasSearch;

// The `count` files sorted with each path once, and a page of `atlas` for each. The count goes back into `count`. The
// answer is REDDO2D_READ, REDDO2D_NO_CELL, REDDO2D_NO_IMAGE or REDDO2D_TEXT_LONG, with the line of the file in `line`
unsigned int atlas_files_paged(const AtlasSearch *search, AtlasFile *files, unsigned int *count, Reddo2dAtlas *atlas,
                               unsigned int *line);
// the page of the file with the path `path` among the sorted files, REDDO2D_NONE for none
unsigned int atlas_file_page(const AtlasFile *files, unsigned int count, StatementWord path);
// The next statement into the walk. The answer is 1, or 0 at the end of the text
int atlas_walk_next(AtlasWalk *walk);
// the image `image` onto the text. The answer is REDDO2D_READ, or REDDO2D_TEXT_LONG for a name past its bound
unsigned int atlas_image_put(VerbaLinea *out, const AtlasImage *image);
// the page with the image file `image`, whose name has the entities of XML, and its size. The answer is as above
unsigned int atlas_page_put(VerbaLinea *out, StatementWord image, double width, double height);
// The start of a page of an atlas with more than one, with its image and its size. Its images come after it, and then a
// line `end`. The answer is as above
unsigned int atlas_texture_begun(VerbaLinea *out, StatementWord image, double width, double height);
// The start of the text into `text`, for the calls above
void atlas_images_begun(const Reddo2dAtlasConvertCfg *args, Reddo2dShadow *text);
// The end of `text`, and its conversion as `args` asks, where `answer` is REDDO2D_READ. The answer is that of the
// conversion, or `answer`
unsigned int atlas_images_ended(const Reddo2dAtlasConvertCfg *args, Reddo2dShadow *text, unsigned int answer);

#endif
