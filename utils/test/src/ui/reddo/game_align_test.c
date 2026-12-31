// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_align_test.c: the commands of the menu GameObject that place an instance, in the game editor of reddo. Two of
// them put the instance at the middle of the Scene, and one of the two takes the turn of the Scene too. One puts the
// camera at the instance. One puts a parent at the middle of its children. The last one turns the state of the instance
// round
#include "../../../../../includes/reddo/icon/reddo_icons.h"
#include "../../../../../ui/reddo/game/game_editor.h"
#include "../../../../../ui/reddo/game/game_hierarchy.h"
#include "../../../../../ui/reddo/game/game_nested.h"
#include "../../../../../ui/reddo/reddo.c"
#include "../../../../../ui/reddo/reddo_text.h"
#include "../../../../../ui/reddo/view/gameview.h"
#include "../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_pool_check.h"
#include "memoria_operor/memoria_operor.h"
#include "window/block.h"
#include "window/icons.h"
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

// The body has a turn of 90 degrees and a scale of 2. Its two arms have their lines apart, with other statements and an
// instance between them. The last line has no line end
static const char s_game[] = "game nest\n"
                             "view 320 180\n"
                             "atlas dot dot.skeleton\n"
                             "object post sprite_index dot.dot.move\n"
                             "object limb.arm sprite_index dot.dot.move\n"
                             "object ghost sprite_index dot.dot.move active_self false\n"
                             "instance post 100 80 name body image_angle 90 image_xscale 2 image_yscale 2\n"
                             "instance limb.arm 10 0 name left parent body\n"
                             "instance post 200 40\n"
                             "variable post age 3\n"
                             "instance limb.arm 2 0 parent left image_alpha 0.5\n"
                             "instance limb.arm 120 60 name loose\n"
                             "instance ghost 30 30\n"
                             "instance limb.arm 5 5 parent body name \"right arm\"";

// the instances of the game, in their order
#define BODY 0u
#define LEFT 1u
#define POST 2u
#define LOOSE 4u
#define GHOST 5u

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

// what each part of the check reads: the view with its frame, and the file of the game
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

// the text of the game that the editor shows
static const char *s_shown = s_game;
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

// the step of the editor, which reads a changed text
static void stepped(void)
{
    (void)EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = s_check.key, .path = s_check.path);
}

// the game of the file `relative` opened in the editor, in place of the game that it shows
static void game_opened(const char *relative)
{
    char error_text[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(error_text, EMBED_SIZEOF(error_text));
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = s_check.key);
    check_that(EMBED_CALL(reddo_text.opened, ReddoTextCfg, .root = s_root, .path = relative, .key_out = s_check.key,
                          .err_msg = &why),
               "the view of the game opens");
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = relative, .joined = s_check.path);
    const int reads = EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = s_check.key) &&
                      EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = s_check.key, .path = s_check.path);
    const ReddoGameEditorShown shown = shown_read();
    check_that(reads && (shown.refusal_length == 0u), (shown.refusal_length == 0u) ? relative : shown.refusal);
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

// whether the whole text of the view is `text`
static int view_is(const char *text)
{
    char now[4096] = {0};
    (void)EMBED_CALL(reddo_text.whole, ReddoTextCfg, .key = s_check.key, .each = text_copied, .context = now);
    return cellul.eq(&(CatenaFinitaCfg){.src = now, .other = text, .cap = EMBED_SIZEOF(now)}) != 0;
}

// one undo of the view, and the step after it. 1 where the text is the game of the check again
static int undone(void)
{
    char why[ERR_MSG_MAX_LEN];
    VerbaLinea err_msg = mmgr_line_over(why, EMBED_SIZEOF(why));
    const int taken =
        EMBED_CALL(reddo_text.stepped, ReddoTextCfg, .key = s_check.key, .name = "undo", .err_msg = &err_msg);
    stepped();
    return taken && view_is(s_shown);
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

// whether the command `name` has a use now
static int offered(const char *name)
{
    return !EMBED_CALL(reddo_game_selection.barred, ReddoGameEditorCfg, .name = name);
}

// The command `name` run as the menu runs it, then the step that reads its text. 1 where the game reads the text with
// no refusal
static int commanded(const char *name)
{
    const int taken = offered(name) && (EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = &s_reddo, .text = name) == 1);
    stepped();
    return taken && (shown_read().refusal_length == 0u);
}

// the middle of the Scene, which a command of the check moved to `x`, `y`
static int middle_is(long long x, long long y)
{
    long long place[2] = {0LL, 0LL};
    (void)shown_read();
    return EMBED_CALL(game_camera_middle, GameCameraCfg, .x_out = &place[0], .y_out = &place[1]) && (place[0] == x) &&
           (place[1] == y);
}

// The commands with no use: each of them for the room, and the middle of the children for an instance with no child
static void barred_checked(void)
{
    (void)EMBED_CALL(reddo_game_selection.chosen, ReddoGameEditorCfg, .index = 0u);
    check_that(!offered("move-to-view") && !offered("align-with-view") && !offered("align-view-to-selected") &&
                   !offered("center-on-children") && !offered("toggle-active-state"),
               "the room has none of the commands");
    chosen(LOOSE);
    check_that(offered("move-to-view") && offered("align-with-view") && offered("align-view-to-selected") &&
                   offered("toggle-active-state") && !offered("center-on-children"),
               "an instance with no child has each command but one");
    chosen(BODY);
    check_that(offered("center-on-children"), "an instance with children has that one too");
}

// The place and the turn of the Scene. The Scene of the check begins at the middle of the view of the game, 160 by 90
static void viewed_checked(void)
{
    check_that(middle_is(160LL, 90LL), "the Scene begins at the middle of the view of the game");
    chosen(LOOSE);
    check_that(commanded("move-to-view") && view_holds("instance limb.arm 160 90 name loose\n") && undone(),
               "an instance goes to the middle of the Scene, in one step of the undo");
    // the body has a turn of 90 and a scale of 2: a pixel across it is 2 up, and a pixel down it is 2 across
    chosen(LEFT);
    check_that(commanded("move-to-view") && view_holds("instance limb.arm -5 30 name left parent body\n") && undone(),
               "a child goes there by the values inside its parent");
    check_that(commanded("align-with-view") &&
                   view_holds("instance limb.arm -5 30 name left parent body image_angle -90\n") && undone(),
               "and Align With View takes its turn out of the room");
    chosen(BODY);
    check_that(commanded("align-with-view") &&
                   view_holds("instance post 160 90 name body image_angle 0 image_xscale 2 image_yscale 2\n") &&
                   undone(),
               "an instance with no parent gets the turn 0, and its scale stays");
}

// the camera at the instance, also where it followed another one
static void camera_checked(void)
{
    chosen(LOOSE);
    int zoom[2] = {0, 0};
    long long place[2];
    (void)EMBED_CALL(game_camera_place, GameCameraCfg, .x_out = &place[0], .y_out = &place[1], .zoom_out = &zoom[0]);
    check_that(commanded("align-view-to-selected") && middle_is(120LL, 60LL) && view_is(s_game),
               "the camera goes to the instance, and the text stays");
    (void)EMBED_CALL(game_camera_place, GameCameraCfg, .x_out = &place[0], .y_out = &place[1], .zoom_out = &zoom[1]);
    check_that(zoom[0] == zoom[1], "the zoom stays");
    chosen(LEFT);
    check_that(commanded("align-view-to-selected") && middle_is(100LL, 60LL), "a child has its place in the room");
    chosen(LOOSE);
    check_that(commanded("lock-view-to-selected") && middle_is(120LL, 60LL), "the camera follows an instance");
    chosen(POST);
    check_that(commanded("align-view-to-selected") && middle_is(200LL, 40LL), "and the command ends that");
}

// The body at the middle of its two children. The left arm is at 100 by 60 and the right one at 110 by 70, thus the
// middle is 105 by 65. Each of them keeps its place in the room
static void centered_checked(void)
{
    chosen(BODY);
    check_that(commanded("center-on-children") &&
                   view_holds("instance post 105 65 name body image_angle 90 image_xscale 2 image_yscale 2\n") &&
                   view_holds("instance limb.arm 2.5 -2.5 name left parent body\n") &&
                   view_holds("instance limb.arm 2 0 parent left image_alpha 0.5\n") &&
                   view_holds("instance limb.arm -2.5 2.5 parent body name \"right arm\""),
               "the parent goes to the middle of its children");
    Reddo2dTransform left = {0};
    check_that(game_nested_frame(&(GameNestedCfg){.index = LEFT, .frame_out = &left}) &&
                   (left.x == REDDO2D_FIXED(100)) && (left.y == REDDO2D_FIXED(60)),
               "a child keeps its place in the room");
    check_that(commanded("center-on-children") && undone(), "one undo takes it back, as a second run changes nothing");
    chosen(LEFT);
    check_that(commanded("center-on-children") && view_holds("instance limb.arm 12 0 name left parent body\n") &&
                   view_holds("instance limb.arm 0 0 parent left image_alpha 0.5\n") && undone(),
               "a child with a child of its own goes by the values inside its parent");
}

// the state of an instance turned round, and turned back
static void toggled_checked(void)
{
    chosen(LOOSE);
    check_that(commanded("toggle-active-state") &&
                   view_holds("instance limb.arm 120 60 name loose active_self false\n"),
               "an active instance gets the state false");
    check_that(commanded("toggle-active-state") && view_is(s_game), "the next run takes the key out of the line");
    chosen(GHOST);
    check_that(commanded("toggle-active-state") && view_holds("instance ghost 30 30 active_self true\n"),
               "an instance of an object with the state false gets the state true");
    check_that(commanded("toggle-active-state") && view_is(s_game), "and its next run takes the key out too");
}

// the commands in a play, which change the world and not the text
static void played_checked(void)
{
    EMBED_CALL(reddo_game_play.played, ReddoGameEditorCfg, .key = s_check.key);
    stepped();
    chosen(BODY);
    check_that(!offered("center-on-children") && !commanded("center-on-children") && offered("move-to-view"),
               "a parent in a play has each command but one");
    chosen(LOOSE);
    check_that(commanded("toggle-active-state") && !game_nested_active(&(GameNestedCfg){.index = LOOSE}) &&
                   view_is(s_game),
               "the state changes in the world alone");
    check_that(commanded("toggle-active-state") && game_nested_active(&(GameNestedCfg){.index = LOOSE}),
               "and it changes back");
    chosen(POST);
    check_that(commanded("align-view-to-selected") && commanded("move-to-view") && view_is(s_game),
               "a place changes in the world alone");
    EMBED_CALL(reddo_game_play.played, ReddoGameEditorCfg, .key = s_check.key);
    stepped();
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
               "the raster of the view is taken");
    s_check.palette = EMBED_CALL(palette_scheme.palette, PaletteCfg, .scheme = SCHEME_DARK);
    EMBED_CALL(frame_scale.layout, FrameScaleCfg, .frame = &s_check.frame, .width = 1440u, .height = 920u,
               .scale = 100);
    check_folder("game_align_tree", s_root);
    char room[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room", .joined = room);
    (void)EMBED_CALL(query_folder_context_internal.folder_init, QueryFolderContextCtx, .folder = room);
    file_written("room/nest.game", s_game);
    file_written("room/dot.skeleton", s_skeleton);
    game_opened("room/nest.game");
    EMBED_CALL(window_work.init, WorkCfg, .work = &s_check.work);
    EMBED_CALL(window_work.open, WorkCfg, .work = &s_check.work, .table = reddo_gameview_work_table(),
               .frame = &s_check.frame);
    s_reddo.game = 1;
    barred_checked();
    viewed_checked();
    camera_checked();
    centered_checked();
    toggled_checked();
    played_checked();
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = s_check.key);
    return check_ended();
}
