// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_started.c: the calls of reddo_started.h, with the steps that only they take
#include "reddo_started.h"
#include "base/pool/pool.h"
#include "base/system_calls/command_line_base.h"
#include "base/system_calls/query_calls.h"
#include "base/system_calls/system_calls.h"
#include "console.h"
#include "game/game_editor.h"
#include "graphics/raster/raster.h"
#include "program/command_line/commands.h"
#include "program/machine/reach.h"
#include "program/machine/report.h"
#include "reddo.h"
#include "reddo_text.h"
#include "sheets/sheets.h"
#include "skeleton/skeleton_editor.h"
#include "text/messages/messages.h"
#include "text/text.h"
#include "view/gameview.h"
#include "view/gameview_play.h"
#include "view/projectview.h"
#include "view/skeletonview.h"
#include "view/viewpanels.h"
#include "window/block.h"
#include "window/chrome.h"
#include "window/controls.h"
#include "window/faces.h"
#include "window/frame.h"
#include "window/glyphs.h"
#include "window/hits.h"
#include "window/icons.h"
#include "window/input_event.h"
#include "window/lights.h"
#include "window/menubar.h"
#include "window/pages.h"
#include "window/palette.h"
#include "window/pointer.h"
#include "window/preferences_view.h"
#include "window/statusbar.h"
#include "window/system.h"
#include "window/tip.h"
#include "window/window_ground.h"
#include "window/work.h"

// The message `id` said with the end of a line
void reddo_message_said(const char *id)
{
    char text[ERR_MSG_MAX_LEN];
    VerbaLinea said = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&said, command_line_message(id));
    mmgr_line_ch(&said, '\n');
    (void)mmgr_line_finish(&said);
    EMBED_CALL(reddo_said, ReddoCfg, .text = text);
}

void reddo_usage_said(void)
{
    reddo_message_said("reddo.usage");
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    const unsigned int list = EMBED_CALL(command_line_commands.read, CommandsCfg, .err_msg = &why) ? line_list() : 0u;
    const unsigned int count = (list != 0u) ? EMBED_CALL(command_line_rows_count, MenusCfg, .list = list) : 0u;
    CommandLineItem *const rows =
        (count != 0u) ? EMBED_CALL(command_line_items_alloc, MenusCfg, .count = count) : EMBED_NULL;
    if (rows == EMBED_NULL)
    {
        return;
    }
    const unsigned int read =
        EMBED_CALL(command_line_menu_rows, MenusCfg, .list = list, .items = rows, .capacity = count);
    for (unsigned int at = 0u; at < read; at += 1u)
    {
        // a row has a word, its arguments and its label, each below LABEL_MAX_LEN bytes
        char text[4u * LABEL_MAX_LEN];
        VerbaLinea said = mmgr_line_over(text, EMBED_SIZEOF(text));
        mmgr_line_put(&said, "reddo ");
        mmgr_line_put(&said, rows[at].command);
        mmgr_line_ch(&said, ' ');
        mmgr_line_put(&said, rows[at].args);
        mmgr_line_put(&said, "\n    ");
        mmgr_line_put(&said, rows[at].label);
        mmgr_line_ch(&said, '\n');
        (void)mmgr_line_finish(&said);
        EMBED_CALL(reddo_said, ReddoCfg, .text = text);
    }
    EMBED_CALL(items_release, MenusCfg, .items = rows);
}

int reddo_command_named(const ReddoReadCfg *args)
{
    CommandLineItem item;
    const unsigned int titles = menu_titles();
    for (unsigned int at = 0u; at < titles; at += 1u)
    {
        if (command_line_menu_command(&(CommandsMenuCfg){
                .menu = menu_title_menu(&(MenusCfg){.at = at}), .word_text = args->text, .item = &item}))
        {
            return 1;
        }
    }
    // a popup menu stands on no title of the bar, and the settings of Preferences are in one
    return menus_named(&(MenusCfg){.name = args->text, .item = &item}) && (item.setting == 0);
}

// 1 where the path `path` ends in `end`, after a name of its own
int reddo_path_ends(const char *path, const char *end)
{
    const unsigned long long length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = PATH_MAX_LEN);
    const unsigned long long tail = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = end, .cap = LABEL_MAX_LEN);
    return (length > tail) &&
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = path + (length - tail), .other = end, .cap = LABEL_MAX_LEN);
}

// Reddo started on the file `relative` of the tree `root`, beside this reddo, and let go. 1, or 0 where it does not
// start
int reddo_import_started(const char *root, const char *relative)
{
    char program[PATH_MAX_LEN];
    const PlatformSetting settings[1u] = {{REDDO_SETTING_ROOT, root}};
    const char *const words[3u] = {program, relative, EMBED_NULL};
    unsigned int id = 0u;
    // the new reddo starts outside the job of this reddo, which ends each process in it, and so it runs on alone
    return EMBED_CALL(path_capacity_internal.program_own, PathCapacityCtx, .path_out = program,
                      .capacity_bytes = PATH_MAX_LEN) &&
           EMBED_CALL(words_id_internal.started_outside, WordsIdCtx, .words = words, .id = &id, .settings = settings,
                      .count = 1u);
}

// the folders of the PATH that the search for tab reads, the first ones where there are more
#define STARTED_FOLDERS 64u

// The program tab in the folder `folder`, its first `bytes` bytes, into `program`. 1 where the file is there
static int tab_there(const char *folder, embed_word bytes, char *program)
{
    VerbaLinea line = mmgr_line_over(program, PATH_MAX_LEN);
    mmgr_line_put_n(&line, folder, bytes);
    mmgr_line_put(&line, "/tab");
    mmgr_line_put(&line, system_facts()->program_end);
    unsigned long long size = 0ULL;
    return (mmgr_line_finish(&line) != 0ULL) && platform_file_size(program, &size);
}

// The program tab into `program`, PATH_MAX_LEN bytes: the one beside this reddo, or else the first one on the PATH. 1,
// or 0 where there is none
static int tab_found(char *program)
{
    char own[PATH_MAX_LEN];
    if (!EMBED_CALL(path_capacity_internal.program_own, PathCapacityCtx, .path_out = own,
                    .capacity_bytes = PATH_MAX_LEN))
    {
        return 0;
    }
    // the place after the last separator, and the folder ends before it
    const embed_word name =
        EMBED_CALL(text_at_size_classes.back_any, TextAtSizeClassesCfg, .text = own,
                   .at = cellul.len(&(CatenaFinitaCfg){.src = own, .cap = EMBED_SIZEOF(own)}), .set = "/\\");
    if ((name != 0u) && tab_there(own, name - 1u, program))
    {
        return 1;
    }
    char (*const folders)[PATH_MAX_LEN] =
        g_platform_guard->temporary_buf_alloc((embed_word)STARTED_FOLDERS * PATH_MAX_LEN, g_reddo_owner);
    if (folders == EMBED_NULL)
    {
        return 0;
    }
    const unsigned int count =
        command_line_path_folders(&(CapacityFoldersCtx){.folders = folders, .capacity_u32 = STARTED_FOLDERS});
    int found = 0;
    for (unsigned int at = 0u; !found && (at < count); at += 1u)
    {
        found =
            tab_there(folders[at], cellul.len(&(CatenaFinitaCfg){.src = folders[at], .cap = PATH_MAX_LEN}), program);
    }
    g_platform_guard->buf_release(folders, g_reddo_owner);
    return found;
}

// Tab started on the tree `root` with the command `command` of its File menu on the path `path`, and let go. It is the
// program beside this reddo, or else the first one on the PATH. 1, or 0 where it does not start
int reddo_tab_started(const char *root, const char *command, const char *path)
{
    char program[PATH_MAX_LEN];
    if (!tab_found(program))
    {
        return 0;
    }
    // the start takes out a setting with no value, and thus tab does not get a file or a workspace that reddo started
    // with
    const PlatformSetting settings[3u] = {
        {REDDO_SETTING_ROOT, root}, {"TABVLA_FILE", EMBED_NULL}, {"TABVLA_WORKSPACE", EMBED_NULL}};
    const char *const words[5u] = {program, "file", command, path, EMBED_NULL};
    unsigned int id = 0u;
    // tab starts outside the job of this reddo, which ends each process in it, and so it runs on alone
    return EMBED_CALL(words_id_internal.started_outside, WordsIdCtx, .words = words, .id = &id, .settings = settings,
                      .count = 3u);
}
