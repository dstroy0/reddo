// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert.h: a JSON atlas of TexturePacker or of Aseprite as an atlas that a game plays from (atlas.h). An XML
// atlas of Starling and a `.plist` atlas of Cocos2d go through the same steps (atlas_convert_xml.c,
// atlas_convert_plist.c). So does a compact atlas of Phaser 4 (atlas_convert_pct.c), and so do the animations of a
// scene or a resource of Godot (atlas_convert_godot.c). An atlas and a tile source of Defold give their regions
// directly (atlas_convert_defold.c).
//
// Each image becomes a region. The end of an image file goes from its name, and so `walk_01.png` is `walk_01`. A number
// after the last `_` of a name is the index of a frame, as libGDX reads it, and thus `walk_01` is the frame 1 of
// `walk`. An image with a time has its number after a blank too, as Aseprite names its frames. Adobe Animate puts four
// digits at the end of a name, and thus `walk0001` is the frame 1 of `walk` too.
//
// Each tag of Aseprite becomes an animation of its name, with the frames in the direction of the tag. The time of a
// frame is its `duration`. A `pivot` or an `anchor` becomes the origin of the region.
//
// TexturePacker turns an image with the clock, and `rotate` counts against it. Thus a turned image has `rotate: 270`
#ifndef REDDO2D_ATLAS_CONVERT_H
#define REDDO2D_ATLAS_CONVERT_H
#include "graphics/raster/raster.h"
#include "locus_carcerum/locus_carcerum.h"
#include "platform/platform.h"
#include "reddo2d.h"
#include "shadow.h"

typedef struct Reddo2dAtlasConvertCfg Reddo2dAtlasConvertCfg;

// The `length` bytes at `text`, the text of a JSON atlas (json_text.h), as the text of an atlas onto `text_out`.
// `image` is the name of the page for an atlas that names none.
//
// Two images can come to one name and one index. The images of that atlas then keep their whole names, with no index.
// Where a tag still has the name of an image, the atlas has the images alone.
//
// A page with the whole path of a machine takes the name of its file alone.
//
// The answer is REDDO2D_READ, REDDO2D_TOO_LARGE, REDDO2D_NO_CELL, or a refusal of the read of the text at the line in
// `line_out`. It is REDDO2D_TWICE for two images of one whole name, and REDDO2D_UNKNOWN for a name with a colon, which
// an atlas cannot hold
unsigned int reddo2d_atlas_converted(const Reddo2dAtlasConvertCfg *args);
// The same for the text of an XML atlas of Starling (map_text.h). It is REDDO2D_TEXT_LONG too, for a name past its
// bound or with an entity that names no code point
unsigned int reddo2d_atlas_xml_converted(const Reddo2dAtlasConvertCfg *args);
// The same for the text of a `.plist` atlas of Cocos2d (json_text.h). It is REDDO2D_NUMBER too, for an image with no
// place on the page
unsigned int reddo2d_atlas_plist_converted(const Reddo2dAtlasConvertCfg *args);
// The same for the text of a compact atlas of Phaser 4 (line_text.h). It is REDDO2D_NAME_UNKNOWN too, for an image on a
// page or in a folder that the atlas does not have. It is REDDO2D_TABLE_FULL past 256 pages, 1024 folders or a million
// images
unsigned int reddo2d_atlas_pct_converted(const Reddo2dAtlasConvertCfg *args);
// The same for each `SpriteFrames` in the text of a file of Godot (godot_text.h). `sized` gives the size of an image
// file. A text with no such animation leaves `text_out` empty. The answer is REDDO2D_NO_IMAGE too, for an image that
// `sized` does not find, with the line of its `ext_resource` in the text
unsigned int reddo2d_atlas_godot_converted(const Reddo2dAtlasConvertCfg *args);
// The same for the text of an atlas or of a tile source of Defold (defold_text.h). Another text of Defold leaves
// `text_out` empty
unsigned int reddo2d_atlas_defold_converted(const Reddo2dAtlasConvertCfg *args);

// The same for the images of a script of Ren'Py (renpy_text.h). A text with no image file leaves `text_out` empty. An
// image whose file `sized` does not find stays out of the atlas, with a note
unsigned int reddo2d_atlas_renpy_converted(const Reddo2dAtlasConvertCfg *args);

// The text of a tile map of Defold (defold_text.h) as a map text that a game reads (map_text.h). `file` loads its tile
// source. A map with no cell leaves `text_out` empty. These are the other answers:
// - REDDO2D_NO_IMAGE for a tile source or an image that is not there
// - REDDO2D_RANGE for a source with no size of a tile
// - REDDO2D_TOO_LARGE for more than 2^24 cells
unsigned int reddo2d_map_defold_converted(const Reddo2dAtlasConvertCfg *args);

// The text of a map of RPG Maker MV or MZ (json_text.h) as a map text that a game reads. The image of its tiles comes
// with it.
//
// `file` loads `Tilesets.json` and `System.json` from the folder of the map. `pixels` loads the images of its tileset,
// and `page_put` takes the image of the map, which the text names `image`. A map with no tile leaves `text_out` empty.
// These are the other answers:
// - REDDO2D_NO_IMAGE for a tileset or an image that is not there
// - REDDO2D_RANGE for a tile whose side is not from 4 to 256 in steps of 4
// - REDDO2D_TOO_LARGE for a map past the bounds of map.h, or for an image past those of png_write.h
unsigned int reddo2d_map_rpgmaker_converted(const Reddo2dAtlasConvertCfg *args);

// The tile maps in the text of a scene of Godot 3 or 4 (godot_text.h) as a map text that a game reads. `file` loads the
// tile sets of the project, and `pixels` and `page_put` go as above. The layers share the grid of the first one. A
// layer that the map cannot hold stays out with a note. A scene with no tile leaves `text_out` empty. These are the
// other answers:
// - REDDO2D_NO_IMAGE for an image that is not there
// - REDDO2D_TOO_LARGE for a map past the bounds of map.h, or for an image past those of png_write.h
// - REDDO2D_TABLE_FULL past the bounds of map_convert_godot_internal.h, and REDDO2D_TEXT_LONG for a path past them
unsigned int reddo2d_map_godot_converted(const Reddo2dAtlasConvertCfg *args);

struct Reddo2dAtlasConvertCfg
{
    const char *text;
    unsigned int length;
    const char *image;
    // the size of the image file at `path`, a path of the project that begins with `res://` or with `/`, or one beside
    // the text. The count of the folders from the text up to the project goes into `up`. 1, or 0 for no such file
    int (*sized)(void *context, const char *path, unsigned int *up, unsigned int *width, unsigned int *height);
    // The file at `path` of the project, whose bytes go into a cell of the temporary tier of `owner`. 1, or 0 for none
    int (*file)(void *context, const char *path, char **bytes, embed_word *size);
    // The image at `path` of the project, with its size. Its pixels go into a cell of the temporary tier of `owner`,
    // with straight colors. 1, or 0 for none
    int (*pixels)(void *context, const char *path, Raster *raster);
    // The same for an image of RPG Maker 2000 or 2003 (image_keyed.h). `path` has no end, as the file can be of three
    // kinds
    int (*keyed)(void *context, const char *path, Raster *raster);
    // the image that the conversion made. The answer is REDDO2D_READ, or a refusal
    unsigned int (*page_put)(void *context, const Raster *page);
    void *context;
    Reddo2dShadow *text_out;
    // the notes for what an atlas does not hold, EMBED_NULL for none
    Reddo2dShadow *notes_out;
    const CellOwner *owner;
    unsigned int *line_out;
};

#endif
