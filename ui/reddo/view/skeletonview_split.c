// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_split.c: the pane of Split of Spine for a bone. It stands at the top of the viewport, or at its foot
// where it covers a bone that it splits. Its title stands in its top row. Under it stand the field and the slider of
// the number of bones, then those of the percentage under its title. Nested and Fibonacci follow, then OK and Cancel.
//
// While the pane is open, marks across each bone show where the new bones end, as in Spine 4.3.
//
// An option is lit while it is on. OK or Enter splits the bones, and Enter takes the number of the open field first.
// Cancel or Escape closes the pane
#include "skeletonview_internal.h"

#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "text/messages/messages.h"

// the pixels of a mark of the split to each side of its bone
#define SPLIT_MARK 5
// the bytes of a title of the pane at most
#define SPLIT_TITLE 64ULL

// the title of the pane, and the words of its options and its buttons as Spine names them
static const char *const s_split_titles[REDDO_SKELETON_SPLIT_NUMBERS] = {
    "skeleton.split.enter-the-number-of-bones-for-the-split", "skeleton.split.percentage"};
static const char *const s_split_words[REDDO_SKELETONVIEW_SPLIT_PARTS] = {"",
                                                                          "",
                                                                          "",
                                                                          "",
                                                                          "",
                                                                          "skeleton.split.nested",
                                                                          "skeleton.split.fibonacci",
                                                                          "skeleton.split.ok",
                                                                          "skeleton.split.cancel"};
_Static_assert((REDDO_SKELETONVIEW_SPLIT_NESTED ==
                (REDDO_SKELETONVIEW_SPLIT_SLIDER + (REDDO_SKELETON_SPLIT_NUMBERS * REDDO_SKELETONVIEW_SPLIT_STEP))) &&
                   (REDDO_SKELETONVIEW_SPLIT_FIBONACCI == (REDDO_SKELETONVIEW_SPLIT_NESTED + 1u)) &&
                   (REDDO_SKELETONVIEW_SPLIT_OK == (REDDO_SKELETONVIEW_SPLIT_FIBONACCI + 1u)) &&
                   (REDDO_SKELETONVIEW_SPLIT_PARTS == (REDDO_SKELETONVIEW_SPLIT_OK + 2u)),
               "skeletonview_split.c: the options stand after the numbers, and OK and Cancel after them");

// The bones that the open pane splits as one rectangle of the viewport, with the reach of a mark round it. It is empty
// where the view has no bones
static Rect split_bones_box(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const SkeletonviewLaid *const laid = args->laid_out;
    const int reach = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = args->work, .pixels = SPLIT_MARK);
    int edges[4] = {0, 0, 0, 0};
    int found = 0;
    const unsigned int count =
        ((shown->bones != EMBED_NULL) && (shown->split.picks != EMBED_NULL)) ? shown->head->bones : 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        if (((shown->split.picks[at / 64u] >> (at % 64u)) & 1ULL) == 0ULL)
        {
            continue;
        }
        const Reddo2dBakeBone *const bone = &shown->bones[at];
        const float ends[4] = {bone->x0, bone->y0, bone->x1, bone->y1};
        for (unsigned int end = 0u; end < 4u; end += 1u)
        {
            const unsigned int axis = end % 2u;
            const int pixel = EMBED_CALL(skeletonview_placed, SkeletonviewCtx, .laid = laid, .place = ends[end],
                                         .start = (axis == 0u) ? laid->box.x : laid->box.y);
            edges[axis] = (!found || (pixel < edges[axis])) ? pixel : edges[axis];
            edges[axis + 2u] = (!found || (pixel > edges[axis + 2u])) ? pixel : edges[axis + 2u];
            // the first two ends give the first corner
            found = found || (end == 1u);
        }
    }
    // a viewport turned over shows the left end at the right
    const int turned[2] = {skeletonview_flip_x(laid, edges[0]), skeletonview_flip_x(laid, edges[2])};
    const int left = (turned[0] < turned[1]) ? turned[0] : turned[1];
    const Rect box = {left - reach, edges[1] - reach, (edges[2] - edges[0]) + (2 * reach),
                      (edges[3] - edges[1]) + (2 * reach)};
    return found ? box : (Rect){0, 0, 0, 0};
}

// The place of the pane of `width` by `height` pixels, which leaves the bones of the split on show. The places along
// the top of the viewport go first, then those along its foot. Where each covers a bone, it is the middle of the top. A
// viewport smaller than the pane shows its top left
static Rect split_place(const SkeletonviewCtx *args, int width, int height, int pad)
{
    const Rect view = args->laid_out->viewport;
    const Rect bones = split_bones_box(args);
    const int lefts[3] = {view.x + ((view.width - width) / 2), view.x + pad, view.x + view.width - width - pad};
    const int tops[2] = {view.y + pad, view.y + view.height - height - pad};
    Rect place = {0, 0, 0, 0};
    int found = 0;
    for (unsigned int at = 0u; at < 6u; at += 1u)
    {
        const int left = lefts[at % 3u];
        const int top = tops[at / 3u];
        const Rect here = {(left > view.x) ? left : view.x, (top > view.y) ? top : view.y, width, height};
        const int covers = (here.x < (bones.x + bones.width)) && (bones.x < (here.x + here.width)) &&
                           (here.y < (bones.y + bones.height)) && (bones.y < (here.y + here.height));
        place = ((at == 0u) || (!found && !covers)) ? here : place;
        found = found || !covers;
    }
    return place;
}

void skeletonview_split_laid(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    SkeletonviewLaid *const laid = args->laid_out;
    for (unsigned int at = 0u; at < REDDO_SKELETONVIEW_SPLIT_PARTS; at += 1u)
    {
        laid->split_parts[at] = (Rect){0, 0, 0, 0};
    }
    if (!args->shown->split.open)
    {
        return;
    }
    const int bar = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_BAR);
    const int pad = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_PAD);
    const int gap = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_GAP);
    const int high = bar - (2 * gap);
    const int inner = EMBED_CALL(skeletonview_word_width, SkeletonviewCtx, .work = work,
                                 .text = command_line_message(s_split_titles[REDDO_SKELETON_SPLIT_COUNT]));
    // the pane is one title wide. Each number has a row for its title and one for its field
    const int width = inner + (2 * pad);
    const int rows = (2 * (int)REDDO_SKELETON_SPLIT_NUMBERS) + 2;
    const int height = (rows * high) + ((rows - 1) * gap) + (2 * pad);
    const Rect place = split_place(args, width, height, pad);
    const int x = place.x;
    const int y = place.y;
    const int half = (inner - gap) / 2;
    const int first = x + pad;
    const int second = first + half + gap;
    const int options_y = y + pad + ((rows - 2) * (high + gap));
    const int buttons_y = options_y + high + gap;
    laid->split_parts[0] = (Rect){x, y, width, height};
    for (unsigned int field = 0u; field < REDDO_SKELETON_SPLIT_NUMBERS; field += 1u)
    {
        // the line of the slider stands at the right half of its row, and the field at the left half.
        // The numbers are two, and the rows fit an int
        const int slider_y = y + pad + (((2 * (int)field) + 1) * (high + gap));
        const unsigned int part = field * REDDO_SKELETONVIEW_SPLIT_STEP;
        laid->split_parts[REDDO_SKELETONVIEW_SPLIT_SLIDER + part] = (Rect){first, slider_y, inner, high};
        laid->split_parts[REDDO_SKELETONVIEW_SPLIT_FIELD + part] = (Rect){first, slider_y, half, high};
    }
    laid->split_parts[REDDO_SKELETONVIEW_SPLIT_NESTED] = (Rect){first, options_y, half, high};
    laid->split_parts[REDDO_SKELETONVIEW_SPLIT_FIBONACCI] = (Rect){second, options_y, half, high};
    laid->split_parts[REDDO_SKELETONVIEW_SPLIT_OK] = (Rect){first, buttons_y, half, high};
    laid->split_parts[REDDO_SKELETONVIEW_SPLIT_OK + 1u] = (Rect){second, buttons_y, half, high};
}

int skeletonview_split_hit(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    // a part of the pane stands over its ground, and so the search goes from the last part to the
    // ground
    for (unsigned int at = REDDO_SKELETONVIEW_SPLIT_PARTS; at > 0u; at -= 1u)
    {
        if (EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = args->laid->split_parts[at - 1u],
                       .x = work->x, .y = work->y))
        {
            *work->index_out = REDDO_SKELETONVIEW_SPLIT + at - 1u;
            return 1;
        }
    }
    return 0;
}

// OK on the pane of the view `key`: the bones split, and the cursor of the text on the statement of
// the bone on show
static unsigned int split_taken(const char *key)
{
    const unsigned int line = EMBED_CALL(reddo_skeleton_split.put, ReddoSkeletonEditorCfg, .key = key);
    if (line == 0u)
    {
        return WORK_TAKEN;
    }
    EMBED_CALL(skeletonview_cursor_put, SkeletonviewCtx, .key = key, .line = line);
    return WORK_EDITED;
}

// the number `field` at the place of the pointer on its slider
static void split_slid(const SkeletonviewCtx *args, unsigned int field)
{
    const Rect slider =
        args->laid->split_parts[REDDO_SKELETONVIEW_SPLIT_SLIDER + (field * REDDO_SKELETONVIEW_SPLIT_STEP)];
    EMBED_CALL(reddo_skeleton_split.slid, ReddoSkeletonEditorCfg, .at = field,
               .place = skeletonview_slider_share(slider, args->work->x));
}

unsigned int skeletonview_split_press(const SkeletonviewCtx *args)
{
    const unsigned int index = args->work->index;
    if ((index < REDDO_SKELETONVIEW_SPLIT) || (index >= (REDDO_SKELETONVIEW_SPLIT + REDDO_SKELETONVIEW_SPLIT_PARTS)))
    {
        return WORK_PASSED;
    }
    const unsigned int part = index - REDDO_SKELETONVIEW_SPLIT;
    switch (part)
    {
    case REDDO_SKELETONVIEW_SPLIT_SLIDER:
    case REDDO_SKELETONVIEW_SPLIT_SLIDER + REDDO_SKELETONVIEW_SPLIT_STEP:
        split_slid(args, (part - REDDO_SKELETONVIEW_SPLIT_SLIDER) / REDDO_SKELETONVIEW_SPLIT_STEP);
        break;
    case REDDO_SKELETONVIEW_SPLIT_FIELD:
    case REDDO_SKELETONVIEW_SPLIT_FIELD + REDDO_SKELETONVIEW_SPLIT_STEP:
        EMBED_CALL(reddo_skeleton_field.opened, ReddoSkeletonEditorCfg,
                   .at = REDDO_SKELETON_FIELD_SPLIT +
                         ((part - REDDO_SKELETONVIEW_SPLIT_FIELD) / REDDO_SKELETONVIEW_SPLIT_STEP));
        break;
    case REDDO_SKELETONVIEW_SPLIT_NESTED:
    case REDDO_SKELETONVIEW_SPLIT_FIBONACCI:
        EMBED_CALL(reddo_skeleton_split.turned, ReddoSkeletonEditorCfg,
                   .at = (part == REDDO_SKELETONVIEW_SPLIT_NESTED) ? REDDO2D_SPLIT_NESTED : REDDO2D_SPLIT_FIBONACCI);
        break;
    case REDDO_SKELETONVIEW_SPLIT_OK:
        return split_taken(args->shown->key);
    case REDDO_SKELETONVIEW_SPLIT_OK + 1u:
        EMBED_CALL(reddo_skeleton_split.closed, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
        break;
    default:
        // the ground takes the press and does nothing
        break;
    }
    return WORK_TAKEN;
}

unsigned int skeletonview_split_moved(const SkeletonviewCtx *args)
{
    if (!EMBED_CALL(reddo_skeleton_split.held, ReddoSkeletonEditorCfg, .key = EMBED_NULL))
    {
        return WORK_PASSED;
    }
    ReddoSkeletonEditorShown shown;
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .shown_out = &shown);
    // the bit of a pressed slider is that of its number
    split_slid(args, shown.split.held - 1u);
    return WORK_TAKEN;
}

void skeletonview_split_checks(const SkeletonviewCtx *args)
{
    args->checks->box = REDDO_SKELETONVIEW_SPLIT_FIELD;
    skeletonview_check_put(args->checks, command_line_message(s_split_words[REDDO_SKELETONVIEW_SPLIT_NESTED]),
                           REDDO_SKELETONVIEW_SPLIT_NESTED);
    skeletonview_check_put(args->checks, command_line_message(s_split_words[REDDO_SKELETONVIEW_SPLIT_FIBONACCI]),
                           REDDO_SKELETONVIEW_SPLIT_FIBONACCI);
}

// 1 where the open field is one of the pane
static int split_fielded(const ReddoSkeletonEditorShown *shown)
{
    return shown->field_open && (shown->field >= REDDO_SKELETON_FIELD_SPLIT) &&
           (shown->field < (REDDO_SKELETON_FIELD_SPLIT + REDDO_SKELETON_SPLIT_NUMBERS));
}

unsigned int skeletonview_split_key(const SkeletonviewCtx *args)
{
    ReddoSkeletonEditorShown shown;
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .shown_out = &shown);
    // the open field of another part takes its keys first
    if (!shown.split.open || (shown.field_open && !split_fielded(&shown)))
    {
        return WORK_PASSED;
    }
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->work->name, .other = "Enter", .cap = 16ULL))
    {
        (void)EMBED_CALL(reddo_skeleton_field.key, ReddoSkeletonEditorCfg, .name = args->work->name);
        return split_taken(shown.key);
    }
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->work->name, .other = "Escape", .cap = 16ULL))
    {
        EMBED_CALL(reddo_skeleton_field.closed, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
        EMBED_CALL(reddo_skeleton_split.closed, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
        return WORK_TAKEN;
    }
    return WORK_PASSED;
}

// the number `field` of the pane: its title, and under it its field and its slider
static void split_number_draw(const SkeletonviewCtx *args, unsigned int field)
{
    const WorkCfg *const work = args->work;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const unsigned int part = field * REDDO_SKELETONVIEW_SPLIT_STEP;
    const Rect slider = args->laid->split_parts[REDDO_SKELETONVIEW_SPLIT_SLIDER + part];
    const int gap = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_GAP);
    const Rect title = {slider.x, slider.y - slider.height - gap, slider.width, slider.height};
    const char *const word = command_line_message(s_split_titles[field]);
    EMBED_CALL(skeletonview_text, SkeletonviewCtx, .work = work, .rect = title, .x = title.x, .text = word,
               .length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = word, .cap = SPLIT_TITLE),
               .color = work->palette->text);
    skeletonview_slider_draw(work, &(SkeletonviewSlider){.rect = slider,
                                                         .text = "",
                                                         .length = 0u,
                                                         .share = shown->split.share[field],
                                                         .held = (shown->split.held - 1u) == field});
    const int open = shown->field_open && (shown->field == (REDDO_SKELETON_FIELD_SPLIT + field));
    const char *const text = open ? shown->field_text : shown->split.text[field];
    const unsigned long long length =
        open ? (unsigned long long)shown->field_length
             : EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO_SKELETON_FIELD_BYTES);
    // an open field is 1 or 0
    EMBED_CALL(skeletonview_box_draw, SkeletonviewCtx, .work = work, .shown = shown,
               .rect = args->laid->split_parts[REDDO_SKELETONVIEW_SPLIT_FIELD + part], .text = text, .length = length,
               .lit = (unsigned long long)open);
}

void skeletonview_split_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const SkeletonviewLaid *const laid = args->laid;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const Rect pane = laid->split_parts[0];
    if (EMBED_CALL(glass_raster_rect.rect_empty, RasterRectCfg, .rect = pane))
    {
        return;
    }
    EMBED_CALL(skeletonview_panel_draw, SkeletonviewCtx, .work = work, .rect = pane);
    for (unsigned int field = 0u; field < REDDO_SKELETON_SPLIT_NUMBERS; field += 1u)
    {
        split_number_draw(args, field);
    }
    const unsigned int on[REDDO_SKELETONVIEW_SPLIT_PARTS] = {
        [REDDO_SKELETONVIEW_SPLIT_NESTED] = shown->split.options & REDDO2D_SPLIT_NESTED,
        [REDDO_SKELETONVIEW_SPLIT_FIBONACCI] = shown->split.options & REDDO2D_SPLIT_FIBONACCI};
    for (unsigned int at = REDDO_SKELETONVIEW_SPLIT_NESTED; at < REDDO_SKELETONVIEW_SPLIT_PARTS; at += 1u)
    {
        EMBED_CALL(skeletonview_word_draw, SkeletonviewCtx, .work = work, .rect = laid->split_parts[at],
                   .text = command_line_message(s_split_words[at]), .lit = (on[at] != 0u) ? 1ULL : 0ULL);
    }
    EMBED_CALL(skeletonview_checks_draw, SkeletonviewCtx, .work = work, .shown = shown,
               .at = REDDO_SKELETONVIEW_DIALOG_SPLIT, .from_parts = laid->split_parts);
}

// a mark across the bone `bone` at the share `share` of its length, SPLIT_MARK pixels to each side
static void split_mark_draw(const SkeletonviewCtx *args, const Reddo2dBakeBone *bone, float share)
{
    const float across = bone->x1 - bone->x0;
    const float down = bone->y1 - bone->y0;
    const float length = arith_hypot_f32(across, down);
    const float units = args->laid->units;
    if ((length <= 0.0f) || (units <= 0.0f))
    {
        return;
    }
    // a mark is a few pixels, which a float holds whole
    const float half =
        (float)EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = args->work, .pixels = SPLIT_MARK) / units;
    const float side_x = (-down / length) * half;
    const float side_y = (across / length) * half;
    const float x = bone->x0 + (across * share);
    const float y = bone->y0 + (down * share);
    skeletonview_frame_line(args, x - side_x, y - side_y, x + side_x, y + side_y, args->work->palette->text);
}

void skeletonview_split_marks_draw(const SkeletonviewCtx *args)
{
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const ReddoSkeletonSplitShown *const split = &shown->split;
    if (!split->open || (split->picks == EMBED_NULL) || (shown->bones == EMBED_NULL))
    {
        return;
    }
    for (unsigned int at = 0u; at < shown->head->bones; at += 1u)
    {
        const int splits = ((split->picks[at / 64u] >> (at % 64u)) & 1ULL) != 0ULL;
        for (unsigned int piece = 1u; splits && (piece < split->number[REDDO_SKELETON_SPLIT_COUNT]); piece += 1u)
        {
            split_mark_draw(args, &shown->bones[at], split->ends[piece]);
        }
    }
}
