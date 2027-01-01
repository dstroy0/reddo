// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_field_test.c: the check of the fields that take a typed text, with no editor
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_editor.h"
#include "../../../../../ui/reddo/skeleton/skeleton_field.h"
#include "../../check/check.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "program/command_line/commands.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

static char s_text[REDDO_SKELETON_FIELD_LONG];

// 1 where the field `field` has the owner `owner` and the place `at`
static int owns(unsigned int field, unsigned int owner, unsigned int at)
{
    const ReddoSkeletonFieldOwner own =
        EMBED_CALL(reddo_skeleton_field_rule.owner, ReddoSkeletonFieldCfg, .field = field);
    return (own.owner == owner) && (own.at == at);
}

// the text `text` typed into the field `field` after `kept` bytes: the new length, REDDO2D_NONE for a refusal
static unsigned int typed(unsigned int field, const char *text, unsigned int kept)
{
    return EMBED_CALL(reddo_skeleton_field_rule.put, ReddoSkeletonFieldCfg, .field = field, .text = text,
                      .length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 64u), .kept = kept,
                      .digits = 6u, .text_out = s_text);
}

static ReddoSkeletonFieldStep stepped(const char *key)
{
    return EMBED_CALL(reddo_skeleton_field_rule.stepped, ReddoSkeletonFieldCfg, .text = key);
}

static void owners_checked(void)
{
    check_that(owns(REDDO_SKELETON_FIELD_END, REDDO_SKELETON_FIELD_OF_BAR, 2u), "Loop End belongs to the bar");
    check_that(owns(REDDO_SKELETON_FIELD_VALUES, REDDO_SKELETON_FIELD_OF_VALUE, 0u),
               "a tool has its fields after the bar");
    check_that(owns(REDDO_SKELETON_FIELD_REPLACE, REDDO_SKELETON_FIELD_OF_REPLACE, 1u),
               "Find and Replace belong to one pane");
    check_that(owns(REDDO_SKELETON_FIELD_CONSTRAINT + 3u, REDDO_SKELETON_FIELD_OF_CONSTRAINT, 3u),
               "a row of a constraint has its place");
    check_that(
        owns(REDDO_SKELETON_SLIDER(2u, 5u), REDDO_SKELETON_FIELD_OF_SLIDER, (2u * REDDO_SKELETON_PANE_SLIDERS) + 5u),
        "a slider has its place over each pane");
}

static void typed_checked(void)
{
    check_that((typed(REDDO_SKELETON_FIELD_FRAME, "12.5", 0u) == 4u) && (s_text[2] == '.'),
               "a frame can stand between two frames");
    check_that(typed(REDDO_SKELETON_FIELD_START, "1.5", 0u) == REDDO2D_NONE, "Loop Start is a whole frame");
    check_that(typed(REDDO_SKELETON_FIELD_VALUES, "*2", 1u) == 3u, "a tool takes an act before its number");
    check_that((typed(REDDO_SKELETON_FIELD_VALUES, "clamp(v, 0, 10) += 2", 0u) == 20u) &&
                   (typed(REDDO_SKELETON_FIELD_VALUES, "2^3", 0u) == REDDO2D_NONE) &&
                   (typed(REDDO_SKELETON_FIELD_VALUES, "2;", 0u) == REDDO2D_NONE) &&
                   (typed(REDDO_SKELETON_FIELD_VALUES, "2", REDDO_SKELETON_MATH_BYTES - 1u) == REDDO2D_NONE),
               "a tool takes the bytes of math alone, up to the length of a text with math");
    check_that(typed(REDDO_SKELETON_FIELD_COLOR, "ff00", 4u) == REDDO2D_NONE, "a color has no room past its digits");
    check_that(typed(REDDO_SKELETON_FIELD_COLOR, "g", 0u) == REDDO2D_NONE, "a color takes hex digits alone");
    check_that((typed(REDDO_SKELETON_FIELD_RENAME, "left\"arm", 0u) == REDDO2D_NONE) &&
                   (typed(REDDO_SKELETON_FIELD_RENAME, "left arm", 0u) == 8u) &&
                   (typed(REDDO_SKELETON_FIELD_SEARCH, "left arm", 0u) == 8u),
               "a name can have a blank and no quote, and a search can have a blank");
    // a letter of two bytes after one of one byte
    static const char s_word[4] = "a\xc3\xa9";
    check_that(EMBED_CALL(reddo_skeleton_field_rule.erased, ReddoSkeletonFieldCfg, .text = s_word, .kept = 3u) == 1u,
               "Backspace takes a whole character");
    check_that(EMBED_CALL(reddo_skeleton_field_rule.erased, ReddoSkeletonFieldCfg, .text = s_word, .kept = 0u) == 0u,
               "Backspace in an empty field does nothing");
    check_that(EMBED_CALL(reddo_skeleton_field_rule.erased, ReddoSkeletonFieldCfg, .text = "arm left", .kept = 8u,
                          .words = 1) == 4u,
               "Ctrl with Backspace takes the last word");
}

static void steps_checked(void)
{
    check_that((stepped("Up").steps == 1.0f) && (stepped("Shift+Down").steps == -1.0f) && stepped("Shift+Down").fine,
               "Up and Down step a number, and Shift makes the step smaller");
    check_that(stepped("Left").steps == 0.0f, "another key is no step");
    check_that(
        EMBED_CALL(reddo_skeleton_field_rule.steps, ReddoSkeletonFieldCfg, .field = REDDO_SKELETON_FIELD_LENGTH) &&
            !EMBED_CALL(reddo_skeleton_field_rule.steps, ReddoSkeletonFieldCfg, .field = REDDO_SKELETON_FIELD_COLOR) &&
            !EMBED_CALL(reddo_skeleton_field_rule.steps, ReddoSkeletonFieldCfg, .field = REDDO_SKELETON_FIELD_FRAME),
        "a length has steps, and a color and a frame have none");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(1u << 26u);
    char error_text[1024];
    VerbaLinea why = mmgr_line_over(error_text, EMBED_SIZEOF(error_text));
    // the keys of the fields come from the catalog, as main.c reads it
    check_that(EMBED_CALL(command_line_commands.read, CommandsCfg, .err_msg = &why),
               "the catalog of the commands reads");
    owners_checked();
    typed_checked();
    steps_checked();
    return check_ended();
}
