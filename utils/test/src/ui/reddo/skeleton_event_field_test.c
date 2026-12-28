// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_event_field_test.c: the check of the properties of an event, with no editor
#include "../../../../../includes/reddo/reddo2d/dopesheet.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_event_field.h"
#include "../../../../../ui/reddo/skeleton/skeleton_run.h"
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

static const char s_text[] = "skeleton o\nfps 10\nbone root\nevent bell int 4 float 0.5 string \"big bell\"\n"
                             "animation ring\ntime 0\nevent bell int 7\ntime 0.5\nevent bell int 9 string \"small\"\n"
                             "end\n";

// the place of the read in parts of a frame, and its animation
typedef struct
{
    unsigned int animation;
    unsigned int frame;
    ReddoSkeletonEventRead read;
} EventAsked;

static void asked(const Reddo2dSkeleton *skeleton, void *context)
{
    EventAsked *const ask = (EventAsked *)context;
    EMBED_CALL(reddo_skeleton_event_field.read, ReddoSkeletonEventFieldCfg, .skeleton_read = skeleton,
               .animation = ask->animation, .place = ask->frame * REDDO2D_DOPESHEET_PARTS, .read_out = &ask->read);
}

// 1 where the event `event` at the frame `frame` of the animation has the integer `whole` and the string `string`
static int reads(unsigned int event, unsigned int animation, unsigned int frame, double whole, const char *string)
{
    EventAsked ask = {.animation = animation, .frame = frame, .read = {.event = event}};
    const int read =
        EMBED_CALL(reddo_skeleton_run.read, ReddoSkeletonRunCfg, .text = s_text, .length = EMBED_SIZEOF(s_text) - 1u,
                   .use = asked, .context = &ask, .owner = g_view_owner);
    return read && ask.read.found && ask.read.values.whole && (ask.read.line == 4u) &&
           (ask.read.values.amounts[REDDO2D_EVENT_INT] == whole) &&
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = ask.read.values.string, .other = string,
                      .cap = REDDO_SKELETON_FIELD_LONG);
}

// 1 where the text `text` gives the field `field` the number `number`, from the number `had`
static int types(unsigned int field, const char *text, double had, double number)
{
    double made = -1.0;
    return EMBED_CALL(reddo_skeleton_event_field.typed, ReddoSkeletonEventFieldCfg, .field = field, .number = had,
                      .text = text,
                      .length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO_SKELETON_FIELD_LONG),
                      .number_out = &made) &&
           (made == number);
}

// 1 where the field `field` with the number `number` or the text `text` has the value `said` in a statement, EMBED_NULL
// for none
static int states(unsigned int field, double number, const char *text, const char *said)
{
    char word[REDDO_SKELETON_EVENT_WORD];
    const embed_word length =
        (text != EMBED_NULL) ? EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO_SKELETON_FIELD_LONG)
                             : 0u;
    const char *const made = EMBED_CALL(reddo_skeleton_event_field.word, ReddoSkeletonEventFieldCfg, .field = field,
                                        .number = number, .text = text, .length = length, .word_out = word);
    return ((said == EMBED_NULL) || (made == EMBED_NULL))
               ? (said == made)
               : (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = made, .other = said, .cap = EMBED_SIZEOF(word)) !=
                  EMBED_FALSE);
}

static double kept(unsigned int field, double number)
{
    return EMBED_CALL(reddo_skeleton_event_field.kept, ReddoSkeletonEventFieldCfg, .field = field, .number = number);
}

static double stepped(unsigned int field, double number, float steps)
{
    return EMBED_CALL(reddo_skeleton_event_field.stepped, ReddoSkeletonEventFieldCfg, .field = field, .number = number,
                      .steps = steps);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(1u << 26u);
    check_that(reads(0u, REDDO2D_NONE, 0u, 4.0, "big bell"), "with no animation, an event has its own values");
    check_that(reads(0u, 0u, 0u, 7.0, "big bell"), "a key gives its values, and one with no string that of the event");
    check_that(reads(0u, 0u, 5u, 9.0, "small"), "a key gives its string");
    check_that(reads(0u, 0u, 2u, 4.0, "big bell"), "a frame with no key has the values of the event");
    check_that(!reads(1u, 0u, 0u, 0.0, ""), "a lost event has no read");
    check_that((EMBED_CALL(reddo_skeleton_event_field.amount, ReddoSkeletonEventFieldCfg,
                           .field = REDDO_SKELETON_EVENT_VOLUME) == REDDO2D_EVENT_VOLUME) &&
                   (EMBED_CALL(reddo_skeleton_event_field.amount, ReddoSkeletonEventFieldCfg,
                               .field = REDDO_SKELETON_EVENT_AUDIO) == REDDO2D_EVENT_VALUES),
               "a field has its number, and a text has none");
    check_that(types(REDDO_SKELETON_EVENT_INTEGER, "16777217", 0.0, 16777217.0),
               "an integer keeps each digit that is typed");
    check_that(types(REDDO_SKELETON_EVENT_INTEGER, "+3", 4.0, 7.0) &&
                   types(REDDO_SKELETON_EVENT_INTEGER, "-3", 4.0, -3.0) &&
                   types(REDDO_SKELETON_EVENT_FLOAT, "0.25", 0.0, 0.25),
               "a plus before a number adds it, and a minus gives a negative one");
    check_that(!types(REDDO_SKELETON_EVENT_INTEGER, "4", 4.0, 4.0) &&
                   !types(REDDO_SKELETON_EVENT_FLOAT, "bell", 0.0, 0.0),
               "the same number and a word change nothing");
    check_that((kept(REDDO_SKELETON_EVENT_VOLUME, 3.0) == 1.0) && (kept(REDDO_SKELETON_EVENT_BALANCE, -3.0) == -1.0) &&
                   (kept(REDDO_SKELETON_EVENT_INTEGER, 12.0) == 12.0),
               "a number stays inside the range of its field");
    check_that((stepped(REDDO_SKELETON_EVENT_INTEGER, 4.0, -0.1f) == 3.0) &&
                   (stepped(REDDO_SKELETON_EVENT_FLOAT, 1.0, 2.0f) == 3.0),
               "a step of an integer is a whole one");
    check_that(states(REDDO_SKELETON_EVENT_INTEGER, 5.0, EMBED_NULL, "5") &&
                   states(REDDO_SKELETON_EVENT_STRING, 0.0, "ding", "\"ding\""),
               "a value goes into the statement, a text in quotes");
    check_that(states(REDDO_SKELETON_EVENT_VOLUME, 1.0, EMBED_NULL, EMBED_NULL) &&
                   states(REDDO_SKELETON_EVENT_STRING, 0.0, "", EMBED_NULL),
               "a value at its default has no key in the statement");
    return check_ended();
}
