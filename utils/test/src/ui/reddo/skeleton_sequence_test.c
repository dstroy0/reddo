// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_sequence_test.c: the check of the sequence of an attachment in the properties, with no editor
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_deform.h"
#include "../../../../../ui/reddo/skeleton/skeleton_sequence.h"
#include "../../check/check.h"
#include "platform/platform.h"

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

static const char s_text[] =
    "skeleton o\nfps 10\nimages art\nbone root\nslot root.body attachment walk\nskin default\n"
    "attachment root.body.walk region width 4 height 4 path walk count 4 setup 1 start 2\nend\n"
    "animation go\ntime 0\nroot.body.sequence(walk loop 0 0.1)\ntime 0.5\n"
    "root.body.sequence(walk hold 3 0)\nend\n";

// the read of a check: the place of the frame on show, and the change of the attachment, EMBED_NULL for none
typedef struct
{
    unsigned int place;
    unsigned int animation;
    const unsigned long long *changed;
    const double (*changes)[REDDO_SKELETON_SEQUENCE_VALUES];
    ReddoSkeletonSequenceRead read;
} SequenceUse;

static void sequence_used(const Reddo2dSkeleton *skeleton, void *context)
{
    static const unsigned long long s_clear[REDDO_SKELETON_DEFORM_WORDS];
    SequenceUse *const use = (SequenceUse *)context;
    use->read = (ReddoSkeletonSequenceRead){.row_line = skeleton->attachments[0].line, .keyer = REDDO2D_NONE};
    // a place of this check is a few frames
    EMBED_CALL(reddo_skeleton_sequence.read, ReddoSkeletonSequenceCfg, .skeleton = skeleton,
               .animation = use->animation, .place = use->place,
               .frames = (float)use->place / (float)REDDO2D_DOPESHEET_PARTS,
               .changed_read = (use->changed != EMBED_NULL) ? use->changed : s_clear, .changes_read = use->changes,
               .read_out = &use->read);
}

// the read of the attachment at the frame `frame` of the animation `animation`
static ReddoSkeletonSequenceRead read_at(unsigned int animation, unsigned int frame, const unsigned long long *changed,
                                         const double (*changes)[REDDO_SKELETON_SEQUENCE_VALUES])
{
    SequenceUse use = {
        .place = frame * REDDO2D_DOPESHEET_PARTS, .animation = animation, .changed = changed, .changes = changes};
    check_that(EMBED_CALL(reddo_skeleton_run.read, ReddoSkeletonRunCfg, .text = s_text,
                          .length = EMBED_SIZEOF(s_text) - 1u, .use = sequence_used, .context = &use,
                          .owner = g_view_owner),
               "the text of the check reads as a skeleton");
    return use.read;
}

// 1 where the row `row` of `read` has the text `said`
static int row_says(const ReddoSkeletonSequenceRead *read, int animates, unsigned int row, const char *said)
{
    char text[REDDO_SKELETON_FIELD_BYTES];
    EMBED_CALL(reddo_skeleton_sequence.text, ReddoSkeletonSequenceCfg, .read = read, .animates = animates, .row = row,
               .text_out = text);
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = text, .other = said, .cap = EMBED_SIZEOF(text)) != 0;
}

static void read_checked(void)
{
    const ReddoSkeletonSequenceRead setup = read_at(REDDO2D_NONE, 0u, EMBED_NULL, EMBED_NULL);
    unsigned int rows[REDDO_SKELETON_SEQUENCE_ROWS];
    check_that(setup.found && (setup.sequence.count == 4u) && (setup.sequence.start == 2u) &&
                   (EMBED_CALL(reddo_skeleton_sequence.rows, ReddoSkeletonSequenceCfg, .read = &setup,
                               .rows_out = rows) == 4u) &&
                   (rows[2] == REDDO_SKELETON_SEQUENCE_FRAME) && (rows[3] == REDDO_SKELETON_SEQUENCE_PATH) &&
                   row_says(&setup, 0, REDDO_SKELETON_SEQUENCE_RANGE, "2-5") &&
                   row_says(&setup, 0, REDDO_SKELETON_SEQUENCE_FRAME, "1"),
               "setup mode shows the check, the range, the frame and the path");
    const ReddoSkeletonSequenceRead loops = read_at(0u, 2u, EMBED_NULL, EMBED_NULL);
    check_that((loops.amounts[REDDO2D_SEQUENCE_INDEX] == 2.0) && !loops.keyed &&
                   (EMBED_CALL(reddo_skeleton_sequence.rows, ReddoSkeletonSequenceCfg, .read = &loops, .animates = 1,
                               .rows_out = rows) == REDDO_SKELETON_SEQUENCE_PATH) &&
                   row_says(&loops, 1, REDDO_SKELETON_SEQUENCE_FPS, "10") &&
                   row_says(&loops, 1, REDDO_SKELETON_SEQUENCE_FRAME, "2"),
               "animate mode shows the key before the frame on show, played up to it");
    const ReddoSkeletonSequenceRead holds = read_at(0u, 5u, EMBED_NULL, EMBED_NULL);
    check_that(holds.keyed && (holds.amounts[REDDO2D_SEQUENCE_INDEX] == 3.0) &&
                   (EMBED_CALL(reddo_skeleton_sequence.fps, ReddoSkeletonSequenceCfg, .read = &holds) == 10.0),
               "a key at the frame on show is that key, and no seconds give the FPS of the skeleton");
    static const double s_changes[REDDO2D_ATTACHMENTS][REDDO_SKELETON_SEQUENCE_VALUES] = {{0.0, 1.0, 0.0}};
    static const unsigned long long s_changed[REDDO_SKELETON_DEFORM_WORDS] = {1ULL};
    const ReddoSkeletonSequenceRead changed = read_at(0u, 5u, s_changed, s_changes);
    check_that(changed.amounts[REDDO2D_SEQUENCE_INDEX] == 1.0, "a change that no key holds shows over the key");
}

// the number `number` inside the bounds of the row `row` of a sequence of 4 images
static double ended(unsigned int row, double number)
{
    const ReddoSkeletonSequenceRead read = {.sequence = {.count = 4u}};
    return EMBED_CALL(reddo_skeleton_sequence.ended, ReddoSkeletonSequenceCfg, .read = &read, .row = row,
                      .number = number);
}

// 1 where the range `text` of `length` bytes is another range than 2 to 5, with the sequence into `out`
static int ranged(const char *text, unsigned long long length, Reddo2dSequence *out)
{
    const ReddoSkeletonSequenceRead read = {.sequence = {.count = 4u, .start = 2u, .setup = 3u}};
    return EMBED_CALL(reddo_skeleton_sequence.ranged, ReddoSkeletonSequenceCfg, .read = &read, .text = text,
                      .length = length, .sequence_out = out);
}

static void numbers_checked(void)
{
    check_that(
        (ended(REDDO_SKELETON_SEQUENCE_FRAME, 9.0) == 3.0) && (ended(REDDO_SKELETON_SEQUENCE_FRAME, -1.0) == 0.0) &&
            (ended(REDDO_SKELETON_SEQUENCE_FRAME, 1.6) == 2.0) && (ended(REDDO_SKELETON_SEQUENCE_FPS, 0.0) == 0.01) &&
            (ended(REDDO_SKELETON_SEQUENCE_FPS, 1.5) == 1.5) && (ended(REDDO_SKELETON_SEQUENCE_FPS, 5000.0) == 1000.0),
        "a frame stays a whole one inside the range, and FPS stays inside its bounds");
    Reddo2dSequence out = {0};
    check_that(ranged("01-03", 5ULL, &out) && (out.start == 1u) && (out.count == 3u) && (out.digits == 2u) &&
                   (out.setup == 2u),
               "a range with a 0 before it gives the least digits, and keeps its setup frame inside it");
    check_that(ranged("7", 1ULL, &out) && (out.start == 7u) && (out.count == 1u), "one number is a range of one image");
    check_that(!ranged("2-5", 3ULL, &out) && !ranged("5-2", 3ULL, &out) && !ranged("2-", 2ULL, &out),
               "the same range, a range that goes back and an open range give no change");
    const ReddoSkeletonSequenceRead read = {
        .path = "walk", .sequence = {.count = 4u, .start = 2u, .digits = 3u, .setup = 1u}, .fps = 20.0};
    char path[REDDO2D_CHAIN_BYTES];
    check_that(EMBED_CALL(reddo_skeleton_sequence.path, ReddoSkeletonSequenceCfg, .read = &read, .text_out = path) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = path, .other = "walk003", .cap = EMBED_SIZEOF(path)),
               "the path takes the number of the setup frame");
    double amounts[REDDO_SKELETON_SEQUENCE_VALUES];
    EMBED_CALL(reddo_skeleton_sequence.amounts, ReddoSkeletonSequenceCfg, .read = &read, .row = REDDO2D_SEQUENCE_MODE,
               .number = (double)REDDO2D_SEQUENCE_PINGPONG, .amounts_out = amounts);
    check_that((amounts[REDDO2D_SEQUENCE_MODE] == (double)REDDO2D_SEQUENCE_PINGPONG) &&
                   (amounts[REDDO2D_SEQUENCE_DELAY] == 0.05),
               "a mode that plays takes the seconds of the FPS on show");
}

static void rows_checked(void)
{
    const unsigned long long changed[REDDO_SKELETON_DEFORM_WORDS] = {0ULL};
    const char texts[REDDO_SKELETON_SEQUENCE_ROWS][REDDO_SKELETON_FIELD_BYTES] = {"", "1-4"};
    ReddoSkeletonSequenceRead read = {.found = 1, .sequence = {.count = 4u}, .keyer = 0u, .keyed = 1};
    read.amounts[REDDO2D_SEQUENCE_MODE] = (double)REDDO2D_SEQUENCE_ONCE_REVERSE;
    unsigned int rows[REDDO_SKELETON_SEQUENCE_ROWS];
    ReddoSkeletonConstraintShown shown;
    ReddoSkeletonSequenceCfg call = {.read = &read,
                                     .animates = 1,
                                     .keys = 1,
                                     .rows_out = rows,
                                     .rows_read = rows,
                                     .texts_read = texts,
                                     .changed_read = changed,
                                     .shown_out = &shown};
    call.count = reddo_skeleton_sequence.rows(&call);
    reddo_skeleton_sequence.shown(&call);
    check_that((shown.rows == REDDO_SKELETON_SEQUENCE_PATH) && (shown.row[0].lit == 1u) && (shown.row[0].locked == 1) &&
                   (shown.row[1].state == REDDO_SKELETON_EDITOR_KEY_KEYED) && (shown.row[1].beside == 1),
               "animate mode locks the check, and the range has the key button");
    check_that((shown.row[2].lit == REDDO_SKELETON_CONSTRAINT_CHOICES) && (shown.row[3].lit == 0u) &&
                   (shown.row[4].beside == 0) && (shown.row[5].beside == 1) && (shown.row[5].locked == 0),
               "a mode lights its word in its own row alone, and Frame stands beside FPS");
    check_that((EMBED_CALL(reddo_skeleton_sequence.moded, ReddoSkeletonSequenceCfg,
                           .row = REDDO_SKELETON_SEQUENCE_REVERSES, .word = 1u) == REDDO2D_SEQUENCE_LOOP_REVERSE) &&
                   (EMBED_CALL(reddo_skeleton_sequence.moded, ReddoSkeletonSequenceCfg,
                               .row = REDDO_SKELETON_SEQUENCE_REVERSES, .word = 3u) == REDDO2D_NONE) &&
                   (EMBED_CALL(reddo_skeleton_sequence.moded, ReddoSkeletonSequenceCfg,
                               .row = REDDO_SKELETON_SEQUENCE_FPS) == REDDO2D_NONE),
               "a word gives its mode, and a place with no word gives none");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(1u << 26u);
    read_checked();
    numbers_checked();
    rows_checked();
    return check_ended();
}
