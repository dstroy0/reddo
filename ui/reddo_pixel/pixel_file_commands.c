// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_file_commands.c: the commands of the menu File, and those of the menu Sprite, which change the whole sprite
#include "pixel_command.h"

#include "text/messages/messages.h"

// the sides of a new sprite, and the quality of a file that loses some of the picture
#define NEW_SIDE 32
#define QUALITY_BEST 100u
// the most of a side of a pixel, which a file of Aseprite keeps in a byte
#define RATIO_MOST 255
#define PROPERTY_ALL 0u
#define PROPERTY_CLEAR 1u
// the character before the end of a name
#define PATH_POINT '.'

// ---- the files ----

int pixel_sprite_shown(Studio *studio, PixelSprite *sprite)
{
    char name[PIXEL_TEXT];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    command_line_message_put(&(MessageCfg){.id = "studio.name.sprite",
                                           .out = &line,
                                           .number_names = (const char *const[]){"number"},
                                           .numbers = (const unsigned long long[]){studio->numbers + 1u},
                                           .number_count = 1u});
    (void)mmgr_line_finish(&line);
    return (sprite != EMBED_NULL) ? studio_opened(studio, sprite, "", name)
                                  : studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
}

static int made(const PixelCommandCfg *args)
{
    const int width = pixel_word_number(args, 0u, NEW_SIDE);
    const int height = pixel_word_number(args, 1u, width);
    const int frames = pixel_word_number(args, 2u, 1);
    if (!pixel_words_good(args) || (width < 1) || (height < 1) || (frames < 1) ||
        !pixel_sides_good((unsigned int)width, (unsigned int)height))
    {
        return studio_refused(args->studio, STUDIO_SAY_WORDS, args->name);
    }
    PixelSprite *const sprite =
        pixel_sprite_plain((unsigned int)width, (unsigned int)height, PIXEL_RGB, (unsigned int)frames);
    if (sprite != EMBED_NULL)
    {
        pixel_preset(sprite, PIXEL_PRESET_DB32);
        pixel_layer_first_named(sprite);
    }
    return pixel_sprite_shown(args->studio, sprite);
}

int pixel_file_opened(Studio *studio, const char *path)
{
    PixelSprite *const sprite = pixel_file_read(path);
    if (sprite == EMBED_NULL)
    {
        return studio_refused(studio, STUDIO_SAY_FILE_UNREAD, path);
    }
    pixel_layer_first_named(sprite);
    const int opened = studio_opened(studio, sprite, path, "");
    if (opened)
    {
        studio_recent_put(studio, path);
    }
    return opened;
}

static int opened(const PixelCommandCfg *args)
{
    int done = 1;
    for (unsigned int at = 0u; done && (at < args->count); at += 1u)
    {
        done = pixel_file_opened(args->studio, args->words[at]);
    }
    return done;
}

// The path of the word `word` into `out` of STUDIO_PATH bytes. A name with no end gets that of the format of the studio
static void path_ended(const char *word, char *out)
{
    VerbaLinea line = mmgr_line_over(out, STUDIO_PATH);
    mmgr_line_put(&line, word);
    if (word[pixel_path_stem(word)] == '\0')
    {
        mmgr_line_ch(&line, PATH_POINT);
        mmgr_line_put(&line, pixel_word(PIXEL_WORDS_END, PIXEL_END_RPX));
    }
    (void)mmgr_line_finish(&line);
}

// the sprite written to `path` at the scale `scale`: the layer `layer` alone, or each one
static int written(Studio *studio, const char *path, unsigned int scale)
{
    const PixelSprite *const sprite = studio_sprite(studio);
    const PixelExport how = {0u, sprite->frames - 1u, scale, PIXEL_NONE, 1u, QUALITY_BEST};
    if (!pixel_file_written(sprite, path, &how))
    {
        return studio_refused(studio, STUDIO_SAY_FILE_UNWRITTEN, path);
    }
    studio_say(studio, STUDIO_SAY_SAVED, pixel_path_name(path));
    return 1;
}

static int saved(const PixelCommandCfg *args)
{
    StudioDoc *const doc = studio_doc(args->studio);
    char path[STUDIO_PATH];
    path_ended((args->count != 0u) ? args->words[0] : doc->path, path);
    if ((args->count == 0u) && (doc->path[0] == '\0'))
    {
        return studio_refused(args->studio, STUDIO_SAY_PATH_NONE, EMBED_NULL);
    }
    if (!written(args->studio, path, 1u))
    {
        return 0;
    }
    if (args->count != 0u)
    {
        pixel_name_put(doc->path, STUDIO_PATH, path);
        pixel_name_put(doc->name, PIXEL_TEXT, pixel_path_name(path));
        studio_recent_put(args->studio, path);
    }
    doc->saved = doc->at;
    return 1;
}

static int copy_saved(const PixelCommandCfg *args)
{
    const int scale = pixel_word_number(args, 1u, 1);
    char path[STUDIO_PATH];
    path_ended(args->words[0], path);
    return pixel_words_good(args) && written(args->studio, path, (scale > 0) ? (unsigned int)scale : 1u);
}

static int closed(const PixelCommandCfg *args)
{
    studio_closed(args->studio, args->studio->active);
    return 1;
}

static int next_shown(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    studio->active = (studio->active + ((args->what != 0u) ? 1u : (studio->docs - 1u))) % studio->docs;
    return 1;
}

// ---- the sheets ----

// the words are the picture, the data, the frames in a row, and the form of the sheet
static int sheet_written(const PixelCommandCfg *args)
{
    const int per = pixel_word_number(args, 2u, 0);
    if (!pixel_words_good(args) || (per < 0))
    {
        return 0;
    }
    const PixelSheet sheet = {.image = args->words[0],
                              .data = ((args->count > 1u) && (args->words[1][0] != '\0')) ? args->words[1] : EMBED_NULL,
                              .title = studio_doc(args->studio)->name,
                              .type = args->what,
                              .per = (unsigned int)per,
                              .scale = 1u,
                              .tag = PIXEL_NONE,
                              .list_layers = 1u,
                              .list_tags = 1u,
                              .list_slices = 1u};
    if (!pixel_sheet_written(studio_sprite(args->studio), &sheet))
    {
        return studio_refused(args->studio, STUDIO_SAY_FILE_UNWRITTEN, args->words[0]);
    }
    studio_say(args->studio, STUDIO_SAY_SAVED, pixel_path_name(args->words[0]));
    return 1;
}

// the frames of a sheet of cells, taken out of the active sprite or out of the file of the fifth word
static int sheet_read(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const Rect cell = {pixel_word_number(args, 0u, 0), pixel_word_number(args, 1u, 0), pixel_word_number(args, 2u, 1),
                       pixel_word_number(args, 3u, 1)};
    const int columns = pixel_word_number(args, 4u, 0);
    if (!pixel_words_good(args) || (cell.width < 1) || (cell.height < 1) || (columns < 0))
    {
        return studio_refused(studio, STUDIO_SAY_WORDS, args->name);
    }
    return pixel_sprite_shown(studio, pixel_sheet_read(studio_sprite(studio), cell, 0, 0, (unsigned int)columns, 0u));
}

// ---- the sprite ----

static int moded(const PixelCommandCfg *args)
{
    const int most = pixel_word_number(args, 0u, (int)PIXEL_COLORS);
    if (!pixel_words_good(args) || (most < 1))
    {
        return 0;
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    return (sprite != EMBED_NULL) && pixel_mode_changed(sprite, args->what, PIXEL_DITHER_NONE, (unsigned int)most);
}

static int duplicated(const PixelCommandCfg *args)
{
    return pixel_sprite_shown(args->studio, pixel_sprite_copied(studio_sprite(args->studio)));
}

// the whole sprite changed by `shape`, as one state of the history
static int reshaped(const PixelCommandCfg *args, PixelReshape shape)
{
    StudioDoc *const doc = studio_doc(args->studio);
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    shape.back = pixel_color_word(sprite, args->studio->back | 0xff000000u);
    if (!pixel_reshaped(sprite, &shape))
    {
        return studio_refused(args->studio, STUDIO_SAY_WORDS, args->name);
    }
    doc->axis_x = (int)sprite->width;
    doc->axis_y = (int)sprite->height;
    return 1;
}

static int turned(const PixelCommandCfg *args)
{
    return reshaped(args, (PixelReshape){.kind = args->what});
}

static int scaled(const PixelCommandCfg *args)
{
    const Rect sides = {0, 0, pixel_word_number(args, 0u, 0), pixel_word_number(args, 1u, 0)};
    return pixel_words_good(args) &&
           ((sides.width > 0) && (sides.height > 0)
                ? reshaped(args, (PixelReshape){.kind = PIXEL_RESHAPE_SCALE, .part = sides, .method = args->what})
                : studio_refused(args->studio, STUDIO_SAY_WORDS, args->name));
}

// the part of the canvas from the third and the fourth word, 0 with none, with the sides of the first two
static int sized(const PixelCommandCfg *args)
{
    const Rect part = {pixel_word_number(args, 2u, 0), pixel_word_number(args, 3u, 0), pixel_word_number(args, 0u, 0),
                       pixel_word_number(args, 1u, 0)};
    return pixel_words_good(args) && ((part.width > 0) && (part.height > 0)
                                          ? reshaped(args, (PixelReshape){.kind = PIXEL_RESHAPE_PART, .part = part})
                                          : studio_refused(args->studio, STUDIO_SAY_WORDS, args->name));
}

static int cropped(const PixelCommandCfg *args)
{
    const Rect box = pixel_select_box(studio_sprite(args->studio));
    return (box.width != 0) ? reshaped(args, (PixelReshape){.kind = PIXEL_RESHAPE_PART, .part = box})
                            : studio_refused(args->studio, STUDIO_SAY_SELECTION_NONE, EMBED_NULL);
}

// the canvas cut to the box of the pixels of each frame
static int trimmed(const PixelCommandCfg *args)
{
    const PixelSprite *const sprite = studio_sprite(args->studio);
    Rect box = {0, 0, 0, 0};
    for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
    {
        PixelImage *const flat = pixel_flat(sprite, frame);
        const Rect found = (flat != EMBED_NULL) ? pixel_image_bounds(flat, 0u) : (Rect){0, 0, 0, 0};
        box = (box.width == 0) ? found : ((found.width == 0) ? box : pixel_rect_joined(box, found));
        pixel_image_free(flat);
    }
    return (box.width != 0) ? reshaped(args, (PixelReshape){.kind = PIXEL_RESHAPE_PART, .part = box})
                            : studio_refused(args->studio, STUDIO_SAY_CEL_EMPTY, EMBED_NULL);
}

// The width and the height of a pixel, and the place in the palette that is transparent. The pixels keep their places
// in the palette, and thus another place alone shows and hides them
static int propertied(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const PixelSprite *const before = studio_sprite(studio);
    const unsigned int first = (args->what == PROPERTY_ALL) ? 2u : 0u;
    const int wide = (first != 0u) ? pixel_word_number(args, 0u, 1) : (int)before->ratio_x;
    const int high = (first != 0u) ? pixel_word_number(args, 1u, 1) : (int)before->ratio_y;
    const int clear = pixel_word_number(args, first, (int)before->clear);
    if (!pixel_words_good(args))
    {
        return 0;
    }
    if ((wide < 1) || (wide > RATIO_MOST) || (high < 1) || (high > RATIO_MOST))
    {
        return studio_refused(studio, STUDIO_SAY_NUMBER, args->words[((wide < 1) || (wide > RATIO_MOST)) ? 0u : 1u]);
    }
    if ((args->count > first) && (before->mode != PIXEL_INDEXED))
    {
        return studio_refused(studio, STUDIO_SAY_CLEAR_NONE, EMBED_NULL);
    }
    if ((args->count > first) && ((clear < 0) || (clear >= (int)before->colors)))
    {
        return studio_refused(studio, STUDIO_SAY_NUMBER, args->words[first]);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    // the bounds above leave no number below 0
    sprite->ratio_x = (unsigned int)wide;
    sprite->ratio_y = (unsigned int)high;
    sprite->clear = (unsigned int)clear;
    return 1;
}

static const PixelCommand s_commands[] = {
    {"new-sprite", 0u, PIXEL_COMMAND_FREE, made, 0u},
    {"open", 1u, PIXEL_COMMAND_FREE, opened, 0u},
    {"save", 0u, 0u, saved, 0u},
    {"save-as", 1u, 0u, saved, 0u},
    {"save-copy-as", 1u, 0u, copy_saved, 0u},
    {"close", 0u, 0u, closed, 0u},
    {"next-sprite", 0u, 0u, next_shown, 1u},
    {"previous-sprite", 0u, 0u, next_shown, 0u},
    {"import-sprite-sheet", 4u, 0u, sheet_read, 0u},
    {"export-sprite-sheet", 1u, 0u, sheet_written, PIXEL_SHEET_ROWS},
    {"export-sprite-sheet-columns", 1u, 0u, sheet_written, PIXEL_SHEET_COLUMNS},
    {"export-sprite-sheet-packed", 1u, 0u, sheet_written, PIXEL_SHEET_PACKED},
    {"color-mode-rgb", 0u, 0u, moded, PIXEL_RGB},
    {"color-mode-grayscale", 0u, 0u, moded, PIXEL_GRAY},
    {"color-mode-indexed", 0u, 0u, moded, PIXEL_INDEXED},
    {"duplicate-sprite", 0u, 0u, duplicated, 0u},
    {"sprite-size", 2u, 0u, scaled, PIXEL_NEAREST},
    {"sprite-size-bilinear", 2u, 0u, scaled, PIXEL_BILINEAR},
    {"sprite-size-rotsprite", 2u, 0u, scaled, PIXEL_ROTSPRITE},
    {"canvas-size", 2u, 0u, sized, 0u},
    {"canvas-180", 0u, 0u, turned, PIXEL_RESHAPE_HALF},
    {"canvas-90-cw", 0u, 0u, turned, PIXEL_RESHAPE_RIGHT},
    {"canvas-90-ccw", 0u, 0u, turned, PIXEL_RESHAPE_LEFT},
    {"canvas-flip-horizontal", 0u, 0u, turned, PIXEL_RESHAPE_FLIP_X},
    {"canvas-flip-vertical", 0u, 0u, turned, PIXEL_RESHAPE_FLIP_Y},
    {"crop", 0u, 0u, cropped, 0u},
    {"trim", 0u, 0u, trimmed, 0u},
    {"sprite-properties", 2u, 0u, propertied, PROPERTY_ALL},
    {"transparent-color", 1u, 0u, propertied, PROPERTY_CLEAR},
};

const PixelCommandTable g_pixel_file_commands = PIXEL_COMMANDS(s_commands);
