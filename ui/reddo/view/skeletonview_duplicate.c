// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_duplicate.c: the pane of Duplicate of Spine for a skin, in the middle of the viewport. Its title and the
// name of the skin stand in its top row. Under them stand the options that the skin has a use for, then OK and Cancel.
//
// A press on an option turns it on or off, and an option is lit while it is on. OK or Enter makes the new skin, and the
// cursor of the text goes to its statement. Cancel or Escape closes the pane.
//
// The same pane asks for the options of a drop on a skin. Its title is then Merge, with the names of the two skins
#include "skeletonview_internal.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "text/messages/messages.h"

// the title of the pane, and the words of its options and its buttons as Spine names them
static const char s_duplicate_title[] = "skeleton.duplicate.duplicate";
static const char s_merge_title[] = "skeleton.duplicate.merge";
// the bytes of the names of two skins with an arrow between them
#define DUPLICATE_NAME_BYTES ((2u * REDDO2D_CHAIN_BYTES) + 8u)
static const char *const s_duplicate_words[REDDO_SKELETONVIEW_DUPLICATE_PARTS] = {
    "",
    "skeleton.duplicate.linked-meshes",
    "skeleton.duplicate.inherit-deform",
    "skeleton.duplicate.duplicate-keys",
    "skeleton.duplicate.rename-attachments",
    "skeleton.duplicate.ok",
    "skeleton.duplicate.cancel"};
_Static_assert((REDDO_SKELETONVIEW_DUPLICATE_OK == (1u + REDDO_SKELETON_DUPLICATE_OPTIONS)) &&
                   (REDDO_SKELETONVIEW_DUPLICATE_PARTS == (REDDO_SKELETONVIEW_DUPLICATE_OK + 2u)),
               "skeletonview_duplicate.c: the options stand after the ground, and OK and Cancel after the options");

// the title of the pane: that of a duplicate, or that of a drop on a skin
static const char *duplicate_title(const ReddoSkeletonEditorShown *shown)
{
    return (shown->duplicate_into[0] != '\0') ? command_line_message(s_merge_title)
                                              : command_line_message(s_duplicate_title);
}

// the name of the skin of the pane into `name`, of DUPLICATE_NAME_BYTES. A drop has the name of its skin after it
static void duplicate_name_put(const ReddoSkeletonEditorShown *shown, char *name)
{
    VerbaLinea line = mmgr_line_over(name, DUPLICATE_NAME_BYTES);
    mmgr_line_put(&line, shown->duplicate_skin);
    if (shown->duplicate_into[0] != '\0')
    {
        mmgr_line_put(&line, " -> ");
        mmgr_line_put(&line, shown->duplicate_into);
    }
    (void)mmgr_line_finish(&line);
}

void skeletonview_duplicate_laid(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    SkeletonviewLaid *const laid = args->laid_out;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    for (unsigned int at = 0u; at < REDDO_SKELETONVIEW_DUPLICATE_PARTS; at += 1u)
    {
        laid->duplicate_parts[at] = (Rect){0, 0, 0, 0};
    }
    if (!shown->duplicate_open)
    {
        return;
    }
    const int bar = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_BAR);
    const int pad = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_PAD);
    const int gap = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_GAP);
    const int high = bar - (2 * gap);
    char name[DUPLICATE_NAME_BYTES];
    duplicate_name_put(shown, name);
    int widest = EMBED_CALL(skeletonview_word_width, SkeletonviewCtx, .work = work, .text = duplicate_title(shown)) +
                 EMBED_CALL(skeletonview_word_width, SkeletonviewCtx, .work = work, .text = name);
    int rows = 0;
    for (unsigned int at = 0u; at < REDDO_SKELETON_DUPLICATE_OPTIONS; at += 1u)
    {
        const int width = EMBED_CALL(skeletonview_word_width, SkeletonviewCtx, .work = work,
                                     .text = command_line_message(s_duplicate_words[1u + at]));
        widest = (width > widest) ? width : widest;
        rows += (int)((shown->duplicate_offers >> at) & 1u);
    }
    // the rows of the pane are few, and the pane is a few hundred pixels at most
    const int width = widest + (2 * pad);
    const int height = ((2 + rows) * high) + (2 * pad) + gap;
    const Rect view = laid->viewport;
    const int left = view.x + ((view.width - width) / 2);
    const int top = view.y + ((view.height - height) / 2);
    // a viewport smaller than the pane shows its top left
    const int x = (left > view.x) ? left : view.x;
    const int y = (top > view.y) ? top : view.y;
    laid->duplicate_parts[0] = (Rect){x, y, width, height};
    int row_y = y + pad + high;
    for (unsigned int at = 0u; at < REDDO_SKELETON_DUPLICATE_OPTIONS; at += 1u)
    {
        const int row = (((shown->duplicate_offers >> at) & 1u) != 0u) ? high : 0;
        laid->duplicate_parts[1u + at] = (Rect){x + pad, row_y, (row != 0) ? (width - (2 * pad)) : 0, row};
        row_y += row;
    }
    const int side = EMBED_CALL(skeletonview_word_width, SkeletonviewCtx, .work = work,
                                .text = command_line_message(s_duplicate_words[REDDO_SKELETONVIEW_DUPLICATE_OK + 1u]));
    const int right = x + width - pad - side;
    laid->duplicate_parts[REDDO_SKELETONVIEW_DUPLICATE_OK] = (Rect){right - gap - side, row_y + gap, side, high};
    laid->duplicate_parts[REDDO_SKELETONVIEW_DUPLICATE_OK + 1u] = (Rect){right, row_y + gap, side, high};
}

int skeletonview_duplicate_hit(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    // a part of the pane stands over its ground, and so the search goes from the last part to the ground
    for (unsigned int at = REDDO_SKELETONVIEW_DUPLICATE_PARTS; at > 0u; at -= 1u)
    {
        if (EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = args->laid->duplicate_parts[at - 1u],
                       .x = work->x, .y = work->y))
        {
            *work->index_out = REDDO_SKELETONVIEW_DUPLICATE + at - 1u;
            return 1;
        }
    }
    return 0;
}

// OK on the pane of `shown`: the new skin put, and the cursor of the text on its statement
static unsigned int duplicate_taken(const ReddoSkeletonEditorShown *shown)
{
    const unsigned int line = EMBED_CALL(reddo_skeleton_duplicate.put, ReddoSkeletonEditorCfg, .key = shown->key);
    if (line == 0u)
    {
        return WORK_TAKEN;
    }
    EMBED_CALL(skeletonview_cursor_put, SkeletonviewCtx, .key = shown->key, .line = line);
    return WORK_EDITED;
}

unsigned int skeletonview_duplicate_press(const SkeletonviewCtx *args)
{
    const unsigned int index = args->work->index;
    if ((index < REDDO_SKELETONVIEW_DUPLICATE) ||
        (index >= (REDDO_SKELETONVIEW_DUPLICATE + REDDO_SKELETONVIEW_DUPLICATE_PARTS)))
    {
        return WORK_PASSED;
    }
    const unsigned int part = index - REDDO_SKELETONVIEW_DUPLICATE;
    if (part == REDDO_SKELETONVIEW_DUPLICATE_OK)
    {
        return duplicate_taken(args->shown);
    }
    if (part > REDDO_SKELETONVIEW_DUPLICATE_OK)
    {
        EMBED_CALL(reddo_skeleton_duplicate.closed, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
    }
    else if (part != 0u)
    {
        EMBED_CALL(reddo_skeleton_duplicate.turned, ReddoSkeletonEditorCfg, .at = part - 1u);
    }
    return WORK_TAKEN;
}

unsigned int skeletonview_duplicate_key(const SkeletonviewCtx *args)
{
    ReddoSkeletonEditorShown shown;
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .shown_out = &shown);
    if (!shown.duplicate_open)
    {
        return WORK_PASSED;
    }
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->work->name, .other = "Enter", .cap = 16ULL))
    {
        return duplicate_taken(&shown);
    }
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->work->name, .other = "Escape", .cap = 16ULL))
    {
        EMBED_CALL(reddo_skeleton_duplicate.closed, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
        return WORK_TAKEN;
    }
    return WORK_PASSED;
}

void skeletonview_duplicate_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    const Palette *const palette = work->palette;
    const SkeletonviewLaid *const laid = args->laid;
    const ReddoSkeletonEditorShown *const shown = args->shown;
    const Rect pane = laid->duplicate_parts[0];
    if (EMBED_CALL(glass_raster_rect.rect_empty, RasterRectCfg, .rect = pane))
    {
        return;
    }
    EMBED_CALL(skeletonview_panel_draw, SkeletonviewCtx, .work = work, .rect = pane);
    const int pad = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_PAD);
    const int named =
        EMBED_CALL(skeletonview_word_width, SkeletonviewCtx, .work = work, .text = duplicate_title(shown));
    char name[DUPLICATE_NAME_BYTES];
    duplicate_name_put(shown, name);
    const Rect title = {pane.x + pad, pane.y + pad, pane.width - (2 * pad),
                        laid->duplicate_parts[REDDO_SKELETONVIEW_DUPLICATE_OK].height};
    EMBED_CALL(skeletonview_text, SkeletonviewCtx, .work = work, .rect = title, .x = title.x,
               .text = duplicate_title(shown),
               .length = EMBED_CALL(skeletonview_word_length, SkeletonviewCtx, .text = duplicate_title(shown)),
               .color = palette->text);
    EMBED_CALL(skeletonview_text, SkeletonviewCtx, .work = work, .rect = title, .x = title.x + named, .text = name,
               .length = EMBED_CALL(skeletonview_word_length, SkeletonviewCtx, .text = name), .color = palette->text_2);
    for (unsigned int at = 1u; at < REDDO_SKELETONVIEW_DUPLICATE_PARTS; at += 1u)
    {
        const Rect part = laid->duplicate_parts[at];
        if (!EMBED_CALL(glass_raster_rect.rect_empty, RasterRectCfg, .rect = part))
        {
            // an option is a bit of the options, and the bits past them are 0
            EMBED_CALL(skeletonview_word_draw, SkeletonviewCtx, .work = work, .rect = part,
                       .text = command_line_message(s_duplicate_words[at]),
                       .lit = (unsigned long long)((shown->duplicate_options >> (at - 1u)) & 1u));
        }
    }
}
