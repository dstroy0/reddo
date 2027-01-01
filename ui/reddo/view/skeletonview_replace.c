// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_replace.c: the pane of Find and replace in the middle of the viewport, as in Spine.
//
// The left half has the fields Find and Replace, the options, the scopes, Name and Path, and the types of nodes. A word
// is lit while it is on. The right half has the matches, each with a check, its name, an arrow and its new name. The
// arrow is green where the new name can go, and red where it cannot. The wheel moves the matches.
//
// Tab goes from one field to the other. Enter replaces, Mod and Enter selects the matches in the tree, and Escape
// closes the pane
#include "skeletonview_internal.h"

#include "../../../includes/reddo/reddo2d/edit_tree.h"
#include "../../../includes/reddo/window/key.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "text/messages/messages.h"
#include "window/input_event.h"

// the words of the parts, as Spine names them. The ground, the fields and the matches have none
static const char *const s_replace_words[REDDO_SKELETONVIEW_REPLACE_ROW] = {"",
                                                                            "",
                                                                            "",
                                                                            "skeleton.replace.match-case",
                                                                            "skeleton.replace.first-occurrence",
                                                                            "skeleton.replace.regular-expression",
                                                                            "skeleton.replace.unused",
                                                                            "skeleton.replace.missing-images",
                                                                            "skeleton.replace.show-folders",
                                                                            "skeleton.replace.entire-project",
                                                                            "skeleton.replace.tree-selection",
                                                                            "skeleton.replace.current-skin",
                                                                            "skeleton.replace.name",
                                                                            "skeleton.replace.path",
                                                                            "skeleton.replace.bones",
                                                                            "skeleton.replace.slots",
                                                                            "skeleton.replace.skin-placeholders",
                                                                            "skeleton.replace.region",
                                                                            "skeleton.replace.mesh",
                                                                            "skeleton.replace.bounding-box",
                                                                            "skeleton.replace.clipping",
                                                                            "skeleton.replace.path",
                                                                            "skeleton.replace.point",
                                                                            "skeleton.replace.constraints",
                                                                            "skeleton.replace.events",
                                                                            "skeleton.replace.skins",
                                                                            "skeleton.replace.animations",
                                                                            "skeleton.replace.all",
                                                                            "skeleton.replace.none",
                                                                            "skeleton.replace.select",
                                                                            "skeleton.replace.replace",
                                                                            "skeleton.replace.cancel"};
_Static_assert(REDDO_SKELETONVIEW_REPLACE_ACTION == (REDDO_SKELETONVIEW_REPLACE_TYPE + REDDO2D_FIND_TYPES),
               "skeletonview_replace.c: a word for each type stands before the actions");

// The labels at the left of the rows of the pane, and the title
static const char s_replace_title[] = "skeleton.replace.find-and-replace";
#define REPLACE_LABELS 6u
static const char *const s_replace_labels[REPLACE_LABELS] = {
    "skeleton.replace.find",  "skeleton.replace.replace", "",
    "skeleton.replace.scope", "skeleton.replace.field",   "skeleton.replace.types"};

// the rows of the left half: the title, the fields, the options, the scopes, the field and the types
#define REPLACE_ROW_FIND 1
#define REPLACE_ROW_REPLACE 2
#define REPLACE_ROW_OPTIONS 3
#define REPLACE_ROW_SCOPES 5
#define REPLACE_ROW_FIELD 6
#define REPLACE_ROW_TYPES 7
#define REPLACE_ROW_ACTIONS 13
#define REPLACE_HIGH 15

// the widths of the label and of a word of the left half, and that of the matches, in pixels of the page
#define REPLACE_LABEL 58
#define REPLACE_WORD 124
#define REPLACE_MATCHES 330
#define REPLACE_COLUMNS 3u

// the words from `first` on, `count` of them, in columns from the row `row` on
static void replace_words_laid(SkeletonviewLaid *laid, Rect cell, int row, unsigned int first, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        // a few words stand in a few rows
        laid->replace_parts[first + at] =
            (Rect){cell.x + ((int)(at % REPLACE_COLUMNS) * cell.width),
                   cell.y + ((row + (int)(at / REPLACE_COLUMNS)) * laid->row), cell.width, laid->row};
    }
}

void skeletonview_replace_laid(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    SkeletonviewLaid *const laid = args->laid_out;
    for (unsigned int at = 0u; at < REDDO_SKELETONVIEW_REPLACE_PARTS; at += 1u)
    {
        laid->replace_parts[at] = (Rect){0, 0, 0, 0};
    }
    if (!args->shown->replace.open)
    {
        return;
    }
    const int pad = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_PAD);
    const int label = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REPLACE_LABEL);
    const int word = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REPLACE_WORD);
    const int matches = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REPLACE_MATCHES);
    const int space = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = 2);
    const int fields = (int)REPLACE_COLUMNS * word;
    const int width = label + fields + matches + (3 * pad);
    const int height = (REPLACE_HIGH * laid->row) + (2 * pad);
    const Rect view = laid->viewport;
    const int left = view.x + ((view.width - width) / 2);
    const int top = view.y + ((view.height - height) / 2);
    // a viewport smaller than the pane shows its top left
    const int x = (left > view.x) ? left : view.x;
    const int y = (top > view.y) ? top : view.y;
    laid->replace_parts[0] = (Rect){x, y, width, height};
    const Rect cell = {x + pad + label, y + pad, word, laid->row};
    for (int field = 0; field < 2; field += 1)
    {
        laid->replace_parts[REDDO_SKELETONVIEW_REPLACE_FIND + (unsigned int)field] =
            (Rect){cell.x, cell.y + ((REPLACE_ROW_FIND + field) * laid->row) + space, fields, laid->row - (2 * space)};
    }
    replace_words_laid(laid, cell, REPLACE_ROW_OPTIONS, REDDO_SKELETONVIEW_REPLACE_OPTION,
                       REDDO_SKELETON_REPLACE_OPTIONS);
    replace_words_laid(laid, cell, REPLACE_ROW_SCOPES, REDDO_SKELETONVIEW_REPLACE_SCOPE, REDDO_SKELETON_REPLACE_SCOPES);
    replace_words_laid(laid, cell, REPLACE_ROW_FIELD, REDDO_SKELETONVIEW_REPLACE_FIELD, 2u);
    replace_words_laid(laid, cell, REPLACE_ROW_TYPES, REDDO_SKELETONVIEW_REPLACE_TYPE, REDDO2D_FIND_TYPES);
    replace_words_laid(laid, cell, REPLACE_ROW_ACTIONS, REDDO_SKELETONVIEW_REPLACE_ACTION,
                       REDDO_SKELETONVIEW_REPLACE_ACTIONS);
    for (unsigned int at = 0u; at < args->shown->replace.rows; at += 1u)
    {
        laid->replace_parts[REDDO_SKELETONVIEW_REPLACE_ROW + at] =
            (Rect){cell.x + fields + pad, cell.y + ((1 + (int)at) * laid->row), matches, laid->row};
    }
}

int skeletonview_replace_hit(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    // a part stands over the ground, and so the search goes from the last part to the ground
    for (unsigned int at = REDDO_SKELETONVIEW_REPLACE_PARTS; at > 0u; at -= 1u)
    {
        if (EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = args->laid->replace_parts[at - 1u],
                       .x = work->x, .y = work->y))
        {
            *work->index_out = REDDO_SKELETONVIEW_REPLACE + at - 1u;
            return 1;
        }
    }
    return 0;
}

// Select: the matches in the tree, with the cursor of the text at the first one
static unsigned int replace_selected(const WorkCfg *work, const char *key)
{
    const unsigned int line = EMBED_CALL(reddo_skeleton_replace.selected, ReddoSkeletonEditorCfg, .key = key);
    if (line == 0u)
    {
        return WORK_TAKEN;
    }
    EMBED_CALL(skeletonview_cursor_put, SkeletonviewCtx, .key = key, .line = line);
    EMBED_CALL(reddo_skeleton_vertices.shaped, ReddoSkeletonEditorCfg, .key = key, .line = line);
    EMBED_CALL(skeletonview_tree_filtered, SkeletonviewCtx, .work = work);
    return WORK_CURSOR;
}

unsigned int skeletonview_replace_press(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const unsigned int part = work->index - REDDO_SKELETONVIEW_REPLACE;
    if ((work->index < REDDO_SKELETONVIEW_REPLACE) || (part >= REDDO_SKELETONVIEW_REPLACE_PARTS))
    {
        return WORK_PASSED;
    }
    if (part >= REDDO_SKELETONVIEW_REPLACE_ROW)
    {
        EMBED_CALL(reddo_skeleton_replace.checked, ReddoSkeletonEditorCfg,
                   .at = args->shown->replace.first + part - REDDO_SKELETONVIEW_REPLACE_ROW);
        return WORK_TAKEN;
    }
    if (part >= REDDO_SKELETONVIEW_REPLACE_ACTION)
    {
        switch (part - REDDO_SKELETONVIEW_REPLACE_ACTION)
        {
        case 0u:
        case 1u:
            EMBED_CALL(reddo_skeleton_replace.checked, ReddoSkeletonEditorCfg, .every = 1,
                       .on = part == REDDO_SKELETONVIEW_REPLACE_ACTION);
            return WORK_TAKEN;
        case 2u:
            return replace_selected(work, args->shown->key);
        case 3u:
            return EMBED_CALL(reddo_skeleton_replace.put, ReddoSkeletonEditorCfg, .key = args->shown->key) ? WORK_EDITED
                                                                                                           : WORK_TAKEN;
        default:
            EMBED_CALL(reddo_skeleton_replace.opened, ReddoSkeletonEditorCfg, .on = 0);
            return WORK_TAKEN;
        }
    }
    if (part >= REDDO_SKELETONVIEW_REPLACE_TYPE)
    {
        EMBED_CALL(reddo_skeleton_replace.typed, ReddoSkeletonEditorCfg, .at = part - REDDO_SKELETONVIEW_REPLACE_TYPE,
                   .adds = (work->mods & (MOD_SHIFT | MOD_CONTROL)) != 0u);
    }
    else if (part >= REDDO_SKELETONVIEW_REPLACE_FIELD)
    {
        EMBED_CALL(reddo_skeleton_replace.fielded, ReddoSkeletonEditorCfg,
                   .on = part != REDDO_SKELETONVIEW_REPLACE_FIELD);
    }
    else if (part >= REDDO_SKELETONVIEW_REPLACE_SCOPE)
    {
        EMBED_CALL(reddo_skeleton_replace.scoped, ReddoSkeletonEditorCfg,
                   .at = part - REDDO_SKELETONVIEW_REPLACE_SCOPE);
    }
    else if (part >= REDDO_SKELETONVIEW_REPLACE_OPTION)
    {
        EMBED_CALL(reddo_skeleton_replace.turned, ReddoSkeletonEditorCfg,
                   .at = part - REDDO_SKELETONVIEW_REPLACE_OPTION);
    }
    else if (part >= REDDO_SKELETONVIEW_REPLACE_FIND)
    {
        EMBED_CALL(reddo_skeleton_field.opened, ReddoSkeletonEditorCfg,
                   .at = REDDO_SKELETON_FIELD_FIND + part - REDDO_SKELETONVIEW_REPLACE_FIND);
    }
    return WORK_TAKEN;
}

void skeletonview_replace_checks(const SkeletonviewCtx *args)
{
    for (unsigned int part = REDDO_SKELETONVIEW_REPLACE_OPTION; part < REDDO_SKELETONVIEW_REPLACE_ACTION; part += 1u)
    {
        // a scope is one of a choice, and no check
        const int scope = (part >= REDDO_SKELETONVIEW_REPLACE_SCOPE) &&
                          (part < (REDDO_SKELETONVIEW_REPLACE_SCOPE + REDDO_SKELETON_REPLACE_SCOPES));
        if (!scope)
        {
            skeletonview_check_put(args->checks, command_line_message(s_replace_words[part]), part);
        }
    }
}

unsigned int skeletonview_replace_key(const SkeletonviewCtx *args)
{
    static const unsigned int s_keys[5] = {REDDO_KEY_ACCEPT, REDDO_KEY_ACCEPT_SELECTED, REDDO_KEY_CANCEL,
                                           REDDO_KEY_FIELD_NEXT, REDDO_KEY_FIELD_PREVIOUS};
    ReddoSkeletonEditorShown shown;
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .shown_out = &shown);
    const int finds = shown.field == REDDO_SKELETON_FIELD_FIND;
    const int own = finds || (shown.field == REDDO_SKELETON_FIELD_REPLACE);
    // the open field of another part takes its keys first
    if (!shown.replace.open || (shown.field_open && !own))
    {
        return WORK_PASSED;
    }
    unsigned int key = 0u;
    while ((key < 5u) && !reddo_key_is(args->work->name, s_keys[key]))
    {
        key += 1u;
    }
    switch (key)
    {
    case 0u:
        return EMBED_CALL(reddo_skeleton_replace.put, ReddoSkeletonEditorCfg, .key = shown.key) ? WORK_EDITED
                                                                                                : WORK_TAKEN;
    case 1u:
        return replace_selected(args->work, shown.key);
    case 2u:
        EMBED_CALL(reddo_skeleton_replace.opened, ReddoSkeletonEditorCfg, .on = 0);
        return WORK_TAKEN;
    case 3u:
    case 4u:
        EMBED_CALL(reddo_skeleton_field.opened, ReddoSkeletonEditorCfg,
                   .at = (shown.field_open && finds) ? REDDO_SKELETON_FIELD_REPLACE : REDDO_SKELETON_FIELD_FIND);
        return WORK_TAKEN;
    default:
        return WORK_PASSED;
    }
}

int skeletonview_replace_wheel(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    if (!EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = args->laid->replace_parts[0], .x = work->x,
                    .y = work->y))
    {
        return 0;
    }
    EMBED_CALL(reddo_skeleton_replace.scrolled, ReddoSkeletonEditorCfg, .rows = work->rows);
    return 1;
}

// the text `text` in `rect`, cut at its right edge
static void replace_text_draw(const WorkCfg *work, Rect rect, const char *text, Color color)
{
    EMBED_CALL(skeletonview_text, SkeletonviewCtx, .work = work, .rect = rect, .x = rect.x, .text = text,
               .length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO2D_CHAIN_BYTES),
               .color = color);
}

// The match `row` in `rect`: its check, its name, its arrow and its new name
static void replace_row_draw(const WorkCfg *work, Rect rect, const ReddoSkeletonReplaceRow *row)
{
    const Palette *const palette = work->palette;
    const int side = rect.height;
    const int name = (rect.width - (2 * side)) / 2;
    const int inset = side / 4;
    const Rect box = {rect.x + inset, rect.y + inset, side - (2 * inset), side - (2 * inset)};
    EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work, .rect = box,
               .color = row->on ? palette->text_2 : palette->well);
    replace_text_draw(work, (Rect){rect.x + side, rect.y, name, side}, row->name,
                      row->on ? palette->text : palette->text_3);
    if (!row->on)
    {
        return;
    }
    const Rect arrow = {rect.x + side + name + inset, rect.y + inset, side - (2 * inset), side - (2 * inset)};
    // two lines side by side show the color of the arrow
    for (int line = 0; line < 2; line += 1)
    {
        EMBED_CALL(window_tree_rows.arrow, TreeRowsCfg, .raster = work->raster, .x = arrow.x + line, .y = arrow.y,
                   .side = arrow.width, .open = 0, .color = row->fits ? palette->dot_up : palette->dot_failed,
                   .clip = work->rect);
    }
    replace_text_draw(work, (Rect){rect.x + (2 * side) + name, rect.y, name, side}, row->made,
                      row->changes ? palette->text : palette->text_2);
}

// 1 where the word of the part `part` is on
static int replace_lit(const ReddoSkeletonReplaceShown *pane, unsigned int part)
{
    if (part >= REDDO_SKELETONVIEW_REPLACE_TYPE)
    {
        return ((pane->types >> (part - REDDO_SKELETONVIEW_REPLACE_TYPE)) & 1u) != 0u;
    }
    if (part >= REDDO_SKELETONVIEW_REPLACE_FIELD)
    {
        return pane->paths == (part != REDDO_SKELETONVIEW_REPLACE_FIELD);
    }
    return (part >= REDDO_SKELETONVIEW_REPLACE_SCOPE)
               ? (pane->scope == (part - REDDO_SKELETONVIEW_REPLACE_SCOPE))
               : (((pane->options >> (part - REDDO_SKELETONVIEW_REPLACE_OPTION)) & 1u) != 0u);
}

void skeletonview_replace_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const Palette *const palette = work->palette;
    const SkeletonviewLaid *const laid = args->laid;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const ReddoSkeletonReplaceShown *const pane = &shown->replace;
    const Rect ground = laid->replace_parts[0];
    if (EMBED_CALL(glass_raster_rect.rect_empty, RasterRectCfg, .rect = ground))
    {
        return;
    }
    EMBED_CALL(skeletonview_panel_draw, SkeletonviewCtx, .work = work, .rect = ground);
    const int pad = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_PAD);
    const Rect title = {ground.x + pad, ground.y + pad, ground.width - (2 * pad), laid->row};
    replace_text_draw(work, title, command_line_message(s_replace_title), palette->text);
    static const int s_rows[REPLACE_LABELS] = {REPLACE_ROW_FIND,   REPLACE_ROW_REPLACE, REPLACE_ROW_OPTIONS,
                                               REPLACE_ROW_SCOPES, REPLACE_ROW_FIELD,   REPLACE_ROW_TYPES};
    for (unsigned int at = 0u; at < REPLACE_LABELS; at += 1u)
    {
        const Rect label = {title.x, title.y + (s_rows[at] * laid->row), title.width, laid->row};
        replace_text_draw(work, label, command_line_message(s_replace_labels[at]), palette->text_2);
    }
    for (unsigned int field = 0u; field < 2u; field += 1u)
    {
        const int open = shown->field_open && (shown->field == (REDDO_SKELETON_FIELD_FIND + field));
        const char *const text = open ? shown->field_text : ((field == 0u) ? pane->find : pane->with);
        const Rect box = laid->replace_parts[REDDO_SKELETONVIEW_REPLACE_FIND + field];
        EMBED_CALL(skeletonview_box_draw, SkeletonviewCtx, .work = work, .shown = shown, .rect = box, .text = text,
                   .length =
                       open ? (unsigned long long)shown->field_length
                            : EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO_SKELETON_FIELD_LONG),
                   .lit = open ? 1ULL : 0ULL);
        // the field of a regular expression that does not read has a red foot
        const int one = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = 1);
        EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work,
                   .rect = (Rect){box.x, box.y + box.height - one, box.width, one},
                   .color = ((field == 0u) && pane->wrong) ? palette->error : palette->line);
    }
    for (unsigned int part = REDDO_SKELETONVIEW_REPLACE_OPTION; part < REDDO_SKELETONVIEW_REPLACE_ROW; part += 1u)
    {
        const int lit = (part < REDDO_SKELETONVIEW_REPLACE_ACTION) && replace_lit(pane, part);
        EMBED_CALL(skeletonview_word_draw, SkeletonviewCtx, .work = work, .rect = laid->replace_parts[part],
                   .text = command_line_message(s_replace_words[part]), .lit = lit ? 1ULL : 0ULL);
    }
    EMBED_CALL(skeletonview_checks_draw, SkeletonviewCtx, .work = work, .shown = shown,
               .at = REDDO_SKELETONVIEW_DIALOG_REPLACE, .from_parts = laid->replace_parts);
    // the count of the matches with a check, and of all of them, stands over the matches
    char counted[48];
    VerbaLinea line = mmgr_line_over(counted, EMBED_SIZEOF(counted));
    mmgr_line_decimal(&line, pane->checked, 1u);
    mmgr_line_put(&line, " / ");
    mmgr_line_decimal(&line, pane->count, 1u);
    (void)mmgr_line_finish(&line);
    const Rect last = laid->replace_parts[REDDO_SKELETONVIEW_REPLACE_FIND];
    replace_text_draw(work, (Rect){last.x + last.width + pad, title.y, title.width, laid->row}, counted,
                      palette->text_2);
    for (unsigned int at = 0u; at < pane->rows; at += 1u)
    {
        replace_row_draw(work, laid->replace_parts[REDDO_SKELETONVIEW_REPLACE_ROW + at], &pane->row[at]);
    }
}
