// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// servers_sheets_test.c: the cases of two sources, named below.
// Each function of the sources gets a case that shows what it does. The sources:
// ui/reddo/sheets/servers_sheets.c
// ui/reddo/sheets/servers_sheets_bake.c
//
// A sheet of a case has one page of 2 by 2 pixels, one frame and one animation, each in a movable cell. The store and
// the bake are real, and a job of the ring runs at once on the case's thread. The two sources are sources of reddo and
// not of the library, and so the suite compiles them in
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/sheets/servers_sheets.c"
#include "../../../../../ui/reddo/sheets/servers_sheets_bake.c"
#include "../../check/check.h"
#include "base/arith/arith.h"

// the errors and the refusals of reddo, which main.c gives the program. A case of this file asks for none
void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// the pixels of the page of a case
static const embed_u32 s_page[4] = {0xff0000ffu, 0xff00ff00u, 0xffff0000u, 0xffffffffu};

// the key of the file at `path` into `key`
static void key_of(const char *path, char *key)
{
    reddo_sheets_key(path, key);
}

// a movable cell of `bytes` bytes, filled from `from`
static const CarcerMovableEntry *cell_of(const void *from, embed_word bytes)
{
    const CarcerMovableEntry *const cell = g_platform_guard->movable_buf_alloc(bytes, g_servers_owner);
    check_that(cell != EMBED_NULL, "the pool has a cell for the case");
    (void)g_platform_guard->movable_buf_write(
        &(CarcerMovableCfg){.cell = cell, .offset = 0u, .src = from, .bytes = bytes});
    return cell;
}

// the sheet of a case, its frame `x` across on its page
static ReddoSheetMade made_of(unsigned int x)
{
    const ReddoSheetFrame frame = {0u, x, 0u, 1u, 1u, 0, 0, 125u};
    const ReddoSheetSpan span = {"walk", 3u, 9u, 0u, 1u};
    ReddoSheetMade made = {0};
    made.head.width = 2u;
    made.head.height = 2u;
    made.head.pages = 1u;
    made.head.page_width[0] = 2u;
    made.head.page_height[0] = 2u;
    made.head.frames = 1u;
    made.head.spans = 1u;
    made.pages[0] = cell_of(s_page, EMBED_SIZEOF(s_page));
    made.frames = cell_of(&frame, EMBED_SIZEOF(frame));
    made.spans = cell_of(&span, EMBED_SIZEOF(span));
    return made;
}

// the sheet of a case put for the file at `path` by the check `run`. 1 where the store takes it
static int put(const char *path, unsigned long long run, unsigned int x)
{
    char key[PATH_MAX_LEN];
    key_of(path, key);
    ReddoSheetMade made = made_of(x);
    return reddo_sheets_put(key, run, &made);
}

// the head of the sheet of the file at `path` into `head`
static int head_of(const char *path, ReddoSheetHead *head)
{
    return EMBED_CALL(reddo_sheets.head, CliServersSheetsCfg, .path = path, .head_out = head);
}

static void a_put_sheet_reads_back_under_the_count_of_its_put_checked(void)
{
    const unsigned long long before = reddo_sheets_count();
    check_that(put("/t/a.skeleton", 1ULL, 1u), "a put sheet reads back under the count of its put");
    ReddoSheetHead head;
    check_that(head_of("/t/a.skeleton", &head), "a put sheet reads back under the count of its put");
    check_that(reddo_sheets_count() == before + 1ULL, "a put sheet reads back under the count of its put");
    check_that(head.puts == reddo_sheets_count(), "a put sheet reads back under the count of its put");
    check_that(head.pages == 1u, "a put sheet reads back under the count of its put");
    check_that(!head_of("/t/b.skeleton", &head), "a put sheet reads back under the count of its put");
}

static void a_put_of_a_lower_check_puts_nothing_checked(void)
{
    check_that(put("/t/a.skeleton", 2ULL, 0u), "a put of a lower check puts nothing");
    const unsigned long long count = reddo_sheets_count();
    check_that(!put("/t/a.skeleton", 1ULL, 1u), "a put of a lower check puts nothing");
    check_that(reddo_sheets_count() == count, "a put of a lower check puts nothing");
    check_that(put("/t/a.skeleton", 2ULL, 1u), "a put of a lower check puts nothing");
}

static void a_check_of_the_tree_takes_no_place_of_an_open_file_checked(void)
{
    char path[32];
    for (unsigned int at = 0u; at < REDDO_SHEETS; at += 1u)
    {
        VerbaLinea line = {path, EMBED_SIZEOF(path), 0ULL};
        mmgr_line_put(&line, "/t/open");
        mmgr_line_decimal(&line, at, 1u);
        (void)mmgr_line_finish(&line);
        check_that(put(path, 1ULL, 0u), "a check of the tree takes no place of an open file");
    }
    check_that(!put("/t/tree.skeleton", 0ULL, 0u), "a check of the tree takes no place of an open file");
    ReddoSheetHead head;
    check_that(head_of("/t/open0", &head), "a check of the tree takes no place of an open file");
    check_that(put("/t/next.skeleton", 1ULL, 0u), "a check of the tree takes no place of an open file");
    check_that(head_of("/t/next.skeleton", &head), "a check of the tree takes no place of an open file");
}

static void the_reads_of_a_sheet_give_its_animation_its_frame_and_its_rows_checked(void)
{
    check_that(put("/t/a.skeleton", 1ULL, 1u), "the reads of a sheet give its animation its frame and its rows");
    ReddoSheetHead head;
    check_that(head_of("/t/a.skeleton", &head), "the reads of a sheet give its animation its frame and its rows");
    ReddoSheetSpan span;
    check_that(EMBED_CALL(reddo_sheets.span, CliServersSheetsCfg, .path = "/t/a.skeleton", .puts = head.puts, .at = 0u,
                          .span_out = &span),
               "the reads of a sheet give its animation its frame and its rows");
    check_that(cellul.eq(&(CatenaFinitaCfg){.src = span.name, .other = "walk", .cap = POOL_BYTES}),
               "the reads of a sheet give its animation its frame and its rows");
    ReddoSheetFrame frame;
    check_that(EMBED_CALL(reddo_sheets.frame, CliServersSheetsCfg, .path = "/t/a.skeleton", .puts = head.puts, .at = 0u,
                          .frame_out = &frame),
               "the reads of a sheet give its animation its frame and its rows");
    check_that(frame.x == 1u, "the reads of a sheet give its animation its frame and its rows");
    embed_u32 row[2] = {0u, 0u};
    check_that(EMBED_CALL(reddo_sheets.row, CliServersSheetsCfg, .path = "/t/a.skeleton", .puts = head.puts, .page = 0u,
                          .x = 0u, .y = 1u, .width = 2u, .row_out = row),
               "the reads of a sheet give its animation its frame and its rows");
    check_that(row[0] == 0xffff0000u, "the reads of a sheet give its animation its frame and its rows");
    check_that(!EMBED_CALL(reddo_sheets.row, CliServersSheetsCfg, .path = "/t/a.skeleton", .puts = head.puts,
                           .page = 0u, .x = 1u, .y = 0u, .width = 2u, .row_out = row),
               "the reads of a sheet give its animation its frame and its rows");
    check_that(!EMBED_CALL(reddo_sheets.span, CliServersSheetsCfg, .path = "/t/a.skeleton", .puts = head.puts, .at = 1u,
                           .span_out = &span),
               "the reads of a sheet give its animation its frame and its rows");
}

static void a_read_under_the_count_of_an_older_put_refuses_checked(void)
{
    check_that(put("/t/a.skeleton", 1ULL, 1u), "a read under the count of an older put refuses");
    ReddoSheetHead head;
    check_that(head_of("/t/a.skeleton", &head), "a read under the count of an older put refuses");
    check_that(put("/t/a.skeleton", 2ULL, 0u), "a read under the count of an older put refuses");
    ReddoSheetFrame frame;
    check_that(!EMBED_CALL(reddo_sheets.frame, CliServersSheetsCfg, .path = "/t/a.skeleton", .puts = head.puts,
                           .at = 0u, .frame_out = &frame),
               "a read under the count of an older put refuses");
}

// the skeleton of the bake cases: a square in an animation of two frames
static const char s_square[] = "skeleton dot\nsize 16 16\nfps 2\nbone root\nslot root.body attachment square\n"
                               "skin default\nattachment root.body.square region\nrect -4 -4 8 8 color ff0000ff\nend\n"
                               "end\nanimation move\ntime 0\nroot.translate(px 0 0)\ntime 1\n"
                               "root.translate(px 4 0)\nend\n";

// the text `text` baked for `path` by the bake `run`
static void baked(const char *path, const char *text, unsigned long long run)
{
    EMBED_CALL(reddo_sheets.baked, CliServersSheetsCfg, .root = "/t", .path = path, .text = text,
               .size = cellul.len(&(CatenaFinitaCfg){.src = text, .cap = POOL_BYTES}), .run = run);
}

static void a_skeleton_bakes_once_for_each_text_checked(void)
{
    baked("/t/dot.skeleton", s_square, 1ULL);
    ReddoSheetHead head;
    check_that(head_of("/t/dot.skeleton", &head), "a skeleton bakes once for each text");
    check_that(cellul.eq(&(CatenaFinitaCfg){.src = head.name, .other = "dot", .cap = POOL_BYTES}),
               "a skeleton bakes once for each text");
    check_that(head.frames == 3u, "a skeleton bakes once for each text");
    check_that(head.setup == 0u, "a skeleton bakes once for each text");
    const unsigned long long count = reddo_sheets_count();
    baked("/t/dot.skeleton", s_square, 2ULL);
    check_that(reddo_sheets_count() == count, "a skeleton bakes once for each text");
}

// the calls that bake_stopped_at_second took
static unsigned int s_stop_calls;

// the stop of a bake at its second call, for the bake of the count 2 alone
static int bake_stopped_at_second(unsigned long long run)
{
    s_stop_calls += 1u;
    return (run == 2ULL) && (s_stop_calls >= 2u);
}

static void a_bake_that_its_caller_stops_puts_nothing_checked(void)
{
    static const char s_other[] = "skeleton other\nsize 16 16\nfps 2\nbone root\nslot root.body attachment square\n"
                                  "skin default\nattachment root.body.square region\nrect -4 -4 8 8 color ff0000ff\n"
                                  "end\nend\nanimation move\ntime 0\nroot.translate(px 0 0)\ntime 1\n"
                                  "root.translate(px 4 0)\nend\n";
    baked("/t/stop.skeleton", s_square, 1ULL);
    const unsigned long long count = reddo_sheets_count();
    s_stop_calls = 0u;
    EMBED_CALL(reddo_sheets.baked, CliServersSheetsCfg, .root = "/t", .path = "/t/stop.skeleton", .text = s_other,
               .size = cellul.len(&(CatenaFinitaCfg){.src = s_other, .cap = POOL_BYTES}), .run = 2ULL,
               .stopped = bake_stopped_at_second);
    check_that(s_stop_calls == 2u, "a bake that its caller stops puts nothing");
    check_that(reddo_sheets_count() == count, "a bake that its caller stops puts nothing");
    ReddoSheetHead head;
    check_that(head_of("/t/stop.skeleton", &head), "a bake that its caller stops puts nothing");
    check_that(cellul.eq(&(CatenaFinitaCfg){.src = head.name, .other = "dot", .cap = POOL_BYTES}),
               "a bake that its caller stops puts nothing");
    // the same text bakes whole after the stop, and its sheet takes the place of the last one
    EMBED_CALL(reddo_sheets.baked, CliServersSheetsCfg, .root = "/t", .path = "/t/stop.skeleton", .text = s_other,
               .size = cellul.len(&(CatenaFinitaCfg){.src = s_other, .cap = POOL_BYTES}), .run = 3ULL,
               .stopped = bake_stopped_at_second);
    check_that(head_of("/t/stop.skeleton", &head), "a bake that its caller stops puts nothing");
    check_that(cellul.eq(&(CatenaFinitaCfg){.src = head.name, .other = "other", .cap = POOL_BYTES}),
               "a bake that its caller stops puts nothing");
}

// the head of the sheet that first_put read, and the count of its calls
static ReddoSheetHead s_first_head;
static unsigned int s_first_puts;

// the stop of a bake that never stops
static int bake_never_stopped(unsigned long long run)
{
    (void)run;
    return 0;
}

// the call after the put of the setup pose, which reads the head of that sheet
static void first_put(void)
{
    s_first_puts += 1u;
    (void)head_of("/t/first.skeleton", &s_first_head);
}

static void a_file_with_no_sheet_gets_its_setup_pose_before_its_animations_checked(void)
{
    s_first_puts = 0u;
    for (unsigned long long run = 1ULL; run <= 2ULL; run += 1ULL)
    {
        EMBED_CALL(reddo_sheets.baked, CliServersSheetsCfg, .root = "/t", .path = "/t/first.skeleton", .text = s_square,
                   .size = cellul.len(&(CatenaFinitaCfg){.src = s_square, .cap = POOL_BYTES}), .run = run,
                   .stopped = bake_never_stopped, .put = first_put);
    }
    // the second bake finds the whole sheet of the same text, and puts nothing
    check_that(s_first_puts == 1u, "a file with no sheet gets its setup pose before its animations");
    check_that(s_first_head.frames == 1u, "a file with no sheet gets its setup pose before its animations");
    check_that(s_first_head.setup == 0u, "a file with no sheet gets its setup pose before its animations");
    check_that(s_first_head.spans == 1u, "a file with no sheet gets its setup pose before its animations");
    ReddoSheetHead head;
    check_that(head_of("/t/first.skeleton", &head), "a file with no sheet gets its setup pose before its animations");
    check_that(head.frames == 3u, "a file with no sheet gets its setup pose before its animations");
}

static void a_bake_keeps_the_line_of_each_bone_and_its_place_in_each_frame_checked(void)
{
    baked("/t/bones.skeleton", s_square, 1ULL);
    ReddoSheetHead head;
    check_that(head_of("/t/bones.skeleton", &head), "a bake keeps the line of each bone and its place in each frame");
    check_that(head.bones == 1u, "a bake keeps the line of each bone and its place in each frame");
    check_that(head.bone_lines[0] == 4u, "a bake keeps the line of each bone and its place in each frame");
    Reddo2dBakeBone bones[1];
    check_that(EMBED_CALL(reddo_sheets.bones, CliServersSheetsCfg, .path = "/t/bones.skeleton", .puts = head.puts,
                          .at = head.setup, .bones_out = bones),
               "a bake keeps the line of each bone and its place in each frame");
    check_that(arith_abs_f32(bones[0].x0) < 0.01f, "a bake keeps the line of each bone and its place in each frame");
    check_that(EMBED_CALL(reddo_sheets.bones, CliServersSheetsCfg, .path = "/t/bones.skeleton", .puts = head.puts,
                          .at = 2u, .bones_out = bones),
               "a bake keeps the line of each bone and its place in each frame");
    check_that(arith_abs_f32(bones[0].x0 - 2.0f) < 0.01f,
               "a bake keeps the line of each bone and its place in each frame");
    check_that(arith_abs_f32(bones[0].y0) < 0.01f, "a bake keeps the line of each bone and its place in each frame");
    check_that(!EMBED_CALL(reddo_sheets.bones, CliServersSheetsCfg, .path = "/t/bones.skeleton", .puts = head.puts,
                           .at = 3u, .bones_out = bones),
               "a bake keeps the line of each bone and its place in each frame");
}

static void a_refusal_is_a_text_of_the_head_at_its_line_checked(void)
{
    baked("/t/bad.skeleton", "skeleton bad\nwobble 3\n", 1ULL);
    ReddoSheetHead head;
    check_that(head_of("/t/bad.skeleton", &head), "a refusal is a text of the head at its line");
    check_that(cellul.starts(&(CatenaFinitaCfg){
                   .src = head.refusal, .cap = EMBED_SIZEOF(head.refusal), .other = "bad.skeleton:2: "}),
               "a refusal is a text of the head at its line");
    check_that(head.pages == 0u, "a refusal is a text of the head at its line");
}

// the cases, in the order that they run
static void (*const s_cases[])(void) = {a_put_sheet_reads_back_under_the_count_of_its_put_checked,
                                        a_put_of_a_lower_check_puts_nothing_checked,
                                        a_check_of_the_tree_takes_no_place_of_an_open_file_checked,
                                        the_reads_of_a_sheet_give_its_animation_its_frame_and_its_rows_checked,
                                        a_read_under_the_count_of_an_older_put_refuses_checked,
                                        a_skeleton_bakes_once_for_each_text_checked,
                                        a_bake_that_its_caller_stops_puts_nothing_checked,
                                        a_file_with_no_sheet_gets_its_setup_pose_before_its_animations_checked,
                                        a_bake_keeps_the_line_of_each_bone_and_its_place_in_each_frame_checked,
                                        a_refusal_is_a_text_of_the_head_at_its_line_checked};

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    for (unsigned int at = 0u; at < (unsigned int)(EMBED_SIZEOF(s_cases) / EMBED_SIZEOF(s_cases[0])); at += 1u)
    {
        reddo_sheets_ended();
        s_cases[at]();
        reddo_sheets_ended();
    }
    return check_ended();
}
