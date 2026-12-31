// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_popup_test.c: the menu of a right press on the Hierarchy of reddo. A press on a row selects the row, and a
// press past the rows selects the room. The menu opens at the pointer, and a press on one of its rows runs its command.
// A right press on the Scene moves the camera and opens no menu
#include "../../../../../includes/reddo/icon/reddo_icons.h"
#include "../../../../../ui/reddo/game/game_editor.h"
#include "../../../../../ui/reddo/game/game_hierarchy.h"
#include "../../../../../ui/reddo/reddo.c"
#include "../../../../../ui/reddo/view/gameview.h"
#include "../../../../../ui/reddo/view/gameview_tree.h"
#include "../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_pool_check.h"
#include "memoria_operor/memoria_operor.h"
#include "window/block.h"
#include "window/faces.h"
#include "window/pages.h"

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
                             "instance post 100 80 name body image_angle 90 image_xscale 2 image_yscale 2\n"
                             "instance limb.arm 10 0 name left parent body\n"
                             "instance post 200 40\n"
                             "variable post age 3\n"
                             "instance limb.arm 2 0 parent left image_alpha 0.5\n"
                             "instance limb.arm 120 60 name loose\n"
                             "instance limb.arm 5 5 parent body name \"right arm\"";

// the instances of the game, in their order
#define LEFT 1u
#define LOOSE 4u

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

// what each part of the check reads: the key of the view and the file of the game
typedef struct
{
    char key[NAME_MAX_LEN];
    char path[PATH_MAX_LEN];
} Check;

static Check s_check;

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
    const WorkCfg work = {.frame = &s_reddo.frame, .rect = s_reddo.frame.editor};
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

// The first place down the window, from its middle across the Hierarchy, whose hit is `index`. 1, or 0 for no such
// place
static int hit_found(unsigned int index, Input *place)
{
    const Rect editor = s_reddo.frame.editor;
    for (int y = editor.y; y < (editor.y + editor.height); y += 1)
    {
        *place = (Input){.type = INPUT_DOWN, .button = BUTTON_RIGHT, .x = editor.x + 90, .y = y};
        if (EMBED_CALL(window_work.hit, WorkCfg, .work_read = &s_reddo.work, .frame = &s_reddo.frame, .x = place->x,
                       .y = y) == index)
        {
            return 1;
        }
    }
    return 0;
}

// The place of the row of the open menu whose command is `command` into `place`. 1, or 0 where the menu has none
static int row_found(const char *command, Input *place)
{
    const Rect menu = s_reddo.menubar.menu_rect[0];
    for (int y = menu.y; y < (menu.y + menu.height); y += 1)
    {
        unsigned int level = 0u;
        unsigned int index = 0u;
        CommandLineItem item;
        *place = (Input){.type = INPUT_DOWN, .button = BUTTON_LEFT, .x = menu.x + (menu.width / 2), .y = y};
        if ((EMBED_CALL(window_menubar_x.hit, WindowMenubarXCfg, .menubar_read = &s_reddo.menubar,
                        .scale = s_reddo.frame.scale, .x = place->x, .y = y, .level = &level,
                        .index = &index) == WINDOW_HIT_MENU_ROW) &&
            menus_row(&(MenusCfg){.level = level, .at = index, .item = &item}) &&
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = item.command, .other = command, .cap = LABEL_MAX_LEN))
        {
            return 1;
        }
    }
    return 0;
}

// a press with the right button at `place`
static void right_pressed(const Input *place)
{
    EMBED_CALL(reddo_right_pressed, ReddoCfg, .reddo = &s_reddo, .input = place);
}

// a right press on a selected row keeps the selection, and one on another row selects that row alone
static void kept_checked(void)
{
    Input place;
    chosen(LEFT);
    check_that(EMBED_CALL(reddo_game_selection.chosen, ReddoGameEditorCfg, .index = row_of(LOOSE),
                          .how = REDDO_GAME_PICK_TURNED) &&
                   hit_found(REDDO_GAMEVIEW_TREE_ROWS + row_of(LEFT), &place),
               "a second row goes into the selection");
    right_pressed(&place);
    check_that((reddo_game_picks.count(&(ReddoGamePicksCfg){.tops = 0}) == 2u) && (menus_levels() == 1u),
               "a right press on a selected row keeps the selection for the commands of the menu");
    menus_close(&(MenusCfg){.level = 0u});
    check_that(hit_found(REDDO_GAMEVIEW_TREE_ROWS + row_of(0u), &place), "the Hierarchy has the row of the body");
    right_pressed(&place);
    check_that((reddo_game_picks.count(&(ReddoGamePicksCfg){.tops = 0}) == 1u) && (shown_read().selected == 0u),
               "a right press on another row selects it alone");
    menus_close(&(MenusCfg){.level = 0u});
}

// The menu of a row
static void row_checked(void)
{
    Input place;
    const unsigned int at = row_of(LEFT);
    check_that(hit_found(REDDO_GAMEVIEW_TREE_ROWS + at, &place), "the Hierarchy has the row of the left arm");
    right_pressed(&place);
    check_that(shown_read().selected == LEFT, "a right press on a row selects its instance");
    check_that((menus_levels() == 1u) && (s_reddo.held == REDDO_HELD_NONE),
               "a menu opens, and no press holds the view");
    const Rect menu = s_reddo.menubar.menu_rect[0];
    check_that((menu.width > 0) && (menu.x >= place.x) && (menu.x <= (place.x + 8)) && (menu.y >= place.y) &&
                   (menu.y <= (place.y + 8)),
               "the menu stands at the pointer");
    static const char *const s_rows[] = {"cut",
                                         "copy",
                                         "paste",
                                         "paste-as-child-world",
                                         "paste-as-child-local",
                                         "rename",
                                         "duplicate",
                                         "delete",
                                         "set-as-first-sibling",
                                         "set-as-last-sibling",
                                         "set-as-default-parent",
                                         "clear-default-parent",
                                         "create-empty",
                                         "create-empty-child",
                                         "create-empty-parent",
                                         "freeform-light-2d",
                                         "global-light-2d"};
    for (unsigned int row = 0u; row < (EMBED_SIZEOF(s_rows) / EMBED_SIZEOF(s_rows[0])); row += 1u)
    {
        Input at_row;
        check_that(row_found(s_rows[row], &at_row), s_rows[row]);
    }
    Input row;
    check_that(row_found("paste", &row) &&
                   EMBED_CALL(reddo_menus_pressed, ReddoCfg, .reddo = &s_reddo, .input = &row) &&
                   (menus_levels() == 1u),
               "with no copy, the row of Paste cannot be chosen");
    check_that(row_found("duplicate", &row) &&
                   EMBED_CALL(reddo_menus_pressed, ReddoCfg, .reddo = &s_reddo, .input = &row) &&
                   (menus_levels() == 0u),
               "a press on Duplicate closes the menu");
    stepped();
    check_that(view_holds("name left_1 parent body"), "and the game has a second left arm");
}

// The menu past the rows, and on a row of a hand
static void rest_checked(void)
{
    Input place;
    check_that(hit_found(REDDO_GAMEVIEW_TREE_ROWS + row_of(LOOSE), &place),
               "the Hierarchy has the row of the loose arm");
    Input hand = place;
    hand.x = s_reddo.frame.editor.x + 30;
    right_pressed(&hand);
    check_that((shown_read().selected == LOOSE) && (menus_levels() == 1u), "a right press on a hand is on its row");
    // the last row of the panel is far below the rows of the game
    place.y = s_reddo.frame.editor.y + s_reddo.frame.editor.height;
    while ((place.y > s_reddo.frame.editor.y) &&
           !EMBED_CALL(window_work.menu, WorkCfg, .work_read = &s_reddo.work, .frame = &s_reddo.frame,
                       .index = WORK_NOTHING, .x = place.x, .y = place.y))
    {
        place.y -= 1;
    }
    right_pressed(&place);
    ReddoGameTreeRow row;
    EMBED_CALL(reddo_game_tree.picked, ReddoGameTreeCfg, .row_out = &row);
    check_that((row.kind == REDDO_GAME_TREE_ROOM) && (menus_levels() == 1u),
               "a right press past the rows selects the room and opens the menu");
    menus_close(&(MenusCfg){.level = 0u});
}

// the move of the pointer to `x`, `y` while the view has the press
static void work_moved_to(int x, int y)
{
    (void)EMBED_CALL(window_work.moved, WorkCfg, .work = &s_reddo.work, .frame = &s_reddo.frame, .x = x, .y = y);
}

// A press of the right button at `from` with the keys `mods`, a move by `across` and `down`, and the release there. The
// answer is the count of the levels of the open menu
static unsigned int right_dragged(Input from, unsigned int mods, int across, int down)
{
    menus_close(&(MenusCfg){.level = 0u});
    from.mods = mods;
    right_pressed(&from);
    check_that((menus_levels() == 0u) && (s_reddo.held == REDDO_HELD_RIGHT),
               "a right press on the Scene holds the camera");
    work_moved_to(from.x + across, from.y + down);
    from.type = INPUT_UP;
    from.x += across;
    from.y += down;
    EMBED_CALL(reddo_released, ReddoCfg, .reddo = &s_reddo, .input = &from);
    check_that(s_reddo.held == REDDO_HELD_NONE, "the release lets the view go");
    return menus_levels();
}

// 1 where the open menu has each of the `count` commands `rows`
static int rows_found(const char *const *rows, unsigned int count)
{
    unsigned int found = 0u;
    for (unsigned int row = 0u; row < count; row += 1u)
    {
        Input place;
        found += row_found(rows[row], &place) ? 1u : 0u;
    }
    return found == count;
}

// A press of the button `button` at `at` and its release there, with no menu open before
static void clicked(unsigned int button, Input at)
{
    menus_close(&(MenusCfg){.level = 0u});
    const unsigned int index =
        EMBED_CALL(window_work.hit, WorkCfg, .work_read = &s_reddo.work, .frame = &s_reddo.frame, .x = at.x, .y = at.y);
    const WorkCfg press = {
        .work = &s_reddo.work, .frame = &s_reddo.frame, .index = index, .x = at.x, .y = at.y, .clicks = 1u};
    if (button == BUTTON_MIDDLE)
    {
        (void)window_work.middle_press(&press);
    }
    else
    {
        (void)window_work.press(&press);
    }
    s_reddo.held = (button == BUTTON_MIDDLE) ? REDDO_HELD_MIDDLE : REDDO_HELD_LEFT;
    at.type = INPUT_UP;
    at.button = button;
    EMBED_CALL(reddo_released, ReddoCfg, .reddo = &s_reddo, .input = &at);
}

// 1 where a right press at `at` of the Hierarchy opens the menu of the Hierarchy, which alone has Rename
static int tree_menu_opens(const Input *at)
{
    Input place;
    menus_close(&(MenusCfg){.level = 0u});
    right_pressed(at);
    const int opens = (menus_levels() == 1u) && row_found("rename", &place);
    menus_close(&(MenusCfg){.level = 0u});
    return opens;
}

// The menu of the Hierarchy after each way that a press on the Scene ends. No release but that of the right button
// opens a menu
static void ends_checked(Input scene)
{
    Input row;
    check_that(hit_found(REDDO_GAMEVIEW_TREE_ROWS + row_of(LEFT), &row), "the Hierarchy has the row of the left arm");
    (void)right_dragged(scene, 0u, 0, 0);
    check_that(tree_menu_opens(&row),
               "after the menu of the Scene, a right press on a row opens that of the Hierarchy");
    (void)right_dragged(scene, 0u, 0, 0);
    clicked(BUTTON_LEFT, row);
    check_that(menus_levels() == 0u, "a press of the left button on a row opens no menu");
    check_that(tree_menu_opens(&row), "and a right press on the row then opens the menu of the Hierarchy");
    clicked(BUTTON_MIDDLE, scene);
    check_that(menus_levels() == 0u, "a press of the middle button on the Scene opens no menu");
    check_that(tree_menu_opens(&row), "and a right press on a row then opens the menu of the Hierarchy");
    check_that((right_dragged(scene, 0u, 0, -40) == 0u) && (right_dragged(scene, 0u, 0, 40) == 0u) &&
                   (right_dragged(scene, 0u, -40, 0) == 0u),
               "a right drag up, down or to the left opens no menu");
}

// an isolation of an instance ends with the room as the selection too
static void isolation_checked(void)
{
    ReddoGameTreeEyes eyes = {0};
    chosen(LOOSE);
    (void)EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = &s_reddo, .text = "isolate");
    (void)EMBED_CALL(reddo_game_selection.chosen, ReddoGameEditorCfg, .index = 0u);
    const int offered = !EMBED_CALL(reddo_game_selection.barred, ReddoGameEditorCfg, .name = "isolate");
    (void)EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = &s_reddo, .text = "isolate");
    EMBED_CALL(reddo_game_tree.eyes, ReddoGameTreeCfg, .eyes_out = &eyes);
    check_that(offered && (eyes.isolating == 0u), "with the room selected, Isolate ends an isolation");
}

// The menu of the Scene. It opens at the release of a right press with no drag
static void scene_checked(void)
{
    static const char *const s_plain[] = {"paste", "create-empty", "freeform-light-2d", "global-light-2d"};
    static const char *const s_rows[] = {"cut",
                                         "copy",
                                         "paste",
                                         "duplicate",
                                         "delete",
                                         "frame-selected",
                                         "lock-view-to-selected",
                                         "align-view-to-selected",
                                         "move-to-view",
                                         "align-with-view",
                                         "isolate",
                                         "light-2d",
                                         "shadow-caster-2d",
                                         "composite-shadow-caster-2d",
                                         "center-on-children",
                                         "push-to-grid",
                                         "move-grid-to-handle-position",
                                         "reset-grid-to-world"};
    const Rect editor = s_reddo.frame.editor;
    const Input scene = {
        .button = BUTTON_RIGHT, .x = editor.x + (editor.width / 2), .y = editor.y + (editor.height / 3)};
    long long before[2] = {0LL, 0LL};
    long long after[2] = {0LL, 0LL};
    Input place;
    (void)shown_read();
    (void)EMBED_CALL(game_camera_middle, GameCameraCfg, .x_out = &before[0], .y_out = &before[1]);
    check_that(right_dragged(scene, 0u, 2, 1) == 1u, "a right press with no drag opens the menu of the Scene");
    const Rect menu = s_reddo.menubar.menu_rect[0];
    check_that((menu.x >= scene.x) && (menu.x <= (scene.x + 10)) && (menu.y >= scene.y) && (menu.y <= (scene.y + 9)),
               "it stands at the pointer");
    check_that(rows_found(s_plain, 4u) && !row_found("delete", &place) && !row_found("isolate", &place),
               "with the room selected it has the rows of the room");
    (void)EMBED_CALL(game_camera_middle, GameCameraCfg, .x_out = &after[0], .y_out = &after[1]);
    check_that((before[0] == after[0]) && (before[1] == after[1]), "the camera stays where it was");
    chosen(LOOSE);
    check_that((right_dragged(scene, 0u, 0, 0) == 1u) && (shown_read().selected == LOOSE),
               "the press selects nothing else");
    check_that(rows_found(s_rows, (unsigned int)(EMBED_SIZEOF(s_rows) / EMBED_SIZEOF(s_rows[0]))),
               "with an instance selected it has the rows of an instance");
    ReddoGameTreeEyes eyes = {0};
    check_that(row_found("isolate", &place) &&
                   EMBED_CALL(reddo_menus_pressed, ReddoCfg, .reddo = &s_reddo, .input = &place) &&
                   (menus_levels() == 0u),
               "a press on Isolate closes the menu");
    EMBED_CALL(reddo_game_tree.eyes, ReddoGameTreeCfg, .eyes_out = &eyes);
    check_that(eyes.isolating == 1u, "and the Scene shows the instance alone");
    check_that((EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = &s_reddo, .text = "isolate") == 1),
               "the command runs again");
    EMBED_CALL(reddo_game_tree.eyes, ReddoGameTreeCfg, .eyes_out = &eyes);
    check_that(eyes.isolating == 0u, "and ends the isolation");
    check_that(!EMBED_CALL(reddo_command_named, ReddoReadCfg, .text = "freeze-lattice"), "a setting is no command");
    check_that(right_dragged(scene, 0u, 40, 0) == 0u, "a right drag opens no menu");
    (void)shown_read();
    (void)EMBED_CALL(game_camera_middle, GameCameraCfg, .x_out = &after[0], .y_out = &after[1]);
    check_that(after[0] < before[0], "and it moves the camera");
    check_that(right_dragged(scene, MOD_ALT, 0, 0) == 0u, "a right press with Alt opens no menu");
    check_that(hit_found(REDDO_GAMEVIEW_TREE_ROWS + row_of(LEFT), &place), "the Hierarchy has the row of the left arm");
    check_that((right_dragged(scene, 0u, place.x - scene.x, place.y - scene.y) == 0u) &&
                   (shown_read().selected == LOOSE),
               "a drag that ends on the Hierarchy opens no menu there and selects nothing");
    (void)EMBED_CALL(reddo_game_selection.chosen, ReddoGameEditorCfg, .index = 0u);
    check_that(EMBED_CALL(reddo_game_selection.barred, ReddoGameEditorCfg, .name = "isolate") != 0,
               "the room has no isolation");
    isolation_checked();
    ends_checked(scene);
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
    check_folder("reddo_popup_tree", s_root);
    char room[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room", .joined = room);
    (void)EMBED_CALL(query_folder_context_internal.folder_init, QueryFolderContextCtx, .folder = room);
    file_written("room/nest.game", s_game);
    file_written("room/dot.skeleton", s_skeleton);
    EMBED_CALL(window_icons.init, IconsCfg, .shapes = reddo_icons, .shapes_count = REDDO_ICONS_COUNT);
    EMBED_CALL(palette_scheme.own_init, PaletteCfg, .own = &s_reddo.palette_own, .scheme = SCHEME_DARK);
    s_reddo.palette = &s_reddo.palette_own.colors;
    s_reddo.game = 1;
    s_reddo.monitor_width = CHECK_MONITOR_WIDTH;
    s_reddo.monitor_height = CHECK_MONITOR_HEIGHT;
    // no paint of the lattice wakes a window, as the check opens none
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &s_reddo.ended, .value = 1u);
    check_that(
        EMBED_CALL(reddo_chrome_begun, ReddoCfg, .reddo = &s_reddo) &&
            EMBED_CALL(reddo_chrome_sized, ReddoCfg, .reddo = &s_reddo, .width = 1440u, .height = 920u, .scale = 100),
        "the chrome of reddo takes its size");
    game_opened("room/nest.game");
    EMBED_CALL(window_work.init, WorkCfg, .work = &s_reddo.work);
    EMBED_CALL(window_work.open, WorkCfg, .work = &s_reddo.work, .table = reddo_gameview_work_table(),
               .frame = &s_reddo.frame);
    kept_checked();
    row_checked();
    rest_checked();
    scene_checked();
    EMBED_CALL(reddo_chrome_ended, ReddoCfg, .reddo = &s_reddo);
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = s_check.key);
    return check_ended();
}
