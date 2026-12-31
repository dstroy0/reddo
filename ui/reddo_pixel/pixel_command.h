// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_command.h: the commands of the pixel studio. The catalog commands.json has each command with its label, its
// words and its keys, as the catalogs of tab and of reddo have theirs. Each file pixel_*_commands.c has a table with
// the runs of its commands. The door, the command line, the menus, the strip, the keys and a macro give a command to
// pixel_command_run alone. Thus each of them does the same thing
#ifndef REDDO_PIXEL_COMMAND_H
#define REDDO_PIXEL_COMMAND_H
#include "../../includes/reddo/pixel/studio.h"
#include "base/system_calls/command_line_base.h"
#include "program/command_line/commands.h"
#include "program/machine/reach.h"

typedef struct PixelCommandCfg PixelCommandCfg;

// the message with the name of the tag of a loop section
#define PIXEL_LOOP_NAME "studio.name.loop"

// The bits of a command. The first works with no open sprite. The second leaves a stroke or a floating image as it is.
// A macro does not record the third. The keys of the fourth are free for other commands while the sprite has no
// selection or the tool does not select. The whole line that a person types for the fifth is its one word
#define PIXEL_COMMAND_FREE 1u
#define PIXEL_COMMAND_KEEPS 2u
#define PIXEL_COMMAND_PASSES 4u
#define PIXEL_COMMAND_SELECTED 8u
#define PIXEL_COMMAND_TEXT 16u

// a tool as a bit, and the tools of a kind: those that select, those that draw free, and those that have a brush
#define PIXEL_TOOL_BIT(tool_) (1u << (tool_))
#define PIXEL_TOOLS_SELECT                                                                                             \
    (PIXEL_TOOL_BIT(STUDIO_MARQUEE) | PIXEL_TOOL_BIT(STUDIO_MARQUEE_ELLIPSE) | PIXEL_TOOL_BIT(STUDIO_LASSO) |          \
     PIXEL_TOOL_BIT(STUDIO_LASSO_POLYGON) | PIXEL_TOOL_BIT(STUDIO_WAND))
#define PIXEL_TOOLS_FREE (PIXEL_TOOL_BIT(STUDIO_PENCIL) | PIXEL_TOOL_BIT(STUDIO_ERASER))
#define PIXEL_TOOLS_SHAPE                                                                                              \
    (PIXEL_TOOL_BIT(STUDIO_LINE) | PIXEL_TOOL_BIT(STUDIO_CURVE) | PIXEL_TOOL_BIT(STUDIO_RECTANGLE) |                   \
     PIXEL_TOOL_BIT(STUDIO_ELLIPSE) | PIXEL_TOOL_BIT(STUDIO_CONTOUR) | PIXEL_TOOL_BIT(STUDIO_POLYGON))
#define PIXEL_TOOLS_BRUSH                                                                                              \
    (PIXEL_TOOLS_FREE | PIXEL_TOOLS_SHAPE | PIXEL_TOOL_BIT(STUDIO_BLUR) | PIXEL_TOOL_BIT(STUDIO_JUMBLE) |              \
     PIXEL_TOOL_BIT(STUDIO_SPRAY))

// a side of a cell of the grid of a sprite that has none
#define GRID_SIDE 16

// A command: its name in the catalog, the least count of its words, the bits PIXEL_COMMAND_* and its run. The run reads
// the number `what`, and thus one run can do a few commands
typedef struct
{
    const char *name;
    unsigned int least;
    unsigned int flags;
    int (*run)(const PixelCommandCfg *args);
    unsigned int what;
} PixelCommand;

// The session, the words and their count. `asking` is 1 where a person chose the command, which then asks for the words
// that it needs. `place` and `what` are those of the command
struct PixelCommandCfg
{
    Studio *studio;
    const char *name;
    const char *const *words;
    unsigned int count;
    int asking;
    unsigned int place;
    unsigned int what;
};

typedef struct
{
    const PixelCommand *command;
    unsigned int count;
} PixelCommandTable;

extern const PixelCommandTable g_pixel_file_commands;
extern const PixelCommandTable g_pixel_edit_commands;
extern const PixelCommandTable g_pixel_layer_commands;
extern const PixelCommandTable g_pixel_frame_commands;
extern const PixelCommandTable g_pixel_select_commands;
extern const PixelCommandTable g_pixel_color_commands;
extern const PixelCommandTable g_pixel_tool_commands;
extern const PixelCommandTable g_pixel_brush_commands;
extern const PixelCommandTable g_pixel_view_commands;
extern const PixelCommandTable g_pixel_macro_commands;
extern const PixelCommandTable g_pixel_window_commands;

// The stroke that waits for more points and the pixels that float go onto the sprite, and into the macro that records
void pixel_work_ended(Studio *studio);
// both given up, with nothing of them on the sprite or in the macro
void pixel_work_dropped(Studio *studio);

// The command `name` run with its words: 1 where it ran, 0 with the reason said, or REACH_NONE where the studio has no
// such command
int pixel_command_run(const PixelCommandCfg *args);
// the command at `place` among those of each table, EMBED_NULL past the last; and the place of the command `name`, the
// count of the commands for none
const PixelCommand *pixel_command_at(unsigned int place);
unsigned int pixel_command_place(const char *name);
// whether a person cannot choose the command `name` now, by its row or by its keys
int pixel_command_disabled(const Studio *studio, const char *name);
// the place of the command that chooses the tool `tool`
unsigned int pixel_tool_place(unsigned int tool);
// what the session said last as a text into `out`: 1, or 0 where it said nothing
int pixel_said_put(const Studio *studio, VerbaLinea *out);
// the name of the state of the history with the label `label`, as the menus write it, into the `room` bytes at `to`
void pixel_edit_name_put(char *to, unsigned int room, unsigned int label);
// 1 where a truth that the menus show with a mark is on (`checks` of the catalog)
int pixel_checked(const Studio *studio, const char *name);
// the number that the command `name` sets on the active tool, into `value`: 1, or 0 where it sets none
int pixel_option_number(const Studio *studio, const char *name, int *value);

// ---- for the files of the commands ----

// The word `at` as a whole number, which can have a sign, or `fallback` where the command has no such word. A word that
// is no number refuses the command
int pixel_word_number(const PixelCommandCfg *args, unsigned int at, int fallback);
// the word `at` as a color of 6 or 8 digits, or `fallback` where the command has no such word
Color pixel_word_color_read(const PixelCommandCfg *args, unsigned int at, Color fallback);
// whether each word that the command read was good. Else the studio has the reason
int pixel_words_good(const PixelCommandCfg *args);
// a new state of the history with the name of the command
PixelSprite *pixel_command_edit(const PixelCommandCfg *args);

// a new layer of the type `type` over the active one, and active then. With no name it takes the next number
int pixel_layer_made(Studio *studio, PixelSprite *sprite, unsigned int type, const char *name);
// a name for the one layer of a new sprite or of a plain image, whose file has none for it
void pixel_layer_first_named(PixelSprite *sprite);
// a sprite with no file opened, with the next number as its name. It takes the sprite over
int pixel_sprite_shown(Studio *studio, PixelSprite *sprite);
// the file `path` opened
int pixel_file_opened(Studio *studio, const char *path);

#define PIXEL_COMMANDS(table_) {(table_), EMBED_SIZEOF(table_) / EMBED_SIZEOF((table_)[0])}

#endif
