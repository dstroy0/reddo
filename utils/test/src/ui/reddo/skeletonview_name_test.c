// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_name_test.c: the check of the color tags of a name, with no window
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/view/skeletonview.h"
#include "../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the color of a name before its first tag, and the bytes of a name of this check at most
#define GROUND 0xff102030u
#define NAME_BYTES 256ULL

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// the parts of the name `text`
static SkeletonviewNameRuns runs_of(const char *text)
{
    SkeletonviewNameRuns runs;
    reddo_skeletonview_name_read(text, EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = NAME_BYTES), GROUND,
                                 &runs);
    return runs;
}

// 1 where the part `at` of `runs` is `text` in `color`
static int run_is(const SkeletonviewNameRuns *runs, unsigned int at, const char *text, Color color)
{
    const unsigned long long length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = NAME_BYTES);
    return (at < runs->count) && (runs->run[at].length == length) && (runs->run[at].color == color) &&
           EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = runs->run[at].text, .cap = NAME_BYTES, .other = text);
}

static void colors_checked(void)
{
    SkeletonviewNameRuns runs = runs_of("arm");
    check_that((runs.count == 1u) && run_is(&runs, 0u, "arm", GROUND), "a name with no tag is one part");
    runs = runs_of("[RED]arm");
    check_that((runs.count == 1u) && run_is(&runs, 0u, "arm", 0xffff0000u),
               "a tag with the name of a color colors the text after it, and does not show");
    runs = runs_of("a [#00ff00]green[] b");
    check_that((runs.count == 3u) && run_is(&runs, 0u, "a ", GROUND) && run_is(&runs, 1u, "green", 0xff00ff00u) &&
                   run_is(&runs, 2u, " b", GROUND),
               "an empty tag goes back to the color before");
    runs = runs_of("[#0000FF80]half");
    check_that((runs.count == 1u) && run_is(&runs, 0u, "half", 0x800000ffu),
               "eight digits give the alpha as the last two");
    runs = runs_of("[GOLD]a[GOLDENROD]b[]c[]d[]e");
    check_that((runs.count == 5u) && run_is(&runs, 0u, "a", 0xffffd700u) && run_is(&runs, 1u, "b", 0xffdaa520u) &&
                   run_is(&runs, 2u, "c", 0xffffd700u) && run_is(&runs, 3u, "d", GROUND) &&
                   run_is(&runs, 4u, "e", GROUND),
               "tags nest, and one end too many changes nothing");
}

static void literal_checked(void)
{
    SkeletonviewNameRuns runs = runs_of("arm [left]");
    check_that((runs.count == 1u) && run_is(&runs, 0u, "arm [left]", GROUND), "a word that names no color shows");
    runs = runs_of("[red]arm");
    check_that((runs.count == 1u) && run_is(&runs, 0u, "[red]arm", GROUND), "a color in small letters is no tag");
    runs = runs_of("arm [");
    check_that((runs.count == 1u) && run_is(&runs, 0u, "arm [", GROUND), "a bracket with no end shows");
    runs = runs_of("[#12]arm");
    check_that((runs.count == 1u) && run_is(&runs, 0u, "[#12]arm", GROUND), "two digits are no color");
    runs = runs_of("[[RED]");
    check_that((runs.count == 2u) && run_is(&runs, 0u, "[", GROUND) && run_is(&runs, 1u, "RED]", GROUND),
               "two brackets show one, and begin no tag");
    runs = runs_of("[left [BLUE]arm");
    check_that((runs.count == 2u) && run_is(&runs, 0u, "[left ", GROUND) && run_is(&runs, 1u, "arm", 0xff0000ffu),
               "a tag after a bracket that is none still colors");
    runs = runs_of("");
    check_that(runs.count == 0u, "an empty name has no part");
}

// a name with more tags than the parts hold: the last part has the rest with its tags
static void full_checked(void)
{
    char text[NAME_BYTES];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    for (unsigned int at = 0u; at < 30u; at += 1u)
    {
        mmgr_line_put(&line, "[RED]a[]");
    }
    (void)mmgr_line_finish(&line);
    const SkeletonviewNameRuns runs = runs_of(text);
    check_that((runs.count == REDDO_SKELETONVIEW_NAME_RUNS) &&
                   (runs.run[REDDO_SKELETONVIEW_NAME_RUNS - 1u].length > 8ULL),
               "a name with too many tags shows the rest as it is");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(1u << 26u);
    colors_checked();
    literal_checked();
    full_checked();
    return check_ended();
}
