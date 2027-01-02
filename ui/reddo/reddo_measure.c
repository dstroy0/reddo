// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_measure.c: the word `measure` of reddo. `reddo measure <skeleton> [<animation>]...` says the numbers of each
// animation, or of those that the words name (measure.h). Each `--foot <bone>` names a bone whose end is a foot.
// `--way <animation>` names the animation that moves the character through the room.
//
// A line comes for each joint that goes past the range of a person, with how far and when (joint.h). With `--joints`
// such a joint gives the exit 1.
//
// `--slide <units>` is the most that a foot may slide, and a foot that slides further gives the exit 1. The skeleton
// stays as it is
#include "../../includes/reddo/reddo2d/joint.h"
#include "../../includes/reddo/reddo2d/measure.h"
#include "../../includes/reddo/reddo2d/statement.h"
#include "reddo.h"
#include "reddo_started.h"

// the place of the skeleton among the words
#define MEASURE_SKELETON 2

// The words of a run: the name of the way, and the names of the feet with their count. Then come the count of the names
// of animations, and the most slide, below 0 for none. `joints` is 1 where a joint past its range is a fault
typedef struct
{
    const char *way;
    const char *foot[REDDO2D_MEASURE_FEET];
    unsigned int feet;
    unsigned int animations;
    double slide;
    int joints;
} ReddoMeasureRun;

static int measure_word_is(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = PATH_MAX_LEN) != 0;
}

// the option `word` with its value `value` into `run`: 1, or 0 for no such option or a value that it does not take
static int measure_option_read(const char *word, const char *value, ReddoMeasureRun *run)
{
    if (value == EMBED_NULL)
    {
        return 0;
    }
    if (measure_word_is(word, "--way"))
    {
        run->way = value;
        return 1;
    }
    if (measure_word_is(word, "--foot"))
    {
        const int fits = run->feet < REDDO2D_MEASURE_FEET;
        run->foot[run->feet % REDDO2D_MEASURE_FEET] = value;
        run->feet += fits ? 1u : 0u;
        return fits;
    }
    // a word of the command line is far shorter than an unsigned int counts
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = value, .cap = REDDO2D_CHAIN_BYTES);
    return measure_word_is(word, "--slide") &&
           (statement_number((StatementWord){value, length}, &run->slide) == REDDO2D_READ) && (run->slide >= 0.0);
}

// The words of `args` into `run`. 1, or 0 where they are those of no measure. The names of the animations stay among
// the words, and `measure_name` finds them there
static int measure_run_read(const ReddoWordsCfg *args, ReddoMeasureRun *run)
{
    int reads = (args->count > MEASURE_SKELETON) && (args->words[MEASURE_SKELETON][0] != '-');
    for (int at = MEASURE_SKELETON + 1; reads && (at < args->count); at += 1)
    {
        if (args->words[at][0] != '-')
        {
            run->animations += 1u;
            continue;
        }
        if (measure_word_is(args->words[at], "--joints"))
        {
            run->joints = 1;
            continue;
        }
        reads = measure_option_read(args->words[at], ((at + 1) < args->count) ? args->words[at + 1] : EMBED_NULL, run);
        at += 1;
    }
    return reads;
}

// the name of the animation `number` of the words of `args`
static const char *measure_name(const ReddoWordsCfg *args, unsigned int number)
{
    unsigned int seen = 0u;
    for (int at = MEASURE_SKELETON + 1; at < args->count; at += 1)
    {
        if (args->words[at][0] == '-')
        {
            at += measure_word_is(args->words[at], "--joints") ? 0 : 1;
            continue;
        }
        if (seen == number)
        {
            return args->words[at];
        }
        seen += 1u;
    }
    return "";
}

// The place of the record `name` of the kind `kind`, REDDO2D_NONE for none with the reason said
static unsigned int measure_found(const Reddo2dSkeleton *skeleton, unsigned int kind, const char *name,
                                  const char *path)
{
    const unsigned int place =
        EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = skeleton, .name = name);
    if ((place != REDDO2D_NONE) && (REDDO2D_SKELETON_KIND(place) == kind))
    {
        return REDDO2D_SKELETON_INDEX(place);
    }
    char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
    command_line_message_put(&(MessageCfg){.id = "reddo.measure-unknown",
                                           .out = &line,
                                           .names = (const char *const[]){"path", "name"},
                                           .values = (const char *const[]){path, name},
                                           .count = 2u});
    mmgr_line_ch(&line, '\n');
    (void)mmgr_line_finish(&line);
    EMBED_CALL(reddo_said, ReddoCfg, .text = said);
    return REDDO2D_NONE;
}

// the number `value` with `places` digits after the point into `text`, 32 bytes
static const char *measure_number(char *text, double value, unsigned int places)
{
    VerbaLinea line = mmgr_line_over(text, 32u);
    mmgr_line_fixed(&line, value, places, 0u, EMBED_FALSE);
    (void)mmgr_line_finish(&line);
    return text;
}

// the numbers `measure` of the animation `animation` said, those of the feet with them where the run has feet
static void measure_said(const ReddoMeasureRun *run, const Reddo2dAnimation *animation, const Reddo2dMeasure *measure)
{
    char text[4][32];
    char said[REDDO2D_CHAIN_BYTES + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
    // a part of the time goes out as a percentage
    command_line_message_put(
        &(MessageCfg){.id = (run->feet != 0u) ? "reddo.measured-feet" : "reddo.measured",
                      .out = &line,
                      .names = (const char *const[]){"name", "seconds", "gap", "slide", "air"},
                      .values = (const char *const[]){animation->name, measure_number(text[0], animation->duration, 2u),
                                                      measure_number(text[1], (double)measure->gap, 2u),
                                                      measure_number(text[2], (double)measure->slide, 2u),
                                                      measure_number(text[3], 100.0 * (double)measure->air, 0u)},
                      .count = 5u,
                      .number_names = (const char *const[]){"keys"},
                      .numbers = (const unsigned long long[]){animation->keys},
                      .number_count = 1u});
    mmgr_line_ch(&line, '\n');
    (void)mmgr_line_finish(&line);
    EMBED_CALL(reddo_said, ReddoCfg, .text = said);
}

// Each joint of the animation `animation` that goes past its range said. 1 where there is none, or where the skeleton
// has no limb
static int measure_joints_said(const Reddo2dSkeleton *skeleton, unsigned int animation)
{
    static const char *const s_said[REDDO2D_JOINT_KINDS] = {"reddo.joint-shoulder", "reddo.joint-hip",
                                                            "reddo.joint-elbow",    "reddo.joint-knee",
                                                            "reddo.joint-twist",    "reddo.joint-lean"};
    Reddo2dJointOver overs[REDDO2D_JOINT_OVERS];
    unsigned int count = 0u;
    const unsigned int answer =
        EMBED_CALL(reddo2d_joint.measured, Reddo2dJointCfg, .skeleton_read = skeleton, .animation = animation,
                   .overs_out = overs, .count_out = &count, .owner = g_reddo_owner);
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < count); at += 1u)
    {
        char text[2][32];
        char said[REDDO2D_CHAIN_BYTES + ERR_MSG_MAX_LEN];
        VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
        command_line_message_put(
            &(MessageCfg){.id = s_said[overs[at].kind],
                          .out = &line,
                          .names = (const char *const[]){"name", "degrees", "seconds"},
                          .values = (const char *const[]){skeleton->bones[overs[at].bone].name,
                                                          measure_number(text[0], (double)overs[at].degrees, 0u),
                                                          measure_number(text[1], overs[at].time, 2u)},
                          .count = 3u});
        mmgr_line_ch(&line, '\n');
        (void)mmgr_line_finish(&line);
        EMBED_CALL(reddo_said, ReddoCfg, .text = said);
    }
    return count == 0u;
}

// Each animation of the run measured and said. The answer is the exit of the program
static int measure_each(const ReddoWordsCfg *args, const ReddoMeasureRun *run, const Reddo2dSkeleton *skeleton)
{
    const char *const path = args->words[MEASURE_SKELETON];
    unsigned int feet[REDDO2D_MEASURE_FEET];
    int found = 1;
    for (unsigned int foot = 0u; found && (foot < run->feet); foot += 1u)
    {
        feet[foot] = measure_found(skeleton, REDDO2D_SKELETON_BONE, run->foot[foot], path);
        found = feet[foot] != REDDO2D_NONE;
    }
    const int moves = run->way != EMBED_NULL;
    const unsigned int way =
        (found && moves) ? measure_found(skeleton, REDDO2D_SKELETON_ANIMATION, run->way, path) : REDDO2D_NONE;
    found = found && (!moves || (way != REDDO2D_NONE));
    const unsigned int count = (run->animations != 0u) ? run->animations : skeleton->count.animations;
    int whole = found;
    for (unsigned int at = 0u; found && (at < count); at += 1u)
    {
        const unsigned int animation =
            (run->animations != 0u) ? measure_found(skeleton, REDDO2D_SKELETON_ANIMATION, measure_name(args, at), path)
                                    : at;
        if (animation == REDDO2D_NONE)
        {
            whole = 0;
            continue;
        }
        Reddo2dMeasure measure;
        const unsigned int answer = EMBED_CALL(reddo2d_measure.measured, Reddo2dMeasureCfg, .skeleton_read = skeleton,
                                               .animation = animation, .way = way, .feet_read = feet, .feet = run->feet,
                                               .measure_out = &measure, .owner = g_reddo_owner);
        if (answer != REDDO2D_READ)
        {
            return reddo_file_refused(path, 0u, answer) ? 0 : 1;
        }
        measure_said(run, &skeleton->animations[animation], &measure);
        const int ranges = measure_joints_said(skeleton, animation);
        whole = whole && (ranges || (run->joints == 0));
        whole = whole && ((run->slide < 0.0) || ((double)measure.slide <= run->slide));
    }
    return whole ? 0 : 1;
}

// The skeleton of the `length` bytes at `text` read, and each animation of the run measured. The answer is the exit of
// the program
static int measure_text(const ReddoWordsCfg *args, const ReddoMeasureRun *run, const char *text, unsigned int length)
{
    const char *const path = args->words[MEASURE_SKELETON];
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    unsigned int answer =
        EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = text, .length = length, .counts_out = &counts);
    if (answer != REDDO2D_READ)
    {
        (void)reddo_file_refused(path, 0u, answer);
        return 1;
    }
    // the tables of a text under REDDO2D_FILE_BYTES fit an embed_word
    const embed_word bytes = (embed_word)EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts);
    void *const cell = g_platform_guard->temporary_buf_alloc(bytes, g_reddo_owner);
    if (cell == EMBED_NULL)
    {
        (void)reddo_file_refused(path, 0u, REDDO2D_NO_CELL);
        return 1;
    }
    Reddo2dSkeleton skeleton;
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = cell, .skeleton = &skeleton);
    answer = EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = text, .length = length,
                        .skeleton = &skeleton, .owner = g_reddo_owner, .line_out = &line);
    int exit = 1;
    if (answer == REDDO2D_READ)
    {
        exit = measure_each(args, run, &skeleton);
    }
    else
    {
        (void)reddo_file_refused(path, line, answer);
    }
    g_platform_guard->buf_release(cell, g_reddo_owner);
    return exit;
}

int reddo_measured(const ReddoWordsCfg *args)
{
    ReddoMeasureRun run = {.slide = -1.0};
    if (!measure_run_read(args, &run))
    {
        reddo_message_said("reddo.measure-usage");
        return 2;
    }
    const char *const path = args->words[MEASURE_SKELETON];
    char *text = EMBED_NULL;
    unsigned long long got = 0ULL;
    const unsigned int answer =
        EMBED_CALL(reddo_file_read, ReddoFileCfg, .path = path, .text_out = &text, .got_out = &got);
    int exit = 1;
    if (answer == REDDO2D_READ)
    {
        // the text is below REDDO2D_FILE_BYTES, as the read checks, and fits an unsigned int
        exit = measure_text(args, &run, text, (unsigned int)got);
    }
    else
    {
        (void)reddo_file_refused(path, 0u, answer);
    }
    if (text != EMBED_NULL)
    {
        g_platform_guard->buf_release(text, g_reddo_owner);
    }
    return exit;
}
