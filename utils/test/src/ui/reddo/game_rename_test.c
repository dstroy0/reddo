// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_rename_test.c: Rename of an instance in the game editor of reddo, on a tree of its own. The command opens the
// field of the name, and the row of the Hierarchy shows it. The write changes the `parent` of each child too, as one
// step of the undo. A name that another instance has is a refusal, and the text stays
#include "../../../../../includes/reddo/icon/reddo_icons.h"
#include "../../../../../ui/reddo/game/game_editor.h"
#include "../../../../../ui/reddo/game/game_hierarchy.h"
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
                             "instance post 100 80 name body image_angle 90 image_xscale 2 image_yscale 2\n"
                             "instance limb.arm 10 0 name left parent body\n"
                             "instance post 200 40\n"
                             "variable post age 3\n"
                             "instance limb.arm 2 0 parent left image_alpha 0.5\n"
                             "instance limb.arm 120 60 name loose\n"
                             "instance limb.arm 5 5 parent body name \"right arm\"";

// the instances of the game, in their order
#define BODY 0u
#define LEFT 1u
#define POST 2u
#define FINGER 3u
#define LOOSE 4u
#define RIGHT 5u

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

// the head of the text of the check, before its instances
#define HEAD                                                                                                           \
    "game nest\nview 320 180\natlas dot dot.skeleton\nobject post sprite_index dot.dot.move\n"                         \
    "object limb.arm sprite_index dot.dot.move\n"

// the key `name` to the view, as a press of it, and the step after it
static void keyed(const char *name)
{
    (void)EMBED_CALL(window_work.key, WorkCfg, .work = &s_check.work, .frame = &s_check.frame, .name = name);
    stepped();
}

// Rename of the selection: its field emptied, then `text` typed into it, then Enter
static void renamed(const char *text)
{
    check_that(commanded("rename"), "Rename opens a field");
    while (shown_read().field_length != 0u)
    {
        keyed("Backspace");
    }
    (void)EMBED_CALL(window_work.text, WorkCfg, .work = &s_check.work, .frame = &s_check.frame, .text = text,
                     .length = cellul.len(&(CatenaFinitaCfg){.src = text, .cap = REDDO2D_CHAIN_BYTES}));
    keyed("Enter");
}

// whether the field of a name is open with `text`
static int field_is(const char *text)
{
    const ReddoGameEditorShown shown = shown_read();
    return (shown.renaming != 0u) &&
           (cellul.eq(&(CatenaFinitaCfg){.src = shown.field, .other = text, .cap = EMBED_SIZEOF(shown.field)}) != 0);
}

// whether no field is open and the game reads
static int settled(void)
{
    const ReddoGameEditorShown shown = shown_read();
    return (shown.editing == REDDO_GAME_EDITOR_NONE) && (shown.renaming == 0u) && (shown.refusal_length == 0u);
}

// the pixels with the color of the caret in the row `at` of the Hierarchy, after a draw of the view
static unsigned int caret_pixels(unsigned int at)
{
    const WorkCfg work = {.frame = &s_check.frame, .rect = s_check.frame.editor};
    const Rect body = gameview_panels(&work).body[REDDO_PANEL_HIERARCHY];
    EMBED_CALL(window_work.draw, WorkCfg, .work_read = &s_check.work, .frame = &s_check.frame,
               .raster = &s_check.raster, .palette = s_check.palette);
    unsigned int count = 0u;
    for (int y = 0; y < TREE_ROW_HEIGHT; y += 1)
    {
        for (int x = body.x; x < (body.x + body.width); x += 1)
        {
            // the rows of the check are few, and each place is inside the raster and thus not negative
            const unsigned int place =
                ((unsigned int)(body.y + ((int)at * TREE_ROW_HEIGHT) + y) * s_check.raster.width) + (unsigned int)x;
            count += (s_check.raster.pixels[place] == s_check.palette->caret) ? 1u : 0u;
        }
    }
    return count;
}

// the field of the name in the row of the Hierarchy
static void field_checked(void)
{
    (void)EMBED_CALL(reddo_game_selection.chosen, ReddoGameEditorCfg, .index = 0u);
    check_that(!offered("rename"), "the room has no Rename");
    chosen(LEFT);
    check_that(offered("rename") && (caret_pixels(row_of(LEFT)) == 0u), "an instance can get a new name");
    check_that(commanded("rename") && field_is("left"), "Rename opens a field with the name");
    check_that((caret_pixels(row_of(LEFT)) != 0u) && (caret_pixels(row_of(LOOSE)) == 0u),
               "the row of the instance shows the field");
    keyed("Escape");
    check_that(settled() && view_is(s_game), "Escape keeps the name");
    check_that(commanded("rename"), "and the field opens again");
    keyed("Enter");
    check_that(settled() && view_is(s_game), "Enter with the same name keeps the text");
}

// The new name in the line of the instance and in those of its children
static void renamed_checked(void)
{
    EMBED_CALL(reddo_game_tree.eyed, ReddoGameTreeCfg, .at = row_of(LEFT));
    chosen(LEFT);
    renamed("hand");
    check_that(settled() && view_is(HEAD "instance post 100 80 name body image_angle 90 image_xscale 2 image_yscale 2\n"
                                         "instance limb.arm 10 0 name hand parent body\n"
                                         "instance post 200 40\n"
                                         "variable post age 3\n"
                                         "instance limb.arm 2 0 parent hand image_alpha 0.5\n"
                                         "instance limb.arm 120 60 name loose\n"
                                         "instance limb.arm 5 5 parent body name \"right arm\""),
               "a new name goes to the instance and to the parent of its child");
    check_that((shown_read().selected == LEFT) && EMBED_CALL(reddo_game_tree.unseen, ReddoGameTreeCfg, .index = LEFT),
               "the selection and the eye stay with it");
    check_that(undone() && settled(), "one undo gives each line back");
    EMBED_CALL(reddo_game_tree.eyed, ReddoGameTreeCfg, .at = row_of(LEFT));
    chosen(LEFT);
    renamed("left hand");
    check_that(settled() && view_holds(" name \"left hand\" parent body\n") &&
                   view_holds(" parent \"left hand\" image_alpha") && undone(),
               "a name with a blank goes in quotes");
    chosen(BODY);
    renamed("trunk");
    check_that(settled() && view_holds("instance post 100 80 name trunk image_angle") &&
                   view_holds(" name left parent trunk\n") && view_holds("5 5 parent trunk name \"right arm\"") &&
                   undone(),
               "each child gets the new name, and the last line of the file too");
    chosen(POST);
    renamed("post");
    check_that(settled() && view_holds("instance post 200 40 name post\n") && undone(),
               "an instance with no name can get one");
}

// The names that an instance cannot have
static void refused_checked(void)
{
    chosen(LEFT);
    renamed("loose");
    check_that((shown_read().field_refusal != EMBED_NULL) && field_is("loose") && view_is(s_game),
               "a name that another instance has is a refusal, and the field stays");
    keyed("Escape");
    renamed("");
    check_that((shown_read().field_refusal != EMBED_NULL) && view_is(s_game), "an instance with a child keeps a name");
    keyed("Escape");
    // with a name on each instance, no other instance has the empty name
    chosen(POST);
    renamed("post");
    const int posted = settled();
    chosen(FINGER);
    renamed("finger");
    const int named = posted && settled();
    chosen(LEFT);
    renamed("");
    check_that(named && (shown_read().field_refusal != EMBED_NULL) && view_holds(" name left"),
               "it keeps the name where each other instance has a name too");
    keyed("Escape");
    check_that(!undone() && undone(), "two undos take the two names back");
    chosen(LOOSE);
    renamed("");
    check_that(settled() && view_holds("instance limb.arm 120 60\n") && undone(),
               "an instance with no child can lose its name");
    EMBED_CALL(reddo_game_play.played, ReddoGameEditorCfg, .key = s_check.key);
    stepped();
    check_that(!offered("rename"), "a play has no Rename");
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
    check_folder("game_rename_tree", s_root);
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
    field_checked();
    renamed_checked();
    refused_checked();
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = s_check.key);
    return check_ended();
}
