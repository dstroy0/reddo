// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_checks.c: the keys of the checks of a dialog, as in Spine. Alt with the letter of a check turns the
// check, and Tab opens the first text box.
//
// Each dialog gives the names of its checks in their order. A check takes the first letter of its name that no check
// before it has, and a line under the letter shows it. A check whose letters are all taken has no key.
//
// The keys go to the dialog in front. The Split pane and the Find and replace pane stand over the floating panes
#include "skeletonview_internal.h"

#include "ascii_persona_bitorum/ascii_persona_bitorum.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"

// the keys before the letter of a check, and the bytes of the name of a key and of a check at most
static const char s_checks_alt[] = "Alt+";
#define CHECKS_ALT 4u
#define CHECKS_KEY 16ULL

// the bit of the letter `byte`, 0 for a byte that is no letter
static unsigned int checks_bit(char byte)
{
    // the byte of a name as its eight bits
    const embed_u8 lower = ascii.lower(&(AsciiCfg){.byte = (embed_u8)byte});
    return ((lower >= (embed_u8)'a') && (lower <= (embed_u8)'z')) ? (1u << (lower - (embed_u8)'a')) : 0u;
}

// The checks of the dialog `dialog` of `shown` into `list`, each with its letter. A pane that is no dialog has none
static void checks_read(const ReddoSkeletonEditorShown *shown, unsigned int dialog, SkeletonviewChecks *list)
{
    list->count = 0u;
    list->box = 0u;
    const SkeletonviewCtx args = {.shown = shown, .checks = list, .at = dialog};
    switch (dialog)
    {
    case REDDO_SKELETON_PANE_EXPORT:
        skeletonview_export_checks(&args);
        break;
    case REDDO_SKELETON_PANE_PACK:
        skeletonview_pack_checks(&args);
        break;
    case REDDO_SKELETON_PANE_PACKER:
    case REDDO_SKELETON_PANE_UNPACKER:
    case REDDO_SKELETON_PANE_PSD:
        skeletonview_texture_checks(&args);
        break;
    case REDDO_SKELETONVIEW_DIALOG_SPLIT:
        skeletonview_split_checks(&args);
        break;
    case REDDO_SKELETONVIEW_DIALOG_REPLACE:
        skeletonview_replace_checks(&args);
        break;
    default:
        break;
    }
    unsigned int taken = 0u;
    for (unsigned int at = 0u; at < list->count; at += 1u)
    {
        SkeletonviewCheck *const check = &list->checks[at];
        const unsigned long long length =
            EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = check->name, .cap = NAME_MAX_LEN);
        // each byte is a letter to try, and the first free one ends the search
        unsigned long long letter = 0ULL;
        while ((letter < length) && ((checks_bit(check->name[letter]) & ~taken) == 0u))
        {
            letter += 1ULL;
        }
        check->letter = letter;
        check->bit = (letter < length) ? checks_bit(check->name[letter]) : 0u;
        taken |= check->bit;
    }
}

// the dialog in front, or the front pane where no dialog is over it. REDDO_SKELETONVIEW_DIALOGS where none is open
static unsigned int checks_front(const ReddoSkeletonEditorShown *shown)
{
    if (shown->replace.open)
    {
        return REDDO_SKELETONVIEW_DIALOG_REPLACE;
    }
    if (shown->split.open)
    {
        return REDDO_SKELETONVIEW_DIALOG_SPLIT;
    }
    unsigned int place = REDDO_SKELETON_PANES;
    while ((place > 0u) && !shown->panes.pane[shown->panes.order[place - 1u]].open)
    {
        place -= 1u;
    }
    return (place > 0u) ? shown->panes.order[place - 1u] : REDDO_SKELETONVIEW_DIALOGS;
}

// The part of the dialog `dialog` that the key `name` presses, 0 for a key that is none of its own. The part 0 of each
// dialog is its ground
static unsigned int checks_part(const ReddoSkeletonEditorShown *shown, unsigned int dialog, const char *name)
{
    SkeletonviewChecks list;
    checks_read(shown, dialog, &list);
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = "Tab", .cap = CHECKS_KEY))
    {
        // an open field has its own Tab
        return shown->field_open ? 0u : list.box;
    }
    const int alted =
        EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = name, .cap = CHECKS_KEY, .other = s_checks_alt) &&
        (EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = CHECKS_KEY) == (CHECKS_ALT + 1u));
    const unsigned int bit = alted ? checks_bit(name[CHECKS_ALT]) : 0u;
    unsigned int at = 0u;
    while ((at < list.count) && ((list.checks[at].bit & bit) == 0u))
    {
        at += 1u;
    }
    return (at < list.count) ? list.checks[at].part : 0u;
}

int reddo_skeletonview_checked(const char *name)
{
    ReddoSkeletonEditorShown shown;
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .shown_out = &shown);
    return checks_part(&shown, checks_front(&shown), name) != 0u;
}

unsigned int skeletonview_checks_key(const SkeletonviewCtx *args)
{
    ReddoSkeletonEditorShown shown;
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .shown_out = &shown);
    const unsigned int dialog = checks_front(&shown);
    const unsigned int part = checks_part(&shown, dialog, args->work->name);
    if (part == 0u)
    {
        return WORK_PASSED;
    }
    SkeletonviewLaid laid;
    EMBED_CALL(skeletonview_read, SkeletonviewCtx, .work = args->work, .shown_out = &shown, .laid_out = &laid);
    const int replaces = dialog == REDDO_SKELETONVIEW_DIALOG_REPLACE;
    const int splits = dialog == REDDO_SKELETONVIEW_DIALOG_SPLIT;
    const Rect rect = replaces ? laid.replace_parts[part] : splits ? laid.split_parts[part] : laid.panes[dialog][part];
    // The press goes to the left of the part. A part with a slider at its right has its field there
    WorkCfg work = *args->work;
    work.x = rect.x;
    work.y = rect.y;
    work.index = part + (replaces ? REDDO_SKELETONVIEW_REPLACE
                         : splits ? REDDO_SKELETONVIEW_SPLIT
                                  : REDDO_SKELETONVIEW_PANE(dialog));
    const SkeletonviewCtx press = {.work = &work, .shown = &shown, .laid = &laid};
    return replaces ? skeletonview_replace_press(&press)
           : splits ? skeletonview_split_press(&press)
                    : skeletonview_panes_press(&press);
}

// the pixels of the first `length` bytes of `text` in the face of a word
static float checks_width(const WorkCfg *work, const char *text, unsigned long long length)
{
    return (length == 0ULL) ? 0.0f
                            : EMBED_CALL(glyphs_face_size.text_width, GlyphsFaceSizeCfg, .face = FACE_HEAD,
                                         .size = EMBED_CALL(skeletonview_size, SkeletonviewCtx, .work = work),
                                         .text = text, .length = length);
}

void skeletonview_checks_draw(const SkeletonviewCtx *args)
{
    const WorkCfg *const work = args->work;
    if (!EMBED_CALL(window_glyphs.ready, GlyphsCfg))
    {
        return;
    }
    SkeletonviewChecks list;
    checks_read(args->shown, args->at, &list);
    const int pad = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_PAD);
    const int line = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = 1);
    const unsigned int size = EMBED_CALL(skeletonview_size, SkeletonviewCtx, .work = work);
    for (unsigned int at = 0u; at < list.count; at += 1u)
    {
        const SkeletonviewCheck *const check = &list.checks[at];
        const Rect rect = args->from_parts[check->part];
        if ((check->bit == 0u) || (rect.width <= 0))
        {
            continue;
        }
        const float before = checks_width(work, check->name, check->letter);
        const float wide = checks_width(work, check->name + check->letter, 1ULL);
        const int foot = EMBED_CALL(glyphs_face.baseline, GlyphsFaceCfg, .face = FACE_HEAD, .size = size, .top = rect.y,
                                    .pixel_height = rect.height);
        // the width of a word is a few dozen pixels, far inside an int
        const Rect under = {rect.x + pad + (int)before, foot + (2 * line), (int)arith_ceil_f32(wide), line};
        EMBED_CALL(skeletonview_fill, SkeletonviewCtx, .work = work,
                   .rect = EMBED_CALL(raster_one.rect_intersect, RasterOneCfg, .one = under, .other = rect),
                   .color = work->palette->text_2);
    }
}
