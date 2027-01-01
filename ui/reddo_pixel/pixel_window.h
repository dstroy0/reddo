// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_window.h: the window of the pixel studio, over the session that the command line has too. A press, a key, a row
// of a menu, a line of a macro and the door each run a command of the catalog. A stroke of the pointer goes to the tool
#ifndef REDDO_PIXEL_WINDOW_H
#define REDDO_PIXEL_WINDOW_H
#include "../../includes/reddo/window/driven.h"
#include "../../includes/reddo/window/pace.h"
#include "../../includes/reddo/window/sent.h"
#include "pixel_command.h"
#include "window/chrome.h"
#include "window/frame.h"
#include "window/input_event.h"
#include "window/menubar.h"
#include "window/palette.h"
#include "window/pointer.h"
#include "window/preferences_view.h"
#include "window/system.h"

// what holds the pointer from a press to its release
#define PIXEL_HELD_NONE 0u
#define PIXEL_HELD_STROKE 1u
#define PIXEL_HELD_SCROLL 2u
#define PIXEL_HELD_COLOR 3u
#define PIXEL_HELD_OTHER 4u
#define PIXEL_HELD_CHANNEL 5u
#define PIXEL_HELD_TIMELINE 6u

// A part of the view that a press can hit. The draw puts each on a list, and the last one that holds the place is on
// top. A spot with a command runs it. The other parts read the place in their rectangle
#define PIXEL_SPOT_NONE 0u
#define PIXEL_SPOT_COMMAND 1u
#define PIXEL_SPOT_CANVAS 2u
#define PIXEL_SPOT_DOC 3u
#define PIXEL_SPOT_COLORS 4u
#define PIXEL_SPOT_SPECTRUM 5u
#define PIXEL_SPOT_LAYERS 6u
#define PIXEL_SPOT_FRAMES 7u
#define PIXEL_SPOT_CELS 8u
#define PIXEL_SPOT_PROMPT 9u
#define PIXEL_SPOT_PANE 10u
#define PIXEL_SPOT_CHANNEL 11u
#define PIXEL_SPOTS 96u

// `number` is 1 where the wheel steps the number of the command, whose value now is `value`
typedef struct
{
    Rect rect;
    unsigned int part;
    unsigned int at;
    const char *command;
    int number;
    int value;
} PixelSpot;

// The line that asks for the words of a command: the command, and the text that the person typed. Where `placed` is 1,
// the pixel x, y of the sprite goes after the text
typedef struct
{
    int open;
    char command[LABEL_MAX_LEN];
    char text[STUDIO_VALUE];
    embed_word length;
    int placed;
    int x;
    int y;
} PixelPrompt;

// The play of the frames: whether it runs, its tag and its way, and the time of the next frame. `from` is the frame
// that the play began at
typedef struct
{
    int on;
    int way;
    unsigned int tag;
    unsigned int from;
    unsigned long long due_ms;
} PixelPlay;

// The press in the palette: the place of the color that a drag selects from. Then the part of the color that the
// pointer sets, with its track and its value so far. The command runs at the release, and a drag is thus one edit
typedef struct
{
    unsigned int from;
    unsigned int channel;
    unsigned int value;
    Rect track;
} PixelColorHold;

// The press in the timeline: the part of the view with its rectangle, and the place of the press. `to_layer` and
// `to_frame` are the place of the pointer now. `carries` is 1 where the press was at the border of the selection,
// which then goes with the pointer. A drag from another place selects
typedef struct
{
    unsigned int part;
    Rect rect;
    unsigned int layer;
    unsigned int frame;
    unsigned int to_layer;
    unsigned int to_frame;
    int carries;
} PixelTimelineHold;

// The state of the window. First the session, the system window with its raster and its frame, and the chrome. Then the
// pointer that the window draws, and the picture of it that the surface has. Then the hold of the pointer, with the
// place of the press and the scroll at it. Then the parts that the last frame put on the list, the prompt and the play.
//
// `owed` is 1 where the window owes a frame, and `stepped` where the lattice took a step. `stale` is 1 where the image
// of the canvas does not show the sprite as it is
typedef struct
{
    Studio *studio;
    unsigned int monitor_width;
    unsigned int monitor_height;
    System *system;
    int system_scale;
    Raster *raster;
    WindowFrame frame;
    PaletteOwn palette_own;
    const Palette *palette;
    WindowChrome chrome;
    WindowMenubar menubar;
    int owed;
    int stale;
    ReddoKept kept;
    Pointer pointer;
    // Preferences, its window, EMBED_NULL while none is open, and the pixels that it has. `preferences_turning` is 1
    // while the system opens or closes it
    WindowPreferencesView preferences;
    System *preferences_system;
    ReddoKept preferences_kept;
    int preferences_turning;
    // the pointer that the system has: that of the studio or that of Preferences
    const Pointer *pointer_sent;
    unsigned int shape_sent;
    unsigned int bakes_sent;
    int scale_sent;
    int shown_sent;
    unsigned int held;
    unsigned int button;
    int held_x;
    int held_y;
    float held_scroll_x;
    float held_scroll_y;
    int space;
    unsigned int clicks;
    unsigned int clicked_button;
    int clicked_x;
    int clicked_y;
    unsigned long long click_deadline_ms;
    PixelSpot spot[PIXEL_SPOTS];
    unsigned int spots;
    unsigned int layers_scroll;
    unsigned int frames_scroll;
    PixelPrompt prompt;
    PixelPlay play;
    // the time of the next line of the macro that plays
    unsigned long long macro_due_ms;
    PixelColorHold color;
    PixelTimelineHold timeline;
    int text_taken;
    // 1 after a close that unsaved changes stopped, until the next input that is no close
    int leaving;
    char title[STUDIO_PATH];
    char said[ERR_MSG_MAX_LEN];
    int said_failed;
    int door;
    embed_atomic_word ended;
} PixelWindow;

PixelWindow *pixel_window(void);
// the window over the session, run until it closes: 1, or 0 with the reason said
int pixel_window_ran(Studio *studio);
// The command `name` run as the window runs each of them, with the frame that it owes. `asking` is 1 where a person
// chose it, and a command with too few words then opens the prompt
int pixel_window_command(const char *name, const char *const *words, unsigned int count, int asking);
// what the session said last put on the status bar
void pixel_window_told(PixelWindow *window);
// `pixels` of the page at the scale of the window
int pixel_paged(const PixelWindow *window, int pixels);
int pixel_name_is(const char *name, const char *other);

// ---- pixel_menus.c ----

void pixel_menus_begun(PixelWindow *window);
void pixel_menus_laid(PixelWindow *window);
void pixel_menus_closed(PixelWindow *window);
// each answers 1 where the menus took the input
int pixel_menus_pressed(PixelWindow *window, const Input *input);
int pixel_menus_wheeled(PixelWindow *window, const Input *input);
int pixel_menus_keyed(PixelWindow *window, const char *name);
void pixel_menus_moved(PixelWindow *window, const Input *input);
void pixel_menus_ticked(PixelWindow *window);
int pixel_menus_hold(const PixelWindow *window, const Input *input);
// the rectangles of the titles and of the open menus into `rects`, and their count
unsigned int pixel_menus_clients(const PixelWindow *window, Rect *rects);

// ---- pixel_strip.c ----

// The tools of the strip and the one of the active tool, and the tool `at` pressed. Then the place of the command
// `name` among them, or the count for none
const Tool *pixel_strip_tools(unsigned int *count);
void pixel_strip_lit(PixelWindow *window);
void pixel_strip_pressed(PixelWindow *window, unsigned int at);
unsigned int pixel_strip_place(const char *name);
void pixel_bar_drawn(PixelWindow *window);

// ---- pixel_view.c ----

void pixel_view_drawn(PixelWindow *window);
void pixel_view_ended(void);
// A picture of the pixels `box` of the sprite in the state `state` of the view. A pixel of it is a square of the sprite
// with `1 << level` pixels on a side
typedef struct
{
    PixelPlain *shown;
    Rect box;
    unsigned int level;
    unsigned int state;
} ViewPicture;
// The picture that has the pixels `part` of the sprite, drawn where none has them yet. It stays until the next call.
// EMBED_NULL with no cell
const ViewPicture *pixel_view_picture(const PixelWindow *window, Rect part, unsigned int level);
const PixelSpot *pixel_view_spot(const PixelWindow *window, int x, int y);
void pixel_spot_put(PixelWindow *window, const PixelSpot *spot);
// the place of the canvas, and the pixel of the sprite at x, y of the window
Rect pixel_canvas_place(PixelWindow *window);
void pixel_canvas_pixel(const PixelWindow *window, int x, int y, int *across, int *down);
// the middle of the pixel at `across`, `down` in the window
void pixel_canvas_point(const PixelWindow *window, int across, int down, int *x, int *y);
void pixel_canvas_fitted(PixelWindow *window);
void pixel_canvas_centered(PixelWindow *window);
// the zoom `zoom` with the pixel at x, y of the window at its place
void pixel_canvas_zoomed(PixelWindow *window, float zoom, int x, int y);
float pixel_zoom_stepped(float zoom, int by);
// the width and the height of a pixel of the sprite over its shorter side, which is 1
float pixel_ratio_wide(const PixelSprite *sprite);
float pixel_ratio_high(const PixelSprite *sprite);
void pixel_view_pressed(PixelWindow *window, const Input *input);
void pixel_view_moved(PixelWindow *window, const Input *input);
void pixel_view_released(PixelWindow *window, const Input *input);
void pixel_view_wheeled(PixelWindow *window, const Input *input);

// ---- pixel_panes.c ----

// the panes drawn in `whole`
void pixel_panes_drawn(PixelWindow *window, Rect whole);
// the part of `whole` that the panes leave to the canvas, empty where the window is too small for them
Rect pixel_panes_left(const PixelWindow *window, Rect whole);
void pixel_preview_drawn(PixelWindow *window, Rect canvas);
void pixel_panes_pressed(PixelWindow *window, const PixelSpot *spot, const Input *input);
void pixel_panes_moved(PixelWindow *window, const Input *input);
void pixel_panes_released(PixelWindow *window, const Input *input);
// the middle of the color `at` of the palette in the window: 1, or 0 where it does not show
int pixel_color_point(const PixelWindow *window, unsigned int at, int *x, int *y);
// the same for the cel of a frame and a layer, or with `border` 1 for its left border
int pixel_cel_point(const PixelWindow *window, unsigned int frame, unsigned int layer, int border, int *x, int *y);
int pixel_panes_wheeled(PixelWindow *window, const PixelSpot *spot, const Input *input);
void pixel_prompt_drawn(PixelWindow *window, Rect whole);
void pixel_prompt_opened(PixelWindow *window, const char *command);
int pixel_prompt_keyed(PixelWindow *window, const char *name);
// the command run with the words of the text (pixel_window_commands.c)
void pixel_prompt_run(const PixelPrompt *prompt);
void pixel_prompt_typed(PixelWindow *window, const char *text, unsigned long long size);

// ---- pixel_window.c, for Preferences ----

// The parts laid out again for a size and the scale of the system, times the zoom of Preferences
int pixel_chrome_sized(PixelWindow *window, unsigned int width, unsigned int height, int scale);
// the pointer over the window that it is on, the studio or Preferences
void pixel_pointer_sent(PixelWindow *window);

// ---- pixel_preferences.c ----

// Preferences with the saved settings, which the window takes: 1, or 0 with no cell
int pixel_preferences_begun(PixelWindow *window);
void pixel_preferences_ended(PixelWindow *window);
// Preferences opened, or closed where it is open
void pixel_preferences_toggled(PixelWindow *window);
// Preferences open at Keyboard Shortcuts
void pixel_preferences_keys(PixelWindow *window);
// the window of Preferences opened, drawn or closed, as its record says
void pixel_preferences_framed(PixelWindow *window);
// the time of its next frame, or 0
unsigned long long pixel_preferences_due(const PixelWindow *window);

// the draws of the parts. Each stays inside `clip`
void pixel_box_filled(PixelWindow *window, Rect rect, Rect clip, Color color);
void pixel_text_drawn(PixelWindow *window, Rect line, const char *text, Color color, Rect clip);
int pixel_text_wide(const PixelWindow *window, const char *text);
// the name of `doc` on `line`, with its mark where the file does not have the last change (pixel_window.c)
void pixel_doc_named(const StudioDoc *doc, VerbaLinea *line);
// the number `number` as the text `word` of LABEL_MAX_LEN bytes (pixel_window_commands.c)
void pixel_number_worded(char *word, int number);
void pixel_icon_drawn(PixelWindow *window, Rect rect, const char *icon, Color color, Rect clip);

#endif
