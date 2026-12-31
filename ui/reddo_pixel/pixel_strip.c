// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_strip.c: the tools of the strip, and the options of the active tool in the row under the menus. A place of the
// strip has a few tools, as in Aseprite. It shows the one of them that was active last, and a press on the active one
// goes to the next
#include "pixel_window.h"

#include "program/command_line/commands.h"
#include "window/side_menu.h"

#define STRIP_TOOLS 17u
#define GROUP_MOST 2u

// the tools of a place of the strip, each with its icon. A place with one tool has it twice
typedef struct
{
    unsigned int tool[GROUP_MOST];
    const char *icon[GROUP_MOST];
} StripGroup;

static const StripGroup s_groups[STRIP_TOOLS] = {
    {{STUDIO_MARQUEE, STUDIO_MARQUEE_ELLIPSE}, {"tool_marquee", "tool_marquee_ellipse"}},
    {{STUDIO_LASSO, STUDIO_LASSO_POLYGON}, {"tool_lasso", "tool_lasso_polygon"}},
    {{STUDIO_WAND, STUDIO_WAND}, {"tool_wand", "tool_wand"}},
    {{STUDIO_PENCIL, STUDIO_SPRAY}, {"pencil", "tool_spray"}},
    {{STUDIO_ERASER, STUDIO_ERASER}, {"tool_eraser", "tool_eraser"}},
    {{STUDIO_EYEDROPPER, STUDIO_EYEDROPPER}, {"tool_eyedropper", "tool_eyedropper"}},
    {{STUDIO_ZOOM, STUDIO_ZOOM}, {"tool_zoom", "tool_zoom"}},
    {{STUDIO_HAND, STUDIO_HAND}, {"hand", "hand"}},
    {{STUDIO_MOVE, STUDIO_MOVE}, {"move", "move"}},
    {{STUDIO_SLICE, STUDIO_SLICE}, {"tool_slice", "tool_slice"}},
    {{STUDIO_BUCKET, STUDIO_GRADIENT}, {"tool_bucket", "tool_gradient"}},
    {{STUDIO_LINE, STUDIO_CURVE}, {"tool_line", "tool_curve"}},
    {{STUDIO_RECTANGLE, STUDIO_RECTANGLE_FILLED}, {"tool_rectangle", "tool_rectangle_filled"}},
    {{STUDIO_ELLIPSE, STUDIO_ELLIPSE_FILLED}, {"tool_ellipse", "tool_ellipse_filled"}},
    {{STUDIO_CONTOUR, STUDIO_POLYGON}, {"tool_contour", "tool_polygon"}},
    {{STUDIO_BLUR, STUDIO_JUMBLE}, {"tool_blur", "tool_jumble"}},
    {{STUDIO_TEXT, STUDIO_TEXT}, {"tool_text", "tool_text"}},
};

// the tools as the chrome shows them, with the one of each group that was active last
static Tool s_tools[STRIP_TOOLS];
static unsigned int s_shown[STRIP_TOOLS];

static const char *tool_command(unsigned int tool)
{
    const PixelCommand *const command = pixel_command_at(pixel_tool_place(tool));
    return (command != EMBED_NULL) ? command->name : "";
}

static void tool_put(unsigned int at)
{
    const char *const command = tool_command(s_groups[at].tool[s_shown[at]]);
    s_tools[at] = (Tool){command, s_groups[at].icon[s_shown[at]], command, command, TOOL_TOP, 0, 0};
}

const Tool *pixel_strip_tools(unsigned int *count)
{
    for (unsigned int at = 0u; at < STRIP_TOOLS; at += 1u)
    {
        tool_put(at);
    }
    *count = STRIP_TOOLS;
    return s_tools;
}

// the group that has the active tool, STRIP_TOOLS for none, with the place of the tool in it
static unsigned int group_active(const PixelWindow *window, unsigned int *in)
{
    unsigned int at = 0u;
    while ((at < STRIP_TOOLS) && (s_groups[at].tool[0] != window->studio->tool) &&
           (s_groups[at].tool[1] != window->studio->tool))
    {
        at += 1u;
    }
    *in = ((at < STRIP_TOOLS) && (s_groups[at].tool[0] != window->studio->tool)) ? 1u : 0u;
    return at;
}

void pixel_strip_lit(PixelWindow *window)
{
    SideMenu *const strip = &window->chrome.side_menu;
    unsigned int in = 0u;
    const unsigned int at = group_active(window, &in);
    if (at < STRIP_TOOLS)
    {
        s_shown[at] = in;
        tool_put(at);
    }
    strip->panes->collapsed = 0;
    // the tools are fewer than an int counts
    strip->panes->displayed = (at < STRIP_TOOLS) ? (int)at : SIDE_MENU_NONE;
    strip->panes->foot = SIDE_MENU_NONE;
    strip->panes->right = SIDE_MENU_NONE;
    strip->window_lit = 0u;
}

void pixel_strip_pressed(PixelWindow *window, unsigned int at)
{
    unsigned int in = 0u;
    if (at < STRIP_TOOLS)
    {
        const int again = group_active(window, &in) == at;
        const unsigned int next = again ? ((in + 1u) % GROUP_MOST) : s_shown[at];
        (void)pixel_window_command(tool_command(s_groups[at].tool[next]), EMBED_NULL, 0u, 1);
    }
}

unsigned int pixel_strip_place(const char *name)
{
    unsigned int at = 0u;
    while ((at < STRIP_TOOLS) && !pixel_name_is(s_tools[at].command, name))
    {
        at += 1u;
    }
    return at;
}

// ---- the options ----

#define TOOL_BIT(tool_) (1u << (tool_))
#define TOOLS_SELECT                                                                                                   \
    (TOOL_BIT(STUDIO_MARQUEE) | TOOL_BIT(STUDIO_MARQUEE_ELLIPSE) | TOOL_BIT(STUDIO_LASSO) |                            \
     TOOL_BIT(STUDIO_LASSO_POLYGON) | TOOL_BIT(STUDIO_WAND))
#define TOOLS_FREE (TOOL_BIT(STUDIO_PENCIL) | TOOL_BIT(STUDIO_ERASER))
#define TOOLS_SHAPE                                                                                                    \
    (TOOL_BIT(STUDIO_LINE) | TOOL_BIT(STUDIO_CURVE) | TOOL_BIT(STUDIO_RECTANGLE) | TOOL_BIT(STUDIO_ELLIPSE) |          \
     TOOL_BIT(STUDIO_CONTOUR) | TOOL_BIT(STUDIO_POLYGON))
#define TOOLS_BRUSH                                                                                                    \
    (TOOLS_FREE | TOOLS_SHAPE | TOOL_BIT(STUDIO_BLUR) | TOOL_BIT(STUDIO_JUMBLE) | TOOL_BIT(STUDIO_SPRAY))
#define TOOLS_FILL (TOOL_BIT(STUDIO_WAND) | TOOL_BIT(STUDIO_BUCKET))

// an option of the row: its command, and the tools that it is for
typedef struct
{
    const char *command;
    unsigned int tools;
} StripOption;

static const StripOption s_options[] = {
    {"selection-replace", TOOLS_SELECT},
    {"selection-add", TOOLS_SELECT},
    {"selection-subtract", TOOLS_SELECT},
    {"selection-intersect", TOOLS_SELECT},
    {"brush-size", TOOLS_BRUSH},
    {"brush-circle", TOOLS_BRUSH},
    {"brush-square", TOOLS_BRUSH},
    {"brush-line", TOOLS_BRUSH},
    {"brush-angle", TOOLS_BRUSH},
    {"spray-width", TOOL_BIT(STUDIO_SPRAY)},
    {"spray-speed", TOOL_BIT(STUDIO_SPRAY)},
    {"corner-radius", TOOL_BIT(STUDIO_RECTANGLE) | TOOL_BIT(STUDIO_RECTANGLE_FILLED)},
    {"gradient-linear", TOOL_BIT(STUDIO_GRADIENT)},
    {"gradient-radial", TOOL_BIT(STUDIO_GRADIENT)},
    {"dither-none", TOOL_BIT(STUDIO_GRADIENT)},
    {"dither-bayer-2", TOOL_BIT(STUDIO_GRADIENT)},
    {"dither-bayer-4", TOOL_BIT(STUDIO_GRADIENT)},
    {"dither-bayer-8", TOOL_BIT(STUDIO_GRADIENT)},
    {"tool-opacity", TOOLS_BRUSH | TOOL_BIT(STUDIO_BUCKET) | TOOL_BIT(STUDIO_GRADIENT) |
                         TOOL_BIT(STUDIO_RECTANGLE_FILLED) | TOOL_BIT(STUDIO_ELLIPSE_FILLED)},
    {"tool-tolerance", TOOLS_FILL},
    {"toggle-contiguous", TOOLS_FILL},
    {"toggle-diagonal", TOOLS_FILL},
    {"toggle-refer-all-layers", TOOLS_FILL},
    {"toggle-stop-at-grid", TOOL_BIT(STUDIO_BUCKET)},
    {"toggle-pixel-perfect", TOOLS_FREE | TOOL_BIT(STUDIO_CONTOUR)},
    {"stabilizer", TOOLS_FREE},
    {"toggle-sample-all-layers", TOOL_BIT(STUDIO_EYEDROPPER)},
    {"text-size", TOOL_BIT(STUDIO_TEXT)},
    {"text-sans", TOOL_BIT(STUDIO_TEXT)},
    {"text-monospace", TOOL_BIT(STUDIO_TEXT)},
    {"text-font", TOOL_BIT(STUDIO_TEXT)},
    {"toggle-text-bold", TOOL_BIT(STUDIO_TEXT)},
    {"toggle-text-italic", TOOL_BIT(STUDIO_TEXT)},
    {"toggle-text-smooth", TOOL_BIT(STUDIO_TEXT)},
};

void pixel_bar_drawn(PixelWindow *window)
{
    const Rect row = window->frame.tool_row;
    const Palette *const palette = window->palette;
    const int pad = pixel_paged(window, 8);
    const int high = pixel_paged(window, 24);
    int x = row.x + pad;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_options) / EMBED_SIZEOF(s_options[0])); at += 1u)
    {
        CommandLineItem item;
        if (((s_options[at].tools & TOOL_BIT(window->studio->tool)) == 0u) ||
            !menus_named(&(MenusCfg){.name = s_options[at].command, .item = &item}))
        {
            continue;
        }
        char text[LABEL_MAX_LEN];
        VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
        int value = 0;
        const int number = pixel_option_number(window->studio, s_options[at].command, &value);
        mmgr_line_put(&line, item.label);
        if (number)
        {
            mmgr_line_put(&line, (value < 0) ? "  -" : "  ");
            mmgr_line_decimal(&line, (unsigned int)((value < 0) ? -value : value), 1u);
        }
        (void)mmgr_line_finish(&line);
        const Rect box = {x, row.y + ((row.height - high) / 2), pixel_text_wide(window, text) + (2 * pad), high};
        if ((box.x + box.width) > (row.x + row.width))
        {
            return;
        }
        const int lit = !number && pixel_checked(window->studio, s_options[at].command);
        const int pointed = EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = box, .x = window->pointer.x,
                                       .y = window->pointer.y) &&
                            window->pointer.shown;
        if (lit || pointed || number)
        {
            const Color ground = lit ? palette->signal : (pointed ? palette->hover : palette->well);
            // no corner's bit rounds all four
            EMBED_CALL(raster_rect_color.round, RasterRectColorCfg, .raster = window->raster, .rect = box,
                       .radius = (unsigned int)pixel_paged(window, 4), .color = ground, .corners = 0u);
        }
        pixel_text_drawn(window, (Rect){box.x + pad, box.y, box.width, box.height}, text,
                         lit ? palette->well : palette->text, row);
        pixel_spot_put(window, &(PixelSpot){.rect = box,
                                            .part = PIXEL_SPOT_COMMAND,
                                            .command = s_options[at].command,
                                            .number = number,
                                            .value = value});
        x += box.width + pixel_paged(window, 4);
    }
}
