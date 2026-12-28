// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_toast_test.c: the check of the text and the time of a toast, with no editor
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_toast.h"
#include "../../check/check.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

static ReddoSkeletonToastShown s_shown;

// 1 where the toast of the counts `first` and `second` has the text `text`
static int says(unsigned int first, unsigned int second, const char *text)
{
    const ReddoSkeletonToast toast = {.action = "Copy", .things = {"Bones", "Attachments"}, .counts = {first, second}};
    EMBED_CALL(reddo_skeleton_toast.put, ReddoSkeletonToastCfg, .toast = &toast, .shown = &s_shown);
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_shown.text, .other = text,
                      .cap = REDDO_SKELETON_TOAST_BYTES);
}

static int faded(unsigned long long now_ms)
{
    return EMBED_CALL(reddo_skeleton_toast.faded, ReddoSkeletonToastCfg, .shown = &s_shown, .now_ms = now_ms);
}

static unsigned long long deadline(void)
{
    return EMBED_CALL(reddo_skeleton_toast.deadline, ReddoSkeletonToastCfg, .shown_read = &s_shown);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    check_that((deadline() == 0ULL) && !faded(500ULL), "no toast has no time");
    check_that(says(3u, 2u, "Copy: Bones 3 Attachments 2"), "a toast has both kinds of things");
    check_that(says(0u, 2u, "Copy: Attachments 2"), "a kind with no things does not show");
    check_that(says(0u, 0u, "Copy: Bones 0"), "the first kind shows with the count 0");
    check_that(says(3u, 0u, "Copy: Bones 3") && (deadline() == 1ULL), "a new toast asks for a step");
    check_that(faded(1000ULL) && (deadline() == 3000ULL), "the step begins its time");
    check_that(!faded(2999ULL) && (s_shown.text[0] != '\0'), "it stays until its end");
    check_that(faded(3000ULL) && (s_shown.text[0] == '\0') && (deadline() == 0ULL), "it goes at its end");
    return check_ended();
}
