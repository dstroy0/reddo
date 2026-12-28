// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_texts_test.c: the texts of the files of a game in the game editor, on a tree of its own. The game names one map.
//
// The step reads the game again where the view of the map opens, changes or closes. A change in the view of the map
// that the disk does not hold refuses the game. Thus the play reads the map from its view, and not from the disk. One
// undo takes the change back, and the game runs again
#include "../../../../../ui/reddo/game/game_editor.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/reddo_text.h"
#include "../../check/check.h"
#include "game_pool_check.h"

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

static char s_root[PATH_MAX_LEN];

// a room of 32 by 24 with the map `one`
static const char s_game[] = "game texts\n"
                             "view 32 24\n"
                             "map one one.tmx\n";

// a map of two empty cells
static const char s_map[] =
    "<map orientation=\"orthogonal\" width=\"2\" height=\"1\" tilewidth=\"8\" tileheight=\"8\">\n"
    " <layer name=\"ground\" width=\"2\" height=\"1\"><data encoding=\"csv\">0,0</data></layer>\n"
    "</map>\n";

// the file `relative` of the tree written with `text`
static void file_written(const char *relative, const char *text)
{
    char path[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = relative, .joined = path);
    check_that(EMBED_CALL(query_path_bytes_size_internal.file_write, QueryPathBytesSizeCtx, .path = path, .bytes = text,
                          .size = cellul.len(&(CatenaFinitaCfg){.src = text, .cap = 1ULL << 20u})),
               relative);
}

// the editor of the view `key` stepped. 1 where the frame or the refusal changed
static int editor_stepped(const char *key)
{
    char path[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room/texts.game", .joined = path);
    return EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = key, .path = path);
}

// the bytes of the refusal that the editor shows, 0 where the game runs
static unsigned int refusal_bytes(void)
{
    ReddoGameEditorShown shown;
    EMBED_CALL(reddo_game_editor.view, ReddoGameEditorCfg, .width = 640u, .height = 480u, .shown_out = &shown);
    return shown.refusal_length;
}

// The view of the file `relative` opened, with its key into `key`. 1 where it opened
static int view_opened(const char *relative, char *key)
{
    char why_text[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(why_text, EMBED_SIZEOF(why_text));
    return EMBED_CALL(reddo_text.opened, ReddoTextCfg, .root = s_root, .path = relative, .key_out = key,
                      .err_msg = &why);
}

// The bytes `text` put in place of the bytes from `from` to `to` on the first line of the view `key`, as one undo step
static int first_line_replaced(const char *key, unsigned long long from, unsigned long long to, const char *text)
{
    const ReddoTextCfg replaced = {.key = key,
                                   .text = text,
                                   .length = cellul.len(&(CatenaFinitaCfg){.src = text, .cap = 64u}),
                                   .from = {0ULL, from},
                                   .to = {0ULL, to},
                                   .drag = REDDO_TEXT_ALONE};
    return reddo_text.replaced(&replaced);
}

// One undo of the view `key`. 1 where the view took it
static int undone(const char *key)
{
    char why[ERR_MSG_MAX_LEN];
    VerbaLinea err_msg = mmgr_line_over(why, EMBED_SIZEOF(why));
    return EMBED_CALL(reddo_text.stepped, ReddoTextCfg, .key = key, .name = "undo", .err_msg = &err_msg);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("game_texts_tree", s_root);
    char room[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "room", .joined = room);
    (void)EMBED_CALL(query_folder_context_internal.folder_init, QueryFolderContextCtx, .folder = room);
    file_written("room/texts.game", s_game);
    file_written("room/one.tmx", s_map);
    char game_key[NAME_MAX_LEN];
    check_that(view_opened("room/texts.game", game_key), "the view of the game opens");
    check_that(EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = game_key) && editor_stepped(game_key) &&
                   (refusal_bytes() == 0u),
               "the editor reads the game and its map from the disk");
    check_that(!editor_stepped(game_key), "a step with no change reads nothing");
    char map_key[NAME_MAX_LEN];
    check_that(view_opened("room/one.tmx", map_key), "the view of the map opens");
    check_that(editor_stepped(game_key) && (refusal_bytes() == 0u), "the step reads the map from its view");
    check_that(!editor_stepped(game_key), "the next step reads nothing");
    check_that(first_line_replaced(map_key, 1ULL, 4ULL, "pam"), "the view of the map takes a change");
    check_that(editor_stepped(game_key) && (refusal_bytes() != 0u),
               "a change in the view of the map that the disk does not hold refuses the game");
    check_that(!editor_stepped(game_key), "a refused game reads nothing with no change");
    check_that(undone(map_key) && editor_stepped(game_key) && (refusal_bytes() == 0u),
               "one undo in the view of the map runs the game again");
    EMBED_CALL(reddo_text.closed, ReddoTextCfg, .key = map_key);
    check_that(editor_stepped(game_key) && (refusal_bytes() == 0u), "a close of the view of the map reads the disk");
    check_that(!editor_stepped(game_key), "the step after the close reads nothing");
    EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = game_key);
    return check_ended();
}
