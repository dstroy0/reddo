// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert_godot_internal.h: what the two kinds of animations of a text of Godot share. One is a `SpriteFrames`
// (atlas_convert_godot.c). The other is a sprite whose image has a grid of frames (atlas_convert_godot_sprite.c)
#ifndef REDDO2D_ATLAS_CONVERT_GODOT_INTERNAL_H
#define REDDO2D_ATLAS_CONVERT_GODOT_INTERNAL_H
#include "art.h"
#include "atlas_convert_internal.h"

// the bytes of a name or a path at most, its end among them
#define SHEET_NAME 1024u
// The sprites with a grid of frames in a scene, and the tracks of their animations, at most
#define SHEET_SPRITES 256u
#define SHEET_TRACKS 2048u

// The numbers of a region, in the order of Godot
#define SHEET_X 0u
#define SHEET_Y 1u
#define SHEET_WIDTH 2u
#define SHEET_HEIGHT 3u
#define SHEET_NUMBERS 4u

// A texture: its `id`, and 1 in `cut` for a region of a file. A file has its `path` and its size. A region has the `id`
// of its file in `path`. `used` is 1 for a file that a frame has, and `up` counts the folders from it to the project.
// With `pivoted` at 1, `pivot` is the origin of the sprite from the corner of the region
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
    double pivot[2];
    int pivoted;
} SheetTexture;

// a `SpriteFrames`: its `id`, the place of its first statement, and the line before that
typedef struct
{
    StatementWord id;
    unsigned int at;
    unsigned int line;
} SheetFrames;

// A sprite with a grid of frames. It has its path in the scene, and the name that its regions begin with. Then it has
// its texture, the counts of its frames, and the region of the texture that they fill, where `cut` is 1. Last is the
// place of a frame from the origin of the sprite
typedef struct
{
    char path[REDDO2D_ART_PATH];
    StatementWord name;
    StatementWord texture;
    unsigned int inner;
    unsigned int across;
    unsigned int down;
    unsigned int cut;
    double region[SHEET_NUMBERS];
    double offset[2];
    int centered;
} SheetSprite;

// A track of an animation that gives the frame of a sprite. `at` is the place of the first statement of the animation,
// with the line before that, and `number` is the number of the track in it. `library` is empty for the main one
typedef struct
{
    unsigned int sprite;
    StatementWord library;
    StatementWord name;
    unsigned int at;
    unsigned int line;
    unsigned int number;
} SheetTrack;

// The atlas on its way: the tables with their counts, and the page that goes out. The page is REDDO2D_NONE for the look
// at which files the frames have. `old` is 1 for a text of Godot 2 or 3
typedef struct
{
    const Reddo2dAtlasConvertCfg *args;
    SheetTexture *textures;
    unsigned int textures_count;
    SheetFrames *sheets;
    unsigned int sheets_count;
    SheetSprite *sprites;
    unsigned int sprites_count;
    SheetTrack *tracks;
    unsigned int tracks_count;
    unsigned int old;
    unsigned int page;
    unsigned int line;
    unsigned int answer;
    VerbaLinea *out;
} SheetAtlas;

// An animation: the name that goes before its own, empty for none, its own name, and its speed. `time` is the time of
// its frames so far in milliseconds, and `index` counts them
typedef struct
{
    StatementWord node;
    StatementWord name;
    double speed;
    double time;
    unsigned int index;
} SheetAnimation;

// the value of the key `key` in the head of the section of the walk, a string, empty for none
StatementWord sheet_key(const AtlasWalk *walk, const char *key);
// `number` in whole pixels, with `more` added before the part below 1 goes
double sheet_pixel(double number, double more);
// the numbers of the `Rect2` of the walk into `numbers`, in whole pixels
void sheet_rect(const AtlasWalk *walk, double *numbers);
// the texture of the `id`, a region with `cut`, EMBED_NULL for none
SheetTexture *sheet_found(const SheetAtlas *atlas, StatementWord id, unsigned int cut);
// The frame with the texture `texture`, which shows for `duration` frames of `animation`. A frame with no image takes
// its time and gives no region
void sheet_frame_put(SheetAtlas *atlas, SheetAnimation *animation, const SheetTexture *texture, double duration);

// The sprites of the text with a grid of frames, and the tracks that give their frames, into the two tables. The answer
// is REDDO2D_READ, or REDDO2D_TABLE_FULL past a bound
unsigned int sheet_sprites_read(SheetAtlas *atlas);
// each frame of each sprite, and each frame of each animation of it, whose image is on the page of `atlas`
void sheet_sprites_put(SheetAtlas *atlas);

#endif
