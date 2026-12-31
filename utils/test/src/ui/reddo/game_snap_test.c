// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_snap_test.c: Grid and Snap of the Scene of reddo, on a tree of its own. The grid starts at its size and shows
// its lines. A drag of a tool goes to the grid or by the increments, by the switches of the overlay and by Control. The
// fields take a number, and the commands of the menu move the grid and the instance
#include "../../../../../includes/reddo/icon/reddo_icons.h"
#include "../../../../../ui/reddo/game/game_editor.h"
#include "../../../../../ui/reddo/reddo.c"
#include "../../../../../ui/reddo/reddo_text.h"
#include "../../../../../ui/reddo/view/gameview.h"
#include "../../../../../ui/reddo/view/gameview_snap.h"
#include "../../../../../ui/reddo/view/gameview_tool.h"
#include "../../../../../ui/reddo/view/viewpanels.h"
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

// The room and its view. The hero is at its middle with no key, and the crate has a turn of 90 degrees and a scale of 2
// across on its line. The sprite of the box has its origin at its top left
#define HERO_X 160
#define HERO_Y 90
static const char s_game[] = "game snap\n"
                             "view 320 180\n"
                             "atlas dot dot.skeleton\n"
                             "atlas side side.skeleton\n"
                             "light sun global\n"
                             "object hero sprite_index dot.dot.move image_yscale 2\n"
                             "object crate sprite_index dot.dot.move\n"
                             "object none\n"
                             "object flag sprite_index side.side.move\n"
                             "instance hero 160 90\n"
                             "instance crate 60 40  image_angle 90 depth 3 image_xscale 2\n"
                             "instance none 260 140\n"
                             "instance flag 100 140\n";

// the instances of the game, in their order
#define HERO 0u
#define CRATE 1u
#define EMPTY 2u
#define FLAG 3u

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

// the same square at the right of its root
static const char s_side[] = "skeleton side\n"
                             "x -8\n"
                             "y -8\n"
                             "size 16 16\n"
                             "fps 2\n"
                             "bone root\n"
                             "slot root.body attachment square\n"
                             "skin default\n"
                             "attachment root.body.square region\n"
                             "rect 0 -4 8 8 color ff0000ff\n"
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

// what the editor shows for the middle of the view
static ReddoGameEditorShown shown_read(void)
{
    ReddoGameEditorShown shown;
    const WorkCfg work = {.frame = &s_check.frame, .rect = s_check.frame.editor};
    (void)gameview_laid(&work, &shown);
    return shown;
}

// the event of the pointer at `x`, `y` of the frame with the modifiers `mods`
static WorkCfg pointer_at(int x, int y, unsigned int mods)
{
    ReddoGameEditorShown shown;
    const WorkCfg laid = {.frame = &s_check.frame, .rect = s_check.frame.editor};
    const Rect place = gameview_laid(&laid, &shown);
    WorkCfg event = {
        .work = &s_check.work, .frame = &s_check.frame, .x = place.x + x, .y = place.y + y, .clicks = 1u, .mods = mods};
    event.index = EMBED_CALL(window_work.hit, WorkCfg, .work_read = &s_check.work, .frame = &s_check.frame,
                             .x = event.x, .y = event.y);
    return event;
}

// the step of the editor, which reads a changed text
static void stepped(void)
{
    (void)EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = s_check.key, .path = s_check.path);
}

// A drag of the left button with `mods` from `x0`, `y0` of the frame to `x1`, `y1`, through the middle of the two. The
// step between two moves reads the text, as the window does. 1 where the last move changed the text
static int dragged(int x0, int y0, int x1, int y1, unsigned int mods)
{
    const WorkCfg press = pointer_at(x0, y0, mods);
    (void)window_work.press(&press);
    const WorkCfg half = pointer_at((x0 + x1) / 2, (y0 + y1) / 2, mods);
    const int began = window_work.moved(&half) == WORK_EDITED;
    stepped();
    const WorkCfg move = pointer_at(x1, y1, mods);
    // a snap can reach its last value at the half of the drag
    const int edited = window_work.moved(&move) == WORK_EDITED;
    window_work.released(&move);
    stepped();
    return began || edited;
}

// the text of a view copied into the text of the context, cut at its room
static void text_copied(const EachTextLengthCfg *args)
{
    // Explicit cast reads the context as the text of the check
    char *const out = (char *)args->context;
    const embed_word bytes = (args->length < 1023ULL) ? (embed_word)args->length : 1023u;
    memor.cpy(&(MemoriaCfg){.dst = out, .src = args->text, .bytes = bytes});
    out[bytes] = '\0';
}

// whether the text of the view holds `line`
static int view_holds(const char *line)
{
    char text[1024] = {0};
    (void)EMBED_CALL(reddo_text.whole, ReddoTextCfg, .key = s_check.key, .each = text_copied, .context = text);
    const embed_word length = cellul.len(&(CatenaFinitaCfg){.src = line, .cap = EMBED_SIZEOF(text)});
    return cellul.has(&(CatenaFinitaCfg){
        .src = text, .cap = EMBED_SIZEOF(text), .other = line, .other_cap = length + 1u, .other_len = length});
}

// one undo of the view, and the step after it. 1 where the text is the game of the check again
static int undone(void)
{
    char why[ERR_MSG_MAX_LEN];
    VerbaLinea err_msg = mmgr_line_over(why, EMBED_SIZEOF(why));
    const int taken =
        EMBED_CALL(reddo_text.stepped, ReddoTextCfg, .key = s_check.key, .name = "undo", .err_msg = &err_msg);
    stepped();
    return taken && view_holds(s_game);
}

// the key `name` to the view. 1 where the view took it
static int key_sent(const char *name)
{
    return EMBED_CALL(window_work.key, WorkCfg, .work = &s_check.work, .frame = &s_check.frame, .name = name) ==
           (int)WORK_TAKEN;
}

// the handle of the instance `index` on the frame
static ReddoGameEditorHandle handle_read(unsigned int index)
{
    ReddoGameEditorHandle handle = {0};
    (void)EMBED_CALL(reddo_game_editor.handle, ReddoGameEditorCfg, .index = index, .handle_out = &handle);
    return handle;
}

// the instance `index` selected by a press on its handle
static void selected(unsigned int index)
{
    const ReddoGameEditorHandle handle = handle_read(index);
    const WorkCfg press = pointer_at(handle.x, handle.y, 0u);
    (void)window_work.press(&press);
    window_work.released(&press);
    check_that(shown_read().selected == index, "a press on a handle selects its instance");
}

// the gizmo of the selection. A gizmo of no tool where none shows
static ReddoSceneGizmo gizmo_read(void)
{
    ReddoSceneGizmo gizmo = {.tool = REDDO_SCENE_TOOLS};
    return EMBED_CALL(reddo_scene_tool.gizmo, ReddoSceneToolCfg, .size = REDDO_GAMEVIEW_TOOL_AXIS, .gizmo_out = &gizmo)
               ? gizmo
               : (ReddoSceneGizmo){.tool = REDDO_SCENE_TOOLS};
}

// the pixels of the window for `pixels` pixels of the room
static int room_pixels(int pixels)
{
    // the scale of a frame is a small whole number
    return pixels * (int)shown_read().scale;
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

// the switches and the values of Grid and Snap
static ReddoSceneSnap snap_read(void)
{
    ReddoSceneSnap snap;
    EMBED_CALL(reddo_scene_snap.read, ReddoSceneSnapCfg, .snap_out = &snap);
    return snap;
}

// the rectangle of the control `at` of Grid and Snap in the window
static Rect control_rect(unsigned int at)
{
    WorkCfg laid = {.frame = &s_check.frame, .rect = s_check.frame.editor};
    ReddoGameEditorShown shown;
    // the Scene covers the whole body of the middle, and thus the frame begins at the corner of the body
    const Rect place = gameview_laid(&laid, &shown);
    Rect rects[REDDO_GAMEVIEW_SNAP_CONTROLS];
    // the sides of a frame are far inside an int
    EMBED_CALL(gameview_snap.laid, GameviewSnapCfg, .work = &laid,
               .panel = {place.x, place.y, (int)shown.width, (int)shown.height}, .rects_out = rects);
    return rects[at];
}

// a press on the control `at` of Grid and Snap
static void control_pressed(unsigned int at)
{
    const Rect rect = control_rect(at);
    const WorkCfg laid = {.frame = &s_check.frame, .rect = s_check.frame.editor};
    ReddoGameEditorShown shown;
    const Rect place = gameview_laid(&laid, &shown);
    const WorkCfg press = pointer_at(rect.x + (rect.width / 2) - place.x, rect.y + (rect.height / 2) - place.y, 0u);
    check_that((rect.width != 0) && (press.index == REDDO_GAMEVIEW_SNAPS + at),
               "a control of Grid and Snap takes a press");
    (void)window_work.press(&press);
    window_work.released(&press);
}

// the number `text` typed in the field of the control `at` in place of its number, then the key `name`
static void number_typed(unsigned int at, const char *text, const char *name)
{
    control_pressed(at);
    for (unsigned int byte = 0u; byte < 24u; byte += 1u)
    {
        (void)key_sent("Backspace");
    }
    (void)EMBED_CALL(window_work.text, WorkCfg, .work = &s_check.work, .frame = &s_check.frame, .text = text,
                     .length = cellul.len(&(CatenaFinitaCfg){.src = text, .cap = 64u}));
    (void)key_sent(name);
}

// the command `name` run, as the menu or its key runs it. 1 where it ran
static int command_run(const char *name)
{
    const int ran = EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = &s_reddo, .text = name) == 1;
    stepped();
    return ran;
}

// 1 where `one` and `other` are the same to a thousandth
static int same(double one, double other)
{
    return ((one - other) < 0.001) && ((other - one) < 0.001);
}

// The grid of a game with no map starts at 16 pixels, and the increment of Move at half of it. Each snap starts off
static void begun_checked(void)
{
    ReddoSceneGrid grid = {0};
    check_that(EMBED_CALL(reddo_scene_snap.grid, ReddoSceneSnapCfg, .grid_out = &grid) != 0, "the grid shows at first");
    const ReddoSceneSnap snap = snap_read();
    check_that(same(snap.value[REDDO_SNAP_GRID_X], 16.0) && same(snap.value[REDDO_SNAP_GRID_Y], 16.0) &&
                   same(snap.value[REDDO_SNAP_STEP_X], 8.0) && same(snap.value[REDDO_SNAP_ANGLE], 15.0) &&
                   !snap.on[REDDO_SNAP_GRIDDED] && !snap.on[REDDO_SNAP_STEPPED] && !snap.on[REDDO_SNAP_TURNED] &&
                   !snap.on[REDDO_SNAP_SCALED],
               "the grid starts at 16 pixels with an increment of 8, and each snap is off");
    const ReddoGameEditorShown shown = shown_read();
    check_that(same(grid.across[0], (double)room_pixels(16)) && same(grid.across[1], 0.0) &&
                   same(grid.down[1], (double)room_pixels(16)) && same(grid.x, (double)shown.view.x) &&
                   same(grid.y, (double)shown.view.y),
               "a line of the grid is at each 16 pixels from the corner of the room");
}

// the pixel of the window at `x`, `y`
static Color pixel_at(int x, int y)
{
    // the places of the check are inside the raster, and thus not negative
    return s_check.raster.pixels[((unsigned int)y * s_check.raster.width) + (unsigned int)x];
}

// The lines draw over the Scene, and the switch of the overlay takes them off. A line that is too near to the next one
// does not draw
static void lines_checked(void)
{
    const WorkCfg laid = {.frame = &s_check.frame, .rect = s_check.frame.editor};
    ReddoGameEditorShown shown;
    const Rect place = gameview_laid(&laid, &shown);
    const int x = place.x + shown.view.x + room_pixels(48);
    const int y = place.y + shown.view.y + room_pixels(8);
    drawn();
    const Color on = pixel_at(x, y);
    const Color beside = pixel_at(x + 3, y);
    check_that(on != beside, "a line of the grid draws over the Scene");
    control_pressed(REDDO_GAMEVIEW_SNAP_SHOWN);
    drawn();
    check_that(pixel_at(x, y) == beside, "the switch of the grid takes its lines off");
    control_pressed(REDDO_GAMEVIEW_SNAP_SHOWN);
    number_typed(REDDO_GAMEVIEW_SNAP_SIZE, "1", "Enter");
    ReddoSceneGrid grid = {0};
    (void)EMBED_CALL(reddo_scene_snap.grid, ReddoSceneSnapCfg, .grid_out = &grid);
    check_that(same(snap_read().value[REDDO_SNAP_GRID_X], 1.0) && (grid.across[0] >= REDDO_SNAP_LEAST) &&
                   (grid.across[0] < (2.0 * REDDO_SNAP_LEAST)),
               "a grid of one pixel shows each line that has room");
    number_typed(REDDO_GAMEVIEW_SNAP_SIZE, "16", "Enter");
}

// A field takes a number at Enter for both axes, and Escape and a text that is no number leave the value
static void fields_checked(void)
{
    number_typed(REDDO_GAMEVIEW_SNAP_STEP, "5", "Enter");
    check_that(same(snap_read().value[REDDO_SNAP_STEP_X], 5.0) && same(snap_read().value[REDDO_SNAP_STEP_Y], 5.0),
               "the increment of the overlay goes to both axes");
    number_typed(REDDO_GAMEVIEW_SNAP_STEP, "9", "Escape");
    check_that(same(snap_read().value[REDDO_SNAP_STEP_X], 5.0), "Escape leaves the number");
    number_typed(REDDO_GAMEVIEW_SNAP_STEP, "x", "Enter");
    check_that(same(snap_read().value[REDDO_SNAP_STEP_X], 5.0), "an empty field and a letter leave the number");
    number_typed(REDDO_GAMEVIEW_SNAP_STEP, "0", "Enter");
    check_that(same(snap_read().value[REDDO_SNAP_STEP_X], 0.125), "a size of 0 goes to the least size");
    number_typed(REDDO_GAMEVIEW_SNAP_STEP, "8", "Enter");
    check_that(control_rect(REDDO_GAMEVIEW_SNAP_SIZE_Y).width == 0, "the panel is not open at first");
    control_pressed(REDDO_GAMEVIEW_SNAP_OPEN);
    number_typed(REDDO_GAMEVIEW_SNAP_SIZE_Y, "10", "Enter");
    check_that(same(snap_read().value[REDDO_SNAP_GRID_X], 16.0) && same(snap_read().value[REDDO_SNAP_GRID_Y], 10.0),
               "the panel has a size for each axis");
    number_typed(REDDO_GAMEVIEW_SNAP_SIZE_Y, "16", "Enter");
    control_pressed(REDDO_GAMEVIEW_SNAP_OPEN);
}

// A drag of Move by the increments from its place, and to the lines of the grid. The place of the hero is 160, 90
static void moved_checked(void)
{
    (void)key_sent("W");
    selected(HERO);
    const ReddoGameEditorHandle hero = handle_read(HERO);
    check_that(dragged(hero.x, hero.y, hero.x + room_pixels(11), hero.y + room_pixels(3), MOD_CONTROL) &&
                   view_holds("instance hero 168 90\n") && undone(),
               "Control in a drag moves the instance by the increments");
    control_pressed(REDDO_GAMEVIEW_SNAP_STEPPED);
    check_that(dragged(hero.x + 50, hero.y, hero.x + 50 + room_pixels(13), hero.y, 0u) &&
                   view_holds("instance hero 176 90\n") && undone(),
               "the switch of the increments does the same with no key");
    control_pressed(REDDO_GAMEVIEW_SNAP_STEPPED);
    control_pressed(REDDO_GAMEVIEW_SNAP_GRIDDED);
    check_that(dragged(hero.x, hero.y, hero.x + room_pixels(9), hero.y + room_pixels(1), 0u) &&
                   view_holds("instance hero 176 96\n") && undone(),
               "a snap to the grid puts the instance on a crossing of its lines");
    check_that(dragged(hero.x, hero.y - 50, hero.x, hero.y - 50 - room_pixels(7), 0u) &&
                   view_holds("instance hero 160 80\n") && undone(),
               "a drag of an axis goes to the lines across it, and the other axis stays");
    selected(CRATE);
    const ReddoGameEditorHandle crate = handle_read(CRATE);
    check_that(dragged(crate.x, crate.y - 50, crate.x, crate.y - 50 - room_pixels(7), 0u) &&
                   view_holds("instance crate 60 32  image_angle 90 depth 3 image_xscale 2\n") && undone(),
               "with Local on a turned instance the snap to the grid goes by the increments");
    control_pressed(REDDO_GAMEVIEW_SNAP_GRIDDED);
}

// Rotate goes by the increment of the angle, Scale by that of the scale, and an edge of the box by that of Move
static void others_checked(void)
{
    selected(HERO);
    (void)key_sent("E");
    const ReddoGameEditorHandle hero = handle_read(HERO);
    const int ring = gizmo_read().ring;
    check_that(dragged(hero.x + ring, hero.y, hero.x + ring - 6, hero.y - 30, MOD_CONTROL) &&
                   view_holds("instance hero 160 90 image_angle 15\n") && undone(),
               "Control turns the instance by 15 degrees at a time");
    (void)key_sent("R");
    const ReddoSceneGizmo gizmo = gizmo_read();
    check_that(dragged(gizmo.wider[0], gizmo.wider[1], gizmo.wider[0] + 23, gizmo.wider[1], MOD_CONTROL) &&
                   view_holds("instance hero 160 90 image_xscale 1.25\n") && undone(),
               "Control scales the instance by a quarter at a time");
    (void)key_sent("T");
    const ReddoSceneGizmo box = gizmo_read();
    check_that(dragged(box.corner[1][0], hero.y, box.corner[1][0] + room_pixels(6), hero.y, MOD_CONTROL) &&
                   view_holds("instance hero 164 90 image_xscale 2\n") && undone(),
               "Control moves an edge of the box by the increments of Move");
    (void)key_sent("W");
}

// The commands put the instance on the grid, and move and turn the grid
static void commands_checked(void)
{
    selected(HERO);
    check_that(command_run("push-to-grid") && view_holds("instance hero 160 96\n") && undone(),
               "Push To Grid puts the instance on the nearest crossing");
    selected(CRATE);
    check_that(command_run("align-to-grid") &&
                   view_holds("instance crate 60 40  image_angle 0 depth 3 image_xscale 2\n") && undone(),
               "Align to Grid gives the instance the turn of the grid");
    selected(CRATE);
    check_that(command_run("increase-grid-size") && same(snap_read().value[REDDO_SNAP_GRID_X], 32.0) &&
                   command_run("decrease-grid-size") && command_run("decrease-grid-size") &&
                   same(snap_read().value[REDDO_SNAP_GRID_Y], 8.0) && command_run("increase-grid-size"),
               "the size of the grid doubles and halves");
    check_that(EMBED_CALL(reddo_scene_snap.run, ReddoSceneSnapCfg, .at = REDDO_SNAP_CUSTOM) == 0,
               "with no custom place yet, the last one changes nothing");
    check_that(command_run("move-grid-to-active-object-position") &&
                   command_run("align-grid-to-active-object-rotation") &&
                   same(snap_read().value[REDDO_SNAP_PLACE_X], 60.0) &&
                   same(snap_read().value[REDDO_SNAP_PLACE_Y], 40.0) && same(snap_read().value[REDDO_SNAP_TURN], 90.0),
               "the grid goes to the place and the turn of the instance");
    selected(HERO);
    check_that(command_run("push-to-grid") && view_holds("instance hero 156 88\n") && undone(),
               "a push then goes to the lines from the new place of the grid");
    check_that(command_run("reset-grid-to-world") && same(snap_read().value[REDDO_SNAP_PLACE_X], 0.0) &&
                   same(snap_read().value[REDDO_SNAP_TURN], 0.0) && command_run("apply-last-custom-grid") &&
                   same(snap_read().value[REDDO_SNAP_PLACE_X], 60.0) &&
                   same(snap_read().value[REDDO_SNAP_TURN], 90.0) && command_run("reset-grid-to-world"),
               "the grid goes back to the room, and again to its last custom place");
    control_pressed(REDDO_GAMEVIEW_SNAP_OPEN);
    selected(HERO);
    control_pressed(REDDO_GAMEVIEW_SNAP_ALIGN_X + 1u);
    stepped();
    check_that(view_holds("instance hero 160 96\n") && undone(), "Align Selected on Y moves the instance down alone");
    selected(CRATE);
    control_pressed(REDDO_GAMEVIEW_SNAP_COPY);
    check_that(same(snap_read().value[REDDO_SNAP_PLACE_X], 60.0) && same(snap_read().value[REDDO_SNAP_TURN], 90.0),
               "Copy from Active Object takes the place and the turn");
    (void)command_run("reset-grid-to-world");
    control_pressed(REDDO_GAMEVIEW_SNAP_OPEN);
    drawn();
}

// the commands that need an instance are gray with none, and each command is gray with no game
static void barred_checked(void)
{
    const WorkCfg press = pointer_at(300, 300, 0u);
    (void)window_work.press(&press);
    window_work.released(&press);
    check_that((shown_read().selected == REDDO_GAME_EDITOR_NONE) &&
                   EMBED_CALL(reddo_game_selection.barred, ReddoGameEditorCfg, .name = "push-to-grid") &&
                   !EMBED_CALL(reddo_game_selection.barred, ReddoGameEditorCfg, .name = "toggle-snapping"),
               "with no selection Push To Grid is gray, and Toggle snapping is not");
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = s_check.key);
    check_that(EMBED_CALL(reddo_game_selection.barred, ReddoGameEditorCfg, .name = "toggle-snapping") != 0,
               "with no game each command of the grid is gray");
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
    check_that(EMBED_CALL(block_raster.init, BlockRasterCfg, .raster = &s_check.raster, .width = 1440u, .height = 920u),
               "the raster is taken");
    EMBED_CALL(frame_scale.layout, FrameScaleCfg, .frame = &s_check.frame, .width = 1440u, .height = 920u,
               .scale = 100);
    check_folder("game_snap_tree", s_root);
    char room[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room", .joined = room);
    (void)EMBED_CALL(query_folder_context_internal.folder_init, QueryFolderContextCtx, .folder = room);
    file_written("room/snap.game", s_game);
    file_written("room/dot.skeleton", s_skeleton);
    file_written("room/side.skeleton", s_side);
    check_that(EMBED_CALL(reddo_text.opened, ReddoTextCfg, .root = s_root, .path = "room/snap.game",
                          .key_out = s_check.key, .err_msg = &why),
               "the view of the game opens");
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room/snap.game",
               .joined = s_check.path);
    check_that(EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = s_check.key) &&
                   EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = s_check.key, .path = s_check.path),
               "the editor opens and reads the game");
    EMBED_CALL(window_work.init, WorkCfg, .work = &s_check.work);
    EMBED_CALL(window_work.open, WorkCfg, .work = &s_check.work, .table = reddo_gameview_work_table(),
               .frame = &s_check.frame);
    begun_checked();
    lines_checked();
    fields_checked();
    moved_checked();
    others_checked();
    commands_checked();
    barred_checked();
    return check_ended();
}
