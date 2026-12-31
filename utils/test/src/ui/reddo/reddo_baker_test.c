// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_baker_test.c: the baker (ui/reddo/reddo_baker.c) and the pacer (includes/reddo/window/pace.c) on their workers,
// with no window. A change of the text, of the art or of a setting bakes the sheet one time, and no change bakes
// nothing. Each bake wakes the window, and so does the end of a wait of the pacer.
//
// The check has the source of the baker, with a count in place of the wake of the system
#include "../../../../../ui/reddo/reddo_parts.h"
#include "../../../../../ui/reddo/skeleton/skeleton_editor_keys.h"
#include "../../../../../ui/reddo/skeleton/skeleton_editor_tree.h"
#include "../../../../../ui/reddo/skeleton/skeleton_text.h"
#include "../../check/check.h"
#include "platform/platform.h"

// the wakes that the window took
static embed_atomic_word s_wakes;

static void check_woken(const SystemCfg *args)
{
    (void)args;
    // the check waits for each job before its next step, and thus the count has one writer at a time
    const embed_atomic_word_value count =
        EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_wakes);
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &s_wakes, .value = count + 1u);
}

typedef struct
{
    void (*wake)(const SystemCfg *args);
} CheckSystemNs;
static const CheckSystemNs s_check_system = {.wake = check_woken};
#define system_table s_check_system
#include "../../../../../includes/reddo/window/pace.c"
#include "../../../../../ui/reddo/reddo_baker.c"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

static const char s_first[] = "skeleton first\nsize 16 16\nfps 2\nbone root\nslot root.box attachment square\n"
                              "skin default\nattachment root.box.square region\nrect 0 0 8 8 color ff0000ff\nend\n"
                              "end\nanimation move\ntime 0\nroot.rotate(deg 0)\ntime 1\nroot.rotate(deg 90)\nend\n";
static const char s_second[] = "skeleton second\nsize 24 24\nbone root\n";

// the skeleton of the check written, and its text open on the view: 1, or 0
static int opened(Reddo *reddo)
{
    static char s_root[PATH_MAX_LEN];
    check_folder("reddo_baker", s_root);
    memor.cpy(&(MemoriaCfg){.dst = reddo->root, .src = s_root, .bytes = EMBED_SIZEOF(s_root)});
    reddo->relative = "one.skeleton";
    reddo->title = "one.skeleton";
    VerbaLinea path = mmgr_line_over(reddo->path, EMBED_SIZEOF(reddo->path));
    mmgr_line_put(&path, s_root);
    mmgr_line_put(&path, "/one.skeleton");
    char why_text[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(why_text, EMBED_SIZEOF(why_text));
    reddo->viewed = (mmgr_line_finish(&path) != 0u) &&
                    platform_file_written(reddo->path, s_first, EMBED_SIZEOF(s_first) - 1u) &&
                    EMBED_CALL(reddo_text.opened, ReddoTextCfg, .root = reddo->root, .path = reddo->relative,
                               .key_out = reddo->view_key, .err_msg = &why);
    return reddo->viewed && EMBED_CALL(reddo_skeleton_editor.opened, ReddoSkeletonEditorCfg, .key = reddo->view_key);
}

// The baker asked one time, and its last bake with its wake waited for. The answer is the count of the bakes that it
// began
static unsigned long long baked(Reddo *reddo)
{
    const unsigned long long before = reddo->bakes;
    reddo_sheet_baked(reddo);
    if (s_bake_pushed)
    {
        job_workers_waited(&s_bake_workers, s_bake_tickets[0]);
        job_workers_waited(&s_bake_workers, s_bake_tickets[1]);
    }
    return reddo->bakes - before;
}

static embed_atomic_word_value wakes(void)
{
    return EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_wakes);
}

// 1 where the sheet of the skeleton is that of `name` at `width` pixels across
static int sheet_is(const Reddo *reddo, const char *name, unsigned int width)
{
    static ReddoSheetHead head;
    return EMBED_CALL(reddo_sheets.head, CliServersSheetsCfg, .path = reddo->path, .head_out = &head) &&
           (head.width == width) &&
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = head.name, .other = name, .cap = EMBED_SIZEOF(head.name));
}

static void baker_checked(Reddo *reddo)
{
    check_that(reddo_baker_begun(), "the worker of the baker starts");
    check_that((baked(reddo) == 1ULL) && sheet_is(reddo, "first", 16u) && (wakes() != 0u),
               "the first look bakes the sheet and wakes the window");
    embed_atomic_word_value before = wakes();
    check_that((baked(reddo) == 0ULL) && (wakes() == before), "a look with no change bakes nothing");
    check_that(EMBED_CALL(reddo_text.replaced, ReddoTextCfg, .key = reddo->view_key, .text = s_second,
                          .length = EMBED_SIZEOF(s_second) - 1u) &&
                   (baked(reddo) == 1ULL) && sheet_is(reddo, "second", 24u) && (wakes() > before),
               "a change of the text bakes the new sheet");
    before = wakes();
    reddo_art_changed();
    check_that((wakes() == (before + 1u)) && (baked(reddo) == 1ULL) && (baked(reddo) == 0ULL),
               "a change of a file of the art wakes the window and bakes one time");
    const int shows =
        EMBED_CALL(reddo_skeleton_sheet.setting, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_MISSING);
    EMBED_CALL(reddo_skeleton_sheet.setting_set, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_MISSING,
               .on = !shows);
    check_that((baked(reddo) == 1ULL) && (baked(reddo) == 0ULL), "a change of Missing images bakes one time");
    EMBED_CALL(reddo_skeleton_sheet.setting_set, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_MISSING,
               .on = shows);
    const embed_atomic_word_value run =
        EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &reddo->baked);
    check_that(!reddo_bake_stopped(run) && reddo_bake_stopped(run + 1u),
               "a bake stops where the window asked for another");
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &reddo->baked,
               .value = REDDO_BAKER_ENDED);
    reddo_baker_ended();
    check_that(reddo_bake_stopped(run) && (s_bake.copy.cell == EMBED_NULL),
               "at the end no bake runs, and its copy goes back");
}

// a wait of the pacer for the word `word`, with the generation `seen`, run here: the count of its wakes
static embed_atomic_word_value paced(embed_atomic_word_value word, unsigned int seen)
{
    const embed_atomic_word_value before = wakes();
    ReddoPace pace = {.word = word, .seen = seen};
    (void)reddo_pace_ran(&pace);
    return wakes() - before;
}

static void pacer_checked(void)
{
    const unsigned int seen = EMBED_CALL(wake_internal.wake_read, WakeCtx, .wake = &s_pace_wake);
    check_that(paced(REDDO_PACER_DELAYED + 1u, seen) == 1u, "a deadline wakes the window");
    EMBED_CALL(wake_internal.wake_all, WakeCtx, .wake = &s_pace_wake);
    check_that(paced(REDDO_PACER_DELAYED + 60000u, seen) == 0u, "another deadline ends the wait before, with no wake");
    check_that(paced(REDDO_PACER_REFRESH, 0u) == 1u, "a refresh wakes the window");
    check_that(reddo_pacer_begun(EMBED_NULL), "the worker of the pacer starts");
    reddo_pacer_ended();
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    Reddo *const reddo = reddo_state();
    if (!opened(reddo))
    {
        check_that(0, "the skeleton of the check opens");
        return check_ended();
    }
    baker_checked(reddo);
    pacer_checked();
    EMBED_CALL(reddo_skeleton_editor.closed, ReddoSkeletonEditorCfg, .key = reddo->view_key);
    EMBED_CALL(reddo_text.closed, ReddoTextCfg, .key = reddo->view_key);
    return check_ended();
}
