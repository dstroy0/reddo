// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_nested_test.c: the instances with a parent in the game editor of reddo, on a tree of its own. The Hierarchy
// shows a child under its parent, and the Inspector shows the values of its line, which are inside the parent. The
// Scene shows each instance at its place in the room, and a tool writes the values inside the parent. An instance that
// is not active has a dim row and no handle. While the game plays, the rows of the Inspector are inside the parent too
#include "../../../../../includes/reddo/icon/reddo_icons.h"
#include "../../../../../ui/reddo/game/game_editor.h"
#include "../../../../../ui/reddo/game/game_hierarchy.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/reddo_text.h"
#include "../../../../../ui/reddo/view/gameview.h"
#include "../../../../../ui/reddo/view/gameview_tool.h"
#include "../../../../../ui/reddo/view/viewpanels.h"
#include "../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_pool_check.h"
#include "memoria_operor/memoria_operor.h"
#include "window/block.h"
#include "window/icons.h"
#include "window/input_event.h"
#include "window/tree_rows.h"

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

// The body goes to the right by 2 pixels a step, and it has a turn of 90 degrees and a scale of 2. Its arm has a
// lantern with a light and an arm of its own. The third arm stands after two other statements, and its row stands under
// the body. The instance `off` is not active, and it has a child. The instance `wide` has two sizes of scale, and
// `flat` has a scale of 0
static const char s_game[] = "game nested\n"
                             "view 320 180\n"
                             "atlas dot dot.skeleton\n"
                             "light sun global\n"
                             "light glow spot outer_radius 8\n"
                             "object body sprite_index dot.dot.move hspeed 2\n"
                             "object post sprite_index dot.dot.move\n"
                             "object arm sprite_index dot.dot.move\n"
                             "object lantern sprite_index dot.dot.move light glow\n"
                             "object shade sprite_index dot.dot.move shadow_caster shape_editor\n"
                             "caster_point shade -4 -4\n"
                             "caster_point shade 4 -4\n"
                             "caster_point shade 4 4\n"
                             "instance body 100 80 name \"the body\" image_angle 90 image_xscale 2 image_yscale 2\n"
                             "instance arm 10 0 name \"left arm\" parent \"the body\"\n"
                             "instance lantern 5 5 name lamp parent \"left arm\"\n"
                             "instance arm 6 0 parent lamp\n"
                             "instance post 240 40 active_self false name off\n"
                             "instance arm 8 0 parent off\n"
                             "instance arm 20 10 parent \"the body\"\n"
                             "instance post 200 150 name wide image_xscale 2\n"
                             "instance arm 20 0 image_angle 45 parent wide\n"
                             "instance post 40 140 name flat image_xscale 0\n"
                             "instance arm 10 16 parent flat\n"
                             "instance shade 0 20 parent \"the body\"\n"
                             "instance shade 0 20 parent off\n"
                             "instance shade 30 0 image_angle 45 parent wide\n";

// the instances of the game, in their order
#define BODY 0u
#define LEFT 1u
#define LAMP 2u
#define HAND 3u
#define OFF 4u
#define OFF_ARM 5u
#define THIRD 6u
#define WIDE 7u
#define WIDE_ARM 8u
#define FLAT 9u
#define FLAT_ARM 10u
#define SHADE 11u
#define OFF_SHADE 12u
#define WIDE_SHADE 13u

// the rows of an instance in the Inspector that the check reads
#define ROW_X 1u
#define ROW_Y 2u
#define ROW_ANGLE (3u + REDDO2D_PLACEMENT_IMAGE_ANGLE)
#define ROW_ACTIVE (3u + REDDO2D_PLACEMENT_ACTIVE)
#define ROW_NAME (3u + REDDO2D_PLACEMENT_NAME)

// the rows of the whole tree of the game
#define TREE_ROWS 17u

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
// the icons of the rows that the view draws
static char s_root[PATH_MAX_LEN];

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
    (void)window_work.moved(&half);
    stepped();
    const WorkCfg move = pointer_at(x1, y1, mods);
    const int edited = window_work.moved(&move) == WORK_EDITED;
    window_work.released(&move);
    stepped();
    return edited;
}

// the text of a view copied into the text of the context, cut at its room
static void text_copied(const EachTextLengthCfg *args)
{
    // Explicit cast reads the context as the text of the check
    char *const out = (char *)args->context;
    const embed_word bytes = (args->length < 4095ULL) ? (embed_word)args->length : 4095u;
    memor.cpy(&(MemoriaCfg){.dst = out, .src = args->text, .bytes = bytes});
    out[bytes] = '\0';
}

// whether the text of the view holds `line`
static int view_holds(const char *line)
{
    char text[4096] = {0};
    (void)EMBED_CALL(reddo_text.whole, ReddoTextCfg, .key = s_check.key, .each = text_copied, .context = text);
    const embed_word length = cellul.len(&(CatenaFinitaCfg){.src = line, .cap = EMBED_SIZEOF(text)});
    return cellul.has(&(CatenaFinitaCfg){
        .src = text, .cap = EMBED_SIZEOF(text), .other = line, .other_cap = length + 1u, .other_len = length});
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

// the time of a wait in the play, and the most waits of the check
#define WAIT_MS 4ULL
#define WAITS 200u

// `count` steps of the world, each by the button Step. 1 where the world took each of them
static int world_steps(unsigned int count)
{
    unsigned int moved = 0u;
    for (unsigned int step = 0u; step < count; step += 1u)
    {
        EMBED_CALL(reddo_game_play.stepped, ReddoGameEditorCfg, .key = s_check.key);
        unsigned int took = 0u;
        for (unsigned int wait = 0u; (wait < WAITS) && (took == 0u); wait += 1u)
        {
            platform_paused(WAIT_MS);
            took = EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = s_check.key, .path = s_check.path)
                       ? 1u
                       : 0u;
        }
        moved += took;
        (void)shown_read();
    }
    return moved == count;
}

// 1 where `one` and `other` lie `most` apart at most
static int near(int one, int other, int most)
{
    return (one - other <= most) && (other - one <= most);
}

// the row `at` of the Inspector
static ReddoGameEditorRow row_read(unsigned int at)
{
    ReddoGameEditorRow row = {0};
    (void)EMBED_CALL(reddo_game_editor.inspected, ReddoGameEditorCfg, .index = at, .row_out = &row);
    return row;
}

// whether the row `at` of the Inspector has the value `value`
static int row_is(unsigned int at, const char *value)
{
    const ReddoGameEditorRow row = row_read(at);
    return cellul.eq(&(CatenaFinitaCfg){.src = row.value, .other = value, .cap = REDDO_GAME_EDITOR_VALUE_BYTES}) != 0;
}

// the row `at` of the Inspector pressed, its value taken out and `value` typed, then Enter. The answer of the key
static int row_typed(unsigned int at, const char *value)
{
    check_that(EMBED_CALL(reddo_game_editor.row_pressed, ReddoGameEditorCfg, .index = at), "a row takes a press");
    for (unsigned int byte = 0u; byte < 16u; byte += 1u)
    {
        (void)EMBED_CALL(reddo_game_editor.keyed, ReddoGameEditorCfg, .key = s_check.key, .name = "Backspace");
    }
    (void)EMBED_CALL(reddo_game_editor.typed, ReddoGameEditorCfg, .text = value,
                     .length = cellul.len(&(CatenaFinitaCfg){.src = value, .cap = 32u}));
    return EMBED_CALL(reddo_game_editor.keyed, ReddoGameEditorCfg, .key = s_check.key, .name = "Enter");
}

// the row of the instance `index` in the Hierarchy
static unsigned int row_of(unsigned int index)
{
    unsigned int at = 0u;
    ReddoGameTreeRow row = {0};
    while (EMBED_CALL(reddo_game_tree.row, ReddoGameTreeCfg, .at = at, .row_out = &row) &&
           ((row.kind != REDDO_GAME_TREE_INSTANCE) || (row.index != index)))
    {
        at += 1u;
    }
    return at;
}

// the instance `index` selected by its row in the Hierarchy
static void chosen(unsigned int index)
{
    check_that(EMBED_CALL(reddo_game_selection.chosen, ReddoGameEditorCfg, .index = row_of(index)) &&
                   (shown_read().selected == index),
               "a row of the Hierarchy selects its instance");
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

// whether the row at the place `at` has the name `name`, the kind `kind`, the index `index` and the depth `depth`
static int tree_row_is(unsigned int at, const char *name, unsigned int kind, unsigned int index, unsigned int depth)
{
    ReddoGameTreeRow row = {0};
    return EMBED_CALL(reddo_game_tree.row, ReddoGameTreeCfg, .at = at, .row_out = &row) &&
           cellul.eq(&(CatenaFinitaCfg){.src = row.name, .other = name, .cap = EMBED_SIZEOF(row.name)}) &&
           (row.kind == kind) && (row.index == index) && (row.depth == depth);
}

// the count of the rows on show
static unsigned int rows_seen(void)
{
    return EMBED_CALL(reddo_game_tree.seen, ReddoGameTreeCfg, .at = 0u);
}

// whether the handle of the instance `index` stands at `x`, `y` of the room from the handle of the body, in pixels
static int handle_is(unsigned int index, int x, int y)
{
    const ReddoGameEditorHandle body = handle_read(BODY);
    const ReddoGameEditorHandle handle = handle_read(index);
    return near(handle.x - body.x, room_pixels(x - 100), 1) && near(handle.y - body.y, room_pixels(y - 80), 1);
}

// The rows: a child stands under its parent, after the light of the parent, and in the order of the lines
static void tree_checked(void)
{
    check_that(rows_seen() == TREE_ROWS,
               "the tree has a row for the room, the free light, each instance and its light");
    check_that(tree_row_is(2u, "the body", REDDO_GAME_TREE_INSTANCE, BODY, 1u) &&
                   tree_row_is(3u, "left arm", REDDO_GAME_TREE_INSTANCE, LEFT, 2u) &&
                   tree_row_is(4u, "lamp", REDDO_GAME_TREE_INSTANCE, LAMP, 3u) &&
                   tree_row_is(5u, "glow", REDDO_GAME_TREE_CARRIED, LAMP, 4u) &&
                   tree_row_is(6u, "arm", REDDO_GAME_TREE_INSTANCE, HAND, 4u),
               "a child stands under its parent and after the light of the parent");
    check_that(tree_row_is(7u, "arm", REDDO_GAME_TREE_INSTANCE, THIRD, 2u) &&
                   tree_row_is(8u, "shade", REDDO_GAME_TREE_INSTANCE, SHADE, 2u) &&
                   tree_row_is(9u, "off", REDDO_GAME_TREE_INSTANCE, OFF, 1u) &&
                   tree_row_is(10u, "arm", REDDO_GAME_TREE_INSTANCE, OFF_ARM, 2u),
               "a child of a later line stands under its parent, before the next instance with no parent");
    ReddoGameTreeRow row = {0};
    check_that(EMBED_CALL(reddo_game_tree.row, ReddoGameTreeCfg, .at = 3u, .row_out = &row) && (row.parent == 1u),
               "a row with children has an arrow");
}

// An arrow closes the whole subtree. The hand and the eye of a parent go to the rows below it
static void arrows_checked(void)
{
    EMBED_CALL(reddo_game_tree.turned, ReddoGameTreeCfg, .at = 3u);
    check_that((rows_seen() == TREE_ROWS - 3u) && tree_row_is(4u, "arm", REDDO_GAME_TREE_INSTANCE, THIRD, 2u),
               "a closed arrow takes each row below its row off show");
    EMBED_CALL(reddo_game_tree.chosen, ReddoGameTreeCfg, .kind = REDDO_GAME_TREE_INSTANCE, .index = HAND);
    check_that((rows_seen() == TREE_ROWS) && (row_of(HAND) == 6u),
               "the selection of a deep child opens the rows above it");
    EMBED_CALL(reddo_game_tree.handed, ReddoGameTreeCfg, .at = 3u, .every = 1);
    check_that(EMBED_CALL(reddo_game_tree.barred, ReddoGameTreeCfg, .index = HAND) &&
                   EMBED_CALL(reddo_game_tree.barred, ReddoGameTreeCfg, .index = LEFT) &&
                   !EMBED_CALL(reddo_game_tree.barred, ReddoGameTreeCfg, .index = THIRD) &&
                   !EMBED_CALL(reddo_game_tree.barred, ReddoGameTreeCfg, .index = BODY),
               "the hand of a row goes to each row below it, and to no other");
    EMBED_CALL(reddo_game_tree.handed, ReddoGameTreeCfg, .at = 3u, .every = 1);
    EMBED_CALL(reddo_game_tree.eyed, ReddoGameTreeCfg, .at = 3u, .every = 1);
    check_that((handle_read(HAND).hidden == 1u) && (handle_read(THIRD).hidden == 0u), "and so does its eye");
    EMBED_CALL(reddo_game_tree.eyed, ReddoGameTreeCfg, .at = 3u, .every = 1);
}

// The handles stand at the places of the room, and the Inspector shows the values of the line
static void placed_checked(void)
{
    check_that(handle_is(LEFT, 100, 60) && handle_is(LAMP, 110, 50) && handle_is(HAND, 110, 38) &&
                   handle_is(THIRD, 120, 40),
               "a handle stands at the place of its instance in the room");
    check_that(handle_is(WIDE_ARM, 240, 150) && handle_is(FLAT_ARM, 40, 156),
               "a parent with two sizes of scale puts its child by each of them");
    chosen(LEFT);
    check_that(row_is(ROW_X, "10") && row_is(ROW_Y, "0"), "the Inspector shows the place inside the parent");
    chosen(SHADE);
    ReddoGameEditorPoint point = {0};
    const ReddoGameEditorHandle shade = handle_read(SHADE);
    check_that((shown_read().points == 3u) &&
                   EMBED_CALL(reddo_game_editor.point, ReddoGameEditorCfg, .index = 0u, .point_out = &point) &&
                   near(point.x - shade.x, room_pixels(-8), 1) && near(point.y - shade.y, room_pixels(8), 1),
               "the points of a caster take the turn and the scale of the parent");
    chosen(WIDE_SHADE);
    const ReddoGameEditorHandle skewed = handle_read(WIDE_SHADE);
    // the corner at the top left of the square, turned by 45 degrees and then twice as wide
    check_that(EMBED_CALL(reddo_game_editor.point, ReddoGameEditorCfg, .index = 0u, .point_out = &point) &&
                   near(point.x - skewed.x, -(int)(11.313708 * (double)room_pixels(1)), 1) &&
                   near(point.y, skewed.y, 1),
               "and the skew that a parent with two sizes of scale gives them");
}

// the pixels of the row of the instance `index` in the drawn Hierarchy that have the color `color`
static unsigned int row_colored(unsigned int index, Color color)
{
    ReddoViewPanels laid;
    const WorkCfg work = {.frame = &s_check.frame, .rect = s_check.frame.editor};
    EMBED_CALL(reddo_view_panels.laid, ReddoViewPanelsCfg, .work = &work, .laid_out = &laid,
               .shows = REDDO_GAMEVIEW_PANELS);
    const Rect body = laid.body[REDDO_PANEL_HIERARCHY];
    // the rows of the check are few
    const int top = body.y + ((int)row_of(index) * TREE_ROW_HEIGHT);
    unsigned int count = 0u;
    for (int y = top; y < (top + TREE_ROW_HEIGHT); y += 1)
    {
        for (int x = body.x; x < (body.x + body.width); x += 1)
        {
            // the place is inside the raster, and thus not negative
            const unsigned int at = ((unsigned int)y * s_check.raster.width) + (unsigned int)x;
            count += (s_check.raster.pixels[at] == color) ? 1u : 0u;
        }
    }
    return count;
}

// An instance that is not active, or below one that is not, has a dim row and no gizmo of its own
static void dimmed_checked(void)
{
    ReddoGameTreeRow row = {0};
    check_that(
        EMBED_CALL(reddo_game_tree.row, ReddoGameTreeCfg, .at = row_of(OFF), .row_out = &row) && (row.dim == 1u) &&
            EMBED_CALL(reddo_game_tree.row, ReddoGameTreeCfg, .at = row_of(OFF_ARM), .row_out = &row) &&
            (row.dim == 1u) && EMBED_CALL(reddo_game_tree.row, ReddoGameTreeCfg, .at = row_of(LEFT), .row_out = &row) &&
            (row.dim == 0u),
        "the row of an instance that is not active is dim, and so is that of its child");
    s_check.work.scroll = 0u;
    EMBED_CALL(window_work.draw, WorkCfg, .work_read = &s_check.work, .frame = &s_check.frame,
               .raster = &s_check.raster, .palette = s_check.palette);
    // the second color of the text has an alpha, and the pixel holds it over the ground of the panel
    const Color dim = EMBED_CALL(raster_color.over, RasterCfg, .background_color = s_check.palette->surface,
                                 .color = s_check.palette->text_2);
    check_that((row_colored(OFF_ARM, s_check.palette->text) == 0u) && (row_colored(OFF_ARM, dim) != 0u) &&
                   (row_colored(OFF, s_check.palette->text) == 0u) && (row_colored(LEFT, s_check.palette->text) != 0u),
               "the name in a dim row has the second color of the text");
    check_that((handle_read(OFF).hidden == 1u) && (handle_read(OFF_ARM).hidden == 1u) &&
                   (handle_read(LEFT).hidden == 0u),
               "an instance that is not active has no handle");
    chosen(OFF_SHADE);
    check_that((shown_read().points == 0u) && (gizmo_read().tool == REDDO_SCENE_TOOL_MOVE),
               "its caster has no points, and the gizmo of the selection stays");
}

// A drag of Move in the room goes into the line as a place inside the parent
static void moved_checked(void)
{
    (void)key_sent("W");
    chosen(LEFT);
    const ReddoGameEditorHandle arm = handle_read(LEFT);
    const ReddoSceneGizmo gizmo = gizmo_read();
    check_that((gizmo.x == arm.x) && (gizmo.y == arm.y) && near(gizmo.across[0], arm.x, 1) &&
                   near(gizmo.across[1], arm.y - REDDO_GAMEVIEW_TOOL_AXIS, 1),
               "the axis across of a child has the turn of its parent");
    check_that(dragged(arm.x, arm.y, arm.x + room_pixels(6), arm.y + room_pixels(8), 0u) &&
                   view_holds("instance arm 6 3 name \"left arm\" parent \"the body\"\n") && undone(),
               "a drag goes back through the turn and the scale of the parent");
    chosen(BODY);
    const ReddoGameEditorHandle body = handle_read(BODY);
    check_that(dragged(body.x, body.y, body.x + room_pixels(4), body.y, 0u) &&
                   view_holds("instance body 104 80 name") && (handle_read(LEFT).x == arm.x + room_pixels(4)) &&
                   undone(),
               "a drag of a parent takes its children with it");
    chosen(FLAT_ARM);
    const ReddoGameEditorHandle flat = handle_read(FLAT_ARM);
    check_that(!dragged(flat.x, flat.y, flat.x + room_pixels(4), flat.y, 0u) && view_holds(s_game),
               "a child of a parent with no area takes no drag");
}

// A turn and a scale of a child go into the line as those inside the parent
static void turned_checked(void)
{
    (void)key_sent("E");
    chosen(LEFT);
    const ReddoGameEditorHandle arm = handle_read(LEFT);
    const int ring = gizmo_read().ring;
    check_that(dragged(arm.x + ring, arm.y, arm.x, arm.y - ring, 0u) &&
                   view_holds("instance arm 10 0 name \"left arm\" parent \"the body\" image_angle 90\n") && undone(),
               "a drag of a quarter of the ring turns the child by 90 degrees inside its parent");
    (void)key_sent("R");
    chosen(LEFT);
    const ReddoSceneGizmo gizmo = gizmo_read();
    check_that(dragged(gizmo.wider[0], gizmo.wider[1], gizmo.wider[0], gizmo.wider[1] - 40, 0u) &&
                   view_holds("instance arm 10 0 name \"left arm\" parent \"the body\" image_xscale 1.5\n") && undone(),
               "a drag by half of the axis across adds half of the scale inside the parent");
    (void)key_sent("W");
}

// The box of Rect has the skew that a parent with two sizes of scale gives a turned child
static void boxed_checked(void)
{
    (void)key_sent("T");
    chosen(WIDE_ARM);
    const ReddoGameEditorHandle arm = handle_read(WIDE_ARM);
    const ReddoSceneGizmo gizmo = gizmo_read();
    const double part = 5.656854 * (double)room_pixels(1);
    // the corners of the square, turned by 45 degrees and then twice as wide. A corner is a few pixels off the handle
    check_that((gizmo.boxed != 0) && near(gizmo.corner[0][0], arm.x - (int)(2.0 * part), 1) &&
                   near(gizmo.corner[0][1], arm.y, 1) && near(gizmo.corner[1][0], arm.x, 1) &&
                   near(gizmo.corner[1][1], arm.y - (int)part, 1) &&
                   near(gizmo.corner[2][0], arm.x + (int)(2.0 * part), 1) &&
                   near(gizmo.corner[3][1], arm.y + (int)part, 1),
               "the box of a turned child is that of its sprite in the room");
    (void)key_sent("W");
}

// A blank goes into a name, and into no number
static void named_checked(void)
{
    chosen(THIRD);
    check_that((row_typed(ROW_NAME, "right arm") == REDDO_GAME_EDITOR_WRITTEN) &&
                   view_holds("instance arm 20 10 parent \"the body\" name \"right arm\"\n"),
               "a name with a blank goes into the line in quotes");
    stepped();
    check_that(tree_row_is(row_of(THIRD), "right arm", REDDO_GAME_TREE_INSTANCE, THIRD, 2u) && undone(),
               "the row of the Hierarchy has the new name");
    chosen(THIRD);
    check_that(EMBED_CALL(reddo_game_editor.row_pressed, ReddoGameEditorCfg, .index = ROW_X) &&
                   !EMBED_CALL(reddo_game_editor.typed, ReddoGameEditorCfg, .text = " 4", .length = 2ULL) &&
                   (shown_read().field_refusal != EMBED_NULL),
               "a number takes no blank");
    (void)EMBED_CALL(reddo_game_editor.keyed, ReddoGameEditorCfg, .key = s_check.key, .name = "Escape");
}

// The children go with their parents while the game plays, and the Inspector shows their places inside them
static void played_checked(void)
{
    chosen(LEFT);
    const ReddoGameEditorHandle start = handle_read(LEFT);
    const ReddoGameEditorHandle still = handle_read(WIDE);
    EMBED_CALL(reddo_game_play.played, ReddoGameEditorCfg, .key = s_check.key);
    stepped();
    check_that(world_steps(5u), "the world takes five steps");
    const ReddoGameEditorHandle now = handle_read(LEFT);
    check_that((now.x > start.x + room_pixels(7)) && (now.x <= start.x + room_pixels(10)) && (now.y == start.y) &&
                   (handle_read(WIDE).x == still.x),
               "the handle of a child goes with its parent");
    check_that(row_is(ROW_X, "10") && row_is(ROW_Y, "0") && row_is(ROW_ANGLE, "0"),
               "the Inspector shows the place and the turn inside the parent, which stay");
    check_that((row_typed(ROW_Y, "4") == REDDO_GAME_EDITOR_WRITTEN) && row_is(ROW_X, "10") && row_is(ROW_Y, "4") &&
                   (row_typed(ROW_Y, "0") == REDDO_GAME_EDITOR_WRITTEN) && row_is(ROW_Y, "0"),
               "an edit of the row down goes to the world as a place inside the parent");
    check_that((row_typed(ROW_X, "20") == REDDO_GAME_EDITOR_WRITTEN) && row_is(ROW_X, "20") && view_holds(s_game),
               "an edit of a row goes to the world as a place inside the parent");
    (void)shown_read();
    check_that(near(handle_read(LEFT).y, now.y - room_pixels(20), 1), "the handle is at the new place");
    const ReddoGameEditorHandle arm = handle_read(LEFT);
    check_that(dragged(arm.x, arm.y, arm.x + room_pixels(10), arm.y, 0u) && row_is(ROW_X, "20") && row_is(ROW_Y, "5"),
               "a drag of the gizmo moves the child of the world");
    chosen(OFF);
    check_that((handle_read(OFF_ARM).hidden == 1u) && (row_typed(ROW_ACTIVE, "true") == REDDO_GAME_EDITOR_WRITTEN) &&
                   (handle_read(OFF).hidden == 0u) && (handle_read(OFF_ARM).hidden == 0u),
               "an instance that becomes active in the play has its handle again, and so has its child");
    ReddoGameTreeRow row = {0};
    check_that(EMBED_CALL(reddo_game_tree.row, ReddoGameTreeCfg, .at = row_of(OFF_ARM), .row_out = &row) &&
                   (row.dim == 0u),
               "and its row is dim no more");
    EMBED_CALL(reddo_game_play.played, ReddoGameEditorCfg, .key = s_check.key);
    stepped();
    check_that((handle_read(OFF).hidden == 1u) && (handle_read(LEFT).y == start.y) && view_holds(s_game),
               "the end of the play puts each instance back");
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
    EMBED_CALL(window_icons.init, IconsCfg, .shapes = reddo_icons, .shapes_count = REDDO_ICONS_COUNT);
    check_that(EMBED_CALL(block_raster.init, BlockRasterCfg, .raster = &s_check.raster, .width = 1440u, .height = 920u),
               "the raster has its pixels");
    s_check.palette = EMBED_CALL(palette_scheme.palette, PaletteCfg, .scheme = SCHEME_DARK);
    EMBED_CALL(frame_scale.layout, FrameScaleCfg, .frame = &s_check.frame, .width = 1440u, .height = 920u,
               .scale = 100);
    check_folder("game_nested_tree", s_root);
    char room[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room", .joined = room);
    (void)EMBED_CALL(query_folder_context_internal.folder_init, QueryFolderContextCtx, .folder = room);
    file_written("room/nested.game", s_game);
    file_written("room/dot.skeleton", s_skeleton);
    check_that(EMBED_CALL(reddo_text.opened, ReddoTextCfg, .root = s_root, .path = "room/nested.game",
                          .key_out = s_check.key, .err_msg = &why),
               "the view of the game opens");
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room/nested.game",
               .joined = s_check.path);
    check_that(EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = s_check.key) &&
                   EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = s_check.key, .path = s_check.path),
               "the editor opens and reads the game");
    EMBED_CALL(window_work.init, WorkCfg, .work = &s_check.work);
    EMBED_CALL(window_work.open, WorkCfg, .work = &s_check.work, .table = reddo_gameview_work_table(),
               .frame = &s_check.frame);
    tree_checked();
    arrows_checked();
    placed_checked();
    dimmed_checked();
    moved_checked();
    turned_checked();
    boxed_checked();
    named_checked();
    played_checked();
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = s_check.key);
    return check_ended();
}
