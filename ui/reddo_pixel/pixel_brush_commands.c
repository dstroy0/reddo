// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_brush_commands.c: the saved brushes. A slot holds a brush with its colors, its ink and its options. It stays in
// the folder of the program: the numbers as a setting `brush.<slot>`, and the pixels of an image brush as the sprite
// `brush-<slot>.rpx`. A slot goes into the session at its first use
#include "pixel_macro.h"

#include "base/system_calls/system_calls.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"
#include "program/command_line/saved_setting.h"
#include "text/text.h"

#define BRUSH_KEY "brush."
#define BRUSH_FILE "/brush-"
#define BRUSH_FILE_END ".rpx"
// the bytes of a setting: nine numbers, each of 11 bytes at the most with the blank after it
#define BRUSH_TEXT 128u
#define BRUSH_WORDS 9u
// the rights of the folder of the program, for its user alone
#define FOLDER_MODE 0700u
#define ANGLE_MOST 180
#define OPACITY_MOST 255

// the slot of the words, from 0, or STUDIO_BRUSHES after a refusal
static unsigned int slot_read(const PixelCommandCfg *args)
{
    const int slot = pixel_word_number(args, 0u, 0);
    if ((slot < 1) || (slot > (int)STUDIO_BRUSHES))
    {
        (void)studio_refused(args->studio, STUDIO_SAY_NUMBER, args->words[0]);
        return STUDIO_BRUSHES;
    }
    // the bound above leaves no number below 1
    return (unsigned int)slot - 1u;
}

// `front`, the number of the slot from 1, and `end`, after what the line has
static void slot_named(VerbaLinea *line, const char *front, unsigned int slot, const char *end)
{
    mmgr_line_put(line, front);
    mmgr_line_decimal(line, slot + 1u, 1u);
    mmgr_line_put(line, end);
}

static int slot_key(char key[NAME_MAX_LEN], unsigned int slot)
{
    VerbaLinea line = mmgr_line_over(key, NAME_MAX_LEN);
    slot_named(&line, BRUSH_KEY, slot, "");
    return mmgr_line_finish(&line) != 0ULL;
}

// the file of the pixels of the slot. The answer is 0 where the system names no folder for the program
static int slot_path(char path[PATH_MAX_LEN], unsigned int slot)
{
    char folder[PATH_MAX_LEN];
    if (!EMBED_CALL(folder_internal.home_folder, FolderCtx, .folder_out = folder) ||
        !platform_folders_made(folder, FOLDER_MODE))
    {
        return 0;
    }
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, folder);
    slot_named(&line, BRUSH_FILE, slot, BRUSH_FILE_END);
    return mmgr_line_finish(&line) != 0ULL;
}

static void slot_said(Studio *studio, unsigned int say, unsigned int slot)
{
    char name[NAME_MAX_LEN];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    slot_named(&line, "", slot, "");
    (void)mmgr_line_finish(&line);
    studio_say(studio, say, name);
}

// ---- the files of a slot ----

static int picture_written(Studio *studio, const PixelBrush *brush, unsigned int slot)
{
    char path[PATH_MAX_LEN];
    if (!slot_path(path, slot))
    {
        return studio_refused(studio, STUDIO_SAY_FILE_UNWRITTEN, EMBED_NULL);
    }
    PixelSprite *const sprite = pixel_sprite_plain(brush->colors->width, brush->colors->height, PIXEL_RGB, 1u);
    if (sprite == EMBED_NULL)
    {
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    // the sprite takes over the reference that it gets
    pixel_cel_put(sprite, 0u, 0u, pixel_image_held(brush->colors), 0, 0);
    const PixelExport how = {.scale = 1u, .layer = PIXEL_NONE};
    const int written = pixel_file_written(sprite, path, &how);
    pixel_sprite_free(sprite);
    return written || studio_refused(studio, STUDIO_SAY_FILE_UNWRITTEN, path);
}

static int picture_read(Studio *studio, PixelBrush *brush, unsigned int slot)
{
    char path[PATH_MAX_LEN];
    PixelSprite *const sprite = slot_path(path, slot) ? pixel_file_read(path) : EMBED_NULL;
    if (sprite == EMBED_NULL)
    {
        return studio_refused(studio, STUDIO_SAY_FILE_UNREAD, path);
    }
    const PixelBrush numbers = *brush;
    const int made = pixel_brush_imaged(brush, sprite, pixel_cel_canvas(sprite, 0u, 0u));
    pixel_sprite_free(sprite);
    if (!made)
    {
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    brush->size = numbers.size;
    brush->angle = numbers.angle;
    brush->pattern = numbers.pattern;
    return 1;
}

static void color_put(VerbaLinea *line, Color color)
{
    // the words of the commands have the alpha last
    mmgr_line_hex(line, ((unsigned long long)(color & 0xffffffu) << 8u) | (color >> 24u), 8u);
    mmgr_line_ch(line, ' ');
}

static void number_put(VerbaLinea *line, int number)
{
    mmgr_line_put(line, (number < 0) ? "-" : "");
    // a number of a brush is far from the least int, and thus its turn fits
    mmgr_line_decimal(line, (unsigned int)((number < 0) ? -number : number), 1u);
    mmgr_line_ch(line, ' ');
}

// the numbers of the slot as the text of its setting, in the order that slot_worded reads
static void slot_texted(const StudioBrush *slot, char text[BRUSH_TEXT])
{
    VerbaLinea line = mmgr_line_over(text, BRUSH_TEXT);
    // each count here is below 1025
    number_put(&line, (int)slot->brush.type);
    number_put(&line, (int)slot->brush.size);
    number_put(&line, slot->brush.angle);
    number_put(&line, (int)slot->brush.pattern);
    color_put(&line, slot->fore);
    color_put(&line, slot->back);
    number_put(&line, (int)slot->ink);
    number_put(&line, (int)slot->opacity);
    number_put(&line, (int)slot->pixel_perfect);
    (void)mmgr_line_finish(&line);
}

// the word `at` between `least` and `most`, or a refusal
static int word_bounded(const PixelCommandCfg *words, unsigned int at, int least, int most)
{
    const int number = pixel_word_number(words, at, least);
    if ((number < least) || (number > most))
    {
        (void)studio_refused(words->studio, STUDIO_SAY_NUMBER, words->words[at]);
        return least;
    }
    return number;
}

static int slot_worded(const PixelCommandCfg *words, StudioBrush *slot)
{
    // each bound is 0 or more but the one of the angle, and thus each other number is a count
    *slot = (StudioBrush){.brush = {.type = (unsigned int)word_bounded(words, 0u, 0, (int)PIXEL_BRUSH_IMAGE),
                                    .size = (unsigned int)word_bounded(words, 1u, 1, (int)PIXEL_BRUSH_MOST),
                                    .angle = word_bounded(words, 2u, -ANGLE_MOST, ANGLE_MOST),
                                    .pattern = (unsigned int)word_bounded(words, 3u, 0, 1)},
                          .fore = pixel_word_color_read(words, 4u, 0u),
                          .back = pixel_word_color_read(words, 5u, 0u),
                          .ink = (unsigned int)word_bounded(words, 6u, 0, (int)PIXEL_INK_GRADIENT),
                          .opacity = (unsigned int)word_bounded(words, 7u, 0, OPACITY_MOST),
                          .pixel_perfect = (unsigned int)word_bounded(words, 8u, 0, 1),
                          .used = 1u};
    return pixel_words_good(words);
}

// The slot from the folder of the program into the session. A slot that has no setting stays empty, which is no
// refusal. The answer is 0 after a refusal
static int slot_loaded(Studio *studio, unsigned int slot)
{
    char key[NAME_MAX_LEN];
    char text[BRUSH_TEXT];
    char bytes[BRUSH_TEXT];
    const char *words[REDDO2D_WORDS];
    unsigned int count = 0u;
    if ((studio->slot[slot].used != 0u) || !slot_key(key, slot) || !pixel_setting_read(key, text, EMBED_SIZEOF(text)))
    {
        return 1;
    }
    VerbaLinea put = mmgr_line_over(bytes, EMBED_SIZEOF(bytes));
    // the text is shorter than BRUSH_TEXT
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = EMBED_SIZEOF(text));
    if (!pixel_words_cut(studio, statement_line(text, length, 0u), &put, words, &count))
    {
        return 0;
    }
    if (count != BRUSH_WORDS)
    {
        return studio_refused(studio, STUDIO_SAY_WORDS, key);
    }
    StudioBrush read;
    if (!slot_worded(&(PixelCommandCfg){.studio = studio, .words = words, .count = count}, &read) ||
        ((read.brush.type == PIXEL_BRUSH_IMAGE) && !picture_read(studio, &read.brush, slot)))
    {
        return 0;
    }
    studio->slot[slot] = read;
    return 1;
}

// ---- the commands ----

// the brush, the colors and the ink of the active tool into the slot, in the session and in the folder of the program
static int slot_saved(Studio *studio, unsigned int slot)
{
    const StudioOptions *const option = &studio->option[studio->tool];
    StudioBrush kept = {.brush = option->brush,
                        .fore = studio->fore,
                        .back = studio->back,
                        .ink = option->ink,
                        .opacity = option->opacity,
                        .pixel_perfect = option->pixel_perfect,
                        .used = 1u};
    char key[NAME_MAX_LEN];
    char text[BRUSH_TEXT];
    // the pixels go first, as a setting with no pixels behind it does not read
    if (!slot_key(key, slot) || ((kept.brush.type == PIXEL_BRUSH_IMAGE) && !picture_written(studio, &kept.brush, slot)))
    {
        return 0;
    }
    slot_texted(&kept, text);
    EMBED_CALL(saved_setting.save, SavedSettingCfg, .key = key, .value = text);
    kept.brush.image = pixel_image_held(option->brush.image);
    kept.brush.colors = pixel_image_held(option->brush.colors);
    pixel_brush_free(&studio->slot[slot].brush);
    studio->slot[slot] = kept;
    slot_said(studio, STUDIO_SAY_BRUSH_SAVED, slot);
    return 1;
}

// the brush of the slot `what` for the active tool, or for the pencil where that tool has no brush
static int brush_taken(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    if (!slot_loaded(studio, args->what))
    {
        return 0;
    }
    const StudioBrush *const slot = &studio->slot[args->what];
    if (slot->used == 0u)
    {
        return slot_saved(studio, args->what);
    }
    studio->tool = ((PIXEL_TOOLS_BRUSH & PIXEL_TOOL_BIT(studio->tool)) != 0u) ? studio->tool : STUDIO_PENCIL;
    StudioOptions *const option = &studio->option[studio->tool];
    pixel_brush_free(&option->brush);
    option->brush = slot->brush;
    option->brush.image = pixel_image_held(slot->brush.image);
    option->brush.colors = pixel_image_held(slot->brush.colors);
    option->ink = slot->ink;
    option->opacity = slot->opacity;
    option->pixel_perfect = slot->pixel_perfect;
    studio->fore = slot->fore;
    studio->back = slot->back;
    return 1;
}

static int brush_saved(const PixelCommandCfg *args)
{
    const unsigned int slot = slot_read(args);
    return (slot < STUDIO_BRUSHES) && slot_saved(args->studio, slot);
}

static int brush_deleted(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const unsigned int slot = slot_read(args);
    char key[NAME_MAX_LEN];
    char path[PATH_MAX_LEN];
    char text[BRUSH_TEXT];
    if ((slot >= STUDIO_BRUSHES) || !slot_key(key, slot))
    {
        return 0;
    }
    // a slot whose files do not read goes away too, and thus the setting alone tells that there is one
    if ((studio->slot[slot].used == 0u) && !pixel_setting_read(key, text, EMBED_SIZEOF(text)))
    {
        return studio_refused(studio, STUDIO_SAY_BRUSH_EMPTY, args->words[0]);
    }
    EMBED_CALL(saved_setting.save, SavedSettingCfg, .key = key, .value = EMBED_NULL);
    if (slot_path(path, slot))
    {
        // a brush with no pixels of its own has no file, and then nothing goes away here
        (void)platform_file_removed(path);
    }
    pixel_brush_free(&studio->slot[slot].brush);
    studio->slot[slot] = (StudioBrush){0};
    return 1;
}

#define FREE (PIXEL_COMMAND_FREE | PIXEL_COMMAND_KEEPS)

static const PixelCommand s_commands[] = {
    {"custom-brush-1", 0u, FREE, brush_taken, 0u}, {"custom-brush-2", 0u, FREE, brush_taken, 1u},
    {"custom-brush-3", 0u, FREE, brush_taken, 2u}, {"custom-brush-4", 0u, FREE, brush_taken, 3u},
    {"custom-brush-5", 0u, FREE, brush_taken, 4u}, {"custom-brush-6", 0u, FREE, brush_taken, 5u},
    {"custom-brush-7", 0u, FREE, brush_taken, 6u}, {"custom-brush-8", 0u, FREE, brush_taken, 7u},
    {"custom-brush-9", 0u, FREE, brush_taken, 8u}, {"custom-brush-10", 0u, FREE, brush_taken, 9u},
    {"save-brush", 1u, FREE, brush_saved, 0u},     {"delete-brush", 1u, FREE, brush_deleted, 0u},
};
const PixelCommandTable g_pixel_brush_commands = PIXEL_COMMANDS(s_commands);
