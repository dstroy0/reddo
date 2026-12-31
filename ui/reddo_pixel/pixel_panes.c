// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_panes.c: the parts round the canvas. The names of the open sprites stand over it, the palette at its left and
// the timeline under it. The preview floats in its corner, and the prompt stands over all of them. Each press runs a
// command of the catalog with its words, and thus a macro and the door do the same
#include "pixel_macro.h"
#include "pixel_window.h"

#include "base/arith/arith.h"
#include "program/command_line/commands.h"
#include "text/messages/messages.h"
#include "window/faces.h"
#include "window/glyphs.h"
#include "window/icons.h"
#include "window/panel.h"

// the sizes in the pixels of the page
#define TEXT_SIZE 12
#define PAD 8
#define DOCS_HIGH 28
#define COLORS_WIDE 184
#define COLOR_SIDE 18
#define SPECTRUM_HIGH 110
#define SWATCH_HIGH 30
#define CHANNEL_HIGH 18
#define CHANNEL_NAME 14
#define CHANNEL_NUMBER 26
// the steps of the colors in the track of a part
#define CHANNEL_STEPS 24
#define TIMELINE_HIGH 190
#define ROW_HIGH 22
#define NAMES_WIDE 220
#define CEL_WIDE 22
#define BORDER_WIDE 5
#define PREVIEW_SIDE 180
#define PROMPT_WIDE 560
#define PROMPT_HIGH 104
// the steps of the spectrum across and down
#define SPECTRUM_ACROSS 36
#define SPECTRUM_DOWN 20
#define NUMBER_ROOM 16u
#define TUTORIAL_WIDE 300
#define TUTORIAL_BUTTON 110

// ---- the draws ----

void pixel_box_filled(PixelWindow *window, Rect rect, Rect clip, Color color)
{
    const Rect met = pixel_rect_met(rect, clip);
    if ((met.width > 0) && (met.height > 0))
    {
        EMBED_CALL(raster_rect_color.fill, RasterRectColorCfg, .raster = window->raster, .rect = met, .color = color);
    }
}

int pixel_text_wide(const PixelWindow *window, const char *text)
{
    // a text of the window is far below the range of an int
    return (int)EMBED_CALL(glyphs_face_size.text_width, GlyphsFaceSizeCfg, .face = FACE_HEAD,
                           .size = (unsigned int)pixel_paged(window, TEXT_SIZE), .text = text,
                           .length = pixel_length(text)) +
           1;
}

void pixel_text_drawn(PixelWindow *window, Rect line, const char *text, Color color, Rect clip)
{
    const unsigned int size = (unsigned int)pixel_paged(window, TEXT_SIZE);
    const Rect met = pixel_rect_met(line, clip);
    if ((met.width <= 0) || (met.height <= 0))
    {
        return;
    }
    (void)EMBED_CALL(glyphs_face_size.text_draw, GlyphsFaceSizeCfg, .raster = window->raster, .face = FACE_HEAD,
                     .size = size, .x_f32 = (float)line.x,
                     .y = EMBED_CALL(glyphs_face.baseline, GlyphsFaceCfg, .face = FACE_HEAD, .size = size,
                                     .top = line.y, .pixel_height = line.height),
                     .text = text, .length = pixel_length(text), .color = color, .clip = met);
}

void pixel_icon_drawn(PixelWindow *window, Rect rect, const char *icon, Color color, Rect clip)
{
    const unsigned int side = (unsigned int)pixel_paged(window, 14);
    const RasterMask *const mask = EMBED_CALL(window_icons.icon, IconsCfg, .name = icon, .size = side,
                                              .stroke = ICON_STROKE * (float)side / ICON_UNITS);
    if (mask != EMBED_NULL)
    {
        // the side of an icon is far inside an int
        EMBED_CALL(raster_xy_color.mask_bits, RasterXYColorCfg, .raster = window->raster, .mask_bits = mask,
                   .x = rect.x + ((rect.width - (int)side) / 2), .y = rect.y + ((rect.height - (int)side) / 2),
                   .color = color, .clip = clip);
    }
}

// ---- the words of a press ----

// the command run with a whole number as its word
static void number_commanded(const char *command, int number)
{
    char text[NUMBER_ROOM];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    if (number < 0)
    {
        mmgr_line_ch(&line, '-');
    }
    mmgr_line_decimal(&line, (unsigned int)((number < 0) ? -number : number), 1u);
    (void)mmgr_line_finish(&line);
    const char *const words[1u] = {text};
    (void)pixel_window_command(command, words, 1u, 1);
}

// the command with one number or more
static void numbers_commanded(const char *command, const unsigned int *numbers, unsigned int count)
{
    char text[4u][NUMBER_ROOM];
    const char *words[4u];
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        VerbaLinea line = mmgr_line_over(text[at], NUMBER_ROOM);
        mmgr_line_decimal(&line, numbers[at], 1u);
        (void)mmgr_line_finish(&line);
        words[at] = text[at];
    }
    (void)pixel_window_command(command, words, count, 0);
}

// the color as the words of the commands write it: red, green, blue and alpha
static void color_put(char *text, embed_word room, Color color)
{
    VerbaLinea line = mmgr_line_over(text, room);
    const unsigned long long turned = ((unsigned long long)(color & 0xffffffu) << 8u) | ALPHA_OF(color);
    mmgr_line_hex(&line, turned, 8u);
    (void)mmgr_line_finish(&line);
}

static void color_commanded(const char *command, Color color)
{
    char text[NUMBER_ROOM];
    color_put(text, EMBED_SIZEOF(text), color);
    const char *const words[1u] = {text};
    (void)pixel_window_command(command, words, 1u, 1);
}

// ---- the open sprites ----

static void docs_drawn(PixelWindow *window, Rect row)
{
    const Studio *const studio = window->studio;
    const Palette *const palette = window->palette;
    const int pad = pixel_paged(window, PAD);
    int x = row.x;
    pixel_box_filled(window, row, row, palette->tab_background);
    for (unsigned int at = 0u; at < studio->docs; at += 1u)
    {
        char text[PIXEL_TEXT + 4u];
        VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
        mmgr_line_put(&line, studio->doc[at]->name);
        if (studio_changed(studio->doc[at]))
        {
            mmgr_line_put(&line, " *");
        }
        (void)mmgr_line_finish(&line);
        const int on = at == studio->active;
        const Rect tab = {x, row.y, pixel_text_wide(window, text) + (2 * pad), row.height};
        pixel_box_filled(window, tab, row, on ? palette->surface : palette->tab_inactive);
        pixel_box_filled(window, (Rect){tab.x, tab.y, tab.width, pixel_paged(window, 2)}, row,
                         on ? palette->signal : palette->tab_line);
        pixel_text_drawn(window, (Rect){tab.x + pad, tab.y, tab.width, tab.height}, text,
                         on ? palette->text : palette->text_3, row);
        pixel_spot_put(window, &(PixelSpot){.rect = pixel_rect_met(tab, row), .part = PIXEL_SPOT_DOC, .at = at});
        x += tab.width + 1;
    }
}

// ---- the palette ----

static int colors_across(const PixelWindow *window, Rect rect)
{
    const int across = rect.width / pixel_paged(window, COLOR_SIDE);
    return (across > 0) ? across : 1;
}

static Color spectrum_color(int across, int down)
{
    const PixelHsv hsl = {((float)across * 360.0f) / (float)SPECTRUM_ACROSS, 1.0f,
                          1.0f - (((float)down + 0.5f) / (float)SPECTRUM_DOWN)};
    // the last column has the grays
    const PixelHsv gray = {0.0f, 0.0f, 1.0f - ((float)down / (float)(SPECTRUM_DOWN - 1))};
    return pixel_hsl_color((across == (SPECTRUM_ACROSS - 1)) ? gray : hsl, 255u);
}

static void spectrum_drawn(PixelWindow *window, Rect rect)
{
    for (int down = 0; down < SPECTRUM_DOWN; down += 1)
    {
        const int y = rect.y + ((down * rect.height) / SPECTRUM_DOWN);
        const int next_y = rect.y + (((down + 1) * rect.height) / SPECTRUM_DOWN);
        for (int across = 0; across < SPECTRUM_ACROSS; across += 1)
        {
            const int x = rect.x + ((across * rect.width) / SPECTRUM_ACROSS);
            const int next_x = rect.x + (((across + 1) * rect.width) / SPECTRUM_ACROSS);
            pixel_box_filled(window, (Rect){x, y, next_x - x, next_y - y}, rect, spectrum_color(across, down));
        }
    }
    pixel_spot_put(window, &(PixelSpot){.rect = rect, .part = PIXEL_SPOT_SPECTRUM});
}

// the part of a color that each track of the palette editor sets, with the command and the message of its name
typedef struct
{
    const char *command;
    const char *name;
} ChannelRow;
static const ChannelRow s_channels[PIXEL_TONES] = {
    {"palette-red", "studio.channel.red"},
    {"palette-green", "studio.channel.green"},
    {"palette-blue", "studio.channel.blue"},
    {"palette-hue", "studio.channel.hue"},
    {"palette-saturation", "studio.channel.saturation"},
    {"palette-value", "studio.channel.value"},
    {"palette-alpha", "studio.channel.alpha"},
};

// the parts of the first selected color, each as a track of the colors that it gives
static void channels_drawn(PixelWindow *window, Rect rect)
{
    const Palette *const palette = window->palette;
    const PixelSprite *const sprite = studio_sprite(window->studio);
    const int high = pixel_paged(window, CHANNEL_HIGH);
    const int name = pixel_paged(window, CHANNEL_NAME);
    const int number = pixel_paged(window, CHANNEL_NUMBER);
    unsigned int from = 0u;
    unsigned int to = 0u;
    if (!studio_colors_ranged(window->studio, &from, &to))
    {
        pixel_text_drawn(window, (Rect){rect.x, rect.y, rect.width, high}, command_line_message("studio.palette.none"),
                         palette->text_3, rect);
        return;
    }
    Color color = sprite->palette[from];
    if (window->held == PIXEL_HELD_CHANNEL)
    {
        color = pixel_tone_put(color, window->color.channel, window->color.value);
    }
    for (unsigned int at = 0u; at < PIXEL_TONES; at += 1u)
    {
        // the rows are few
        const Rect row = {rect.x, rect.y + ((int)at * high), rect.width, high};
        const Rect track = {row.x + name, row.y + 2, row.width - name - number, high - 4};
        const int most = (int)pixel_tone_most(at);
        // the part under the pointer has its own number, as a gray has no hue of its own
        const int held = (window->held == PIXEL_HELD_CHANNEL) && (window->color.channel == at);
        const int value = held ? (int)window->color.value : (int)pixel_tone(color, at);
        if (track.width <= 2)
        {
            return;
        }
        for (int step = 0; step < CHANNEL_STEPS; step += 1)
        {
            const int x = track.x + ((step * track.width) / CHANNEL_STEPS);
            const int next_x = track.x + (((step + 1) * track.width) / CHANNEL_STEPS);
            const unsigned int part = (unsigned int)((step * most) / (CHANNEL_STEPS - 1));
            const Color shown = pixel_tone_put(color, at, part);
            // the pane shows no color through, and thus the alpha is a gray
            pixel_box_filled(window, (Rect){x, track.y, next_x - x, track.height}, rect,
                             (at == PIXEL_TONE_ALPHA) ? (0xff000000u | (part * 0x010101u)) : (shown | 0xff000000u));
        }
        const int mark = track.x + ((value * (track.width - 1)) / most);
        pixel_box_filled(window, (Rect){mark - 2, row.y, 5, row.height}, rect, palette->surface);
        pixel_box_filled(window, (Rect){mark - 1, row.y, 3, row.height}, rect, palette->signal);
        char text[NUMBER_ROOM];
        VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
        mmgr_line_decimal(&line, (unsigned int)value, 1u);
        (void)mmgr_line_finish(&line);
        pixel_text_drawn(window, (Rect){row.x, row.y, name, high}, command_line_message(s_channels[at].name),
                         palette->text_3, rect);
        pixel_text_drawn(window, (Rect){track.x + track.width + 4, row.y, number, high}, text, palette->text, rect);
        pixel_spot_put(window, &(PixelSpot){.rect = track,
                                            .part = PIXEL_SPOT_CHANNEL,
                                            .at = at,
                                            .command = s_channels[at].command,
                                            .number = 1,
                                            .value = value});
    }
}

static void channel_moved(PixelWindow *window, const Input *input)
{
    PixelColorHold *const hold = &window->color;
    const int most = (int)pixel_tone_most(hold->channel);
    const int wide = hold->track.width - 1;
    const int across = input->x - hold->track.x;
    const int inside = (across < 0) ? 0 : ((across > wide) ? wide : across);
    // the sides of a track are above 2, and the value goes from 0 to `most`
    hold->value = (unsigned int)(((inside * most) + (wide / 2)) / wide);
    window->owed = 1;
}

static void channel_released(PixelWindow *window)
{
    window->held = PIXEL_HELD_NONE;
    number_commanded(s_channels[window->color.channel].command, (int)window->color.value);
}

static void swatch_drawn(PixelWindow *window, Rect rect, Color color, const char *command)
{
    pixel_box_filled(window, rect, rect, window->palette->line);
    pixel_box_filled(window, (Rect){rect.x + 1, rect.y + 1, rect.width - 2, rect.height - 2}, rect,
                     color | 0xff000000u);
    pixel_spot_put(window, &(PixelSpot){.rect = rect, .part = PIXEL_SPOT_COMMAND, .command = command});
}

static void colors_drawn(PixelWindow *window, Rect pane)
{
    const Studio *const studio = window->studio;
    const PixelSprite *const sprite = studio_sprite(studio);
    const Palette *const palette = window->palette;
    const int pad = pixel_paged(window, PAD);
    const int side = pixel_paged(window, COLOR_SIDE);
    const int swatch = pixel_paged(window, SWATCH_HIGH);
    const int edits = (studio->show & STUDIO_SHOW_PALETTE) != 0u;
    const int spectrum =
        edits ? ((int)PIXEL_TONES * pixel_paged(window, CHANNEL_HIGH)) : pixel_paged(window, SPECTRUM_HIGH);
    pixel_box_filled(window, pane, pane, palette->surface);
    pixel_spot_put(window, &(PixelSpot){.rect = pane, .part = PIXEL_SPOT_PANE});
    const int wide = pane.width - (2 * pad);
    const int foot = pane.y + pane.height - pad;
    swatch_drawn(window, (Rect){pane.x + pad, foot - swatch, (wide - pad) / 2, swatch}, studio->fore,
                 "foreground-color");
    swatch_drawn(window, (Rect){pane.x + pad + ((wide + pad) / 2), foot - swatch, (wide - pad) / 2, swatch},
                 studio->back, "background-color");
    const int spectrum_y = foot - swatch - pad - spectrum;
    const Rect under = {pane.x + pad, spectrum_y, wide, spectrum};
    if (edits)
    {
        channels_drawn(window, under);
    }
    else
    {
        spectrum_drawn(window, under);
    }
    const Rect grid = {pane.x + pad, pane.y + pad, wide, spectrum_y - pane.y - (2 * pad)};
    if ((sprite == EMBED_NULL) || (grid.height <= 0))
    {
        return;
    }
    unsigned int from = PIXEL_NONE;
    unsigned int to = 0u;
    (void)studio_colors_ranged(studio, &from, &to);
    const int across = colors_across(window, grid);
    for (unsigned int at = 0u; at < sprite->colors; at += 1u)
    {
        // the colors are at most a few hundred
        const Rect cell = {grid.x + (((int)at % across) * side), grid.y + (((int)at / across) * side), side, side};
        const int ranged = (at >= from) && (at <= to);
        // the colors that the pointer changes show at once, and the sprite takes them at the release
        const Color color = (ranged && (window->held == PIXEL_HELD_CHANNEL))
                                ? pixel_tone_put(sprite->palette[at], window->color.channel, window->color.value)
                                : sprite->palette[at];
        const int fore = (color & 0xffffffu) == (studio->fore & 0xffffffu);
        const int back = (color & 0xffffffu) == (studio->back & 0xffffffu);
        if (cell.y >= (grid.y + grid.height))
        {
            break;
        }
        const Color frame = ranged ? palette->text : (back ? palette->text_3 : palette->line);
        pixel_box_filled(window, cell, grid, fore ? palette->signal : frame);
        const int edge = (fore || back || ranged) ? 2 : 1;
        pixel_box_filled(window,
                         (Rect){cell.x + edge, cell.y + edge, cell.width - (2 * edge), cell.height - (2 * edge)}, grid,
                         color | 0xff000000u);
    }
    pixel_spot_put(window, &(PixelSpot){.rect = grid, .part = PIXEL_SPOT_COLORS});
}

int pixel_color_point(const PixelWindow *window, unsigned int at, int *x, int *y)
{
    const PixelSprite *const sprite = studio_sprite(window->studio);
    const int side = pixel_paged(window, COLOR_SIDE);
    for (unsigned int spot = 0u; (sprite != EMBED_NULL) && (at < sprite->colors) && (spot < window->spots); spot += 1u)
    {
        const Rect grid = window->spot[spot].rect;
        const int across = colors_across(window, grid);
        *x = grid.x + (((int)at % across) * side) + (side / 2);
        *y = grid.y + (((int)at / across) * side) + (side / 2);
        if (window->spot[spot].part == PIXEL_SPOT_COLORS)
        {
            return *y < (grid.y + grid.height);
        }
    }
    return 0;
}

// The colors from the press to the place `at`, selected where they are not yet. A press outside the editor with no
// Shift selects none
static void colors_ranged(PixelWindow *window, unsigned int at, int pressed, unsigned int mods)
{
    const Studio *const studio = window->studio;
    unsigned int from = 0u;
    unsigned int to = 0u;
    const int ranged = studio_colors_ranged(studio, &from, &to);
    const int longer = (mods & MOD_SHIFT) != 0u;
    if (pressed)
    {
        window->color.from = (longer && ranged) ? from : at;
    }
    if (((studio->show & STUDIO_SHOW_PALETTE) == 0u) && !longer)
    {
        if (ranged && pressed)
        {
            (void)pixel_window_command("select-colors", EMBED_NULL, 0u, 0);
        }
        return;
    }
    const unsigned int first = (at < window->color.from) ? at : window->color.from;
    const unsigned int last = (at < window->color.from) ? window->color.from : at;
    if (ranged && (from == first) && (to == last))
    {
        return;
    }
    numbers_commanded("select-colors", (const unsigned int[]){first, last}, 2u);
}

static void color_pressed(PixelWindow *window, const PixelSpot *spot, const Input *input)
{
    const int pressed = window->held != PIXEL_HELD_COLOR;
    const PixelSprite *const sprite = studio_sprite(window->studio);
    const char *const command = (window->button == BUTTON_RIGHT) ? "background-color" : "foreground-color";
    const int across = input->x - spot->rect.x;
    const int down = input->y - spot->rect.y;
    window->held = PIXEL_HELD_COLOR;
    if (spot->part == PIXEL_SPOT_SPECTRUM)
    {
        color_commanded(command, spectrum_color((across * SPECTRUM_ACROSS) / spot->rect.width,
                                                (down * SPECTRUM_DOWN) / spot->rect.height));
        return;
    }
    const int side = pixel_paged(window, COLOR_SIDE);
    const int columns = colors_across(window, spot->rect);
    const int column = across / side;
    const unsigned int at = (unsigned int)(((down / side) * columns) + column);
    if ((sprite == EMBED_NULL) || (column >= columns) || (at >= sprite->colors))
    {
        return;
    }
    if (window->button == BUTTON_MIDDLE)
    {
        if (pressed)
        {
            number_commanded("transparent-color", (int)at);
        }
        return;
    }
    if (window->clicks > 1u)
    {
        number_commanded("palette-color", (int)at);
        return;
    }
    colors_ranged(window, at, pressed, input->mods);
    // a drag over colors selects them, and the color of the press stays the one to draw with
    if (pressed || (((window->studio->show & STUDIO_SHOW_PALETTE) == 0u) && ((input->mods & MOD_SHIFT) == 0u)))
    {
        color_commanded(command, sprite->palette[at]);
    }
}

// ---- the timeline ----

// the number from `least` to `most` that is next to `value`
static unsigned int kept_between(int value, unsigned int least, unsigned int most)
{
    return (value < (int)least) ? least : (((unsigned int)value > most) ? most : (unsigned int)value);
}

static unsigned int part_kind(unsigned int part)
{
    return (part == PIXEL_SPOT_FRAMES) ? STUDIO_RANGE_FRAMES
                                       : ((part == PIXEL_SPOT_LAYERS) ? STUDIO_RANGE_LAYERS : STUDIO_RANGE_CELS);
}

// the selection of the kind that the part `part` has. With no selection it is the active frame, layer or cel alone
static StudioRange part_range(const PixelWindow *window, unsigned int part)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    return (doc->range.kind == STUDIO_RANGE_NONE)
               ? (StudioRange){part_kind(part), doc->layer, doc->layer, doc->frame, doc->frame}
               : doc->range;
}

// The selection as the drag of the pointer shows it: the cels from the press to the pointer, or the selection moved
// with the pointer. Without a drag it is the selection of the sprite
static StudioRange timeline_range(const PixelWindow *window)
{
    const PixelTimelineHold *const hold = &window->timeline;
    const PixelSprite *const sprite = studio_sprite(window->studio);
    StudioRange range = studio_doc(window->studio)->range;
    const int frames = (int)hold->to_frame - (int)hold->frame;
    const int layers = (int)hold->to_layer - (int)hold->layer;
    const unsigned int last = sprite->frames - 1u;
    if ((window->held != PIXEL_HELD_TIMELINE) || ((frames == 0) && (layers == 0)))
    {
        return range;
    }
    if (hold->carries)
    {
        range = part_range(window, hold->part);
        // the frames can go past the end, and the layers cannot
        const unsigned int wide = range.frame_to - range.frame_from;
        const unsigned int high = range.layer_to - range.layer_from;
        const unsigned int end = (range.kind == STUDIO_RANGE_CELS) ? hold->to_frame + wide : last - wide;
        range.frame_from = kept_between((int)range.frame_from + frames, 0u, end);
        range.layer_from = kept_between((int)range.layer_from + layers, 0u, sprite->layers - 1u - high);
        range.frame_to = range.frame_from + wide;
        range.layer_to = range.layer_from + high;
        return range;
    }
    range.kind = part_kind(hold->part);
    const unsigned int frame = (hold->to_frame < last) ? hold->to_frame : last;
    range.frame_from = (frame < hold->frame) ? frame : hold->frame;
    range.frame_to = (frame < hold->frame) ? hold->frame : frame;
    range.layer_from = (layers < 0) ? hold->to_layer : hold->layer;
    range.layer_to = (layers < 0) ? hold->layer : hold->to_layer;
    return range;
}

static void frames_drawn(PixelWindow *window, const PixelSprite *sprite, Rect row)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    const Palette *const palette = window->palette;
    const int wide = pixel_paged(window, CEL_WIDE);
    const StudioRange range = timeline_range(window);
    for (unsigned int frame = window->frames_scroll; frame < sprite->frames; frame += 1u)
    {
        const Rect cell = {row.x + ((int)(frame - window->frames_scroll) * wide), row.y, wide, row.height};
        if (cell.x >= (row.x + row.width))
        {
            break;
        }
        char text[NUMBER_ROOM];
        VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
        mmgr_line_decimal(&line, frame + 1u, 1u);
        (void)mmgr_line_finish(&line);
        const int on = frame == doc->frame;
        const int ranged =
            (range.kind == STUDIO_RANGE_FRAMES) && (frame >= range.frame_from) && (frame <= range.frame_to);
        pixel_box_filled(window, cell, row, on ? palette->signal : (ranged ? palette->selection : palette->surface));
        const int room = wide - pixel_text_wide(window, text);
        pixel_text_drawn(window, (Rect){cell.x + (room / 2), cell.y, wide, cell.height}, text,
                         on ? palette->well : palette->text_3, row);
        pixel_box_filled(window, (Rect){cell.x + wide - 1, cell.y, 1, cell.height}, row, palette->line);
    }
    for (unsigned int at = 0u; at < sprite->tags; at += 1u)
    {
        const PixelTag tag = pixel_tag(sprite, at);
        const int from = row.x + (((int)tag.from - (int)window->frames_scroll) * wide);
        const int to = row.x + (((int)tag.to + 1 - (int)window->frames_scroll) * wide);
        const Color color = ((tag.note.color & 0xffffffu) != 0u) ? (tag.note.color | 0xff000000u) : palette->link;
        pixel_box_filled(window, (Rect){from, row.y, to - from - 1, pixel_paged(window, 3)}, row, color);
    }
    pixel_spot_put(window, &(PixelSpot){.rect = row, .part = PIXEL_SPOT_FRAMES});
}

// the layer of the row `row` of the timeline, the highest first
static unsigned int row_layer(const PixelWindow *window, const PixelSprite *sprite, int row)
{
    const unsigned int down = window->layers_scroll + (unsigned int)row;
    return ((row >= 0) && (down < sprite->layers)) ? (sprite->layers - 1u - down) : PIXEL_NONE;
}

static void layer_drawn(PixelWindow *window, const PixelSprite *sprite, unsigned int layer, Rect line)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    const StudioRange range = timeline_range(window);
    const Palette *const palette = window->palette;
    const PixelLayer read = pixel_layer(sprite, layer);
    const int names = pixel_paged(window, NAMES_WIDE);
    const int icon = line.height;
    const int wide = pixel_paged(window, CEL_WIDE);
    const int on = layer == doc->layer;
    const int inside = (layer >= range.layer_from) && (layer <= range.layer_to) && (range.kind != STUDIO_RANGE_NONE) &&
                       (range.kind != STUDIO_RANGE_FRAMES);
    const Rect head = {line.x, line.y, names, line.height};
    pixel_box_filled(window, line, line, on ? palette->selection : (inside ? palette->hover : palette->surface));
    pixel_icon_drawn(window, (Rect){line.x, line.y, icon, icon},
                     ((read.flags & PIXEL_VISIBLE) != 0u) ? "eye" : "view_off", palette->text, head);
    pixel_icon_drawn(window, (Rect){line.x + icon, line.y, icon, icon},
                     ((read.flags & PIXEL_EDITABLE) != 0u) ? "unlock" : "lock", palette->text_3, head);
    const int step = (int)read.level * pixel_paged(window, 12);
    const int text_x = line.x + (2 * icon) + pixel_paged(window, 4) + step;
    if (read.type == PIXEL_LAYER_GROUP)
    {
        pixel_icon_drawn(window, (Rect){text_x, line.y, icon, icon}, "folder", palette->text, head);
    }
    pixel_text_drawn(window, (Rect){text_x + ((read.type == PIXEL_LAYER_GROUP) ? icon : 0), line.y, names, line.height},
                     read.name, palette->text, head);
    const Rect cels = {line.x + names, line.y, line.width - names, line.height};
    for (unsigned int frame = window->frames_scroll; frame < sprite->frames; frame += 1u)
    {
        const Rect cell = {cels.x + ((int)(frame - window->frames_scroll) * wide), cels.y, wide, cels.height};
        if (cell.x >= (cels.x + cels.width))
        {
            break;
        }
        const PixelCel cel = pixel_cel(sprite, layer, frame);
        const int active = on && (frame == doc->frame);
        const int ranged =
            (frame >= range.frame_from) && (frame <= range.frame_to) && (range.kind == STUDIO_RANGE_CELS) && inside;
        if (active || ranged || (frame == doc->frame))
        {
            pixel_box_filled(window, cell, cels, (active || ranged) ? palette->signal : palette->hover);
        }
        if (cel.image != EMBED_NULL)
        {
            const int side = pixel_paged(window, 8);
            const Rect dot = {cell.x + ((wide - side) / 2), cell.y + ((cell.height - side) / 2), side, side};
            pixel_box_filled(window, dot, cels, active ? palette->well : palette->text);
            // a line to the frame before joins the cels of one link
            const int linked =
                (cel.link != 0u) && (frame > 0u) && (pixel_cel(sprite, layer, frame - 1u).link == cel.link);
            if (linked)
            {
                pixel_box_filled(window, (Rect){dot.x - (wide - side), dot.y + (side / 2), wide - side, 1}, cels,
                                 palette->text);
            }
        }
        pixel_box_filled(window, (Rect){cell.x + wide - 1, cell.y, 1, cell.height}, cels, palette->line);
    }
    pixel_box_filled(window, (Rect){line.x, line.y + line.height - 1, line.width, 1}, line, palette->line);
}

// the buttons over the names of the layers: the play of the frames, and the new and the deleted layer
static void timeline_buttons_drawn(PixelWindow *window, Rect head)
{
    static const struct
    {
        const char *command;
        const char *icon;
    } s_buttons[] = {{"first-frame", "first"}, {"previous-frame", "previous"}, {"play", "play"},
                     {"next-frame", "next"},   {"last-frame", "last"},         {"new-layer", "plus"},
                     {"new-frame", "copy"},    {"delete-layer", "trash"}};
    const int side = head.height;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_buttons) / EMBED_SIZEOF(s_buttons[0])); at += 1u)
    {
        const Rect box = {head.x + ((int)at * (side + pixel_paged(window, 4))), head.y, side, side};
        const int plays = pixel_name_is(s_buttons[at].command, "play") && window->play.on;
        pixel_icon_drawn(window, box, plays ? "pause" : s_buttons[at].icon,
                         plays ? window->palette->signal : window->palette->text, head);
        pixel_spot_put(window, &(PixelSpot){.rect = box, .part = PIXEL_SPOT_COMMAND, .command = s_buttons[at].command});
    }
}

static void timeline_drawn(PixelWindow *window, Rect pane)
{
    const PixelSprite *const sprite = studio_sprite(window->studio);
    const Palette *const palette = window->palette;
    const int high = pixel_paged(window, ROW_HIGH);
    const int names = pixel_paged(window, NAMES_WIDE);
    pixel_box_filled(window, pane, pane, palette->surface);
    pixel_spot_put(window, &(PixelSpot){.rect = pane, .part = PIXEL_SPOT_PANE});
    pixel_box_filled(window, (Rect){pane.x, pane.y, pane.width, 1}, pane, palette->line);
    if (sprite == EMBED_NULL)
    {
        return;
    }
    const Rect rows = {pane.x, pane.y + high + 1, pane.width, pane.height - high - 1};
    window->layers_scroll = (window->layers_scroll < sprite->layers) ? window->layers_scroll : 0u;
    window->frames_scroll = (window->frames_scroll < sprite->frames) ? window->frames_scroll : 0u;
    frames_drawn(window, sprite, (Rect){pane.x + names, pane.y + 1, pane.width - names, high});
    for (int row = 0; (row * high) < rows.height; row += 1)
    {
        const unsigned int layer = row_layer(window, sprite, row);
        if ((layer == PIXEL_NONE) || (((row + 1) * high) > rows.height))
        {
            break;
        }
        layer_drawn(window, sprite, layer, (Rect){rows.x, rows.y + (row * high), rows.width, high});
    }
    pixel_spot_put(window, &(PixelSpot){.rect = {rows.x, rows.y, names, rows.height}, .part = PIXEL_SPOT_LAYERS});
    pixel_spot_put(window, &(PixelSpot){.rect = {rows.x + names, rows.y, rows.width - names, rows.height},
                                        .part = PIXEL_SPOT_CELS});
    timeline_buttons_drawn(window, (Rect){pane.x, pane.y + 1, names, high});
}

int pixel_cel_point(const PixelWindow *window, unsigned int frame, unsigned int layer, int border, int *x, int *y)
{
    const PixelSprite *const sprite = studio_sprite(window->studio);
    const int wide = pixel_paged(window, CEL_WIDE);
    const int high = pixel_paged(window, ROW_HIGH);
    for (unsigned int spot = 0u; (layer < sprite->layers) && (spot < window->spots); spot += 1u)
    {
        const Rect rect = window->spot[spot].rect;
        const int row = (int)(sprite->layers - 1u - layer) - (int)window->layers_scroll;
        *x = rect.x + (((int)frame - (int)window->frames_scroll) * wide) +
             (border ? (pixel_paged(window, BORDER_WIDE) / 2) : (wide / 2));
        *y = rect.y + (row * high) + (high / 2);
        if (window->spot[spot].part == PIXEL_SPOT_CELS)
        {
            return (*x >= rect.x) && (*x < (rect.x + rect.width)) && (*y >= rect.y) && (*y < (rect.y + rect.height));
        }
    }
    return 0;
}

// the frame and the layer at the pointer. A frame past the end counts on, and a layer stays among those of the sprite
static void timeline_place(const PixelWindow *window, Rect rect, const Input *input, unsigned int *frame,
                           unsigned int *layer)
{
    const PixelSprite *const sprite = studio_sprite(window->studio);
    const int column = (input->x < rect.x) ? 0 : ((input->x - rect.x) / pixel_paged(window, CEL_WIDE));
    const int row = (input->y < rect.y) ? 0 : ((input->y - rect.y) / pixel_paged(window, ROW_HIGH));
    const unsigned int down = window->layers_scroll + (unsigned int)row;
    *frame = window->frames_scroll + (unsigned int)column;
    *layer = (down < sprite->layers) ? (sprite->layers - 1u - down) : 0u;
}

// what a press selects, with no drag after it
static void timeline_selected(PixelWindow *window)
{
    const PixelTimelineHold *const hold = &window->timeline;
    if (hold->part != PIXEL_SPOT_FRAMES)
    {
        number_commanded("select-layer", (int)hold->layer);
    }
    if (hold->part != PIXEL_SPOT_LAYERS)
    {
        // a frame has its count from 1, and a sprite far fewer than an int holds
        number_commanded("go-to-frame", (int)hold->frame + 1);
    }
}

// whether the pointer is at the border of the selection, where a drag moves it. A drag from inside selects
static int on_border(const PixelWindow *window, const PixelSpot *spot, const Input *input)
{
    const PixelSprite *const sprite = studio_sprite(window->studio);
    const StudioRange range = part_range(window, spot->part);
    const int wide = pixel_paged(window, CEL_WIDE);
    const int high = pixel_paged(window, ROW_HIGH);
    const int border = pixel_paged(window, BORDER_WIDE);
    if (range.kind != part_kind(spot->part))
    {
        return 0;
    }
    Rect box = spot->rect;
    if (range.kind != STUDIO_RANGE_LAYERS)
    {
        box.x += ((int)range.frame_from - (int)window->frames_scroll) * wide;
        box.width = (int)(range.frame_to - range.frame_from + 1u) * wide;
    }
    if (range.kind != STUDIO_RANGE_FRAMES)
    {
        box.y += ((int)(sprite->layers - 1u - range.layer_to) - (int)window->layers_scroll) * high;
        box.height = (int)(range.layer_to - range.layer_from + 1u) * high;
    }
    const int left = input->x - box.x;
    const int up = input->y - box.y;
    const int right = box.width - 1 - left;
    const int down = box.height - 1 - up;
    // the names of the layers are far wider than a row, and thus their border is that over and under them
    const int sides = (range.kind != STUDIO_RANGE_LAYERS) && ((left < border) || (right < border));
    const int ends = (range.kind != STUDIO_RANGE_FRAMES) && ((up < border) || (down < border));
    return (left >= 0) && (right >= 0) && (up >= 0) && (down >= 0) && (sides || ends);
}

static void timeline_pressed(PixelWindow *window, const PixelSpot *spot, const Input *input)
{
    PixelTimelineHold *const hold = &window->timeline;
    const PixelSprite *const sprite = studio_sprite(window->studio);
    const int high = pixel_paged(window, ROW_HIGH);
    unsigned int frame = 0u;
    unsigned int layer = 0u;
    timeline_place(window, spot->rect, input, &frame, &layer);
    const int frames = spot->part == PIXEL_SPOT_FRAMES;
    const int layers = spot->part == PIXEL_SPOT_LAYERS;
    if ((!layers && (frame >= sprite->frames)) ||
        (!frames && (row_layer(window, sprite, (input->y - spot->rect.y) / high) == PIXEL_NONE)))
    {
        return;
    }
    if (layers)
    {
        const int icon = (input->x - spot->rect.x) / high;
        if ((icon == 2) && (pixel_layer(sprite, layer).type == PIXEL_LAYER_GROUP) && (window->clicks > 1u))
        {
            number_commanded("toggle-group", (int)layer);
            return;
        }
        if (icon < 2)
        {
            number_commanded((icon == 0) ? "toggle-visibility" : "toggle-lock", (int)layer);
            return;
        }
        if (window->clicks > 1u)
        {
            number_commanded("select-layer", (int)layer);
            pixel_prompt_opened(window, "layer-name");
            return;
        }
        // the names of the layers have no frames
        frame = 0u;
    }
    layer = frames ? 0u : layer;
    const int carries = on_border(window, spot, input);
    *hold = (PixelTimelineHold){spot->part, spot->rect, layer, frame, layer, frame, carries};
    window->held = PIXEL_HELD_TIMELINE;
    if (!carries)
    {
        timeline_selected(window);
    }
}

static void timeline_moved(PixelWindow *window, const Input *input)
{
    PixelTimelineHold *const hold = &window->timeline;
    unsigned int frame = 0u;
    unsigned int layer = 0u;
    timeline_place(window, hold->rect, input, &frame, &layer);
    hold->to_frame = (hold->part == PIXEL_SPOT_LAYERS) ? hold->frame : frame;
    hold->to_layer = (hold->part == PIXEL_SPOT_FRAMES) ? hold->layer : layer;
    window->owed = 1;
}

// The drag as one command: the new selection, or the old one moved. Alt or Control at the release copies in place of
// the move, as in Aseprite
static void timeline_released(PixelWindow *window, const Input *input)
{
    const PixelTimelineHold hold = window->timeline;
    const StudioRange range = timeline_range(window);
    const StudioRange before = part_range(window, hold.part);
    const int copies = (input->mods & (MOD_ALT | MOD_CONTROL)) != 0u;
    window->held = PIXEL_HELD_NONE;
    if ((hold.to_frame == hold.frame) && (hold.to_layer == hold.layer))
    {
        if (hold.carries)
        {
            timeline_selected(window);
        }
        return;
    }
    const unsigned int cels[4u] = {range.frame_from + 1u, range.frame_to + 1u, range.layer_from, range.layer_to};
    if (!hold.carries)
    {
        const int layers = range.kind == STUDIO_RANGE_LAYERS;
        numbers_commanded(layers ? "select-layers"
                                 : ((range.kind == STUDIO_RANGE_FRAMES) ? "select-frames" : "select-cels"),
                          layers ? &cels[2] : cels, (range.kind == STUDIO_RANGE_CELS) ? 4u : 2u);
        return;
    }
    if (range.kind == STUDIO_RANGE_CELS)
    {
        numbers_commanded(copies ? "copy-cels" : "move-cels", (const unsigned int[]){cels[0], cels[2]}, 2u);
        return;
    }
    // Frames and layers go beside the one at the pointer. That is before it on the way to the start, and after it on
    // the way to the end
    const PixelSprite *const sprite = studio_sprite(window->studio);
    if (range.kind == STUDIO_RANGE_FRAMES)
    {
        const unsigned int to = (hold.to_frame < sprite->frames) ? hold.to_frame : (sprite->frames - 1u);
        const unsigned int after = (to > before.frame_to) ? 1u : 0u;
        if ((to < before.frame_from) || (after != 0u))
        {
            numbers_commanded(copies ? "copy-frames" : "move-frame",
                              &(const unsigned int){to + 1u + (copies ? after : 0u)}, 1u);
        }
        return;
    }
    if ((hold.to_layer < before.layer_from) || (hold.to_layer > before.layer_to))
    {
        numbers_commanded(copies ? "copy-layer" : "move-layer",
                          &(const unsigned int){hold.to_layer + ((hold.to_layer > before.layer_to) ? 1u : 0u)}, 1u);
    }
}

void pixel_panes_moved(PixelWindow *window, const Input *input)
{
    if (window->held == PIXEL_HELD_CHANNEL)
    {
        channel_moved(window, input);
        return;
    }
    timeline_moved(window, input);
}

void pixel_panes_released(PixelWindow *window, const Input *input)
{
    if (window->held == PIXEL_HELD_CHANNEL)
    {
        channel_released(window);
        return;
    }
    timeline_released(window, input);
}

// ---- the preview ----

void pixel_preview_drawn(PixelWindow *window, Rect canvas)
{
    const PixelSprite *const sprite = studio_sprite(window->studio);
    const int side = pixel_paged(window, PREVIEW_SIDE);
    const int pad = pixel_paged(window, PAD);
    const Rect box = {canvas.x + canvas.width - side - pad, canvas.y + pad, side, side};
    if ((box.x < canvas.x) || ((box.y + box.height) > (canvas.y + canvas.height)))
    {
        return;
    }
    pixel_box_filled(window, box, canvas, window->palette->line);
    const int room = side - 2;
    const unsigned int most = (sprite->width > sprite->height) ? sprite->width : sprite->height;
    // a sprite smaller than the box shows at whole pixels, and a larger one at the scale that fits it
    const double across = (double)sprite->width * (double)pixel_ratio_wide(sprite);
    const double down = (double)sprite->height * (double)pixel_ratio_high(sprite);
    const double fits = (double)room / ((across > down) ? across : down);
    const double times = (fits >= 1.0) ? arith_floor(fits) : fits;
    const int wide = (int)(across * times);
    const int high = (int)(down * times);
    // the smallest picture that still has a pixel for each one of the box
    unsigned int level = 0u;
    while ((level < PIXEL_BLOCK_SHIFT) && ((most >> (level + 1u)) >= (unsigned int)room))
    {
        level += 1u;
    }
    const ViewPicture *const picture =
        pixel_view_picture(window, (Rect){0, 0, (int)sprite->width, (int)sprite->height}, level);
    if (picture == EMBED_NULL)
    {
        return;
    }
    PixelPlain *const shown = picture->shown;
    const Raster source = {.width = shown->width, .height = shown->height, .pixels = shown->pixels};
    pixel_box_filled(window, (Rect){box.x + 1, box.y + 1, room, room}, canvas, window->palette->deep);
    (void)EMBED_CALL(raster_scale.stretched, RasterStretchedCfg, .target = window->raster, .source = &source,
                     .from_width = (embed_i32)(shown->width << 16u), .from_height = (embed_i32)(shown->height << 16u),
                     .place = {box.x + ((side - wide) / 2), box.y + ((side - high) / 2), wide, high});
    pixel_spot_put(window, &(PixelSpot){.rect = box, .part = PIXEL_SPOT_COMMAND, .command = "play"});
}

// ---- the prompt ----

void pixel_prompt_opened(PixelWindow *window, const char *command)
{
    window->prompt = (PixelPrompt){.open = 1};
    pixel_name_put(window->prompt.command, LABEL_MAX_LEN, command);
    window->owed = 1;
}

void pixel_prompt_drawn(PixelWindow *window, Rect whole)
{
    PixelPrompt *const prompt = &window->prompt;
    const Palette *const palette = window->palette;
    if (!prompt->open)
    {
        return;
    }
    CommandLineItem item;
    const int named = menus_named(&(MenusCfg){.name = prompt->command, .item = &item});
    const int pad = pixel_paged(window, 14);
    const int high = pixel_paged(window, ROW_HIGH);
    const int wide = pixel_paged(window, PROMPT_WIDE);
    const int tall = pixel_paged(window, PROMPT_HIGH);
    const Rect box = {whole.x + ((whole.width - wide) / 2), whole.y + (whole.height / 4), wide, tall};
    EMBED_CALL(raster_rect_color.round, RasterRectColorCfg, .raster = window->raster, .rect = box,
               .radius = (unsigned int)pixel_paged(window, 6), .color = palette->lifted | 0xff000000u, .corners = 0u);
    const Rect line = {box.x + pad, box.y + (pad / 2), wide - (2 * pad), high};
    if (named)
    {
        pixel_text_drawn(window, line, item.label, palette->text, whole);
        pixel_text_drawn(window, (Rect){line.x, line.y + high, line.width, high}, item.args, palette->text_3, whole);
    }
    const Rect field = {line.x, line.y + (2 * high) + (pad / 2), line.width, high + (pad / 2)};
    pixel_box_filled(window, field, whole, palette->well);
    const int inset = pixel_paged(window, 6);
    // a text wider than the field shows its end, where the person types
    const int text = pixel_text_wide(window, prompt->text);
    const int over = text - (field.width - (3 * inset));
    const int x = field.x + inset - ((over > 0) ? over : 0);
    pixel_text_drawn(window, (Rect){x, field.y, text + inset, field.height}, prompt->text, palette->text, field);
    pixel_box_filled(window, (Rect){x + text, field.y + (inset / 2), pixel_paged(window, 1), field.height - inset},
                     field, palette->caret);
    pixel_spot_put(window, &(PixelSpot){.rect = box, .part = PIXEL_SPOT_PROMPT});
}

int pixel_prompt_keyed(PixelWindow *window, const char *name)
{
    PixelPrompt *const prompt = &window->prompt;
    if (!prompt->open)
    {
        return 0;
    }
    if (pixel_name_is(name, "Escape"))
    {
        prompt->open = 0;
    }
    else if (pixel_name_is(name, "Backspace"))
    {
        // a character of UTF-8 goes with each byte of it
        while ((prompt->length > 0u) && (((unsigned char)prompt->text[prompt->length - 1u] & 0xc0u) == 0x80u))
        {
            prompt->length -= 1u;
        }
        prompt->length -= (prompt->length > 0u) ? 1u : 0u;
        prompt->text[prompt->length] = '\0';
    }
    else if (pixel_name_is(name, "Enter"))
    {
        prompt->open = 0;
        pixel_prompt_run(prompt);
    }
    return 1;
}

void pixel_prompt_typed(PixelWindow *window, const char *text, unsigned long long size)
{
    PixelPrompt *const prompt = &window->prompt;
    if (prompt->open)
    {
        VerbaLinea line = mmgr_line_over(prompt->text + prompt->length, STUDIO_VALUE - prompt->length);
        (void)mmgr_line_put_n(&line, text, size);
        const embed_word length = mmgr_line_finish(&line);
        prompt->length += length;
        prompt->text[prompt->length] = '\0';
    }
}

// ---- the parts together ----

static int timeline_high(const PixelWindow *window)
{
    return ((window->studio->show & STUDIO_SHOW_TIMELINE) != 0u) ? pixel_paged(window, TIMELINE_HIGH) : 0;
}

static int tutorial_wide(const PixelWindow *window)
{
    return (pixel_macro_tutorial() != EMBED_NULL) ? pixel_paged(window, TUTORIAL_WIDE) : 0;
}

// The tutorial that is open: the number of its step, the note of it, and the buttons under the note. The notes come
// from the macro, and the names of the buttons from the catalog
static void tutorial_drawn(PixelWindow *window, Rect pane)
{
    static const char *const s_buttons[] = {"tutorial-next", "tutorial-end"};
    const PixelTutorial *const tutorial = pixel_macro_tutorial();
    if (tutorial == EMBED_NULL)
    {
        return;
    }
    const Palette *const palette = window->palette;
    const int pad = pixel_paged(window, 12);
    const int high = pixel_paged(window, ROW_HIGH);
    char number[2u * NUMBER_ROOM];
    VerbaLinea line = mmgr_line_over(number, EMBED_SIZEOF(number));
    mmgr_line_decimal(&line, tutorial->step, 1u);
    mmgr_line_ch(&line, '/');
    mmgr_line_decimal(&line, tutorial->steps, 1u);
    (void)mmgr_line_finish(&line);
    const Rect inside = {pane.x + pad, pane.y + pad, pane.width - (2 * pad), pane.height - (2 * pad)};
    pixel_text_drawn(window, (Rect){inside.x, inside.y, inside.width, high}, number, palette->signal, inside);
    const Rect note = {inside.x, inside.y + high, inside.width, inside.height - (2 * high) - pad};
    if (note.height > 0)
    {
        (void)EMBED_CALL(panel_raster.markdown, PanelRasterCfg, .raster = window->raster, .palette = palette,
                         .scale = window->frame.scale, .text = tutorial->note, .length = tutorial->length, .x = note.x,
                         .y = note.y, .pixel_width = note.width, .clip = note);
    }
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_buttons) / EMBED_SIZEOF(s_buttons[0])); at += 1u)
    {
        CommandLineItem item;
        const int wide = pixel_paged(window, TUTORIAL_BUTTON);
        const Rect box = {inside.x + ((int)at * (wide + pad)), inside.y + inside.height - high, wide, high};
        if (menus_named(&(MenusCfg){.name = s_buttons[at], .item = &item}))
        {
            pixel_box_filled(window, box, inside, palette->lifted);
            const int left = box.x + ((wide - pixel_text_wide(window, item.label)) / 2);
            pixel_text_drawn(window, (Rect){left, box.y, box.width, box.height}, item.label, palette->text, box);
            pixel_spot_put(window, &(PixelSpot){.rect = box, .part = PIXEL_SPOT_COMMAND, .command = s_buttons[at]});
        }
    }
}

Rect pixel_panes_left(const PixelWindow *window, Rect whole)
{
    if ((window->studio->show & (STUDIO_SHOW_ADVANCED | STUDIO_SHOW_FULL)) != 0u)
    {
        return whole;
    }
    const int docs = pixel_paged(window, DOCS_HIGH);
    const int colors = pixel_paged(window, COLORS_WIDE);
    const int middle = whole.height - docs - timeline_high(window);
    const int sides = colors + tutorial_wide(window);
    return ((middle > 0) && (whole.width > sides))
               ? (Rect){whole.x + colors, whole.y + docs, whole.width - sides, middle}
               : (Rect){0, 0, 0, 0};
}

void pixel_panes_drawn(PixelWindow *window, Rect whole)
{
    const Rect left = pixel_panes_left(window, whole);
    // the canvas alone has the place of the panes too
    if ((left.width <= 0) || (left.width == whole.width))
    {
        return;
    }
    const int timeline = timeline_high(window);
    docs_drawn(window, (Rect){whole.x, whole.y, whole.width, left.y - whole.y});
    colors_drawn(window, (Rect){whole.x, left.y, left.x - whole.x, left.height});
    tutorial_drawn(window, (Rect){left.x + left.width, left.y, tutorial_wide(window), left.height});
    if (timeline != 0)
    {
        timeline_drawn(window, (Rect){whole.x, left.y + left.height, whole.width, timeline});
    }
}

void pixel_panes_pressed(PixelWindow *window, const PixelSpot *spot, const Input *input)
{
    if ((spot->part == PIXEL_SPOT_COLORS) || (spot->part == PIXEL_SPOT_SPECTRUM))
    {
        color_pressed(window, spot, input);
    }
    else if (spot->part == PIXEL_SPOT_CHANNEL)
    {
        window->held = PIXEL_HELD_CHANNEL;
        window->color.channel = spot->at;
        window->color.track = spot->rect;
        channel_moved(window, input);
    }
    else if ((spot->part == PIXEL_SPOT_FRAMES) || (spot->part == PIXEL_SPOT_LAYERS) || (spot->part == PIXEL_SPOT_CELS))
    {
        timeline_pressed(window, spot, input);
    }
    else if (spot->part == PIXEL_SPOT_DOC)
    {
        // the sprites are at most STUDIO_DOCS
        number_commanded("select-sprite", (int)spot->at + 1);
        if (input->button == BUTTON_MIDDLE)
        {
            (void)pixel_window_command("close", EMBED_NULL, 0u, 1);
        }
    }
}

int pixel_panes_wheeled(PixelWindow *window, const PixelSpot *spot, const Input *input)
{
    if (spot->number && (input->rows != 0))
    {
        number_commanded(spot->command, spot->value + ((input->rows < 0) ? 1 : -1));
        return 1;
    }
    const PixelSprite *const sprite = studio_sprite(window->studio);
    if ((sprite == EMBED_NULL) ||
        ((spot->part != PIXEL_SPOT_LAYERS) && (spot->part != PIXEL_SPOT_FRAMES) && (spot->part != PIXEL_SPOT_CELS)))
    {
        return 0;
    }
    // the wheel goes over the layers, and with Shift or over the numbers of the frames it goes over the frames
    const int frames = (spot->part == PIXEL_SPOT_FRAMES) || ((input->mods & MOD_SHIFT) != 0u);
    unsigned int *const scroll = frames ? &window->frames_scroll : &window->layers_scroll;
    const int count = (int)(frames ? sprite->frames : sprite->layers);
    const int next = (int)*scroll + input->rows;
    *scroll = (unsigned int)((next < 0) ? 0 : ((next >= count) ? (count - 1) : next));
    return 1;
}
