// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_problems.c: the floating Problems pane of the skeleton view (skeletonview_panes.c), as the Problems view
// of Spine 4.3. A row has the icon of its record, its name and a sentence. A press on a row selects the record. A
// problem with a fix has a Fix button at its right, and the button in the title fixes each of them.
//
// While there is a problem, the viewport has a warning at its top right, and a press on it opens the pane
#include "skeletonview_internal.h"

#include "text/messages/messages.h"

// the width of the pane at the scale 1, and the bytes of the text of a row
#define PROBLEMS_WIDTH 620
#define PROBLEMS_BYTES 320u
#define PROBLEMS_FIX "hammer"

// the sentence of each kind of problem. That of a weight goes on with the name of its bone
static const char *const s_problem_words[REDDO2D_PROBLEM_KINDS] = {
    [REDDO2D_PROBLEM_TARGET_SKIN] = "skeleton.problem.target-skin",
    [REDDO2D_PROBLEM_BONES_SKIN] = "skeleton.problem.bones-skin",
    [REDDO2D_PROBLEM_IK_INHERIT] = "skeleton.problem.ik-inherit",
    [REDDO2D_PROBLEM_CHAIN_SCALE] = "skeleton.problem.chain-scale",
    [REDDO2D_PROBLEM_PHYSICS_IDLE] = "skeleton.problem.physics-idle",
    [REDDO2D_PROBLEM_PHYSICS_LENGTH] = "skeleton.problem.physics-length",
    [REDDO2D_PROBLEM_PHYSICS_RANGE] = "skeleton.problem.physics-range",
    [REDDO2D_PROBLEM_WEIGHT_SKIN] = "skeleton.problem.weight-skin",
    [REDDO2D_PROBLEM_WEIGHT_BONE] = "skeleton.problem.weight-bone",
    [REDDO2D_PROBLEM_INFLUENCES] = "skeleton.problem.influences",
    [REDDO2D_PROBLEM_IMAGE] = "skeleton.problem.image",
    [REDDO2D_PROBLEM_SOUND] = "skeleton.problem.sound",
    [REDDO2D_PROBLEM_IMAGES_LIMITED] = "skeleton.problem.limited",
    [REDDO2D_PROBLEM_AUDIO_LIMITED] = "skeleton.problem.limited",
    [REDDO2D_PROBLEM_PSD] = "skeleton.problem.psd"};

void skeletonview_problems_laid(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonProblemsShown *const problems = &args->shown->problems;
    Rect *const parts = args->laid_out->panes[REDDO_SKELETON_PANE_PROBLEMS];
    const int bar = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_BAR);
    const int gap = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_GAP);
    const int high = bar - (2 * gap);
    // the rows are a few, far inside an int. An empty list has a row for its sentence
    const int rows = (problems->rows != 0u) ? (int)problems->rows : 1;
    const Rect inner = EMBED_CALL(
        skeletonview_pane_framed, SkeletonviewCtx, .work = work, .shown = args->shown, .laid_out = args->laid_out,
        .at = REDDO_SKELETON_PANE_PROBLEMS,
        .rect = {0, 0, EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = PROBLEMS_WIDTH),
                 rows * high});
    if (problems->fixes)
    {
        // the button of the title stands next to its close mark
        parts[1].width -= high + gap;
        parts[REDDO_SKELETONVIEW_PROBLEMS_MEND] = (Rect){parts[2].x - high - gap, parts[2].y, high, high};
    }
    for (unsigned int at = 0u; at < problems->rows; at += 1u)
    {
        const int fixes = problems->row[at]->problem.fixes != 0u;
        const Rect row = {inner.x, inner.y + ((int)at * high), inner.width - high - gap, high};
        parts[REDDO_SKELETONVIEW_PROBLEMS_ROW + at] = row;
        parts[REDDO_SKELETONVIEW_PROBLEMS_FIX + at] =
            (Rect){row.x + row.width + gap, row.y, fixes ? high : 0, fixes ? high : 0};
    }
}

unsigned int skeletonview_problems_press(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const unsigned int part = args->at;
    if (part == REDDO_SKELETONVIEW_PROBLEMS_MEND)
    {
        return EMBED_CALL(reddo_skeleton_problems.mended, ReddoSkeletonEditorCfg, .key = shown->key) ? WORK_EDITED
                                                                                                     : WORK_TAKEN;
    }
    const int fixes = part >= REDDO_SKELETONVIEW_PROBLEMS_FIX;
    const unsigned int at = part - (fixes ? REDDO_SKELETONVIEW_PROBLEMS_FIX : REDDO_SKELETONVIEW_PROBLEMS_ROW);
    if (at >= shown->problems.rows)
    {
        return WORK_TAKEN;
    }
    const unsigned int place = shown->problems.place[at];
    if (fixes)
    {
        return EMBED_CALL(reddo_skeleton_problems.fixed, ReddoSkeletonEditorCfg, .key = shown->key, .at = place)
                   ? WORK_EDITED
                   : WORK_TAKEN;
    }
    const unsigned int line = shown->problems.row[at]->line;
    const unsigned int row = EMBED_CALL(reddo_skeleton_problems.found, ReddoSkeletonEditorCfg, .at = place);
    if (row == REDDO2D_NONE)
    {
        return WORK_TAKEN;
    }
    EMBED_CALL(reddo_skeleton_editor.tree_picked, ReddoSkeletonEditorCfg, .at = row);
    if (line != 0u)
    {
        EMBED_CALL(skeletonview_cursor_put, SkeletonviewCtx, .key = shown->key, .line = line);
        EMBED_CALL(reddo_skeleton_vertices.shaped, ReddoSkeletonEditorCfg, .key = shown->key, .line = line);
    }
    ReddoSkeletonEditorShown after;
    SkeletonviewLaid laid;
    EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = args->work, .shown_out = &after, .laid_out = &laid);
    EMBED_CALL(skeletonview_row_followed, SkeletonviewCtx, .work = args->work, .shown = &after, .laid = &laid);
    return WORK_CURSOR;
}

int skeletonview_problems_wheel(const SkeletonviewCtx *args)
{
    EMBED_CALL(reddo_skeleton_problems.scrolled, ReddoSkeletonEditorCfg, .rows = args->work->rows);
    return 1;
}

// the row `row` in `rect`: the icon of its record, its name and its sentence
static void problems_row_draw(const SkeletonviewCtx *args, const ReddoSkeletonProblemRow *row)
{
    const WorkCfg *const work = args->work;
    char text[PROBLEMS_BYTES];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, row->name);
    const unsigned long long named = line.at;
    mmgr_line_put(&line, " - ");
    command_line_message_put(&(MessageCfg){.id = s_problem_words[row->problem.kind % REDDO2D_PROBLEM_KINDS],
                                           .out = &line,
                                           .names = (const char *const[]){"bone"},
                                           .values = (const char *const[]){row->bone},
                                           .count = 1u});
    (void)mmgr_line_finish(&line);
    const int x = EMBED_CALL(skeletonview_record_icon_draw, SkeletonviewCtx, .work = work, .rect = args->rect,
                             .x = args->rect.x, .at = row->constraint);
    // the color tags of the name end before the sentence
    const SkeletonviewCtx name = {
        .work = work, .rect = args->rect, .x = x, .text = text, .length = named, .color = work->palette->text};
    skeletonview_name_draw(&name);
    EMBED_CALL(skeletonview_text, SkeletonviewCtx, .work = work, .rect = args->rect,
               .x = x + skeletonview_name_width(&name), .text = text + named, .length = line.at - named,
               .color = work->palette->text);
}

void skeletonview_problems_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonProblemsShown *const problems = &args->shown->problems;
    const Rect *const parts = args->laid->panes[REDDO_SKELETON_PANE_PROBLEMS];
    const int bar = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_BAR);
    const int gap = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_GAP);
    const int high = bar - (2 * gap);
    if (problems->rows == 0u)
    {
        static const char s_none[] = "skeleton.problem.no-problems-found";
        const Rect row = {parts[1].x, parts[1].y + parts[1].height + gap, parts[0].width - (2 * gap), high};
        EMBED_CALL(skeletonview_text, SkeletonviewCtx, .work = work, .rect = row, .x = row.x,
                   .text = command_line_message(s_none),
                   .length =
                       EMBED_CALL(skeletonview_word_length, SkeletonviewCtx, .text = command_line_message(s_none)),
                   .color = work->palette->text_2);
        return;
    }
    // the count of the problems, after the word of the title
    char text[24];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_ch(&line, '(');
    mmgr_line_decimal(&line, problems->count, 1u);
    mmgr_line_ch(&line, ')');
    (void)mmgr_line_finish(&line);
    // the width of a word has a pad at each side
    const int title = EMBED_CALL(skeletonview_word_width, SkeletonviewCtx, .work = work,
                                 .text = command_line_message("skeleton.pane.problems"));
    EMBED_CALL(skeletonview_text, SkeletonviewCtx, .work = work, .rect = parts[1], .x = parts[1].x + title,
               .text = text, .length = line.at, .color = work->palette->text);
    if (problems->fixes)
    {
        EMBED_CALL(skeletonview_control_draw, SkeletonviewCtx, .work = work,
                   .rect = parts[REDDO_SKELETONVIEW_PROBLEMS_MEND], .text = PROBLEMS_FIX, .lit = 0ULL);
    }
    for (unsigned int at = 0u; at < problems->rows; at += 1u)
    {
        problems_row_draw(&(SkeletonviewCtx){.work = work, .rect = parts[REDDO_SKELETONVIEW_PROBLEMS_ROW + at]},
                          problems->row[at]);
        EMBED_CALL(skeletonview_control_draw, SkeletonviewCtx, .work = work,
                   .rect = parts[REDDO_SKELETONVIEW_PROBLEMS_FIX + at], .text = PROBLEMS_FIX, .lit = 0ULL);
    }
}
