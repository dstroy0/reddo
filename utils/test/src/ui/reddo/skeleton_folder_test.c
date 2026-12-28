// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_folder_test.c: the check of the edits of the folders of the tree, with no editor
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_folder.h"
#include "../../check/check.h"
#include "platform/platform.h"
#include "skeleton_lines_check.h"

#include "cellularum_laboro/cellularum_laboro.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

static const char s_text[] = "skeleton o\nfps 10\nbone root\nevent loose\nevent a/one\nevent a/b/two\nevent folder/x\n"
                             "animation walk\ntime 0\nevent a/one\nend\n";
#define EVENT(place_) REDDO2D_SKELETON_PLACE(REDDO2D_SKELETON_EVENT, (place_))

static int equals(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = REDDO2D_CHAIN_BYTES) !=
           EMBED_FALSE;
}

// 1 where the run of the move `read` in the text of the check has `said` in it. The cell of the run goes back
static int moves(ReddoSkeletonFolderRead *read, const char *said)
{
    read->run = (ReddoSkeletonRun){.owner = g_view_owner, .key = s_text, .lines = text_lines};
    (void)EMBED_CALL(reddo_skeleton_run.read, ReddoSkeletonRunCfg, .text = s_text, .length = EMBED_SIZEOF(s_text) - 1u,
                     .use = reddo_skeleton_folder.moved, .context = read, .owner = g_view_owner);
    const int found =
        (read->run.cell != EMBED_NULL) && (read->run.line != 0u) &&
        (EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = read->run.cell, .cap = read->run.bytes, .other = said,
                    .other_len = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = said, .cap = REDDO2D_CHAIN_BYTES)) !=
         EMBED_NULL);
    if (read->run.cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(read->run.cell, g_view_owner);
        read->run.cell = EMBED_NULL;
    }
    return found;
}

static void moves_checked(void)
{
    const unsigned int inside[2] = {EVENT(1u), EVENT(2u)};
    const unsigned int loose = EVENT(0u);
    ReddoSkeletonFolderRead renamed = {
        .nodes = inside, .count = 2u, .lead = inside[0], .from = "a/", .strip = 2u, .to = "c/", .followed = "a/one"};
    check_that(moves(&renamed, "event c/b/two\n") && equals(renamed.path_out, "c/") &&
                   equals(renamed.followed_out, "c/one"),
               "a new path of a folder takes each record in it");
    check_that(moves(&renamed, "event c/b/two\nevent c/one\n"), "the keys take the new names too");
    ReddoSkeletonFolderRead under = {
        .nodes = &inside[1], .count = 1u, .lead = inside[1], .from = "a/b/", .strip = 2u, .to = "d/"};
    check_that(moves(&under, "event d/b/two\n") && equals(under.path_out, "d/b/"),
               "a folder that goes under another one keeps its own name");
    ReddoSkeletonFolderRead itself = {
        .nodes = inside, .count = 2u, .lead = inside[0], .from = "a/", .strip = 0u, .to = "a/b/"};
    check_that(!moves(&itself, "a/b/a") && (itself.run.line == 0u), "a folder does not go into itself");
    ReddoSkeletonFolderRead out = {.nodes = inside, .count = 2u, .lead = inside[0], .to = ""};
    check_that(moves(&out, "event one\nevent two\n"), "the empty path takes the records out of their folders");
    ReddoSkeletonFolderRead grown = {.nodes = &loose, .count = 1u, .lead = loose, .grows = 1, .to = ""};
    check_that(moves(&grown, "event folder2/loose\n") && equals(grown.path_out, "folder2/"),
               "a new folder takes the first name that no folder has");
    grown = (ReddoSkeletonFolderRead){.nodes = &inside[1], .count = 1u, .lead = inside[1], .grows = 1, .to = ""};
    check_that(moves(&grown, "event a/b/folder/two\n"), "a new folder stands in the folder of its record");
    ReddoSkeletonFolderRead stays = {.nodes = inside, .count = 1u, .lead = inside[0], .to = "a/"};
    check_that(!moves(&stays, "a/one") && (stays.run.line == 0u), "a move into its own folder changes nothing");
}

static void paths_checked(void)
{
    check_that(EMBED_CALL(reddo_skeleton_folder.named, ReddoSkeletonFolderCfg, .name = "a/b") &&
                   EMBED_CALL(reddo_skeleton_folder.named, ReddoSkeletonFolderCfg, .name = "a") &&
                   !EMBED_CALL(reddo_skeleton_folder.named, ReddoSkeletonFolderCfg, .name = "") &&
                   !EMBED_CALL(reddo_skeleton_folder.named, ReddoSkeletonFolderCfg, .name = "a/") &&
                   !EMBED_CALL(reddo_skeleton_folder.named, ReddoSkeletonFolderCfg, .name = "/a") &&
                   !EMBED_CALL(reddo_skeleton_folder.named, ReddoSkeletonFolderCfg, .name = "a//b"),
               "each part of the path of a folder has a name");
    static const ReddoSkeletonTreeRow s_rows[6] = {
        {.kind = REDDO2D_TREE_GROUP, .depth = 0u, .name = "Constraints"},
        {.kind = REDDO2D_TREE_FOLDER, .depth = 1u, .name = "a"},
        {.kind = REDDO2D_TREE_FOLDER, .depth = 2u, .name = "a/b"},
        {.kind = REDDO2D_TREE_CONSTRAINT, .depth = 3u, .name = "a/b/x"},
        {.kind = REDDO2D_TREE_CONSTRAINT, .depth = 1u, .name = "y"},
        {.kind = REDDO2D_TREE_FOLDER, .depth = 1u, .name = "shut", .closed = 1u}};
    static const struct
    {
        unsigned int above;
        unsigned int to;
        unsigned int level;
        const char *path;
        const char *said;
    } s_drops[7] = {{0u, 1u, 9u, "", "the gap under the group is in no folder"},
                    {1u, 2u, 0u, "a/", "the gap under an open folder is in it"},
                    {3u, 4u, 9u, "a/b/", "the gap at the end of a folder is in it"},
                    {3u, 4u, 2u, "a/", "with the pointer one depth up, the gap is in the folder over it"},
                    {3u, 4u, 0u, "", "with the pointer at the left, the gap is in no folder"},
                    {4u, 5u, 9u, "", "the gap after a record in no folder is in none"},
                    {5u, 6u, 9u, "", "the gap under a closed folder is outside it"}};
    for (unsigned int at = 0u; at < 7u; at += 1u)
    {
        char path[REDDO2D_CHAIN_BYTES] = "?";
        EMBED_CALL(reddo_skeleton_folder.dropped, ReddoSkeletonFolderCfg, .rows_read = s_rows, .count = 6u,
                   .above = s_drops[at].above, .to = s_drops[at].to, .level = s_drops[at].level, .path_out = path);
        check_that(equals(path, s_drops[at].path), s_drops[at].said);
    }
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    moves_checked();
    paths_checked();
    return check_ended();
}
