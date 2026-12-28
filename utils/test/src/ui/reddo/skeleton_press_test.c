// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_press_test.c: the check of the lines of a press. Each move asks for the lines of the press, and it gives
// other lines for them. The text then has the lines of that move alone, whatever the move before it did
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_editor.h"
#include "../../../../../ui/reddo/skeleton/skeleton_press.h"
#include "../../check/check.h"
#include "skeleton_lines_check.h"
#include "text_file_check.h"

// the check has no window that says a reason
void reddo_said(const ReddoCfg *args)
{
    (void)args;
}

int reddo_refused(const ReddoCfg *args)
{
    (void)args;
    return 1;
}

#define CHECK_TEXT 256u
#define CHECK_PARTS 2u

// some lines of a move: the first and the last one, their text at the press, and the new text for them
typedef struct
{
    unsigned int first;
    unsigned int last;
    const char *asked;
    const char *put;
} CheckLines;

static char s_text[CHECK_TEXT];

// the folder of the check, and the key of its text
static char s_root[PATH_MAX_LEN];
static char s_key[NAME_MAX_LEN];

static embed_word length_of(const char *text)
{
    return EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
}

static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = CHECK_TEXT) != EMBED_FALSE;
}

// the terminated text `text` as the text of the view
static void stored(const char *text)
{
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_text, .src = text, .cap = CHECK_TEXT);
    text_file_changed(s_key, s_text);
}

// The move with the lines `lines`, put into the text of the view: 1 where the press gives their text, and the view then
// has the text `made`
static int moved(const CheckLines *lines, const char *made)
{
    ReddoSkeletonRun run = {.owner = g_skeleton_owner, .line = 1u};
    PlatformText text;
    platform_text_begun(&text, CHECK_TEXT, platform_owner_place(g_skeleton_owner), PLATFORM_TIER_MOVABLE);
    PlatformArray *const pieces =
        EMBED_CALL(reddo_skeleton_run.pieced, ReddoSkeletonRunCfg, .run = &run, .way = REDDO2D_PIECES_RENAME);
    int gives = 1;
    for (unsigned int at = 0u; at < CHECK_PARTS; at += 1u)
    {
        char asked[CHECK_TEXT];
        VerbaLinea line = mmgr_line_over(asked, EMBED_SIZEOF(asked));
        gives = EMBED_CALL(skeleton_press_lines, Reddo2dSkeletonLinesCfg, .context = s_key, .first = lines[at].first,
                           .last = lines[at].last, .out = &line) &&
                (mmgr_line_finish(&line) != EMBED_FALSE) && same(asked, lines[at].asked) && gives;
        const Reddo2dSkeletonPiece piece = {.line = lines[at].first,
                                            .out = (lines[at].last - lines[at].first) + 1u,
                                            // the text of a move is below CHECK_TEXT bytes
                                            .from = (embed_word)platform_text_size(&text),
                                            .bytes = length_of(lines[at].put)};
        mmgr_line_put(&text.line, lines[at].put);
        gives = platform_array_appended(pieces, &piece) && gives;
    }
    gives = EMBED_CALL(reddo_skeleton_run.filled, ReddoSkeletonRunCfg, .run = &run, .text_out = &text, .made = 1) &&
            skeleton_press_turned(&run) && gives;
    char put[CHECK_TEXT];
    VerbaLinea out = mmgr_line_over(put, EMBED_SIZEOF(put));
    lines_pieces_put(&run, s_text, &out);
    gives = (mmgr_line_finish(&out) != EMBED_FALSE) && gives;
    EMBED_CALL(reddo_skeleton_run.ended, ReddoSkeletonRunCfg, .run = &run);
    if (run.cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(run.cell, g_skeleton_owner);
    }
    stored(put);
    skeleton_press_followed();
    return gives && same(s_text, made);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("skeleton_press_tree", s_root);
    text_file_opened(s_root, "press.skeleton", "\n", s_key);
    stored("a\nb\nc\nd\ndd\ne\nf\n");
    skeleton_press_begun();
    const CheckLines first[CHECK_PARTS] = {{2u, 2u, "b", "b1\nb2\n"}, {4u, 5u, "d\ndd", "d1\n"}};
    check_that(moved(first, "a\nb1\nb2\nc\nd1\ne\nf\n"), "the first move changes its lines");
    const CheckLines second[CHECK_PARTS] = {{2u, 2u, "b", "B\n"}, {4u, 5u, "d\ndd", "D\nD2\nD3\n"}};
    check_that(moved(second, "a\nB\nc\nD\nD2\nD3\ne\nf\n"), "the next move works from the lines of the press");
    const CheckLines third[CHECK_PARTS] = {{4u, 5u, "d\ndd", "x\n"}, {6u, 6u, "e", "y\nz\n"}};
    check_that(moved(third, "a\nb\nc\nx\ny\nz\nf\n"),
               "lines that a move leaves go back to the press, and new ones come from the text");
    const CheckLines last[CHECK_PARTS] = {{2u, 2u, "b", "b\n"}, {6u, 6u, "e", "e\n"}};
    check_that(moved(last, "a\nb\nc\nd\ndd\ne\nf\n"), "a move back to the press gives the first text");
    char none[CHECK_TEXT];
    VerbaLinea out = mmgr_line_over(none, EMBED_SIZEOF(none));
    check_that(!EMBED_CALL(skeleton_press_lines, Reddo2dSkeletonLinesCfg, .context = "check:none", .first = 1u,
                           .last = 1u, .out = &out),
               "a view that is not there gives no lines");
    skeleton_press_ended();
    check_that(!EMBED_CALL(skeleton_press_lines, Reddo2dSkeletonLinesCfg, .context = s_key, .first = 1u, .last = 1u,
                           .out = &out),
               "with no press there are no lines");
    return check_ended();
}
