// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo.h: reddo, the skeleton editor and the game editor of reddo2d, a program with a window of its own. Tab starts it
// on the file of a tab. For a skeleton, the window holds the viewport, the tree, the Dopesheet and the Graph. For a
// game, it holds the room and the inspector. It holds no control of the IDE.
//
// The window has the chrome of tab: the lattice, the glass and the outline of the work. It also has the bar with its
// title, the controls and the mark, and the claim. The strip down the left holds the tools of reddo, and the status bar
// shows the state of the editor.
//
// Reddo opens a view of the file and runs the skeleton editor on that view. Reddo keeps the text of the view, its undo,
// and its save. Where the text of the view changes, reddo bakes its sheet again, and the editor reads that sheet.
//
// Reddo has its own catalog of commands (commands.json). Its door takes the commands of that catalog from the command
// line and from the sessions. The door of tab takes the commands of tab in the same way (reach.h).
//
// Four threads run. The window thread takes the inputs and the commands of the door, steps the editor, and draws. The
// grounds' thread paints the lattice. The baker bakes the sheet of a skeleton, and wakes the window. The pacer wakes
// the window at the next deadline of the chrome and the editor (reddo.c)
#ifndef REDDO_H
#define REDDO_H
#include "../../includes/reddo/reddo2d/psd_import.h"
#include "../../includes/reddo/window/pace.h"
#include "../../includes/reddo/window/sent.h"
#include "base/pool/pool.h"
#include "base/system_calls/command_line_base.h"
#include "base/system_calls/query_calls.h"
#include "base/system_calls/system_calls.h"
#include "game/game_editor.h"
#include "graphics/raster/raster.h"
#include "program/command_line/commands.h"
#include "program/machine/reach.h"
#include "reddo_backup.h"
#include "reddo_text.h"
#include "sheets/sheets.h"
#include "skeleton/skeleton_editor.h"
#include "text/messages/messages.h"
#include "text/text.h"
#include "view/gameview.h"
#include "view/skeletonview.h"
#include "window/block.h"
#include "window/chrome.h"
#include "window/frame.h"
#include "window/glyphs.h"
#include "window/icons.h"
#include "window/input_event.h"
#include "window/menubar.h"
#include "window/palette.h"
#include "window/pointer.h"
#include "window/preferences_view.h"
#include "window/system.h"
#include "window/tip.h"
#include "window/window_ground.h"
#include "window/work.h"

// The settings that tab gives reddo at its start: the top of the tree, and the width of the window of tab. With no top,
// reddo takes the folder that it starts in
#define REDDO_SETTING_ROOT "TABVLA_ROOT"
#define REDDO_SETTING_WIDTH "TABVLA_REDDO_WIDTH"

// The border of a window that has the focus, on a system where the program draws it. It is the border of tab
// (ui/gui/src/thread.c), as the two programs share one look
#define REDDO_BORDER_ACTIVE FORMATS_RGB(0x6bu, 0x69u, 0xd6u)

// the command of that menu that opens and closes Preferences
#define REDDO_COMMAND_PREFERENCES "reddo-preferences"
// the setting Interface animations of Spine. Off, it is the wish for less motion of the chrome
#define REDDO_KEY_ANIMATIONS "spine.interface-animations"
#define REDDO_COMMAND_CONSOLE "reddo-console"
// the command that runs the last export again, with the settings that it had
#define REDDO_COMMAND_EXPORT_AGAIN "reddo-export-again"
#define REDDO_COMMAND_PROJECT "reddo-project"
// the command that writes the view to its file
#define REDDO_COMMAND_SAVE "save"
// the command that writes a skeleton and its media into a ZIP file
#define REDDO_COMMAND_PACKAGE "package-project"
// the commands that put the Scene and the Game on show
#define REDDO_COMMAND_SCENE "reddo-scene"
#define REDDO_COMMAND_GAME "reddo-game"

// The word of the baker: the count of the bakes that the window asked for, 0 before the first. A bake of another count
// stops. The greatest value stops the last bake as reddo ends
#define REDDO_BAKER_ENDED ((embed_atomic_word_value) ~(embed_atomic_word_value)0u)

// The tools of the strip at their places. First come the two modes and the two views at the foot of animate mode.
// Then come the play, the floating Preview, the floating Weights and the window of Preferences
#define REDDO_TOOL_SETUP 0u
#define REDDO_TOOL_ANIMATE 1u
#define REDDO_TOOL_DOPESHEET 2u
#define REDDO_TOOL_GRAPH 3u
#define REDDO_TOOL_PLAY 4u
#define REDDO_TOOL_PREVIEW 5u
#define REDDO_TOOL_WEIGHTS 6u
#define REDDO_TOOL_PREFERENCES 7u
#define REDDO_TOOLS 8u

// The tools of the strip where the file is a .game, at their places. They are the light batches, the 2D profiler and
// the window of Preferences
#define REDDO_GAME_TOOL_BATCHING 0u
#define REDDO_GAME_TOOL_PROFILER 1u
#define REDDO_GAME_TOOL_PREFERENCES 2u
#define REDDO_GAME_TOOLS 3u

// the rectangles of the hit test that the caption gives way to: the titles, the open menus, the toolbar, and
// the mark in the bar
#define REDDO_HIT_CLIENTS (MENUBAR_TITLES + MENUBAR_MENU_LEVELS + 2u)

// what holds the view: nothing, a press of the left button, or a press of the right button
#define REDDO_HELD_NONE 0u
#define REDDO_HELD_LEFT 1u
#define REDDO_HELD_RIGHT 2u
#define REDDO_HELD_MIDDLE 3u

// The rate of the frames that the window draws. First the time of the last one, in nanoseconds, 0 where the next draws
// at once. Then come the start of the count of the frames of a play, and that count. Last come the frames a second, 0
// where no play has a count yet
typedef struct
{
    unsigned long long drawn_ns;
    unsigned long long from_ns;
    unsigned long long frames;
    unsigned int shown;
} ReddoRate;

// the parts of the window that a play draws at most: those of the game, or the view of a skeleton and the status bar
#define REDDO_PLAYED_PARTS 2u

// The state of reddo. First the file: the top of the tree, the path from that top, and the whole path. Then the view of
// the file, its key and its place among the views.
//
// Then the window: the largest monitor, the system window and its title. Then its rasters, the raster that it draws
// into, its frame, and the scale of the system there. Then the glyphs, the icons, the colors of reddo and the palette
// over them. Then the chrome, the menu bar, the tip of the tool that the pointer rests on, and whether the window owes
// a frame. Then Preferences and its system window, or EMBED_NULL where Preferences does not show. Then whether the
// system opens or closes that window now.
//
// Then the pointer that reddo draws over its main window. Then the pointer last sent to the surface, with its shape,
// its count of bakes and its scale (pointer.h).
//
// Then the host of the skeleton view and what holds it, and what the editor showed at the last frame. Then
// the count of presses in a row, with the time and place of the last press. Then the serial of the text last baked, and
// the count of the bakes. Then the count of the changes
// in the folder of the skeleton, which its watch writes, and that count at the last bake.
//
// Last, whether the door opened. Then comes `ended`, 1 as reddo ends, after which no other thread wakes the window.
// Then comes the word of the baker
typedef struct
{
    char root[PATH_MAX_LEN];
    const char *relative;
    char path[PATH_MAX_LEN];
    char view_key[NAME_MAX_LEN];
    // 1 while the text `view_key` is open
    int viewed;
    // the backups of the view (reddo_backup.h)
    ReddoBackup backup;
    // 1 where the file is a .game: the game editor and the game view take it, in place of the skeleton editor
    int game;
    // 1 from the frame that put the state of the Scene of the game back (reddo.c)
    int scene_begun;
    // the options of the command line: 1 until the frame that opens animate mode, and 1 where a close asks nothing
    // about unsaved changes
    int animate_waits;
    int close_unasked;
    unsigned int monitor_width;
    unsigned int monitor_height;
    // the width of the window of tab, which reddo opens at, 0 where tab gave none
    unsigned int tab_width;
    System *system;
    const char *title;
    // the frames that the window drew (reddo_pace.h), and 1 where the frame that it owes waits for Editor frame rate
    ReddoRate rate;
    int rate_waits;
    Raster *raster;
    WindowFrame frame;
    int system_scale;
    PaletteOwn palette_own;
    const Palette *palette;
    WindowChrome chrome;
    WindowMenubar menubar;
    unsigned int toolbar_pointed;
    int paused_way;
    int owed;
    // 1 where the lattice took a step that the window does not show yet. A frame that `owed` asks for shows it too
    int stepped;
    // 1 where a play moved its world, and the window does not show that yet. Only the parts of the play then draw
    int played;
    // What the pointer left and entered since the last frame, in one box: rows of the Hierarchy, titles and buttons of
    // the bar. Only that box then draws, and a whole frame draws it too
    Rect hovered;
    // the window as the last frame sent it, by which the next one sends its changes alone
    ReddoKept kept;
    // 1 from a press that ran a hotkey to its text, which the view does not take (reddo_hotkeys.c)
    int text_taken;
    WindowPreferencesView preferences_view;
    System *preferences_system;
    // the window of Preferences as its last frame sent it, which goes back as the window closes
    ReddoKept preferences_kept;
    int preferences_turning;
    Pointer pointer;
    const Pointer *pointer_sent;
    unsigned int pointer_shape_sent;
    unsigned int pointer_bakes_sent;
    int pointer_scale_sent;
    int pointer_shown_sent;
    Work work;
    unsigned int held;
    ReddoSkeletonEditorShown shown;
    unsigned int clicks;
    unsigned int clicked_button;
    int clicked_x;
    int clicked_y;
    unsigned long long double_click_deadline_ms;
    unsigned long long baked_serial;
    unsigned long long bakes;
    embed_atomic_word_value looks;
    embed_atomic_word art_changed;
    embed_atomic_word_value art_baked;
    int door;
    embed_atomic_word ended;
    embed_atomic_word baked;
} Reddo;

// The reddo of a call and a text. Then the words of a command and their count, an input of the window, and the size and
// scale of the client. Then the place of a tool on the strip. Then the rectangles that a call gives. Last whether a
// person chose the command, which then asks for its words
typedef struct
{
    Reddo *reddo;
    const char *text;
    const char *const *words;
    unsigned int count;
    const Input *input;
    unsigned int width;
    unsigned int height;
    int scale;
    unsigned int at;
    Rect *rects_out;
    int asking;
    const char **command_out;
} ReddoCfg;

// The reddo of a call that reads it and does not change it. Then a text and an input of the window. Last the rectangles
// and the command that the call gives
typedef struct
{
    const Reddo *reddo;
    const char *text;
    const Input *input;
    Rect *rects_out;
    const char **command_out;
} ReddoReadCfg;

// the tools of a strip at their places, and their count
typedef struct
{
    const Tool *tools;
    unsigned int count;
} ReddoToolSet;

// the words of the program and their count, as program_main takes them
typedef struct
{
    int count;
    char **words;
} ReddoWordsCfg;

// The word `bake`: `reddo bake <skeleton|game> <folder>` writes the sheets into the folder. The answer is the exit of
// the program (reddo_bake.c)
int reddo_baked(const ReddoWordsCfg *args);
// The word `export`: `reddo export <skeleton> <folder> json[+pack]|binary[+pack]|<settings> [--clean]` exports the
// skeleton into the folder, and a folder of skeletons one after the other. `reddo export <settings> [--clean]` takes
// both paths from the settings. The answer is the exit of the program (reddo_export.c)
int reddo_exported(const ReddoWordsCfg *args);
// The word `pack`: `reddo pack <images> <folder> <name|settings> [<name>] [--project <skeleton>]` packs the folder of
// images into the atlas of the name. The answer is the exit of the program (reddo_pack.c)
int reddo_packed(const ReddoWordsCfg *args);
// The word `package`: `reddo package <game> <out> [--player <program>] [--scales <n>[,<n>]...]` makes one file of a
// game and of all that it plays with. That is a pack, or a program with the pack in it. The answer is the exit of the
// program (reddo_game_package.c)
int reddo_game_packaged(const ReddoWordsCfg *args);

// The word `import`: `reddo import <file>... [--merge <skeleton> [--animation <name>] [--replace]]` imports the files
// of Spine and of Photoshop, or merges their animations into the skeleton. The answer is the exit of the program
// (reddo_import_words.c)
int reddo_imported(const ReddoWordsCfg *args);
// the refusal `answer` at the line `line` of the file at `path` said, 0 for no line. The answer is 0
// (reddo_import_words.c)
int reddo_file_refused(const char *path, unsigned int line, unsigned int answer);

// 1 where the file at `path` is one of another program that goes into a text of reddo (reddo_asset_text.c)
int reddo_asset_is(const char *path);
// 1 where the file at `path` is a sprite of Defold, whose end a sprite text of reddo has too. The first word of it has
// a colon or a bracket after it
int reddo_asset_sprite_is(const char *path);
// 1 where the word `word` of an export is one of those programs
int reddo_asset_word(const char *word);
// The file at `path` imported as a text beside it. 1, or 0 with the refusal said
int reddo_asset_imported(const char *path);
// The bytes of the file at `path` into `bytes`, with their count into `size`. The system pages them in as the caller
// reads them, and they take no cell of the pool. No 0 comes after them. The answer is REDDO2D_READ, and the caller
// lets them go with reddo_asset_read_ended. It can be a refusal too, with no bytes
unsigned int reddo_asset_read(const char *path, const char **bytes, unsigned long long *size);
// the `size` bytes at `bytes` that reddo_asset_read gave, let go. A write of the same file comes after this
void reddo_asset_read_ended(const char *bytes, unsigned long long size);

// An output that goes into a shadow file. A reader then has its bytes where they lie, with no cell for them. `file` is
// there while the output goes out, and `bytes` after it
typedef struct
{
    char path[PATH_MAX_LEN];
    PlatformFile *file;
    const char *bytes;
    unsigned long long size;
} ReddoShadow;

// The shadow `shadow` made, and the line that its bytes go through. EMBED_NULL is the answer where the system makes no
// file (reddo_asset_shadow.c)
VerbaLinea *reddo_shadow_begun(ReddoShadow *shadow);
// The bytes that went out, into `bytes` and `size` of `shadow`. 1, or 0 where the system did not take all of them
int reddo_shadow_read(ReddoShadow *shadow);
// The shadow let go and its file removed. A shadow with zeros, or one that is over, needs nothing
void reddo_shadow_ended(ReddoShadow *shadow);
// Each note `<line>: <text>` of `notes` said for the file at `path`. A line of 0 names no line
void reddo_asset_notes_said(const char *path, PlatformText *notes);
// The path `path` cut into its folder, `.` for none, and the name of its file. The two texts have PATH_MAX_LEN and
// REDDO2D_CHAIN_BYTES bytes. 1, or 0 for a path past its bound
int reddo_asset_path_cut(const char *path, char *folder, char *name);
// The folder `folder` as the first run-time package of RPG Maker of this run (reddo_asset_package.c). The caller keeps
// its bytes
void reddo_asset_package_set(const char *folder);
// Whether a run-time package of RPG Maker has the file `path` with the end `end`, and its path into `whole`, which
// holds PATH_MAX_LEN. The data of the project is in the folder `data`. A `path` that starts with `../` goes from the
// project, and another one goes from that folder
int reddo_asset_package_found(const char *data, const char *path, const char *end, char *whole);
// the message that an import wrote the file `file`
void reddo_asset_written(const char *file);

// What an import of DragonBones gives for its skeletons: the path of its file, the `size` bytes of that file, and the
// `length` bytes of its text
typedef struct
{
    const char *path;
    const char *bytes;
    unsigned long long size;
    const char *text;
    unsigned int length;
} ReddoArmatureCfg;
// The skeleton of each armature of the import of `args` beside its file, with the images of its texture atlas. 1, or 0
// with each refusal said (reddo_import_armature.c)
int reddo_armature_imported(const ReddoArmatureCfg *args);
// 1 where the end of the path `path` is that of a file with frames. That is a GIF, an animated PNG, a FLIC film, a file
// of Aseprite or a sprite text (reddo_import_frames.c)
int reddo_frames_is(const char *path);
// The atlas for a game from the file at `path` beside it, with its pages. 1, or 0 with the refusal said
int reddo_frames_imported(const char *path);
// The page `raster` as a PNG file into a cell, which goes into `bytes` for the caller to give back, with its size into
// `size`. The answer is REDDO2D_READ, or a refusal
unsigned int reddo_png_made(const Raster *raster, unsigned char **bytes, unsigned long long *size);
// The text at `path` exported as a file of the program `word` into the folder `folder`. `version` is the version of
// that program that the file is for, EMBED_NULL for the form of the text. 1, or 0 with the refusal said
int reddo_asset_exported(const char *path, const char *folder, const char *word, const char *version);
// The levels of the `length` bytes at `bytes`, each as a file of Tiled in the folder `folder`. The bytes are the text
// of a project of LDtk or of a room of GameMaker at `path`. `version` is the version of Tiled, as above. 1, or 0 with
// the refusal said (reddo_export_level.c)
int reddo_levels_exported(const char *path, const char *folder, const char *bytes, unsigned int length,
                          const char *version);
// The project of LDtk whose text is at `path` with the changes of its maps of Tiled in the folder `maps`, as its files
// in the folder `folder`. 1, or 0 with the refusal said (reddo_export_merge.c)
int reddo_project_merged(const char *path, const char *folder, const char *maps);
// The file of Tiled at `path` as its map text, a cell of the temporary tier with its count of bytes. 1, or 0 with the
// refusal said
int reddo_map_text_read(const char *path, char **bytes, embed_word *size);
// 1 where the name of the file at `path` is that of a JSON file of Tiled
int reddo_asset_tiled_json(const char *path);
// The `length` bytes at `bytes`, the text of a JSON file of Tiled, as a map text onto `text`, with its notes and the
// line of a refusal. The answer is REDDO2D_READ, or a refusal
unsigned int reddo_asset_tiled_put(const char *bytes, unsigned int length, PlatformText *text, PlatformText *notes,
                                   unsigned int *line);

// The word `clean`: `reddo clean <skeleton|pattern|folder>...` does Clean Up of each skeleton and saves it. The answer
// is the exit of the program (reddo_clean.c)
int reddo_cleaned(const ReddoWordsCfg *args);
// The word `mix`: `reddo mix <skeleton> <name> <animation>... [--then <animation>...]...` puts an animation into the
// skeleton that plays the others, step after step. The answer is the exit of the program (reddo_mix.c)
int reddo_mixed(const ReddoWordsCfg *args);
// The word `turn`: `reddo turn <skeleton> [<animation>]... [--yaw <degrees>]... [--pitch <degrees>]` puts the
// animations into the skeleton again from other sides. The answer is the exit of the program (reddo_turn.c)
int reddo_turned(const ReddoWordsCfg *args);
// The word `rig`: `reddo rig <sheet> <body> <skeleton> [--front <x> <y>] [--side <x> <y>] [--back <x> <y>]` puts the
// layers of a character sheet on the bones of a body. The answer is the exit of the program (reddo_rig.c)
int reddo_rigged(const ReddoWordsCfg *args);
// The word `measure`: `reddo measure <skeleton> [<animation>]... [--way <animation>] [--foot <bone>]... [--slide <n>]`
// says how well each animation moves. The answer is the exit of the program (reddo_measure.c)
int reddo_measured(const ReddoWordsCfg *args);

// The word `unpack`: `reddo unpack <atlas> <folder> [<pages>] [--unpremultiply] [--project <skeleton>]` writes each
// image of the atlas into the folder. The answer is the exit of the program (reddo_pack.c)
int reddo_unpacked(const ReddoWordsCfg *args);

// a path, a folder, the format of an export, the text for the answer, and the text for the path of images
typedef struct
{
    const char *path;
    const char *folder;
    unsigned int format;
    char *name_out;
    char *images_out;
} ReddoPathCfg;
// The name of the file at `path` with no folder and no end, into `name_out` of REDDO2D_CHAIN_BYTES bytes. 1, or 0 where
// the name is empty or does not fit (reddo_path.c)
int reddo_path_stemmed(const ReddoPathCfg *args);
// The folder of the output `path` of an export of the format `format`, into `name_out` of REDDO2D_ART_PATH bytes. The
// output of a data format is a folder. That of images is a file or the begin of each path, and its folder ends at the
// last slash. With no slash it is the folder at hand (reddo_path.c)
void reddo_path_foldered(const ReddoPathCfg *args);
// The path `path` from the folder `folder` into `name_out` of REDDO2D_ART_PATH bytes, with a `../` for each folder that
// it goes up. Both have a `/` between two names. A path with no root goes in as it is. So does a path of another drive,
// and one that does not fit (reddo_path.c)
void reddo_path_related(const ReddoPathCfg *args);
// each back slash of `path`, of PATH_MAX_LEN bytes, made a slash (reddo_path.c)
void reddo_path_slashed(char *path);
// the path `path` whole into `name_out`, from the folder `folder` where it has no root. 1, or 0 where it does not fit
int reddo_path_whole(const ReddoPathCfg *args);
// The place of the record of an import (import_record.h) into the skeleton in the folder `folder` with the images
// `path`. Its folder goes into `name_out` of REDDO2D_ART_PATH bytes. The path of the images from there, with a slash at
// its end, goes into `images_out` of REDDO2D_CHAIN_BYTES bytes. A skeleton with no images gets `./images/`.
//
// The record stands beside the skeleton. Where the folder of the images is outside of that folder, the record stands in
// it, and `images_out` is empty. Each path has slashes alone. 1, or 0 where one does not fit (reddo_path.c)
int reddo_path_recorded(const ReddoPathCfg *args);

// a file of a word: its path, then its text and its bytes as the read gives them
typedef struct
{
    const char *path;
    char **text_out;
    unsigned long long *got_out;
} ReddoFileCfg;
// The file at `path` read once into a temporary cell at its size, into `text_out` with its bytes in `got_out`. The
// answer is REDDO2D_READ, REDDO2D_UNREAD for a file that does not read, REDDO2D_TOO_LARGE past REDDO2D_FILE_BYTES, or
// REDDO2D_NO_CELL. The caller gives back the cell where it is not EMBED_NULL (reddo_bake.c)
unsigned int reddo_file_read(const ReddoFileCfg *args);

// The program on the words `words`: the window of the file, until it closes. The answer is the exit of the program
// (reddo.c)
int reddo_ran(const ReddoWordsCfg *args);

// the text `text` written to the standard error (main.c)
void reddo_said(const ReddoCfg *args);
// The refusal `text` said after the path of the file, by the message reddo.refused, with the end of a line. The answer
// is 1, the exit of a refusal (main.c)
int reddo_refused(const ReddoCfg *args);
// The `count` files at `words`, each a JSON or a binary of Spine at its path from the top of the tree, imported in
// their order. Each imports into a skeleton beside it, and the atlases beside it cut into the folder of the art. A file
// that does not import does not stop the next one, and its atlases cut too.
//
// A file of the last import that a person changed stays, and the new one goes beside it. Then reddo starts on the first
// skeleton that went. 1 where each file went, or 0 with each reason shown (reddo_import_file.c)
int reddo_import_files(const ReddoCfg *args);
// The file `path` imported in the same way, with no window, a PSD with the settings `psd` where they are not
// EMBED_NULL. 1, or 0 with each reason said (reddo_import_file.c)
int reddo_import_alone(Reddo *reddo, const char *path, const Reddo2dPsdSettings *psd);
// The text of the skeleton that the JSON or the binary `path` imports as, onto `text_out`, with no file written. 1, or
// 0 with the reason said (reddo_import_file.c)
int reddo_import_text(Reddo *reddo, const char *path, PlatformText *text_out);
// The option `word` of Import PSD with the word `value` after it put into `settings`. The answer is the count of the
// words that the option takes. It is 0 for a word that is no option, and 3 for a value that does not read
// (reddo_import_file.c)
unsigned int reddo_import_option(const char *word, const char *value, Reddo2dPsdSettings *settings);
// The files at `words`, each a PSD at its path from the top of the tree, imported in the same way (psd_import.h). The
// options after them are `--scale <number>`, `--pad <pixels>`, `--no-trim`, and `--hidden` for the layers that do not
// show. `--delete` deletes the images of the last import that this one does not write.
//
// With `--into` the import goes into the skeleton of the view, and `--replace` replaces the attachments that it has.
// The answer is that of the call above
int reddo_import_psds(const ReddoCfg *args);
// The PSD file at the whole path `path` imported with `settings`, for the pane Import PSD. A file outside the tree is a
// refusal. 1, or 0 with each reason shown (reddo_import.c)
int reddo_import_chosen(const char *path, const Reddo2dPsdSettings *settings);
// The file `text`, a path from the top of the tree, opened. A game or a skeleton opens in an reddo of its own, and
// another file opens in the window of tab. Tab starts where no window of it is open on the tree. 1, or 0 with the
// reason shown (reddo.c)
int reddo_file_opened(const ReddoCfg *args);

#endif
