// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_options_test.c: the View Options of the Scene of reddo, on a tree of its own. The light of the Scene goes off
// and on, and the game keeps its lights. The switch of the eyes shows what they hide, with their count. The gizmos go
// off together or by their kind, and one that does not show takes no press. The button of an isolation ends it.
//
// The state of the Scene goes out as a text. The editor of the same game takes it back after a close
#include "../../../../../includes/reddo/icon/reddo_icons.h"
#include "../../../../../ui/reddo/game/game_editor.h"
#include "../../../../../ui/reddo/game/game_hierarchy.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/reddo_text.h"
#include "../../../../../ui/reddo/view/gameview.h"
#include "../../../../../ui/reddo/view/gameview_options.h"
#include "../../../../../ui/reddo/view/gameview_tool.h"
#include "../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_pool_check.h"
#include "memoria_operor/memoria_operor.h"
#include "window/block.h"
#include "window/icons.h"
#include "window/input_event.h"

// The editor of the check gives no text of reddo, and thus a text is a failure
void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

// The editor of the check refuses nothing of reddo, and thus a refusal is a failure. The answer is 1, as main.c gives
// it
int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// A room whose one light gives half of each color. The hero is at the middle, and it carries a light at its right. The
// crate is at the left of it, and its skeleton gives it a box of the collisions
#define HERO_X 160
#define HERO_Y 90
#define CRATE_X 60
static const char s_game[] = "game options\n"
                             "view 320 180\n"
                             "atlas dot dot.skeleton\n"
                             "atlas box box.skeleton\n"
                             "light sun global color ffffff intensity 0.5\n"
                             "light lamp spot color ffffff outer_radius 4 intensity 0.1\n"
                             "object hero sprite_index dot.dot.move light lamp light_x 40\n"
                             "object crate sprite_index box.box.move\n"
                             "instance hero 160 90\n"
                             "instance crate 60 90\n";

// the instances of the game, in their order
#define HERO 0u
#define CRATE 1u

// a red square of eight units round its root, and an animation that holds it still
static const char s_skeleton[] = "skeleton dot\n"
                                 "x -8\n"
                                 "y -8\n"
                                 "size 16 16\n"
                                 "fps 2\n"
                                 "bone root\n"
                                 "slot root.body attachment square\n"
                                 "skin default\n"
                                 "attachment root.body.square region\n"
                                 "rect -4 -4 8 8 color ff0000ff\n"
                                 "end\n"
                                 "end\n"
                                 "animation move\n"
                                 "time 0\n"
                                 "root.translate(px 0 0)\n"
                                 "end\n";

// the same square, with a box of the collisions that goes 8 units each way from its root
static const char s_boxed[] = "skeleton box\n"
                              "x -8\n"
                              "y -8\n"
                              "size 16 16\n"
                              "fps 2\n"
                              "bone root\n"
                              "slot root.box attachment bounds\n"
                              "slot root.body attachment square\n"
                              "skin default\n"
                              "attachment root.box.bounds boundingbox\n"
                              "vertices -8 -8 8 -8 8 8 -8 8\n"
                              "end\n"
                              "attachment root.body.square region\n"
                              "rect -4 -4 8 8 color ff0000ff\n"
                              "end\n"
                              "end\n"
                              "animation move\n"
                              "time 0\n"
                              "root.translate(px 0 0)\n"
                              "end\n";

// what each part of the check reads: the view with its frame and its raster, and the file of the game
typedef struct
{
    Work work;
    WindowFrame frame;
    Raster raster;
    const Palette *palette;
    char key[NAME_MAX_LEN];
    char path[PATH_MAX_LEN];
} Check;

static Check s_check;
static char s_root[PATH_MAX_LEN];

// the icons of the overlays

// the file `relative` of the tree written with `text`
static void file_written(const char *relative, const char *text)
{
    char path[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = relative, .joined = path);
    check_that(EMBED_CALL(query_path_bytes_size_internal.file_write, QueryPathBytesSizeCtx, .path = path, .bytes = text,
                          .size = cellul.len(&(CatenaFinitaCfg){.src = text, .cap = 1ULL << 20u})),
               relative);
}

// the place of the frame in the window, with the editor into `shown`
static Rect frame_place(ReddoGameEditorShown *shown)
{
    const WorkCfg laid = {.frame = &s_check.frame, .rect = s_check.frame.editor};
    return gameview_laid(&laid, shown);
}

// what the editor shows for the middle of the view, which also puts the camera to work
static ReddoGameEditorShown shown_read(void)
{
    ReddoGameEditorShown shown;
    (void)frame_place(&shown);
    return shown;
}

// the event of the pointer at `x`, `y` of the window
static WorkCfg pointer_at(int x, int y)
{
    WorkCfg event = {.work = &s_check.work, .frame = &s_check.frame, .x = x, .y = y, .clicks = 1u};
    event.index =
        EMBED_CALL(window_work.hit, WorkCfg, .work_read = &s_check.work, .frame = &s_check.frame, .x = x, .y = y);
    return event;
}

// the step of the editor, which reads a changed text and draws what an input changed
static void stepped(void)
{
    (void)EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = s_check.key, .path = s_check.path);
}

// the rectangle of the control `at` of View Options in the window
static Rect control_rect(unsigned int at)
{
    const WorkCfg laid = {.frame = &s_check.frame, .rect = s_check.frame.editor};
    ReddoGameEditorShown shown;
    const Rect place = frame_place(&shown);
    Rect rects[REDDO_GAMEVIEW_OPTIONS_CONTROLS];
    // the Scene covers the whole body of the middle, and the sides of a frame are far inside an int
    EMBED_CALL(gameview_options.laid, GameviewOptionsCfg, .work = &laid,
               .panel = {place.x, place.y, (int)shown.width, (int)shown.height}, .rects_out = rects);
    return rects[at];
}

// a press on the control `at` of View Options, and the step after it
static void control_pressed(unsigned int at)
{
    const Rect rect = control_rect(at);
    const WorkCfg press = pointer_at(rect.x + (rect.width / 2), rect.y + (rect.height / 2));
    check_that((rect.width != 0) && (press.index == REDDO_GAMEVIEW_OPTIONS + at),
               "a control of View Options takes a press");
    (void)window_work.press(&press);
    window_work.released(&press);
    stepped();
}

// the raster cleared and the view drawn over it
static void drawn(void)
{
    memor.set(&(MemoriaCfg){.dst = s_check.raster.pixels,
                            .val = 0,
                            .bytes = (embed_word)s_check.raster.width * s_check.raster.height * EMBED_SIZEOF(Color)});
    EMBED_CALL(window_work.draw, WorkCfg, .work_read = &s_check.work, .frame = &s_check.frame,
               .raster = &s_check.raster, .palette = s_check.palette);
}

// the pixel of the window at `across`, `down` pixels of it from the place `x`, `y` of the room, after a draw
static Color pixel_at(int x, int y, int across, int down)
{
    drawn();
    ReddoGameEditorShown shown;
    const Rect place = frame_place(&shown);
    // the scale of a frame is a small whole number
    const int scale = (int)shown.scale;
    const int column = place.x + shown.view.x + (x * scale) + across;
    const int row = place.y + shown.view.y + (y * scale) + down;
    // the places of the check are inside the raster, and thus not negative
    return s_check.raster.pixels[((unsigned int)row * s_check.raster.width) + (unsigned int)column];
}

// the red of the sprite of the crate, off the square of its handle and off the lines of the grid
static unsigned int crate_red(void)
{
    return (pixel_at(CRATE_X, HERO_Y, 9, 9) >> 16u) & 0xffu;
}

// 1 where the square of a handle at `x`, `y` of the room has its top left corner, `side` pixels wide
static int squared(int x, int y, int side)
{
    const Color color = pixel_at(x, y, -(side / 2), -(side / 2));
    return (color == s_check.palette->link) || (color == s_check.palette->signal);
}

// the light of the Scene off and on again
static void lit_checked(void)
{
    const unsigned int lit = crate_red();
    check_that((lit > 100u) && (lit < 160u), "the light of the room gives half of the red");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_LIT);
    check_that(crate_red() == 255u, "with the light of the Scene off a sprite has its own colors");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_LIT);
    check_that(crate_red() == lit, "the light goes on again");
}

// the switch of the eyes
static void eyes_checked(void)
{
    ReddoGameTreeRow row = {0};
    unsigned int at = 0u;
    while (EMBED_CALL(reddo_game_tree.row, ReddoGameTreeCfg, .at = at, .row_out = &row) &&
           ((row.kind != REDDO_GAME_TREE_INSTANCE) || (row.index != CRATE)))
    {
        at += 1u;
    }
    EMBED_CALL(reddo_scene_visibility.eyed, ReddoGameEditorCfg, .index = at, .every = 1);
    stepped();
    check_that(crate_red() < 100u, "the eye hides the crate");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_EYES);
    check_that(crate_red() > 100u, "the switch of the eyes shows it");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_EYES);
    check_that(crate_red() < 100u, "and hides it again");
    EMBED_CALL(reddo_scene_visibility.eyed, ReddoGameEditorCfg, .index = at, .every = 1);
    stepped();
}

// the gizmos off together, and then the kinds of the panel
static void gizmos_checked(void)
{
    check_that(squared(CRATE_X, HERO_Y, REDDO_GAME_EDITOR_GRIP) &&
                   squared(HERO_X + 40, HERO_Y, REDDO_GAME_EDITOR_GRIP / 2),
               "the handles and the place of a light show at first");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_GIZMOS);
    check_that(!squared(CRATE_X, HERO_Y, REDDO_GAME_EDITOR_GRIP) &&
                   !squared(HERO_X + 40, HERO_Y, REDDO_GAME_EDITOR_GRIP / 2),
               "with the gizmos off none of them shows");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_GIZMOS);
    check_that(control_rect(REDDO_GAMEVIEW_OPTIONS_KINDS).width == 0, "the panel is closed at first");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_OPEN);
    // the kinds of the panel are in the order of the options
    control_pressed(REDDO_GAMEVIEW_OPTIONS_KINDS + (REDDO_OPTION_LIGHTS - REDDO_OPTION_INSTANCES));
    check_that(squared(CRATE_X, HERO_Y, REDDO_GAME_EDITOR_GRIP) &&
                   !squared(HERO_X + 40, HERO_Y, REDDO_GAME_EDITOR_GRIP / 2),
               "a kind goes off alone");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_KINDS + (REDDO_OPTION_LIGHTS - REDDO_OPTION_INSTANCES));
    control_pressed(REDDO_GAMEVIEW_OPTIONS_KINDS);
    check_that(!squared(CRATE_X, HERO_Y, REDDO_GAME_EDITOR_GRIP) &&
                   squared(HERO_X + 40, HERO_Y, REDDO_GAME_EDITOR_GRIP / 2),
               "and so does another");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_KINDS);
    // the box of the collisions of the crate goes 8 pixels each way from its place
    const Color boxed = pixel_at(CRATE_X + 8, HERO_Y, 0, 0);
    control_pressed(REDDO_GAMEVIEW_OPTIONS_KINDS + (REDDO_OPTION_COLLIDERS - REDDO_OPTION_INSTANCES));
    check_that((boxed == s_check.palette->note) && (pixel_at(CRATE_X + 8, HERO_Y, 0, 0) != boxed),
               "the box of the collisions goes off with its kind");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_KINDS + (REDDO_OPTION_COLLIDERS - REDDO_OPTION_INSTANCES));
    control_pressed(REDDO_GAMEVIEW_OPTIONS_OPEN);
}

// A drag of `across` pixels from the axis of Move of the hero. 1 where it changed the text
static int axis_dragged(int across)
{
    ReddoGameEditorShown shown;
    const Rect place = frame_place(&shown);
    ReddoGameEditorHandle handle = {0};
    (void)EMBED_CALL(reddo_game_editor.handle, ReddoGameEditorCfg, .index = HERO, .handle_out = &handle);
    const int x = place.x + handle.x + (REDDO_GAMEVIEW_TOOL_AXIS / 2);
    const WorkCfg press = pointer_at(x, place.y + handle.y);
    (void)window_work.press(&press);
    const WorkCfg move = pointer_at(x + across, place.y + handle.y);
    const int edited = window_work.moved(&move) == WORK_EDITED;
    window_work.released(&move);
    stepped();
    return edited;
}

// a gizmo that does not show takes no press
static void press_checked(void)
{
    ReddoGameEditorShown shown;
    const Rect place = frame_place(&shown);
    ReddoGameEditorHandle handle = {0};
    (void)EMBED_CALL(reddo_game_editor.handle, ReddoGameEditorCfg, .index = HERO, .handle_out = &handle);
    const WorkCfg press = pointer_at(place.x + handle.x, place.y + handle.y);
    (void)window_work.press(&press);
    window_work.released(&press);
    (void)frame_place(&shown);
    check_that(shown.selected == HERO, "a press on a handle selects its instance");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_GIZMOS);
    check_that(!axis_dragged(60), "a drag where the axis of a tool stood moves nothing with the gizmos off");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_GIZMOS);
    (void)window_work.press(&press);
    window_work.released(&press);
    check_that(axis_dragged(60), "the axis moves the instance again");
}

// the button that ends an isolation, which shows while one runs
static void isolated_checked(void)
{
    check_that(control_rect(REDDO_GAMEVIEW_OPTIONS_EXIT).width == 0, "with no isolation its button does not show");
    EMBED_CALL(reddo_scene_visibility.isolated, ReddoGameEditorCfg, .key = EMBED_NULL);
    stepped();
    check_that(crate_red() < 100u, "the isolation of the hero hides the crate");
    control_pressed(REDDO_GAMEVIEW_OPTIONS_EXIT);
    check_that((crate_red() > 100u) && (control_rect(REDDO_GAMEVIEW_OPTIONS_EXIT).width == 0),
               "its button ends it, and then goes");
}

// the state of the Scene into the `capacity` bytes at `out`. Its bytes, or 0 where the editor shows no game
static unsigned int state_written(char *out, embed_word capacity)
{
    VerbaLinea line = mmgr_line_over(out, capacity);
    const int written = EMBED_CALL(reddo_scene_state.written, ReddoSceneStateCfg, .out = &line);
    // the text of the check is a few hundred bytes
    return written ? (unsigned int)mmgr_line_finish(&line) : 0u;
}

// whether the `length` bytes at `text` are those of `other`
static int state_same(const char *text, unsigned int length, const char *other, unsigned int other_length)
{
    return (length == other_length) &&
           (memor.cmp(&(MemoriaCfg){.src = text, .other = other, .bytes = (embed_word)length}) == 0);
}

// The state changed in each of its parts, then put back after a close and an open
static void state_checked(void)
{
    static char s_first[4096];
    static char s_changed[4096];
    static char s_again[4096];
    const unsigned int first = state_written(s_first, EMBED_SIZEOF(s_first));
    check_that((first != 0u) && (first < EMBED_CALL(reddo_scene_state.room, ReddoSceneStateCfg, .length = 0u)),
               "the state of the Scene is a text inside its room");
    EMBED_CALL(reddo_scene_tool.used, ReddoSceneToolCfg, .tool = REDDO_SCENE_TOOL_SCALE);
    EMBED_CALL(reddo_scene_tool.globalizing, ReddoSceneToolCfg, .tool = 0u);
    EMBED_CALL(reddo_game_camera.panned, ReddoGameEditorCfg, .x = 48, .y = -32);
    EMBED_CALL(reddo_scene_snap.switched, ReddoSceneSnapCfg, .at = REDDO_SNAP_GRIDDED);
    EMBED_CALL(reddo_scene_snap.valued, ReddoSceneSnapCfg, .at = REDDO_SNAP_ANGLE, .value = 22.5);
    EMBED_CALL(reddo_scene_options.switched, ReddoSceneOptionsCfg, .at = REDDO_OPTION_BONES);
    // the row 2 is the hero, with its light under it
    EMBED_CALL(reddo_scene_visibility.eyed, ReddoGameEditorCfg, .index = 2u, .every = 1);
    EMBED_CALL(reddo_game_tree.handed, ReddoGameTreeCfg, .at = 4u, .every = 1);
    EMBED_CALL(reddo_game_tree.turned, ReddoGameTreeCfg, .at = 2u);
    (void)shown_read();
    stepped();
    const unsigned int changed = state_written(s_changed, EMBED_SIZEOF(s_changed));
    check_that((changed != 0u) && !state_same(s_first, first, s_changed, changed), "each part changes the text");

    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = s_check.key);
    check_that((state_written(s_again, EMBED_SIZEOF(s_again)) == 0u) &&
                   !EMBED_CALL(reddo_scene_state.read, ReddoSceneStateCfg, .text = s_changed, .length = changed),
               "with no game there is no state");
    check_that(EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = s_check.key) != 0,
               "the editor opens again");
    stepped();
    (void)shown_read();
    check_that(EMBED_CALL(reddo_scene_state.read, ReddoSceneStateCfg, .text = s_first, .length = first) &&
                   EMBED_CALL(reddo_scene_state.read, ReddoSceneStateCfg, .text = s_changed, .length = changed),
               "the editor takes a state");
    (void)shown_read();
    stepped();
    check_that(state_same(s_changed, changed, s_again, state_written(s_again, EMBED_SIZEOF(s_again))),
               "the state comes back whole, with the eye, the hand and the arrow of its rows");
    ReddoGameTreeRow row = {0};
    (void)EMBED_CALL(reddo_game_tree.row, ReddoGameTreeCfg, .at = 2u, .row_out = &row);
    check_that((row.kind == REDDO_GAME_TREE_INSTANCE) && (row.index == HERO) && (row.hidden == 1u) &&
                   (row.closed == 1u) &&
                   (EMBED_CALL(reddo_scene_tool.picked, ReddoSceneToolCfg, .tool = 0u) == REDDO_SCENE_TOOL_SCALE),
               "the row and the tool have it");
    static const char s_broken[] = "tool nine\ncamera 1 2\nrow 99 12\nrow 4 x\noptions 1\n\nmoon 1 2 3\n";
    check_that(EMBED_CALL(reddo_scene_state.read, ReddoSceneStateCfg, .text = s_broken,
                          .length = EMBED_SIZEOF(s_broken) - 1u) &&
                   (EMBED_CALL(reddo_scene_tool.picked, ReddoSceneToolCfg, .tool = 0u) == REDDO_SCENE_TOOL_SCALE),
               "a line that does not read changes nothing");
    static const char s_few[] = "options 0\n";
    static const char s_many[] = "options 1 0 0 0 0 0 0 0 0 0 0 0\n";
    const int read =
        EMBED_CALL(reddo_scene_state.read, ReddoSceneStateCfg, .text = s_few, .length = EMBED_SIZEOF(s_few) - 1u);
    check_that(read && !EMBED_CALL(reddo_scene_options.on, ReddoSceneOptionsCfg, .at = REDDO_OPTION_LIT) &&
                   EMBED_CALL(reddo_scene_options.on, ReddoSceneOptionsCfg, .at = REDDO_OPTION_GIZMOS) &&
                   EMBED_CALL(reddo_scene_options.on, ReddoSceneOptionsCfg, .at = REDDO_OPTION_OUTLINE),
               "a line of options with one number changes one option");
    check_that(
        EMBED_CALL(reddo_scene_state.read, ReddoSceneStateCfg, .text = s_many, .length = EMBED_SIZEOF(s_many) - 1u) &&
            !EMBED_CALL(reddo_scene_options.on, ReddoSceneOptionsCfg, .at = REDDO_OPTION_LIT) &&
            EMBED_CALL(reddo_scene_options.on, ReddoSceneOptionsCfg, .at = REDDO_OPTION_GIZMOS),
        "a line with more numbers than the options changes none");
    EMBED_CALL(reddo_scene_options.switched, ReddoSceneOptionsCfg, .at = REDDO_OPTION_LIT);
}

// the overlay goes under Grid and Snap where the Scene is not wide enough for both
static void narrow_checked(void)
{
    const int wide = control_rect(REDDO_GAMEVIEW_OPTIONS_LIT).y;
    EMBED_CALL(frame_scale.layout, FrameScaleCfg, .frame = &s_check.frame, .width = 1240u, .height = 920u,
               .scale = 100);
    const Rect rect = control_rect(REDDO_GAMEVIEW_OPTIONS_LIT);
    check_that((rect.width != 0) && (rect.y == (wide + REDDO_GAMEVIEW_TOOL_BUTTON + REDDO_GAMEVIEW_PAD)),
               "a narrow Scene has View Options one line down");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_that(EMBED_CALL(window_block_size.init, BlockSizeCfg, .pages = window_block_pages(),
                          .width = CHECK_MONITOR_WIDTH, .height = CHECK_MONITOR_HEIGHT),
               "the block is reserved for the monitor");
    char error_text[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(error_text, EMBED_SIZEOF(error_text));
    // the catalog read first, as main.c reads it
    if (!EMBED_CALL(command_line_commands.read, CommandsCfg, .err_msg = &why) ||
        !EMBED_CALL(window_glyphs.init, GlyphsCfg, .faces = window_glyph_faces(), .err_msg = &why))
    {
        (void)mmgr_line_finish(&why);
        check_that(0, error_text);
        return check_ended();
    }
    s_check.palette = EMBED_CALL(palette_scheme.palette, PaletteCfg, .scheme = SCHEME_DARK);
    EMBED_CALL(window_icons.init, IconsCfg, .shapes = reddo_icons, .shapes_count = REDDO_ICONS_COUNT);
    check_that(EMBED_CALL(block_raster.init, BlockRasterCfg, .raster = &s_check.raster, .width = 1840u, .height = 920u),
               "the raster is taken");
    EMBED_CALL(frame_scale.layout, FrameScaleCfg, .frame = &s_check.frame, .width = 1840u, .height = 920u,
               .scale = 100);
    check_folder("game_options_tree", s_root);
    char room[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room", .joined = room);
    (void)EMBED_CALL(query_folder_context_internal.folder_init, QueryFolderContextCtx, .folder = room);
    file_written("room/options.game", s_game);
    file_written("room/dot.skeleton", s_skeleton);
    file_written("room/box.skeleton", s_boxed);
    check_that(EMBED_CALL(reddo_text.opened, ReddoTextCfg, .root = s_root, .path = "room/options.game",
                          .key_out = s_check.key, .err_msg = &why),
               "the view of the game opens");
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room/options.game",
               .joined = s_check.path);
    check_that(EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = s_check.key) &&
                   EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = s_check.key, .path = s_check.path),
               "the editor opens and reads the game");
    EMBED_CALL(window_work.init, WorkCfg, .work = &s_check.work);
    EMBED_CALL(window_work.open, WorkCfg, .work = &s_check.work, .table = reddo_gameview_work_table(),
               .frame = &s_check.frame);
    lit_checked();
    eyes_checked();
    gizmos_checked();
    press_checked();
    isolated_checked();
    narrow_checked();
    state_checked();
    return check_ended();
}
