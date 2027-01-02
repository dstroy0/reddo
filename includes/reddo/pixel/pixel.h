// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel.h: the sprite of the pixel studio, and each operation on it. No part of it opens a window. The studio of
// ui/reddo_pixel, its command line and its check use the same calls.
//
// An image holds one word for each pixel. The word is a color 0xAARRGGBB with straight alpha. In a sprite of the mode
// PIXEL_INDEXED it is a place in the palette, and in a tilemap it is a tile with its flips.
//
// An image that is in a cel never changes. An edit makes a new image and puts it into the cel. Thus the states of the
// history share each image that did not change. A step of the history costs its tables and its new images
#ifndef REDDO_PIXEL_H
#define REDDO_PIXEL_H
#include "embed_types.h"
#include "graphics/raster/raster.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"

#include "../reddo2d/shadow.h"
#include "../reddo2d/statement.h"
#include "program/bundle/bundled_file.h"

#define PIXEL_OWNER g_game_owner

#define PIXEL_NAME 64u
#define PIXEL_TEXT 128u
// The most pixels of a side of a sprite. A file of Aseprite, of TGA, of PCX or of FLC has two bytes for a side, and
// they hold no more. Then the most pixels of a frame, and the rows of the tallest image, one with many tiles
#define PIXEL_SIDE 65535u
#define PIXEL_PIXELS 268435456ULL
#define PIXEL_TALL 1048576u
#define PIXEL_COLORS 256u
#define PIXEL_NONE 0xffffffffu

// the modes of a sprite
#define PIXEL_RGB 0u
#define PIXEL_GRAY 1u
#define PIXEL_INDEXED 2u

// the types and the flags of a layer, with the numbers of a file of Aseprite
#define PIXEL_LAYER_IMAGE 0u
#define PIXEL_LAYER_GROUP 1u
#define PIXEL_LAYER_TILEMAP 2u
#define PIXEL_VISIBLE 1u
#define PIXEL_EDITABLE 2u
#define PIXEL_LOCK_MOVE 4u
#define PIXEL_BACKGROUND 8u
#define PIXEL_CONTINUOUS 16u
#define PIXEL_COLLAPSED 32u
#define PIXEL_REFERENCE 64u

// the directions of a tag, with the numbers of a file of Aseprite
#define PIXEL_FORWARD 0u
#define PIXEL_REVERSE 1u
#define PIXEL_PING_PONG 2u
#define PIXEL_PING_PONG_REVERSE 3u

#define PIXEL_SLICE_CENTER 1u
#define PIXEL_SLICE_PIVOT 2u

// a word of a tilemap: the tile, and the bits of its flips
#define PIXEL_TILE_ID 0x1fffffffu
#define PIXEL_TILE_X 0x80000000u
#define PIXEL_TILE_Y 0x40000000u
#define PIXEL_TILE_D 0x20000000u

// The side of a block of an image, as that of a tile of the compositor
#define PIXEL_BLOCK 64u
#define PIXEL_BLOCK_SHIFT 6u
#define PIXEL_BLOCK_MASK 63u

// A block of the words of an image, row after row, and the count of the images that have it. `whole` is 1 for one of
// PIXEL_BLOCK on each side, which waits for the next image as it goes back. `next` is the spare block after it
typedef struct PixelBlock
{
    struct PixelBlock *next;
    unsigned int refs;
    unsigned int whole;
    embed_u32 words[];
} PixelBlock;

// An image in blocks. A place with no block is empty, and each of its pixels has the word `empty`. Thus the size of an
// image costs its table alone, and an empty block takes no cell. Equal blocks can be one block at many places.
//
// `columns` and `rows` count the blocks. `stride` and `tall` are the sides of a block, which are smaller than
// PIXEL_BLOCK in a small image. `left` and `top` are the place of the first pixel in the first block. The words of a
// block outside the image are empty.
//
// An image and its copy have the same blocks, and a write makes a block of its own first. A part cut out of an image
// keeps the grid of the blocks, and so do the canvas and the cels cut out of it. A stroke thus copies the blocks that
// it touches, and each state of the history has the others. `failed` is 1 after a write that found no cell, and
// pixel_image_whole then refuses the image
typedef struct
{
    unsigned int refs;
    unsigned int width;
    unsigned int height;
    unsigned int columns;
    unsigned int rows;
    unsigned int stride;
    unsigned int tall;
    unsigned int left;
    unsigned int top;
    embed_u32 empty;
    unsigned int failed;
    PixelBlock *block[];
} PixelImage;

// The same words row after row with no blocks, as a codec and the window take them. It is work of one call
typedef struct
{
    unsigned int width;
    unsigned int height;
    embed_u32 pixels[];
} PixelPlain;

// the color and the text that a reader gives a part of the sprite
typedef struct
{
    Color color;
    char text[PIXEL_TEXT];
} PixelNote;

// A layer. `level` counts the groups that hold it. The layers go from the lowest up, and a group goes before its layers
typedef struct
{
    unsigned int type;
    unsigned int flags;
    unsigned int level;
    unsigned int blend;
    unsigned int opacity;
    unsigned int tileset;
    char name[PIXEL_NAME];
    PixelNote note;
} PixelLayer;

// A cel, with no image where the layer is empty in the frame. Cels of one layer with the same `link` above 0 have
// one image, and an edit of one changes each
typedef struct
{
    PixelImage *image;
    int x;
    int y;
    int z;
    unsigned int opacity;
    unsigned int link;
    PixelNote note;
} PixelCel;

typedef struct
{
    unsigned int from;
    unsigned int to;
    unsigned int direction;
    unsigned int repeat;
    char name[PIXEL_NAME];
    PixelNote note;
} PixelTag;

// A slice at the frame `frame` and after it, until a slice of the same group and a later frame. The slices of one
// group are the keys of one slice of a file, and they stand side by side
typedef struct
{
    unsigned int group;
    unsigned int frame;
    unsigned int flags;
    Rect box;
    Rect center;
    int pivot_x;
    int pivot_y;
    char name[PIXEL_NAME];
    PixelNote note;
} PixelSlice;

// a tileset: its tiles lie one under the other in its image, and the tile 0 is empty
typedef struct
{
    PixelImage *image;
    unsigned int width;
    unsigned int height;
    unsigned int count;
    int base;
    char name[PIXEL_NAME];
} PixelTileset;

// A sprite: one state of the history. `cels` has a place for each layer of each frame, and the place of a cel is
// frame * layers + layer. `mask` is the selection, a word of 0 or 1 for each pixel of the sprite, EMBED_NULL for none.
//
// The tables from `layer` to `tileset` grow across the calls, and thus they are on the movable tier. The calls of
// pixel_sprite.c read and write their records by value
typedef struct
{
    unsigned int width;
    unsigned int height;
    unsigned int mode;
    unsigned int clear;
    unsigned int ratio_x;
    unsigned int ratio_y;
    Rect grid;
    unsigned int colors;
    unsigned int layers;
    unsigned int frames;
    unsigned int tags;
    unsigned int slices;
    unsigned int groups;
    unsigned int tilesets;
    unsigned int links;
    Color *palette;
    PlatformArray layer;
    PlatformArray duration;
    PlatformArray cel;
    PlatformArray tag;
    PlatformArray slice;
    PlatformArray tileset;
    PixelImage *mask;
    PixelNote note;
} PixelSprite;

// ---- pixel_image.c ----

// `bytes` bytes of the pool, all 0, or EMBED_NULL; and such a cell given back
void *pixel_cell(unsigned long long bytes);
// the same from the temporary tier, for work that goes back before its call returns
void *pixel_work(unsigned long long bytes);
void pixel_cell_free(void *cell);
// the blocks that went back and wait for the next image given to the pool: 1, or 0 where none waits
int pixel_spares_released(void);
void pixel_copy(void *to, const void *from, unsigned long long bytes);
// the text `from` cut to the room `room`, with its end
void pixel_name_put(char *to, unsigned int room, const char *from);

// A plain image of 0 words. pixel_plain_filed makes the image of its words, and pixel_plain_of goes the other way.
// pixel_cell_free gives a plain image back
PixelPlain *pixel_plain_work(unsigned int width, unsigned int height);
// the same for a plain image that outlives its call
PixelPlain *pixel_plain_kept(unsigned int width, unsigned int height);
PixelImage *pixel_plain_filed(const PixelPlain *plain, embed_u32 empty);
PixelPlain *pixel_plain_of(const PixelImage *image);

// an image of `width` by `height` with each word `word` and one reference, or EMBED_NULL
PixelImage *pixel_image_made(unsigned int width, unsigned int height, embed_u32 word);
// the same as work that goes back before its call returns
PixelImage *pixel_image_work(unsigned int width, unsigned int height, embed_u32 word);
PixelImage *pixel_image_held(PixelImage *image);
void pixel_image_free(PixelImage *image);
// each pixel of the image made empty with the word `word`
void pixel_image_cleared(PixelImage *image, embed_u32 word);
// The image, or EMBED_NULL after a write into it that found no cell. The image goes back then
PixelImage *pixel_image_whole(PixelImage *image);
// the bytes of its table and of the blocks that no other image has
unsigned long long pixel_image_bytes(const PixelImage *image);
PixelImage *pixel_image_copied(const PixelImage *image);
PixelImage *pixel_image_work_copied(const PixelImage *image);
// the word at x, y, or `outside` past the image
embed_u32 pixel_image_at(const PixelImage *image, int x, int y, embed_u32 outside);
// the word at x, y changed, where the place is inside the image
void pixel_image_put(PixelImage *image, int x, int y, embed_u32 word);
// The words from x, y to the end of their block or of the row, with how many. The answer is EMBED_NULL where they are
// empty
const embed_u32 *pixel_image_words(const PixelImage *image, unsigned int x, unsigned int y, unsigned int *count);
// the same to write into, in a block that the image alone has, or EMBED_NULL with no cell
embed_u32 *pixel_image_own_words(PixelImage *image, unsigned int x, unsigned int y, unsigned int *count);
// `count` words of a row, which are inside the image, read from it and put into it
void pixel_image_row_read(const PixelImage *image, unsigned int x, unsigned int y, unsigned int count, embed_u32 *to);
void pixel_image_row_put(PixelImage *image, unsigned int x, unsigned int y, unsigned int count, const embed_u32 *from);
// How many places for a block the image has. Then the words of one of them with its place in the image, in rows of
// `stride` words, EMBED_NULL for an empty one
unsigned int pixel_image_blocks(const PixelImage *image);
const embed_u32 *pixel_image_block(const PixelImage *image, unsigned int at, Rect *place);
// the same for the block that has the pixel x, y, which is inside the image
const embed_u32 *pixel_image_block_round(const PixelImage *image, int x, int y, Rect *place);
// whether the pixels from x, y to the end of their block are empty, and those up to `reach` pixels from them too. `run`
// takes how many the row has there
int pixel_image_empty_run(const PixelImage *image, int x, int y, int reach, int *run);
// whether a block of the image meets the part `part`
int pixel_image_occupied(const PixelImage *image, Rect part);
// Each word of the image changed by `run`, which gets `count` words at a time. The new word of a pixel comes from its
// old one alone, and thus the empty pixels change with one word
typedef void (*PixelWordsRun)(void *context, embed_u32 *words, unsigned int count);
void pixel_image_mapped(PixelImage *image, PixelWordsRun run, void *context);
// The same with the words of a second image of the same size beside them
typedef void (*PixelWordsJoin)(void *context, embed_u32 *words, const embed_u32 *others, unsigned int count);
void pixel_image_joined(PixelImage *image, const PixelImage *other, PixelWordsJoin run, void *context);
// the part `part` with each word `word`, and the image `from` put over `to` with its left top at x, y
void pixel_image_filled(PixelImage *image, Rect part, embed_u32 word);
// The place `place` of one block with each word `word`. `filled` begins as 0, and the blocks that one table filled are
// one block. No other word goes into the image between them
typedef struct
{
    int some;
    int x;
    int y;
} PixelBlockFilled;
void pixel_image_block_filled(PixelImage *image, Rect place, embed_u32 word, PixelBlockFilled *filled);
void pixel_image_laid(PixelImage *to, int x, int y, const PixelImage *from);
// the blocks of `to` that meet `part` made those of `from`, the image that it is a copy of
void pixel_image_again(PixelImage *to, const PixelImage *from, Rect part);
int pixel_image_equal(const PixelImage *one, const PixelImage *other);
// a checksum of the pixels that are not empty, the same for two images that one call made with the same pixels
unsigned int pixel_image_check(const PixelImage *image);
// the smallest rectangle with a word that is not `clear`
Rect pixel_image_bounds(const PixelImage *image, embed_u32 clear);
// the part `part` of the image, with `outside` where the part passes it
PixelImage *pixel_image_part(const PixelImage *image, Rect part, embed_u32 outside);
// the same as work that goes back before its call returns
PixelImage *pixel_image_work_part(const PixelImage *image, Rect part, embed_u32 outside);
PixelImage *pixel_image_flipped(const PixelImage *image, int across, int down);
// the image turned clockwise by `quarters` quarters of a turn
PixelImage *pixel_image_turned(const PixelImage *image, unsigned int quarters);
Rect pixel_rect_joined(Rect one, Rect other);
Rect pixel_rect_met(Rect one, Rect other);

// ---- pixel_word.c ----

// the most bytes of a file that the studio reads or makes
#define PIXEL_FILE_MOST (1ULL << 31u)

// The 8 bytes at `at` as a little endian word, and such a word stored. A cell of the pool has 8 bytes past its size,
// and thus a load at the last byte of a file stays inside
embed_u64 pixel_load(const void *bytes, unsigned long long at);
void pixel_store(void *bytes, unsigned long long at, embed_u64 word);
// the number of `width` bytes at `at` of `length` bytes, 0 past their end; and a number of 4 bytes, the high one first
embed_u64 pixel_number_at(const void *bytes, unsigned long long length, unsigned long long at, unsigned int width);
embed_u32 pixel_turned_at(const void *bytes, unsigned long long at);
void pixel_turned_store(void *bytes, unsigned long long at, embed_u32 number);
unsigned long long pixel_length(const char *text);

// Runs of pixels between a file and the words of an image, a machine word at a time. The bytes of the file are in a
// cell. A lane is a place of 1 byte, and a gray is a value and an alpha. A color has a red, a green, a blue and an
// alpha
void pixel_lanes_widened(embed_u32 *to, const void *from, embed_word count);
void pixel_lanes_narrowed(void *to, const embed_u32 *from, embed_word count);
// places of `depth` bits, 1 to 8 of them; opaque colors of 3 bytes; and the words themselves, their low byte first
void pixel_bits_widened(embed_u32 *to, const void *from, unsigned int depth, embed_word count);
void pixel_rgb_widened(embed_u32 *to, const void *from, embed_word count);
void pixel_words_narrowed(void *to, const embed_u32 *from, embed_word count);
void pixel_grays_widened(embed_u32 *to, const void *from, embed_word count);
void pixel_grays_narrowed(void *to, const embed_u32 *from, embed_word count);
void pixel_colors_widened(embed_u32 *to, const void *from, embed_word count);
void pixel_colors_narrowed(void *to, const embed_u32 *from, embed_word count);

// The bytes of a file that grows, a text of the movable tier. The line of the text takes the texts and the numbers in
// digits. A number of `width` bytes, 1 to 8, goes in as a little endian word, and another can go over it at the place
// `at`. The end of the write gives the text back, and its answer is 1, or 0 where a byte did not go into the file
#define PIXEL_ZEROS_MOST 128u
void pixel_out_begun(Reddo2dShadow *out);
int pixel_out_filed(Reddo2dShadow *out, const char *path);
void pixel_number_put(Reddo2dShadow *out, embed_u64 number, unsigned int width);
int pixel_number_set(Reddo2dShadow *out, unsigned long long at, embed_u64 number, unsigned int width);
// `count` bytes of 0, PIXEL_ZEROS_MOST at the most
void pixel_zeros_put(Reddo2dShadow *out, unsigned int count);

// ---- pixel_rules.c ----

// the tables of words of the ruleset of the studio, in the order of its file
#define PIXEL_WORDS_END 0u
// the end of a file of the studio among the ends of the ruleset. Such a file is a sprite text
#define PIXEL_END_RPX 22u
#define PIXEL_WORDS_PATH 1u
#define PIXEL_WORDS_DIRECTION 2u
#define PIXEL_WORDS_BLEND 3u
#define PIXEL_WORDS_PART 4u
#define PIXEL_WORDS_GPL 5u
#define PIXEL_WORDS_PAL 6u
#define PIXEL_WORDS_MARK 7u
#define PIXEL_WORDS_NAME 8u
#define PIXEL_WORDS_SHEET 9u
#define PIXEL_WORDS_TABLES 10u
const StatementWords *pixel_words(unsigned int table);
// the word of a code, EMBED_NULL for none; and the code of the `length` bytes at `text` in any case, PIXEL_NONE for
// none
const char *pixel_word(unsigned int table, unsigned int code);
unsigned int pixel_word_code(unsigned int table, const char *text, unsigned long long length);
// whether the bytes of a file begin with one of PIXEL_MARK_*
#define PIXEL_MARK_GIF 0u
#define PIXEL_MARK_BMP 1u
#define PIXEL_MARK_QOI 2u
int pixel_marked(const unsigned char *bytes, unsigned int mark);

// the types of the files, by the end of the name
#define PIXEL_TYPE_NONE 0u
#define PIXEL_TYPE_ASEPRITE 1u
#define PIXEL_TYPE_SPRITE 2u
#define PIXEL_TYPE_PNG 3u
#define PIXEL_TYPE_JPEG 4u
#define PIXEL_TYPE_WEBP 5u
#define PIXEL_TYPE_GIF 6u
#define PIXEL_TYPE_APNG 7u
#define PIXEL_TYPE_BMP 8u
#define PIXEL_TYPE_TGA 9u
#define PIXEL_TYPE_PCX 10u
#define PIXEL_TYPE_QOI 11u
#define PIXEL_TYPE_FLI 12u
#define PIXEL_TYPE_ICO 13u
#define PIXEL_TYPE_SVG 14u
#define PIXEL_TYPE_CSS 15u
#define PIXEL_TYPE_GPL 16u
#define PIXEL_TYPE_PAL 17u
#define PIXEL_TYPE_HEX 18u
#define PIXEL_TYPE_ACT 19u
unsigned int pixel_path_type(const char *path);
// the name after the last folder, and the count of the bytes of the path before its end
const char *pixel_path_name(const char *path);
unsigned long long pixel_path_stem(const char *path);

// The lines 0 to `lines` cut into bands of `least` lines or more, one band for each processor. The first runs on the
// thread of the call, and the others are jobs of the workers of one ring. The call ends as the last band ends. A band
// starts no bands of its own
typedef void (*PixelBandRun)(void *context, unsigned int from, unsigned int to);
void pixel_bands_run(PixelBandRun run, void *context, unsigned int lines, unsigned int least);

// the four bytes of a color in the four lanes of 16 bits of a word, and back
EMBED_INLINE embed_u64 pixel_color_lanes(Color color)
{
    const embed_u64 halves = ((embed_u64)color | ((embed_u64)color << 16u)) & 0x0000ffff0000ffffULL;
    return (halves | (halves << 8u)) & 0x00ff00ff00ff00ffULL;
}
EMBED_INLINE Color pixel_lanes_color(embed_u64 lanes)
{
    const embed_u64 halves = (lanes | (lanes >> 8u)) & 0x0000ffff0000ffffULL;
    // the cast keeps the low 32 bits, which have the four bytes
    return (Color)(halves | (halves >> 16u));
}

// ---- pixel_sprite.c ----

// 1 where a sprite can have these sides: from 1 to PIXEL_SIDE each, and PIXEL_PIXELS in a frame at the most
int pixel_sides_good(unsigned int width, unsigned int height);
PixelSprite *pixel_sprite_made(unsigned int width, unsigned int height, unsigned int mode);
PixelSprite *pixel_sprite_copied(const PixelSprite *sprite);
void pixel_sprite_free(PixelSprite *sprite);
// the sprites that went back and wait for the next copy given to the pool
void pixel_sprites_released(void);
// the bytes of the tables of a sprite, and of each image that `sprite` alone holds
unsigned long long pixel_sprite_bytes(const PixelSprite *sprite);
// The records of the tables by value, and a record put back. A place past the end of a table reads as zero
PixelLayer pixel_layer(const PixelSprite *sprite, unsigned int at);
void pixel_layer_put(PixelSprite *sprite, unsigned int at, const PixelLayer *layer);
PixelTag pixel_tag(const PixelSprite *sprite, unsigned int at);
void pixel_tag_put(PixelSprite *sprite, unsigned int at, const PixelTag *tag);
PixelSlice pixel_slice(const PixelSprite *sprite, unsigned int at);
void pixel_slice_put(PixelSprite *sprite, unsigned int at, const PixelSlice *slice);
PixelTileset pixel_tileset(const PixelSprite *sprite, unsigned int at);
void pixel_tileset_put(PixelSprite *sprite, unsigned int at, const PixelTileset *tileset);
// the time of a frame in milliseconds
unsigned int pixel_duration(const PixelSprite *sprite, unsigned int frame);
void pixel_duration_put(PixelSprite *sprite, unsigned int frame, unsigned int duration);
// a cel by its layer and its frame, and by its place in the table
PixelCel pixel_cel(const PixelSprite *sprite, unsigned int layer, unsigned int frame);
void pixel_cel_changed(PixelSprite *sprite, unsigned int layer, unsigned int frame, const PixelCel *cel);
PixelCel pixel_cel_at(const PixelSprite *sprite, unsigned long long at);
void pixel_cel_at_put(PixelSprite *sprite, unsigned long long at, const PixelCel *cel);
// the flags `flags` of a layer set, and those of `off` taken away
void pixel_layer_flagged(PixelSprite *sprite, unsigned int at, unsigned int flags, unsigned int off);
// the image and the place of a cel and of each cel linked to it. The cel takes over the reference of `image`
void pixel_cel_put(PixelSprite *sprite, unsigned int layer, unsigned int frame, PixelImage *image, int x, int y);
// the word of a pixel with no color on `layer`
embed_u32 pixel_clear_word(const PixelSprite *sprite);
Color pixel_word_color(const PixelSprite *sprite, embed_u32 word);
embed_u32 pixel_color_word(const PixelSprite *sprite, Color color);
// the place in the palette that is nearest to `color`. The place of no color is an answer for a color with no alpha
// alone
unsigned int pixel_palette_nearest(const PixelSprite *sprite, Color color);
// Records put into and taken out of the tables. The answer is 1, or 0 where the pool has no cell
int pixel_layers_opened(PixelSprite *sprite, unsigned int at, unsigned int count);
void pixel_layers_closed(PixelSprite *sprite, unsigned int at, unsigned int count);
int pixel_frames_opened(PixelSprite *sprite, unsigned int at, unsigned int count);
void pixel_frames_closed(PixelSprite *sprite, unsigned int at, unsigned int count);
int pixel_tag_added(PixelSprite *sprite, unsigned int at, const PixelTag *tag);
void pixel_tag_removed(PixelSprite *sprite, unsigned int at);
// The slice at `at` is new, in a group of its own whatever `slice` says
int pixel_slice_added(PixelSprite *sprite, unsigned int at, const PixelSlice *slice);
void pixel_slice_removed(PixelSprite *sprite, unsigned int at);
// The tileset goes last, and the sprite takes over the reference of its image
int pixel_tileset_added(PixelSprite *sprite, const PixelTileset *tileset);
// the layer after the last one inside the group `layer`, and the group that holds `layer`, PIXEL_NONE for none
unsigned int pixel_layer_end(const PixelSprite *sprite, unsigned int layer);
unsigned int pixel_layer_parent(const PixelSprite *sprite, unsigned int layer);
// whether the layer and each group over it have the flag `flag`
int pixel_layer_has(const PixelSprite *sprite, unsigned int layer, unsigned int flag);
// the layers from `from` moved before the layer `to`, with the level of the first changed to `level`
int pixel_layers_moved(PixelSprite *sprite, unsigned int from, unsigned int to, unsigned int level);
void pixel_frames_moved(PixelSprite *sprite, unsigned int from, unsigned int count, unsigned int to);

// ---- pixel_render.c ----

// the color `over` put on `under` by the blend mode `mode` (blend_mode.h) at the opacity `opacity` of 255
Color pixel_over(Color under, Color over, unsigned int mode, unsigned int opacity);

// A cel that shows other pixels than the sprite holds, as a stroke draws: `words` has the size of the sprite
typedef struct
{
    unsigned int layer;
    unsigned int frame;
    const PixelImage *words;
} PixelLive;

// The part `part` of the frame drawn onto `out`, a raster with the size of the part. `live` can be EMBED_NULL. A layer
// from `only` alone draws where it is not PIXEL_NONE
void pixel_render(const PixelSprite *sprite, unsigned int frame, const PixelLive *live, unsigned int only, Raster *out,
                  Rect part);
// the cel of `layer` in `frame` as an image with the size of the sprite, each tile of a tilemap drawn.
// The image is work of the call that takes it, and the other one stays
PixelImage *pixel_cel_canvas(const PixelSprite *sprite, unsigned int layer, unsigned int frame);
PixelImage *pixel_cel_canvas_kept(const PixelSprite *sprite, unsigned int layer, unsigned int frame);
// the pixel x, y of a tile word of `tileset`
embed_u32 pixel_tile_word(const PixelTileset *tileset, embed_u32 tile, int x, int y, embed_u32 clear);
// the frame of the sprite as an image of colors, which is work of the call that takes it
PixelImage *pixel_flat(const PixelSprite *sprite, unsigned int frame);
// the same of the layer `layer` with its children alone, or of each layer with PIXEL_NONE
PixelImage *pixel_flat_layer(const PixelSprite *sprite, unsigned int frame, unsigned int layer);
// the colors of `image` made words of the sprite, and its words made colors
void pixel_colors_worded(const PixelSprite *sprite, PixelImage *image);
void pixel_words_colored(const PixelSprite *sprite, PixelImage *image);
// 0 where no cel of the frame has a pixel in `part`, so that a draw passes it
int pixel_frame_occupied(const PixelSprite *sprite, unsigned int frame, const PixelLive *live, Rect part);

// ---- pixel_cover.c ----

// The pixels that a tool touches: a count for each pixel of the sprite, and the box of those above 0. `paint` has the
// word of each pixel for a brush with colors of its own, EMBED_NULL for a brush with none. `flooded` is 1 where a fill
// covered whole blocks
typedef struct
{
    unsigned int width;
    unsigned int height;
    PixelImage *count;
    PixelImage *paint;
    Rect box;
    unsigned int flooded;
} PixelCover;

#define PIXEL_BRUSH_CIRCLE 0u
#define PIXEL_BRUSH_SQUARE 1u
#define PIXEL_BRUSH_LINE 2u
#define PIXEL_BRUSH_IMAGE 3u
#define PIXEL_BRUSH_MOST 128u

#define PIXEL_SYMMETRY_X 1u
#define PIXEL_SYMMETRY_Y 2u
#define PIXEL_SYMMETRY_DOWN 4u
#define PIXEL_SYMMETRY_UP 8u
#define PIXEL_TILED_X 1u
#define PIXEL_TILED_Y 2u

// A brush. `image` has the words of the sprite that it came from, and `mode` is the color mode of that sprite. `colors`
// has the same pixels as colors, for a sprite of another mode. `pattern` is 1 where the image stands still on the
// sprite and the stroke shows it
typedef struct
{
    unsigned int type;
    unsigned int size;
    int angle;
    unsigned int pattern;
    unsigned int mode;
    PixelImage *image;
    PixelImage *colors;
} PixelBrush;

// How a stamp repeats: the axes of the symmetry, in halves of a pixel, and the sides that wrap
typedef struct
{
    unsigned int symmetry;
    int axis_x;
    int axis_y;
    unsigned int tiled;
    embed_u32 clear;
} PixelRepeat;

int pixel_cover_begun(PixelCover *cover, unsigned int width, unsigned int height, int paint);
// the same for a cover that the call gives back before it returns
int pixel_cover_work(PixelCover *cover, unsigned int width, unsigned int height, int paint);
void pixel_cover_free(PixelCover *cover);
void pixel_cover_cleared(PixelCover *cover);
void pixel_cover_dot(PixelCover *cover, const PixelRepeat *repeat, int x, int y);
void pixel_cover_undot(PixelCover *cover, const PixelRepeat *repeat, int x, int y);
void pixel_cover_stamp(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, int x, int y);
// The brush of the pixels `image`, which has the words of `sprite`. It takes the image over, and the answer is 0 where
// a cell fails
int pixel_brush_imaged(PixelBrush *brush, const PixelSprite *sprite, PixelImage *image);
// the pixels of the brush in the words of `sprite`, which the caller frees, or EMBED_NULL
PixelImage *pixel_brush_picture(const PixelBrush *brush, const PixelSprite *sprite);
void pixel_brush_free(PixelBrush *brush);
void pixel_cover_line(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, const int *ends);
void pixel_cover_rect(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, Rect rect, int filled);
void pixel_cover_ellipse(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, Rect rect, int filled);
// the cubic curve through `points`, four points of x and y
void pixel_cover_curve(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, const int *points);
// the inside of the polygon of `count` points, by the even-odd rule, with its edge
void pixel_cover_polygon(PixelCover *cover, const PixelRepeat *repeat, const int *points, unsigned int count);
// The pixels of `image` that look like the one at x, y: those that touch it, or each one where `contiguous` is 0. A
// `stop` that is not empty holds the fill inside a cell of the grid
void pixel_cover_flood(PixelCover *cover, const PixelSprite *sprite, const PixelImage *image, int x, int y,
                       unsigned int tolerance, unsigned int contiguous, unsigned int diagonal, Rect stop);

// ---- pixel_ink.c ----

#define PIXEL_INK_SIMPLE 0u
#define PIXEL_INK_ALPHA 1u
#define PIXEL_INK_COPY 2u
#define PIXEL_INK_LOCK 3u
#define PIXEL_INK_SHADE 4u
#define PIXEL_INK_ERASE 5u
#define PIXEL_INK_BLUR 6u
#define PIXEL_INK_JUMBLE 7u
#define PIXEL_INK_GRADIENT 8u

#define PIXEL_GRADIENT_LINEAR 0u
#define PIXEL_GRADIENT_RADIAL 1u

#define PIXEL_DITHER_NONE 0u
#define PIXEL_DITHER_BAYER2 1u
#define PIXEL_DITHER_BAYER4 2u
#define PIXEL_DITHER_BAYER8 3u
#define PIXEL_DITHER_DIFFUSION 4u

// What an ink does. `word` is the word that it draws and `back` the word that an erased pixel of a background takes. A
// shade moves each color of `ramp` by `step` places
typedef struct
{
    unsigned int ink;
    embed_u32 word;
    embed_u32 back;
    unsigned int background;
    unsigned int opacity;
    int step;
    const Color *ramp;
    unsigned int ramp_count;
    unsigned int gradient;
    unsigned int dither;
    int ends[4];
    embed_u32 *seed;
} PixelInk;

// each pixel that `cover` holds and the selection of the sprite lets through, drawn from `from` into `to`
void pixel_ink(const PixelSprite *sprite, const PixelCover *cover, const PixelInk *ink, const PixelImage *from,
               PixelImage *to);
embed_u32 pixel_random(embed_u32 *seed);
// the threshold of the ordered dither at x, y, from 0 to below 1
float pixel_dither_at(unsigned int dither, int x, int y);

// ---- pixel_select.c ----

#define PIXEL_SELECT_REPLACE 0u
#define PIXEL_SELECT_ADD 1u
#define PIXEL_SELECT_SUBTRACT 2u
#define PIXEL_SELECT_MEET 3u

int pixel_masked(const PixelSprite *sprite, int x, int y);
// The pixels of `canvas` in the selection `mask` made `word`, and those outside it for the second call. EMBED_NULL
// selects each pixel
void pixel_mask_put(const PixelImage *mask, PixelImage *canvas, embed_u32 word);
void pixel_unmasked_put(const PixelImage *mask, PixelImage *canvas, embed_u32 word);
// 0 where no edge of the selection `mask` can go through the pixels `part`, so that a walk passes them
int pixel_mask_edged(const PixelImage *mask, Rect part);
// the selection changed by `cover` as `how` says
void pixel_select_cover(PixelSprite *sprite, const PixelCover *cover, unsigned int how);
void pixel_select_put(PixelSprite *sprite, PixelImage *mask);
Rect pixel_select_box(const PixelSprite *sprite);
void pixel_select_all(PixelSprite *sprite);
void pixel_select_inverse(PixelSprite *sprite);
// the selection grown by `by` pixels, made smaller where it is below 0; or its border alone
void pixel_select_grown(PixelSprite *sprite, int by, int round);
void pixel_select_border(PixelSprite *sprite, int by);
void pixel_select_color(PixelSprite *sprite, unsigned int layer, unsigned int frame, Color color,
                        unsigned int tolerance, unsigned int how);
void pixel_select_moved(PixelSprite *sprite, int across, int down);

// ---- pixel_turn.c ----

#define PIXEL_NEAREST 0u
#define PIXEL_BILINEAR 1u
#define PIXEL_ROTSPRITE 2u

// A turn of a picture: the box that it goes to, its angle in degrees, its slant and its pivot from 0 to 1 in the box
typedef struct
{
    float x;
    float y;
    float width;
    float height;
    float angle;
    float slant;
    float pivot_x;
    float pivot_y;
    unsigned int flip_x;
    unsigned int flip_y;
    unsigned int method;
} PixelTurn;

PixelImage *pixel_scaled(const PixelSprite *sprite, const PixelImage *image, unsigned int width, unsigned int height,
                         unsigned int method);
// `image` with its mask turned and drawn over `to`, which has the size of the sprite. `mask_to` takes the turned mask
// where it is not EMBED_NULL
void pixel_turned(const PixelSprite *sprite, const PixelImage *image, const PixelImage *mask, const PixelTurn *turn,
                  PixelImage *to, PixelImage *mask_to);

// ---- pixel_filter.c ----

// The filters. A filter reads `from` and writes `to`, both with the size of the sprite, inside the selection
#define PIXEL_CHANNEL_RED 1u
#define PIXEL_CHANNEL_GREEN 2u
#define PIXEL_CHANNEL_BLUE 4u
#define PIXEL_CHANNEL_ALPHA 8u

typedef struct
{
    const PixelSprite *sprite;
    const PixelImage *from;
    PixelImage *to;
    unsigned int channels;
} PixelFilter;

#define PIXEL_OUTLINE_INSIDE 0u
#define PIXEL_OUTLINE_OUTSIDE 1u
void pixel_filter_outline(const PixelFilter *filter, Color color, unsigned int place, unsigned int matrix);
void pixel_filter_replaced(const PixelFilter *filter, Color from, Color to, unsigned int tolerance);
void pixel_filter_inverted(const PixelFilter *filter);
// `brightness` and `contrast` go from -100 to 100
void pixel_filter_bright(const PixelFilter *filter, int brightness, int contrast);
// `hue` in degrees, the others from -100 to 100. A `lightness` of HSL where `value` is 0, else a value of HSV
void pixel_filter_hue(const PixelFilter *filter, int hue, int saturation, int lightness, int alpha, unsigned int value);
// each channel put through the curve of `count` points of a value and its new value
void pixel_filter_curve(const PixelFilter *filter, const int *points, unsigned int count);
// the matrix of `side` by `side` weights, over the divisor and plus the bias. A `divisor` of 0 takes the sum
void pixel_filter_matrix(const PixelFilter *filter, const int *weights, unsigned int side, int divisor, int bias);
void pixel_filter_despeckled(const PixelFilter *filter, unsigned int width, unsigned int height);

// ---- pixel_palette.c ----

typedef struct
{
    float hue;
    float saturation;
    float value;
} PixelHsv;
PixelHsv pixel_hsv(Color color);
Color pixel_hsv_color(PixelHsv hsv, unsigned int alpha);
PixelHsv pixel_hsl(Color color);
Color pixel_hsl_color(PixelHsv hsl, unsigned int alpha);
Color pixel_mixed(Color one, Color other, float share);
// The parts of a color, each a whole number from 0 to its most. That is 255 for the parts of RGB and the alpha. It is
// 359 for the hue, and 100 for the two others of HSV
#define PIXEL_TONE_RED 0u
#define PIXEL_TONE_GREEN 1u
#define PIXEL_TONE_BLUE 2u
#define PIXEL_TONE_HUE 3u
#define PIXEL_TONE_SATURATION 4u
#define PIXEL_TONE_VALUE 5u
#define PIXEL_TONE_ALPHA 6u
#define PIXEL_TONES 7u
unsigned int pixel_tone_most(unsigned int channel);
unsigned int pixel_tone(Color color, unsigned int channel);
Color pixel_tone_put(Color color, unsigned int channel, unsigned int value);
unsigned int pixel_light(Color color);

#define PIXEL_SORT_HUE 0u
#define PIXEL_SORT_SATURATION 1u
#define PIXEL_SORT_BRIGHTNESS 2u
#define PIXEL_SORT_LUMINANCE 3u
#define PIXEL_SORT_RED 4u
#define PIXEL_SORT_GREEN 5u
#define PIXEL_SORT_BLUE 6u
#define PIXEL_SORT_ALPHA 7u
#define PIXEL_SORT_REVERSE 8u

int pixel_palette_sized(PixelSprite *sprite, unsigned int colors);
// The pixels of an indexed sprite after a palette whose colors moved: `places` has the new place of each old one
void pixel_palette_mapped(PixelSprite *sprite, const unsigned int *places);
void pixel_palette_sorted(PixelSprite *sprite, unsigned int from, unsigned int to, unsigned int by);
void pixel_palette_ramp(PixelSprite *sprite, unsigned int from, unsigned int to, unsigned int hue);
// The palette of `most` colors at the most that the frames of the sprite show. A sprite with no pixels keeps the
// palette that it has
int pixel_palette_found(PixelSprite *sprite, unsigned int most, unsigned int alpha);
// the palettes of the studio: the files of the folder palettes in the order of their names, and two that it works out
const BundledFile *bundled_palettes(void);
unsigned int bundled_palettes_count(void);
#define PIXEL_PRESET_DB32 5u
#define PIXEL_PRESET_GRAY 13u
#define PIXEL_PRESET_WEB 14u
#define PIXEL_PRESETS 15u
// the palette of the sprite made the preset `preset`, a place among them
void pixel_preset(PixelSprite *sprite, unsigned int preset);
// the bytes of a palette file read by the end of its name: gpl, pal, hex, act or a file that has a palette
int pixel_palette_read(PixelSprite *sprite, const char *path);
int pixel_palette_written(const PixelSprite *sprite, const char *path);
// the sprite changed to the mode `mode`
int pixel_mode_changed(PixelSprite *sprite, unsigned int mode, unsigned int dither, unsigned int most);

// ---- pixel_tile.c ----

#define PIXEL_TILE_MANUAL 0u
#define PIXEL_TILE_AUTO 1u
#define PIXEL_TILE_STACK 2u

// `canvas`, the pixels of a tilemap with the size of the sprite, put back into the tiles of `layer`. Manual changes the
// tiles that are there. Auto uses, changes, adds and removes tiles. Stack adds tiles alone
int pixel_tiles_put(PixelSprite *sprite, unsigned int layer, unsigned int frame, const PixelImage *canvas,
                    unsigned int how);
// the layer made a tilemap of tiles of `width` by `height`, or an image
int pixel_layer_tiled(PixelSprite *sprite, unsigned int layer, unsigned int width, unsigned int height);
int pixel_layer_untiled(PixelSprite *sprite, unsigned int layer);
// the tilemap of the cel over the whole sprite, one word for each tile
PixelImage *pixel_tilemap(const PixelSprite *sprite, unsigned int layer, unsigned int frame);
int pixel_tilemap_put(PixelSprite *sprite, unsigned int layer, unsigned int frame, const PixelImage *map);
unsigned int pixel_tile_added(PixelTileset *tileset, const embed_u32 *words);
// the tiles that no tilemap shows taken out
void pixel_tileset_cleaned(PixelSprite *sprite, unsigned int tileset);

// ---- pixel_canvas.c ----

// A change of the whole canvas. It keeps the part `part` alone, flips the canvas, or turns it clockwise by 90, 180 or
// 270 degrees. The last one scales the picture to the sides of `part` by `method`. `back` is the word of a new pixel of
// a background
#define PIXEL_RESHAPE_PART 0u
#define PIXEL_RESHAPE_FLIP_X 1u
#define PIXEL_RESHAPE_FLIP_Y 2u
#define PIXEL_RESHAPE_RIGHT 3u
#define PIXEL_RESHAPE_HALF 4u
#define PIXEL_RESHAPE_LEFT 5u
#define PIXEL_RESHAPE_SCALE 6u
typedef struct
{
    unsigned int kind;
    Rect part;
    unsigned int method;
    embed_u32 back;
} PixelReshape;

// each cel, the selection and the slices changed: 1, or 0 for a side that no sprite has and with no cell
int pixel_reshaped(PixelSprite *sprite, const PixelReshape *shape);
// The canvas `canvas`, with the size of the sprite, as the whole picture of the cel. It takes the canvas over
int pixel_canvas_filed(PixelSprite *sprite, unsigned int layer, unsigned int frame, PixelImage *canvas);
// the layer drawn onto the one under it, which then has the pixels of both
int pixel_layer_merged(PixelSprite *sprite, unsigned int layer);
// each layer drawn into one layer with the name `name`
int pixel_flattened(PixelSprite *sprite, const char *name);

// ---- pixel_ase.c ----

// The bytes of a file of Aseprite as a sprite, or EMBED_NULL. The write puts a sprite onto `out` as such a file: 1, or
// 0 where it does not fit
PixelSprite *pixel_ase_read(const unsigned char *bytes, unsigned long long length);
int pixel_ase_written(const PixelSprite *sprite, Reddo2dShadow *out);

// ---- pixel_file.c ----

// what an export writes: the frames `from` to `to`, the scale, and the layer alone or PIXEL_NONE
typedef struct
{
    unsigned int from;
    unsigned int to;
    unsigned int scale;
    unsigned int layer;
    unsigned int forever;
    unsigned int quality;
} PixelExport;

unsigned char *pixel_file_bytes(const char *path, unsigned long long *length);
// the sprite of a file by the end of its name, or EMBED_NULL
PixelSprite *pixel_file_read(const char *path);
// The sprite written by the end of `path`. A `.rpx`, a `.aseprite`, a `.ase` and a `.sprite` hold the whole sprite. The
// answer is 1, or 0 for a file that does not write or an end that no writer has
int pixel_file_written(const PixelSprite *sprite, const char *path, const PixelExport *how);
// 1 where the type `type` has a reader
int pixel_type_reads(unsigned int type);
int pixel_png_written(const char *path, const Raster *raster);
PixelPlain *pixel_plain_sized(const PixelPlain *image, unsigned int scale);
// The frame `frame` with each pixel `scale` on a side, of the layer `layer` or of each with PIXEL_NONE
PixelPlain *pixel_frame_plain(const PixelSprite *sprite, unsigned int layer, unsigned int frame, unsigned int scale);
// a sprite of `frames` frames with one empty layer, or EMBED_NULL
PixelSprite *pixel_sprite_plain(unsigned int width, unsigned int height, unsigned int mode, unsigned int frames);
// the picture `shown` put into the frame `frame` of `sprite`, cut to the pixels that it has
int pixel_frame_kept(PixelSprite *sprite, unsigned int frame, const PixelPlain *shown);
PixelSprite *pixel_gif_read(const unsigned char *bytes, unsigned long long length);
PixelSprite *pixel_fli_read(const unsigned char *bytes, unsigned long long length);
// ---- pixel_apng.c ----
// the frames of an animated PNG, or EMBED_NULL for a PNG with no animation and for a file with an error
PixelSprite *pixel_apng_read(const unsigned char *bytes, unsigned long long length);
int pixel_fli_written(const PixelSprite *sprite, const PixelExport *how, Reddo2dShadow *out);
PixelSprite *pixel_simple_read(unsigned int type, const unsigned char *bytes, unsigned long long length);
int pixel_simple_written(unsigned int type, const PixelPlain *image, Reddo2dShadow *out);

// ---- pixel_template.c ----

// the words that a template has in braces, in the order of their table in the ruleset
#define PIXEL_PART_TITLE 0u
#define PIXEL_PART_LAYER 1u
#define PIXEL_PART_TAG 2u
#define PIXEL_PART_FRAME 3u
#define PIXEL_PART_TAG_FRAME 4u
#define PIXEL_PART_EXTENSION 5u
#define PIXEL_PART_GROUP 6u
#define PIXEL_PART_WIDTH 7u
#define PIXEL_PART_HEIGHT 8u
#define PIXEL_PART_X 9u
#define PIXEL_PART_Y 10u
#define PIXEL_PART_RUN 11u
#define PIXEL_PART_SIZE 12u
#define PIXEL_PART_COLOR 13u
#define PIXEL_PART_HEX 14u
#define PIXEL_PART_ALPHA 15u
#define PIXEL_PARTS 16u
// The kinds of the value of such a word. A share is a number to 255 as a number to 1. A number takes the digits after
// its word as the number of the first one, and thus {frame001} counts from 001
#define PIXEL_FILL_NONE 0u
#define PIXEL_FILL_TEXT 1u
#define PIXEL_FILL_NUMBER 2u
#define PIXEL_FILL_COLOR 3u
#define PIXEL_FILL_COLOR_ALPHA 4u
#define PIXEL_FILL_SHARE 5u
typedef struct
{
    unsigned int kind;
    embed_u64 number;
    const char *text;
} PixelFillValue;
typedef struct
{
    PixelFillValue value[PIXEL_PARTS];
} PixelFill;
// The `length` bytes of the template `text` onto `out` with the values of `fill`. Braces with another word stay
void pixel_filled(VerbaLinea *out, const char *text, unsigned long long length, const PixelFill *fill);
const BundledFile *bundled_pixel_parts(void);
unsigned int bundled_pixel_parts_count(void);
// the picture as SVG or CSS with `scale` for each side of a pixel: 1, or 0 where it does not fit
int pixel_part_written(unsigned int type, const PixelPlain *image, const char *title, unsigned int scale,
                       Reddo2dShadow *out);

// ---- pixel_sheet.c ----

#define PIXEL_SHEET_ROWS 0u
#define PIXEL_SHEET_COLUMNS 1u
#define PIXEL_SHEET_PACKED 2u
#define PIXEL_SHEET_STRIP 3u

typedef struct
{
    const char *image;
    const char *data;
    const char *title;
    unsigned int type;
    unsigned int per;
    unsigned int border;
    unsigned int gap;
    unsigned int inner;
    unsigned int scale;
    unsigned int trim;
    unsigned int merge;
    unsigned int split_layers;
    unsigned int split_tags;
    unsigned int array;
    unsigned int extrude;
    // the place of the tag whose frames go on the sheet, PIXEL_NONE for each frame
    unsigned int tag;
    // the template of the name of a frame, EMBED_NULL for that of Aseprite, and what else the JSON has
    const char *format;
    unsigned int list_layers;
    unsigned int list_tags;
    unsigned int list_slices;
} PixelSheet;

int pixel_sheet_written(const PixelSprite *sprite, const PixelSheet *sheet);
// the frames of the sheet that `sprite` holds: cells of `cell`, with `gap` pixels between them
PixelSprite *pixel_sheet_read(const PixelSprite *sprite, Rect cell, int gap_x, int gap_y, unsigned int columns,
                              unsigned int partial);

#endif
