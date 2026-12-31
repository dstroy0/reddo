// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// play_internal.h: what the sources of a play share. That is the path of a name beside a file, and the read of a
// file into one cell. It is also the record of a refusal, and the read of the images of the scene
#ifndef REDDO2D_PLAY_INTERNAL_H
#define REDDO2D_PLAY_INTERNAL_H
#include "game_pack.h"
#include "play.h"

// the bytes of an input file of a play at most
#define PLAY_FILE_BYTES (64ULL << 20u)
// the pixels of a drawn image at most
#define PLAY_DRAWN_PIXELS (1ULL << 26u)

// The path into `out` of `name` from the folder of the file `file`. The answer is REDDO2D_READ, or REDDO2D_TEXT_LONG
// for a path past REDDO2D_MAP_PATH_BYTES (play.c)
unsigned int play_beside(char *out, const char *file, const char *name);
// The file at `path` read into one cell from `owner` on the temporary tier, with a 0 after its bytes. The cell goes
// into `text_out` and its bytes into `length_out`. Where `unheard` is 1, a pack that the program makes does not take
// the file. The answer is REDDO2D_READ, REDDO2D_UNREAD for a file that does not read, REDDO2D_TOO_LARGE, or
// REDDO2D_NO_CELL (play.c)
unsigned int play_file_read(const char *path, unsigned int unheard, const CellOwner *owner, char **text_out,
                            unsigned int *length_out);
// The text file at `path` read as play_file_read reads it. Where the open texts of `play` hold a text of the file, the
// cell takes that text in place of the file (play.c)
unsigned int play_text_read(const Reddo2dPlay *play, const char *path, const CellOwner *owner, char **text_out,
                            unsigned int *length_out);
// The refusal `answer` of the file `path` at `line` put into `play`. The answer is `answer` (play.c)
unsigned int play_refused(Reddo2dPlay *play, const char *path, unsigned int line, unsigned int answer);
// The rasters that a bake at a larger scale gives its companions into: a page of an image of a scene for each kind
#define PLAY_COMPANIONS (REDDO2D_COMPANIONS * REDDO2D_SCENE_IMAGES)
// The skeleton at `path`, the atlas `file` of `play`, baked at the whole scale `scale` through the sheet of the play.
// Its pages go into `pages`. At REDDO2D_READ the atlas of the sheet holds the regions, and the caller ends the sheet.
//
// The normal maps and the masks of its pages go into the list of the play where `companions` is EMBED_NULL. Else they
// go into the PLAY_COMPANIONS rasters at `companions`, the pages of one kind after those of the other. Each has a cell
// of its own on the persistent tier. A companion that is flat normals alone, or white alone, takes no cell and stays
// out. The light reads the same with none.
//
// Other answers put a refusal into the play at the file, the skeleton or its art (play.c)
unsigned int play_sheet_baked(Reddo2dPlay *play, unsigned int file, const char *path, unsigned int scale,
                              unsigned int live, Raster *pages, Raster *companions, const CellOwner *owner);
// The cell of the skeleton that the play keeps for the atlases that share its file given back, where it has one
// (play.c)
void play_shared_released(Reddo2dPlay *play, const CellOwner *owner);
// The turned regions of the image `image` of `play` put upright into rows below its pixels. `base` is the image itself,
// or the page whose normal map or mask it is. Each frame of the page takes its new place, and the frames of a companion
// stay. An image with no turned region stays as it is.
//
// `svg` is 1 where the file of the page is an SVG. The answer is REDDO2D_READ, or a refusal put into the play. It is
// REDDO2D_RANGE for a region past its page or with a turn that is no whole quarter, and for one on an SVG (play_turn.c)
unsigned int play_image_uprighted(Reddo2dPlay *play, unsigned int image, unsigned int base, unsigned int svg,
                                  const CellOwner *owner);
// Each PNG image of the scene of `play` read, its colors multiplied by their alpha. An SVG image waits for
// play_images_drawn. The answer is REDDO2D_READ, or a refusal put into the play (play_image.c)
unsigned int play_images_read(Reddo2dPlay *play, const CellOwner *owner);
// Each image of the scene of `play` that is not the page of a skeleton made at the whole scale `scale` into the drawn
// images. A PNG at the scale 1 is its read image. A PNG at a larger scale takes each pixel as a square of that side. A
// PNG page with the linear filter keeps its own size at each scale. An SVG paints at the scale.
//
// At the scale 1 a page of a skeleton is its read page, too. Its normal map and its mask go as the page does.
//
// The answer is REDDO2D_READ, or a refusal put into the play (play_image.c)
unsigned int play_images_drawn(Reddo2dPlay *play, unsigned int scale, const CellOwner *owner);
// Each sound of the game of `play` read from its file into one cell on the persistent tier, at AUDIO_RATE. The
// answer is REDDO2D_READ, or a refusal put into the play (play_sound.c)
unsigned int play_sounds_read(Reddo2dPlay *play, const CellOwner *owner);
// each cell of the sounds of `play` given back to `owner` (play_sound.c)
void play_sounds_ended(Reddo2dPlay *play, const CellOwner *owner);

typedef struct PlayPackCfg PlayPackCfg;

// The kinds of the images that a play puts into a pack: an SVG painted at a scale, and a PNG at its own size. The scale
// of a PNG is 0. Two kinds of PNG add to that number: the companion of a page, and one whose file has its colors
// multiplied by their alpha
#define PLAY_PACK_SVG 0u
#define PLAY_PACK_PNG 1u
#define PLAY_PACK_COMPANION 1u
#define PLAY_PACK_MULTIPLIED 2u

// The sheet `sheet_read` of the skeleton at `path` and its pages at `pages`, as the bake at `scale` made them. They go
// into the pack that the program makes, and a program that makes none does nothing (play_pack.c)
void play_pack_sheet_put(const PlayPackCfg *args);
// the same for the companion `kind` of the page `page` of a bake, the raster `raster`
void play_pack_companion_put(const PlayPackCfg *args);
// The sheet of the skeleton at `path` at `scale` taken from the open pack into `sheet`, and its pages into `pages`.
// Each companion goes to `companion_kept` with `context`, which takes its cell and answers as this call. The answer is
// REDDO2D_READ, REDDO2D_NONE where the pack has no such sheet, REDDO2D_NO_CELL, or REDDO2D_UNREAD. At REDDO2D_READ the
// caller ends the sheet
unsigned int play_pack_sheet_taken(const PlayPackCfg *args);
// where the program makes a pack, the raster `raster` of the image at `path` put into it, of the kind `kind` at `scale`
void play_pack_image_put(const PlayPackCfg *args);
// the image at `path` of the kind `kind` at `scale` in the open pack, or EMBED_NULL
const Reddo2dPackEntry *play_pack_image_found(const PlayPackCfg *args);

struct PlayPackCfg
{
    const char *path;
    unsigned int scale;
    unsigned int kind;
    unsigned int page;
    const Reddo2dSheet *sheet_read;
    Reddo2dSheet *sheet;
    Raster *pages;
    const Raster *raster;
    unsigned int (*companion_kept)(void *context, unsigned int kind, unsigned int page, Raster *raster);
    void *context;
    const CellOwner *owner;
};

#endif
