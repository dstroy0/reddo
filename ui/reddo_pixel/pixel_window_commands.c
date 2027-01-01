// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_window_commands.c: the commands of the window: the zoom, the scroll, the play, the prompt and the end. Two more
// give the window its inputs. `pixel-pointer` drives the pointer by the words of the `pointer` command of tab
// (pointer_words.h), and `pixel-input` takes the lines of a macro (input_lines.h). A command line with no window
// refuses each of them
#include "pixel_window.h"

#include "base/system_calls/system_calls.h"
#include "pixel_macro.h"
#include "program/command_line/commands.h"
#include "window/side_menu.h"
#include "window/window_hands.h"

#define VIEW_IN 0u
#define PREFER_SHOW 0u
#define PREFER_KEYS 1u
#define VIEW_OUT 1u
#define VIEW_LEVEL 2u
#define VIEW_FIT 3u
#define VIEW_CENTER 4u
#define VIEW_SCROLL 5u

// the window, or EMBED_NULL after the refusal where none is open
static PixelWindow *window_read(const PixelCommandCfg *args)
{
    PixelWindow *const window = pixel_window();
    if (window->system == EMBED_NULL)
    {
        (void)studio_refused(args->studio, STUDIO_SAY_WINDOW_NONE, args->name);
        return EMBED_NULL;
    }
    return window;
}

static int viewed(const PixelCommandCfg *args)
{
    PixelWindow *const window = window_read(args);
    StudioDoc *const doc = studio_doc(args->studio);
    if (window == EMBED_NULL)
    {
        return 0;
    }
    const Rect canvas = pixel_canvas_place(window);
    const int x = canvas.x + (canvas.width / 2);
    const int y = canvas.y + (canvas.height / 2);
    if ((args->what == VIEW_IN) || (args->what == VIEW_OUT))
    {
        pixel_canvas_zoomed(window, pixel_zoom_stepped(doc->zoom, (args->what == VIEW_IN) ? 1 : -1), x, y);
    }
    else if (args->what == VIEW_LEVEL)
    {
        const int percent = pixel_word_number(args, 0u, 100);
        if (!pixel_words_good(args) || (percent < 1) || (percent > 6400))
        {
            return studio_refused(args->studio, STUDIO_SAY_NUMBER, args->words[0]);
        }
        pixel_canvas_zoomed(window, (float)percent / 100.0f, x, y);
    }
    else if (args->what == VIEW_FIT)
    {
        pixel_canvas_fitted(window);
    }
    else if (args->what == VIEW_CENTER)
    {
        pixel_canvas_centered(window);
    }
    else
    {
        const int across = pixel_word_number(args, 0u, 0);
        const int down = pixel_word_number(args, 1u, 0);
        if (!pixel_words_good(args))
        {
            return 0;
        }
        doc->scroll_x -= (float)across;
        doc->scroll_y -= (float)down;
    }
    return 1;
}

// the play of the tag at the active frame, or of the whole sprite. A second one stops it at the frame that shows
static int played(const PixelCommandCfg *args)
{
    PixelWindow *const window = window_read(args);
    if (window == EMBED_NULL)
    {
        return 0;
    }
    const StudioDoc *const doc = studio_doc(args->studio);
    const PixelSprite *const sprite = studio_sprite(args->studio);
    window->play = (PixelPlay){.on = !window->play.on,
                               .way = 1,
                               .tag = (args->studio->play_all != 0u) ? PIXEL_NONE : studio_tag_at(sprite, doc->frame),
                               .from = doc->frame,
                               .due_ms = clock_milliseconds() + pixel_duration(sprite, doc->frame)};
    return 1;
}

static int prompted(const PixelCommandCfg *args)
{
    PixelWindow *const window = window_read(args);
    if (window == EMBED_NULL)
    {
        return 0;
    }
    pixel_prompt_opened(window, args->name);
    return 1;
}

// The end of the program. A sprite with changes that its file does not have stops it once, and the second one ends the
// program without them
static int left(const PixelCommandCfg *args)
{
    PixelWindow *const window = window_read(args);
    if (window == EMBED_NULL)
    {
        return 0;
    }
    for (unsigned int at = 0u; args->asking && !window->leaving && (at < args->studio->docs); at += 1u)
    {
        if (studio_changed(args->studio->doc[at]))
        {
            window->leaving = 1;
            return studio_refused(args->studio, STUDIO_SAY_UNSAVED, args->studio->doc[at]->name);
        }
    }
    EMBED_CALL(system_table.close, SystemCfg, .system = window->system);
    return 1;
}

void pixel_number_worded(char *word, int number)
{
    VerbaLinea line = mmgr_line_over(word, LABEL_MAX_LEN);
    if (number < 0)
    {
        mmgr_line_ch(&line, '-');
    }
    mmgr_line_decimal(&line, (unsigned int)((number < 0) ? -number : number), 1u);
    (void)mmgr_line_finish(&line);
}

void pixel_prompt_run(const PixelPrompt *prompt)
{
    const char *const command = prompt->command;
    const char *const text = prompt->text;
    Studio *const studio = pixel_window()->studio;
    const PixelCommand *const asked = pixel_command_at(pixel_command_place(command));
    if ((asked != EMBED_NULL) && ((asked->flags & PIXEL_COMMAND_TEXT) != 0u))
    {
        char x[LABEL_MAX_LEN];
        char y[LABEL_MAX_LEN];
        pixel_number_worded(x, prompt->x);
        pixel_number_worded(y, prompt->y);
        const unsigned int typed = (prompt->length != 0u) ? 1u : 0u;
        (void)pixel_window_command(command, (const char *const[]){text, x, y},
                                   (prompt->placed && (typed != 0u)) ? 3u : typed, 0);
        return;
    }
    char cell[2u * STUDIO_VALUE];
    const char *words[REDDO2D_WORDS];
    unsigned int count = 0u;
    VerbaLinea put = mmgr_line_over(cell, EMBED_SIZEOF(cell));
    // the text of the prompt is far below the range of an unsigned int
    const StatementLine line = statement_line(text, (unsigned int)pixel_length(text), 0u);
    if (!pixel_words_cut(studio, line, &put, words, &count))
    {
        pixel_window_told(pixel_window());
        return;
    }
    // `run-command` takes the name of a command and its words
    const unsigned int named = pixel_name_is(command, "run-command") ? 1u : 0u;
    if (count >= named)
    {
        (void)pixel_window_command((named != 0u) ? words[0] : command, words + named, count - named, 0);
    }
}

// ---- the inputs of the door ----

// the two numbers of a place `x,y`
static int place_read(const char *name, int *across, int *down)
{
    const embed_word length = pixel_length(name);
    const embed_word comma = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = name, .cap = length, .other = ",");
    char first[LABEL_MAX_LEN];
    VerbaLinea line = mmgr_line_over(first, EMBED_SIZEOF(first));
    (void)mmgr_line_put_n(&line, name, comma);
    (void)mmgr_line_finish(&line);
    return (comma < length) && pointer_words_number(first, across) && pointer_words_number(name + comma + 1u, down);
}

// the types of a control that a door names, each as the place of its word
enum
{
    CONTROL_TOOL,
    CONTROL_COLOR,
    CONTROL_PIXEL,
    CONTROL_CEL,
    CONTROL_CEL_BORDER,
    CONTROLS
};

// the type of the word `type`, CONTROLS where none is
static unsigned int control_typed(const char *type)
{
    static const char *const s_types[CONTROLS] = {"tool", "color", "pixel", "cel", "cel-border"};
    unsigned int at = 0u;
    while ((at < CONTROLS) && !pixel_name_is(type, s_types[at]))
    {
        at += 1u;
    }
    return at;
}

// The middle of the control `name` of the type `type`. An `item` is the next control on the way to a row of the menus,
// by the command of the row. A `tool` is a tool of the strip or an option of the row, by its command. A `pixel` is a
// pixel of the sprite, by its place `x,y`, and a `color` is a color of the palette by its place. A `cel` is a
// cel of the timeline, by its frame from 1 and its layer from 0, and a `cel-border` is
// the left border of it. 1, or 0 where the
// window has no such control
static int control_found(void *context, const PointerDrive *drive, int *to_x, int *to_y)
{
    // Explicit cast reads the context as the window that pointer_driven gave
    PixelWindow *const window = (PixelWindow *)context;
    const unsigned int type = control_typed(drive->type);
    Rect rect = {0, 0, 0, 0};
    if (type == CONTROL_TOOL)
    {
        unsigned int count = 0u;
        (void)pixel_strip_tools(&count);
        const unsigned int at = pixel_strip_place(drive->name);
        unsigned int spot = 0u;
        while ((spot < window->spots) &&
               ((window->spot[spot].command == EMBED_NULL) || !pixel_name_is(window->spot[spot].command, drive->name)))
        {
            spot += 1u;
        }
        if ((at == count) && (spot == window->spots))
        {
            return 0;
        }
        rect = (at < count) ? EMBED_CALL(window_side_menu.button, SideMenuCfg,
                                         .side_menu_read = &window->chrome.side_menu, .frame = &window->frame, .at = at)
                            : window->spot[spot].rect;
    }
    else if (type == CONTROL_COLOR)
    {
        int at = 0;
        return pointer_words_number(drive->name, &at) && (at >= 0) &&
               pixel_color_point(window, (unsigned int)at, to_x, to_y);
    }
    else if ((type < CONTROLS) && (studio_doc(window->studio) != EMBED_NULL))
    {
        int across = 0;
        int down = 0;
        if (!place_read(drive->name, &across, &down))
        {
            return 0;
        }
        if (type != CONTROL_PIXEL)
        {
            return (across > 0) && (down >= 0) &&
                   pixel_cel_point(window, (unsigned int)across - 1u, (unsigned int)down, type == CONTROL_CEL_BORDER,
                                   to_x, to_y);
        }
        // the panes of the command before this one show in the next frame, and their place counts now
        (void)pixel_canvas_place(window);
        pixel_canvas_point(window, across, down, to_x, to_y);
        return 1;
    }
    else
    {
        return 0;
    }
    *to_x = rect.x + (rect.width / 2);
    *to_y = rect.y + (rect.height / 2);
    return 1;
}

static int pointer_driven(const PixelCommandCfg *args)
{
    PixelWindow *const window = window_read(args);
    return (window != EMBED_NULL) && reddo_drive_pointer(&(ReddoDrivePointerCfg){.words = args->words,
                                                                                 .count = args->count,
                                                                                 .pointer = &window->pointer,
                                                                                 .menubar = &window->menubar,
                                                                                 .scale = window->frame.scale,
                                                                                 .found = control_found,
                                                                                 .context = window});
}

static int input_driven(const PixelCommandCfg *args)
{
    return (window_read(args) != EMBED_NULL) && reddo_drive_lines(args->words, args->count);
}

// a sprite of the open ones shown, by its place from 1
static int sprite_selected(const PixelCommandCfg *args)
{
    const int place = pixel_word_number(args, 0u, 1);
    if (!pixel_words_good(args) || (place < 1) || ((unsigned int)place > args->studio->docs))
    {
        return studio_refused(args->studio, STUDIO_SAY_NUMBER, args->words[0]);
    }
    args->studio->active = (unsigned int)place - 1u;
    return 1;
}

// Preferences opened or closed, or open at Keyboard Shortcuts
static int preferred(const PixelCommandCfg *args)
{
    PixelWindow *const window = pixel_window();
    if (window->system == EMBED_NULL)
    {
        return studio_refused(args->studio, STUDIO_SAY_WINDOW_NONE, EMBED_NULL);
    }
    if (args->what == PREFER_KEYS)
    {
        pixel_preferences_keys(window);
        return 1;
    }
    pixel_preferences_toggled(window);
    return 1;
}

#define OPENS PIXEL_COMMAND_FREE
#define PASSES (PIXEL_COMMAND_FREE | PIXEL_COMMAND_KEEPS | PIXEL_COMMAND_PASSES)

static const PixelCommand s_window_commands[] = {
    {"zoom-in", 0u, PIXEL_COMMAND_KEEPS, viewed, VIEW_IN},
    {"zoom-out", 0u, PIXEL_COMMAND_KEEPS, viewed, VIEW_OUT},
    {"zoom-level", 1u, PIXEL_COMMAND_KEEPS, viewed, VIEW_LEVEL},
    {"fit-screen", 0u, PIXEL_COMMAND_KEEPS, viewed, VIEW_FIT},
    {"center-view", 0u, PIXEL_COMMAND_KEEPS, viewed, VIEW_CENTER},
    {"scroll-view", 2u, PIXEL_COMMAND_KEEPS, viewed, VIEW_SCROLL},
    {"play", 0u, 0u, played, 0u},
    {"select-sprite", 1u, OPENS, sprite_selected, 0u},
    {"run-command", 0u, PASSES, prompted, 0u},
    {"preferences", 0u, PASSES, preferred, PREFER_SHOW},
    {"keyboard-shortcuts", 0u, PASSES, preferred, PREFER_KEYS},
    {"exit", 0u, PASSES, left, 0u},
    {"pixel-pointer", 1u, PASSES, pointer_driven, 0u},
    {"pixel-input", 1u, PASSES, input_driven, 0u},
};

const PixelCommandTable g_pixel_window_commands = PIXEL_COMMANDS(s_window_commands);
