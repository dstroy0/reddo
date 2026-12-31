// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_select_commands.c: the commands of the menu Select, and those of the colors and the palette
#include "pixel_command.h"

#include "cellularum_laboro/cellularum_laboro.h"

// ---- the selection ----

#define SELECT_ALL 0u
#define SELECT_NONE 1u
#define SELECT_AGAIN 2u
#define SELECT_INVERSE 3u

static int selected(const PixelCommandCfg *args)
{
    StudioDoc *const doc = studio_doc(args->studio);
    const PixelImage *const mask = studio_sprite(args->studio)->mask;
    if ((args->what == SELECT_AGAIN) && (doc->mask_before == EMBED_NULL))
    {
        return studio_refused(args->studio, STUDIO_SAY_SELECTION_NONE, EMBED_NULL);
    }
    if ((args->what == SELECT_NONE) && (mask == EMBED_NULL))
    {
        return 1;
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    if (args->what == SELECT_ALL)
    {
        pixel_select_all(sprite);
    }
    else if (args->what == SELECT_NONE)
    {
        pixel_image_free(doc->mask_before);
        doc->mask_before = pixel_image_held(sprite->mask);
        pixel_select_put(sprite, EMBED_NULL);
    }
    else if (args->what == SELECT_AGAIN)
    {
        // the canvas can have other sides than at the time of that selection
        const Rect whole = {0, 0, (int)sprite->width, (int)sprite->height};
        pixel_select_put(sprite, pixel_image_part(doc->mask_before, whole, 0u));
    }
    else
    {
        pixel_select_inverse(sprite);
    }
    return 1;
}

// the rectangle of the words put into the selection as `what` says
static int boxed(const PixelCommandCfg *args)
{
    const Rect box = {pixel_word_number(args, 0u, 0), pixel_word_number(args, 1u, 0), pixel_word_number(args, 2u, 0),
                      pixel_word_number(args, 3u, 0)};
    PixelSprite *const sprite = pixel_words_good(args) ? pixel_command_edit(args) : EMBED_NULL;
    PixelCover cover;
    if ((sprite == EMBED_NULL) || (box.width < 1) || (box.height < 1) ||
        !pixel_cover_work(&cover, sprite->width, sprite->height, 0))
    {
        return studio_refused(args->studio, STUDIO_SAY_WORDS, args->name);
    }
    const PixelBrush brush = {.type = PIXEL_BRUSH_SQUARE, .size = 1u};
    const PixelRepeat repeat = {0};
    pixel_cover_rect(&cover, &brush, &repeat, box, 1);
    pixel_select_cover(sprite, &cover, args->what);
    pixel_cover_free(&cover);
    return 1;
}

static int color_ranged(const PixelCommandCfg *args)
{
    const Color color = pixel_word_color_read(args, 0u, args->studio->fore);
    const int tolerance = pixel_word_number(args, 1u, 0);
    if (!pixel_words_good(args) || (tolerance < 0) || !studio_paintable(args->studio))
    {
        return 0;
    }
    const StudioDoc *const doc = studio_doc(args->studio);
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    pixel_select_color(sprite, doc->layer, doc->frame, color, (unsigned int)tolerance, PIXEL_SELECT_REPLACE);
    return 1;
}

#define CHANGE_EXPAND 0u
#define CHANGE_CONTRACT 1u
#define CHANGE_BORDER 2u

static int changed(const PixelCommandCfg *args)
{
    const int by = pixel_word_number(args, 0u, 1);
    const int square = pixel_word_number(args, 1u, 0);
    if (!pixel_words_good(args) || (by < 1))
    {
        return studio_refused(args->studio, STUDIO_SAY_WORDS, args->name);
    }
    if (studio_sprite(args->studio)->mask == EMBED_NULL)
    {
        return studio_refused(args->studio, STUDIO_SAY_SELECTION_NONE, EMBED_NULL);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    if (args->what == CHANGE_BORDER)
    {
        pixel_select_border(sprite, by);
    }
    else
    {
        pixel_select_grown(sprite, (args->what == CHANGE_EXPAND) ? by : -by, square == 0);
    }
    return 1;
}

static const PixelCommand s_selects[] = {
    {"select-all", 0u, 0u, selected, SELECT_ALL},
    {"deselect-all", 0u, 0u, selected, SELECT_NONE},
    {"reselect", 0u, 0u, selected, SELECT_AGAIN},
    {"invert-selection", 0u, 0u, selected, SELECT_INVERSE},
    {"select-box", 4u, 0u, boxed, PIXEL_SELECT_REPLACE},
    {"select-box-add", 4u, 0u, boxed, PIXEL_SELECT_ADD},
    {"select-box-subtract", 4u, 0u, boxed, PIXEL_SELECT_SUBTRACT},
    {"select-box-intersect", 4u, 0u, boxed, PIXEL_SELECT_MEET},
    {"color-range", 0u, 0u, color_ranged, 0u},
    {"expand-selection", 0u, 0u, changed, CHANGE_EXPAND},
    {"contract-selection", 0u, 0u, changed, CHANGE_CONTRACT},
    {"border-selection", 0u, 0u, changed, CHANGE_BORDER},
};

const PixelCommandTable g_pixel_select_commands = PIXEL_COMMANDS(s_selects);

// ---- the colors ----

#define COLOR_FORE 0u
#define COLOR_BACK 1u
#define COLOR_SWAP 2u

// a color of digits, or the place of one in the palette
static int colored(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const Color fore = studio->fore;
    if (args->what == COLOR_SWAP)
    {
        studio->fore = studio->back;
        studio->back = fore;
        return 1;
    }
    const Color color = pixel_word_color_read(args, 0u, fore);
    if (!pixel_words_good(args))
    {
        return 0;
    }
    studio->fore = (args->what == COLOR_FORE) ? color : fore;
    studio->back = (args->what == COLOR_BACK) ? color : studio->back;
    return 1;
}

// the color of the palette after or before that of the foreground or the background
static int color_stepped(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const PixelSprite *const sprite = studio_sprite(studio);
    Color *const color = ((args->what & 1u) != 0u) ? &studio->back : &studio->fore;
    const unsigned int by = ((args->what & 2u) != 0u) ? 1u : (sprite->colors - 1u);
    *color = sprite->palette[(pixel_palette_nearest(sprite, *color) + by) % sprite->colors];
    return 1;
}

static int palette_read(const PixelCommandCfg *args)
{
    PixelSprite *const sprite = pixel_command_edit(args);
    return (sprite != EMBED_NULL) && (pixel_palette_read(sprite, args->words[0]) ||
                                      studio_refused(args->studio, STUDIO_SAY_FILE_UNREAD, args->words[0]));
}

static int palette_preset(const PixelCommandCfg *args)
{
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    pixel_preset(sprite, args->what);
    return 1;
}

static int palette_written(const PixelCommandCfg *args)
{
    if (!pixel_palette_written(studio_sprite(args->studio), args->words[0]))
    {
        return studio_refused(args->studio, STUDIO_SAY_FILE_UNWRITTEN, args->words[0]);
    }
    studio_say(args->studio, STUDIO_SAY_SAVED, pixel_path_name(args->words[0]));
    return 1;
}

static int palette_sized(const PixelCommandCfg *args)
{
    const int colors = pixel_word_number(args, 0u, 0);
    if (!pixel_words_good(args) || (colors < 1) || (colors > (int)PIXEL_COLORS))
    {
        return studio_refused(args->studio, STUDIO_SAY_NUMBER, args->words[0]);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    return (sprite != EMBED_NULL) && pixel_palette_sized(sprite, (unsigned int)colors);
}

// The place `at` of the palette with the color `color`. The foreground follows where it had the color of the place
static void palette_put(Studio *studio, PixelSprite *sprite, unsigned int at, Color color)
{
    studio->fore = (studio->fore == sprite->palette[at]) ? color : studio->fore;
    sprite->palette[at] = color;
}

static int palette_colored(const PixelCommandCfg *args)
{
    const int at = pixel_word_number(args, 0u, 0);
    const Color color = pixel_word_color_read(args, 1u, args->studio->fore);
    if (!pixel_words_good(args) || (at < 0) || ((unsigned int)at >= studio_sprite(args->studio)->colors))
    {
        return studio_refused(args->studio, STUDIO_SAY_NUMBER, args->words[0]);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    palette_put(args->studio, sprite, (unsigned int)at, color);
    return 1;
}

// The colors from the word `word` to the next one. With no words they are the selected ones, or each one of the palette
static int palette_ranged(const PixelCommandCfg *args, unsigned int word, unsigned int *from, unsigned int *to)
{
    const Studio *const studio = args->studio;
    const int last = (int)studio_sprite(studio)->colors - 1;
    unsigned int one = 0u;
    unsigned int other = (unsigned int)last;
    if (args->count <= word)
    {
        (void)studio_colors_ranged(studio, &one, &other);
    }
    const int first = pixel_word_number(args, word, (int)one);
    const int end = pixel_word_number(args, word + 1u, (int)other);
    if (!pixel_words_good(args) || (first < 0) || (end < first) || (end > last))
    {
        return studio_refused(args->studio, STUDIO_SAY_WORDS, args->name);
    }
    *from = (unsigned int)first;
    *to = (unsigned int)end;
    return 1;
}

static int palette_sorted(const PixelCommandCfg *args)
{
    unsigned int from = 0u;
    unsigned int to = 0u;
    PixelSprite *const sprite = palette_ranged(args, 0u, &from, &to) ? pixel_command_edit(args) : EMBED_NULL;
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    pixel_palette_sorted(sprite, from, to, args->what);
    return 1;
}

static int palette_mixed(const PixelCommandCfg *args)
{
    unsigned int from = 0u;
    unsigned int to = 0u;
    PixelSprite *const sprite = palette_ranged(args, 0u, &from, &to) ? pixel_command_edit(args) : EMBED_NULL;
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    pixel_palette_ramp(sprite, from, to, args->what);
    return 1;
}

// one part of each color put to the first word
static int palette_channeled(const PixelCommandCfg *args)
{
    unsigned int from = 0u;
    unsigned int to = 0u;
    const int value = pixel_word_number(args, 0u, -1);
    if (!pixel_words_good(args) || (value < 0) || (value > (int)pixel_tone_most(args->what)))
    {
        return studio_refused(args->studio, STUDIO_SAY_NUMBER, args->words[0]);
    }
    PixelSprite *const sprite = palette_ranged(args, 1u, &from, &to) ? pixel_command_edit(args) : EMBED_NULL;
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    for (unsigned int at = from; at <= to; at += 1u)
    {
        palette_put(args->studio, sprite, at, pixel_tone_put(sprite->palette[at], args->what, (unsigned int)value));
    }
    return 1;
}

// the colors that the commands of the palette and the shading ink take. No words select none
static int colors_selected(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    studio->color_from = PIXEL_NONE;
    studio->color_to = PIXEL_NONE;
    if (args->count == 0u)
    {
        return 1;
    }
    const int first = pixel_word_number(args, 0u, 0);
    const int end = pixel_word_number(args, 1u, first);
    if (!pixel_words_good(args) || (first < 0) || (end < first) || (end >= (int)studio_sprite(studio)->colors))
    {
        return studio_refused(studio, STUDIO_SAY_WORDS, args->name);
    }
    studio->color_from = (unsigned int)first;
    studio->color_to = (unsigned int)end;
    return 1;
}

static int palette_found(const PixelCommandCfg *args)
{
    const int most = pixel_word_number(args, 0u, (int)PIXEL_COLORS);
    if (!pixel_words_good(args) || (most < 1) || (most > (int)PIXEL_COLORS))
    {
        return studio_refused(args->studio, STUDIO_SAY_WORDS, args->name);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    return (sprite != EMBED_NULL) && pixel_palette_found(sprite, (unsigned int)most, 1u);
}

static const PixelCommand s_colors[] = {
    {"foreground-color", 1u, PIXEL_COMMAND_FREE | PIXEL_COMMAND_KEEPS, colored, COLOR_FORE},
    {"background-color", 1u, PIXEL_COMMAND_FREE | PIXEL_COMMAND_KEEPS, colored, COLOR_BACK},
    {"swap-colors", 0u, PIXEL_COMMAND_FREE | PIXEL_COMMAND_KEEPS, colored, COLOR_SWAP},
    {"foreground-previous-color", 0u, PIXEL_COMMAND_KEEPS, color_stepped, 0u},
    {"background-previous-color", 0u, PIXEL_COMMAND_KEEPS, color_stepped, 1u},
    {"foreground-next-color", 0u, PIXEL_COMMAND_KEEPS, color_stepped, 2u},
    {"background-next-color", 0u, PIXEL_COMMAND_KEEPS, color_stepped, 3u},
    {"load-palette", 1u, 0u, palette_read, 0u},
    {"save-palette", 1u, 0u, palette_written, 0u},
    // the places of the presets are those of their files in the order of their names
    {"palette-arne16", 0u, 0u, palette_preset, 0u},
    {"palette-black-white", 0u, 0u, palette_preset, 1u},
    {"palette-c64", 0u, 0u, palette_preset, 2u},
    {"palette-cga", 0u, 0u, palette_preset, 3u},
    {"palette-db16", 0u, 0u, palette_preset, 4u},
    {"palette-db32", 0u, 0u, palette_preset, PIXEL_PRESET_DB32},
    {"palette-endesga32", 0u, 0u, palette_preset, 6u},
    {"palette-gameboy", 0u, 0u, palette_preset, 7u},
    {"palette-gameboy-pocket", 0u, 0u, palette_preset, 8u},
    {"palette-nes", 0u, 0u, palette_preset, 9u},
    {"palette-pico-8", 0u, 0u, palette_preset, 10u},
    {"palette-sweetie16", 0u, 0u, palette_preset, 11u},
    {"palette-zx-spectrum", 0u, 0u, palette_preset, 12u},
    {"palette-gray", 0u, 0u, palette_preset, PIXEL_PRESET_GRAY},
    {"palette-web-safe", 0u, 0u, palette_preset, PIXEL_PRESET_WEB},
    {"palette-size", 1u, 0u, palette_sized, 0u},
    {"palette-color", 1u, 0u, palette_colored, 0u},
    {"palette-red", 1u, 0u, palette_channeled, PIXEL_TONE_RED},
    {"palette-green", 1u, 0u, palette_channeled, PIXEL_TONE_GREEN},
    {"palette-blue", 1u, 0u, palette_channeled, PIXEL_TONE_BLUE},
    {"palette-hue", 1u, 0u, palette_channeled, PIXEL_TONE_HUE},
    {"palette-saturation", 1u, 0u, palette_channeled, PIXEL_TONE_SATURATION},
    {"palette-value", 1u, 0u, palette_channeled, PIXEL_TONE_VALUE},
    {"palette-alpha", 1u, 0u, palette_channeled, PIXEL_TONE_ALPHA},
    {"select-colors", 0u, PIXEL_COMMAND_KEEPS, colors_selected, 0u},
    {"palette-gradient", 0u, 0u, palette_mixed, 0u},
    {"palette-gradient-hue", 0u, 0u, palette_mixed, 1u},
    {"palette-from-sprite", 0u, 0u, palette_found, 0u},
    {"palette-reverse", 0u, 0u, palette_sorted, PIXEL_SORT_REVERSE},
    {"palette-sort-hue", 0u, 0u, palette_sorted, PIXEL_SORT_HUE},
    {"palette-sort-saturation", 0u, 0u, palette_sorted, PIXEL_SORT_SATURATION},
    {"palette-sort-brightness", 0u, 0u, palette_sorted, PIXEL_SORT_BRIGHTNESS},
    {"palette-sort-luminance", 0u, 0u, palette_sorted, PIXEL_SORT_LUMINANCE},
    {"palette-sort-red", 0u, 0u, palette_sorted, PIXEL_SORT_RED},
    {"palette-sort-green", 0u, 0u, palette_sorted, PIXEL_SORT_GREEN},
    {"palette-sort-blue", 0u, 0u, palette_sorted, PIXEL_SORT_BLUE},
    {"palette-sort-alpha", 0u, 0u, palette_sorted, PIXEL_SORT_ALPHA},
};

const PixelCommandTable g_pixel_color_commands = PIXEL_COMMANDS(s_colors);
