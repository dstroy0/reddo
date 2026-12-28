// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_tree_edit_test.c: the check of Delete, Rename and Duplicate of the tree nodes, with no editor
#include "../../../../../includes/reddo/reddo2d/edit.h"
#include "../../../../../includes/reddo/reddo2d/edit_tree.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_tree_edit.h"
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

static const char s_text[] = "skeleton o\nfps 10\nbone root\nbone root.arm\nbone root.arm.hand\n"
                             "ik root.aim bones root.arm.hand target root.arm\n";

// the nodes of an edit, and the names of its copies
static unsigned int s_nodes[4];
static char s_names[4][REDDO2D_CHAIN_BYTES];

// the read of the edit `action` of the one bone at `bone`
static ReddoSkeletonTreeEditRead read_of(unsigned int action, unsigned int bone)
{
    s_nodes[0] = REDDO2D_SKELETON_PLACE(REDDO2D_SKELETON_BONE, bone);
    return (ReddoSkeletonTreeEditRead){.run = {.text = s_text,
                                               .length = EMBED_SIZEOF(s_text) - 1u,
                                               .owner = g_view_owner,
                                               .key = s_text,
                                               .lines = text_lines},
                                       .action = action,
                                       .plain = REDDO2D_NONE,
                                       .nodes = s_nodes,
                                       .count = 1u,
                                       .names = s_names};
}

// the use `use` of `read` in the skeleton of the `length` bytes at `text`
static void used(void (*use)(const Reddo2dSkeleton *skeleton, void *context), ReddoSkeletonTreeEditRead *read,
                 const char *text, embed_word length)
{
    check_that(EMBED_CALL(reddo_skeleton_run.read, ReddoSkeletonRunCfg, .text = text, .length = length, .use = use,
                          .context = read, .owner = g_view_owner),
               "the text reads");
}

// 1 where the run of `read` has `said` in it
static int writes(const ReddoSkeletonTreeEditRead *read, const char *said)
{
    return (read->run.cell != EMBED_NULL) && (read->run.line != 0u) &&
           (EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = read->run.cell, .cap = read->run.bytes, .other = said,
                       .other_len = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = said, .cap = REDDO2D_CHAIN_BYTES)) !=
            EMBED_NULL);
}

static int equals(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = REDDO2D_CHAIN_BYTES) !=
           EMBED_FALSE;
}

// the cell of the run of `read` given back
static void run_ended(ReddoSkeletonTreeEditRead *read)
{
    if (read->run.cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(read->run.cell, g_view_owner);
        read->run.cell = EMBED_NULL;
    }
}

static void panes_checked(void)
{
    ReddoSkeletonTreeEditRead read = read_of(REDDO_SKELETON_TREE_DELETE, 2u);
    used(reddo_skeleton_tree_edit_opened, &read, s_text, EMBED_SIZEOF(s_text) - 1u);
    check_that(read.ready && equals(read.title, "hand") && equals(read.note, "Constraints 1") &&
                   (read.run.cell == EMBED_NULL),
               "the pane of Delete has the name of the bone and what else goes");
    read = read_of(REDDO_SKELETON_TREE_DELETE, 0u);
    used(reddo_skeleton_tree_edit_opened, &read, s_text, EMBED_SIZEOF(s_text) - 1u);
    check_that(!read.ready, "the first root bone takes no Delete");
    read = read_of(REDDO_SKELETON_TREE_DUPLICATE, 0u);
    used(reddo_skeleton_tree_edit_opened, &read, s_text, EMBED_SIZEOF(s_text) - 1u);
    check_that(!read.ready, "a root bone takes no Duplicate");
    read = read_of(REDDO_SKELETON_TREE_DELETE, 1u);
    s_nodes[1] = REDDO2D_SKELETON_PLACE(REDDO2D_SKELETON_BONE, 2u);
    read.count = 2u;
    used(reddo_skeleton_tree_edit_opened, &read, s_text, EMBED_SIZEOF(s_text) - 1u);
    check_that(read.ready && equals(read.title, "2"), "the pane of two nodes has their count");
    read = read_of(REDDO_SKELETON_TREE_RENAME, 1u);
    s_nodes[1] = REDDO2D_SKELETON_PLACE(REDDO2D_SKELETON_BONE, 2u);
    read.count = 2u;
    read.at = 1u;
    used(reddo_skeleton_tree_edit_opened, &read, s_text, EMBED_SIZEOF(s_text) - 1u);
    check_that(read.ready && (read.count == 1u) && equals(read.title, "hand"), "Rename asks for one node at a time");
    check_that((reddo_skeleton_tree_edit_option(0u) == REDDO2D_DELETE_PLACEHOLDERS) &&
                   (reddo_skeleton_tree_edit_option(REDDO_SKELETON_TREE_OPTIONS) == 0u),
               "each row of the panes has its option");
    check_that(reddo_skeleton_tree_edit_rows(REDDO2D_DELETE_PLACEHOLDERS | REDDO2D_RENAME_KEEP_PATH) == 9u,
               "each option has the bit of its row");
}

// Rename of the attachment `head` to `typed`. 1 where the text then has `said`
static int attachment_renamed(const char *typed, const char *said)
{
    static const char s_drawn[] = "skeleton o\nfps 10\nbone root\nslot root.face attachment head\nskin default\n"
                                  "attachment root.face.head region width 4 height 4\nend\n";
    ReddoSkeletonTreeEditRead read = read_of(REDDO_SKELETON_TREE_RENAME, 0u);
    s_nodes[0] = REDDO2D_SKELETON_PLACE(REDDO2D_NODE_ATTACHMENT, 0u);
    read.run.text = s_drawn;
    read.run.length = EMBED_SIZEOF(s_drawn) - 1u;
    read.run.key = s_drawn;
    read.name = "head";
    read.typed = typed;
    used(reddo_skeleton_tree_edit_put, &read, s_drawn, EMBED_SIZEOF(s_drawn) - 1u);
    const int right = writes(&read, said);
    run_ended(&read);
    return right;
}

static void edits_checked(void)
{
    ReddoSkeletonTreeEditRead read = read_of(REDDO_SKELETON_TREE_RENAME, 1u);
    read.name = "arm";
    read.typed = "leg";
    used(reddo_skeleton_tree_edit_put, &read, s_text, EMBED_SIZEOF(s_text) - 1u);
    check_that(writes(&read, "bone root.leg.hand"), "a rename takes each chain under the bone");
    run_ended(&read);
    read = read_of(REDDO_SKELETON_TREE_RENAME, 1u);
    read.name = "arm";
    read.typed = "a..b";
    used(reddo_skeleton_tree_edit_put, &read, s_text, EMBED_SIZEOF(s_text) - 1u);
    check_that(read.run.line == 0u, "a name with an empty link changes nothing");
    run_ended(&read);
    check_that(attachment_renamed("face.png", "attachment root.face.face region") &&
                   attachment_renamed("face.JPEG", "attachment root.face.face region") &&
                   attachment_renamed("face.gif", "attachment root.face.face.gif region"),
               "the end of an image file goes from the new name of an attachment, and each other end stays");
    read = read_of(REDDO_SKELETON_TREE_DELETE, 2u);
    used(reddo_skeleton_tree_edit_put, &read, s_text, EMBED_SIZEOF(s_text) - 1u);
    check_that((read.run.line != 0u) && !writes(&read, "hand"), "a delete takes the bone and its constraint");
    run_ended(&read);
    read = read_of(REDDO_SKELETON_TREE_DELETE, 0u);
    used(reddo_skeleton_tree_edit_put, &read, s_text, EMBED_SIZEOF(s_text) - 1u);
    check_that((read.run.cell == EMBED_NULL) && (read.run.line == 0u), "an edit with no node writes nothing");
}

static void copies_checked(void)
{
    static const char s_copied[] = "skeleton o\nfps 10\nbone root\nbone root.arm\nbone root.arm.hand\n"
                                   "bone root.arm.hand2\n";
    ReddoSkeletonTreeEditRead read = read_of(REDDO_SKELETON_TREE_DUPLICATE, 2u);
    used(reddo_skeleton_tree_edit_put, &read, s_text, EMBED_SIZEOF(s_text) - 1u);
    check_that(writes(&read, "bone root.arm.hand2") && equals(s_names[0], "root.arm.hand2"),
               "a copy takes the first free number");
    run_ended(&read);
    used(reddo_skeleton_tree_edit_copied, &read, s_copied, EMBED_SIZEOF(s_copied) - 1u);
    check_that((read.copies == 1u) && (read.kind == REDDO2D_SKELETON_BONE) && (read.place == 3u) &&
                   (s_nodes[0] == REDDO2D_SKELETON_PLACE(REDDO2D_SKELETON_BONE, 3u)),
               "the copy is the selection after Duplicate");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(1u << 26u);
    panes_checked();
    edits_checked();
    copies_checked();
    return check_ended();
}
