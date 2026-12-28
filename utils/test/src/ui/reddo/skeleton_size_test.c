// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_size_test.c: the check of the settings that are numbers. Each starts at its first value, and a value past
// an end of its range gives that end
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_size.h"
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

static unsigned int value_after(unsigned int at, unsigned int value)
{
    EMBED_CALL(reddo_skeleton_size.put, ReddoSkeletonSizeCfg, .at = at, .value = value);
    return EMBED_CALL(reddo_skeleton_size.value, ReddoSkeletonSizeCfg, .at = at);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    for (unsigned int at = 0u; at < REDDO_SKELETON_SIZES; at += 1u)
    {
        const ReddoSkeletonSizeRange range = EMBED_CALL(reddo_skeleton_size.range, ReddoSkeletonSizeCfg, .at = at);
        check_that((range.least <= range.first) && (range.first < range.most) &&
                       (EMBED_CALL(reddo_skeleton_size.value, ReddoSkeletonSizeCfg, .at = at) == range.first),
                   "a number starts at its first value, inside its range");
        check_that((value_after(at, 0u) == range.least) && (value_after(at, 0xffffffffu) == range.most) &&
                       (value_after(at, range.least + 1u) == range.least + 1u),
                   "a value past an end of the range gives that end");
    }
    check_that((value_after(REDDO_SKELETON_SIZES, 5u) == 0u) &&
                   (EMBED_CALL(reddo_skeleton_size.range, ReddoSkeletonSizeCfg, .at = REDDO_SKELETON_SIZES).most == 0u),
               "a place past the last number has no value and no range");
    return check_ended();
}
