// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_texture.c: the floating Texture Packer, Texture Unpacker and Import PSD panes of the skeleton view, as
// the dialogs of Spine (skeletonview_panes.c). A row has a label, a field, and a button that opens a picker of the
// system.
//
// The packer takes a folder of images, the folder of the output and the name of the atlas. Its foot has Settings, which
// opens the Pack Settings pane over the settings of this packer, and Pack. The unpacker takes the file of an atlas and
// the folder of the output. Its foot has the check Unpremultiply alpha, and Unpack. A refusal shows under the foot.
//
// Import PSD takes the file, the scale and the padding. Its foot has two checks on each row, and Import. With New
// project off, the import goes into the open skeleton, and Replace attachments counts
#include "skeletonview_internal.h"

#include "text/messages/messages.h"

// the width of the pane, of the label of a row and of a button of the foot, in pixels of the page
#define TEXTURE_WIDTH 420
#define TEXTURE_LABEL 110
#define TEXTURE_OPTION 150
#define TEXTURE_BUTTON 84

// a row: its label, its text and the task of its picker, REDDO_SKELETON_EXPORTER_NONE for a row with no picker
typedef struct
{
    const char *label;
    unsigned int text;
    unsigned int task;
} TextureRow;

// a pane: its rows and their count, the options of its foot, its button, the task of the button and its dialog
typedef struct
{
    TextureRow rows[REDDO_SKELETONVIEW_TEXTURE_ROWS];
    unsigned int count;
    const char *options[REDDO_SKELETONVIEW_TEXTURE_OPTIONS];
    const char *button;
    unsigned int task;
    unsigned int dialog;
} TexturePane;

static const TexturePane s_packer_pane = {
    {{"skeleton.texture.input-folder", REDDO_SKELETON_EXPORTER_INPUT, REDDO_SKELETON_EXPORTER_PACK_INPUT},
     {"skeleton.texture.output-folder", REDDO_SKELETON_EXPORTER_PACKED, REDDO_SKELETON_EXPORTER_PACK_OUTPUT},
     {"skeleton.texture.atlas-name", REDDO_SKELETON_EXPORTER_NAME, REDDO_SKELETON_EXPORTER_NONE}},
    3u,
    {"skeleton.texture.settings"},
    "skeleton.texture.pack",
    REDDO_SKELETON_EXPORTER_PACK,
    REDDO_SKELETON_EXPORTER_PACKS};

static const TexturePane s_unpacker_pane = {
    {{"skeleton.texture.atlas-file", REDDO_SKELETON_EXPORTER_ATLAS, REDDO_SKELETON_EXPORTER_UNPACK_ATLAS},
     {"skeleton.texture.output-folder", REDDO_SKELETON_EXPORTER_UNPACKED, REDDO_SKELETON_EXPORTER_UNPACK_OUTPUT}},
    2u,
    {"skeleton.texture.unpremultiply-alpha"},
    "skeleton.texture.unpack",
    REDDO_SKELETON_EXPORTER_UNPACK,
    REDDO_SKELETON_EXPORTER_UNPACKS};

static const TexturePane s_psd_pane = {
    {{"skeleton.texture.psd-file", REDDO_SKELETON_EXPORTER_PSD_PATH, REDDO_SKELETON_EXPORTER_PSD_FILE},
     {"skeleton.texture.scale", REDDO_SKELETON_EXPORTER_PSD_SCALE, REDDO_SKELETON_EXPORTER_NONE},
     {"skeleton.texture.padding", REDDO_SKELETON_EXPORTER_PSD_PAD, REDDO_SKELETON_EXPORTER_NONE}},
    3u,
    {"skeleton.texture.trim-whitespace", "skeleton.texture.ignore-hidden-layers", "skeleton.texture.new-project",
     "skeleton.texture.replace-attachments", "skeleton.texture.delete-previous-png-files"},
    "skeleton.texture.import",
    REDDO_SKELETON_EXPORTER_PSD,
    REDDO_SKELETON_EXPORTER_PSDS};

// the rows of the foot of the pane `own`, with two options on each
static int texture_foot(const TexturePane *own)
{
    unsigned int options = 0u;
    while ((options < REDDO_SKELETONVIEW_TEXTURE_OPTIONS) && (own->options[options] != EMBED_NULL))
    {
        options += 1u;
    }
    // the options are a few, far inside an int
    return (int)((options + 1u) / 2u);
}

// the record of the pane `pane`
static const TexturePane *texture_pane(unsigned int pane)
{
    return (pane == REDDO_SKELETON_PANE_PACKER) ? &s_packer_pane
           : (pane == REDDO_SKELETON_PANE_PSD)  ? &s_psd_pane
                                                : &s_unpacker_pane;
}

// the content of the pane `pane` laid out
static void texture_laid(const SkeletonviewCtx *args, unsigned int pane)
{
    const WorkCfg *const work = args->work;
    const TexturePane *const own = texture_pane(pane);
    Rect *const parts = args->laid_out->panes[pane];
    const int bar = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_BAR);
    const int gap = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = REDDO_SKELETONVIEW_GAP);
    const int width = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = TEXTURE_WIDTH);
    const int label = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = TEXTURE_LABEL);
    const int option = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = TEXTURE_OPTION);
    const int button = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = TEXTURE_BUTTON);
    const int step = bar - gap;
    const int high = step - gap;
    // the rows are a few, far inside an int. The foot and the refusal have a row each
    const Rect content = EMBED_CALL(skeletonview_pane_framed, SkeletonviewCtx, .work = work, .shown = args->shown,
                                    .laid_out = args->laid_out, .at = pane,
                                    .rect = {0, 0, width, ((int)own->count + texture_foot(own) + 1) * step});
    for (unsigned int row = 0u; row < own->count; row += 1u)
    {
        const int y = content.y + ((int)row * step);
        const int picks = own->rows[row].task != REDDO_SKELETON_EXPORTER_NONE;
        parts[REDDO_SKELETONVIEW_TEXTURE_ROW + row] =
            (Rect){content.x + label, y, content.width - label - high - gap, high};
        parts[REDDO_SKELETONVIEW_TEXTURE_BROWSE + row] =
            (Rect){content.x + content.width - high, y, picks ? high : 0, picks ? high : 0};
    }
    const int foot = content.y + ((int)own->count * step);
    for (unsigned int at = 0u; at < REDDO_SKELETONVIEW_TEXTURE_OPTIONS; at += 1u)
    {
        const int has = own->options[at] != EMBED_NULL;
        parts[REDDO_SKELETONVIEW_TEXTURE_OPTION + at] =
            (Rect){content.x + ((int)(at % 2u) * option), foot + ((int)(at / 2u) * step), has ? (option - gap) : 0,
                   has ? high : 0};
    }
    parts[REDDO_SKELETONVIEW_TEXTURE_RUN] =
        (Rect){content.x + content.width - button, foot + ((texture_foot(own) - 1) * step), button, high};
}

// the press on the part of the pane `pane`
static unsigned int texture_press(const SkeletonviewCtx *args, unsigned int pane)
{
    const TexturePane *const own = texture_pane(pane);
    const unsigned int part = args->at;
    if (part == REDDO_SKELETONVIEW_TEXTURE_RUN)
    {
        (void)EMBED_CALL(reddo_skeleton_exporter.asked, ReddoSkeletonExporterCfg, .at = own->task);
    }
    else if ((part == REDDO_SKELETONVIEW_TEXTURE_OPTION) && (pane == REDDO_SKELETON_PANE_PACKER))
    {
        EMBED_CALL(skeletonview_pack_turned, SkeletonviewCtx, .shown = args->shown, .at = 1u);
    }
    else if ((part >= REDDO_SKELETONVIEW_TEXTURE_OPTION) && (pane == REDDO_SKELETON_PANE_PSD))
    {
        EMBED_CALL(reddo_skeleton_exporter.checked, ReddoSkeletonExporterCfg,
                   .at = part - REDDO_SKELETONVIEW_TEXTURE_OPTION);
    }
    else if (part == REDDO_SKELETONVIEW_TEXTURE_OPTION)
    {
        EMBED_CALL(reddo_skeleton_exporter.straightened, ReddoSkeletonExporterCfg, .at = 0u);
    }
    else if ((part >= REDDO_SKELETONVIEW_TEXTURE_BROWSE) && (part < REDDO_SKELETONVIEW_TEXTURE_OPTION))
    {
        (void)EMBED_CALL(reddo_skeleton_exporter.asked, ReddoSkeletonExporterCfg,
                         .at = own->rows[part - REDDO_SKELETONVIEW_TEXTURE_BROWSE].task);
    }
    else if ((part >= REDDO_SKELETONVIEW_TEXTURE_ROW) && (part < REDDO_SKELETONVIEW_TEXTURE_BROWSE))
    {
        EMBED_CALL(reddo_skeleton_field.opened, ReddoSkeletonEditorCfg,
                   .at = REDDO_SKELETON_FIELD_EXPORT + own->rows[part - REDDO_SKELETONVIEW_TEXTURE_ROW].text);
    }
    return WORK_TAKEN;
}

void skeletonview_texture_checks(const SkeletonviewCtx *args)
{
    const TexturePane *const own = texture_pane(args->at);
    args->checks->box = REDDO_SKELETONVIEW_TEXTURE_ROW;
    // Settings of the packer is a button
    const int checks = args->at != REDDO_SKELETON_PANE_PACKER;
    for (unsigned int at = 0u; checks && (at < REDDO_SKELETONVIEW_TEXTURE_OPTIONS) && (own->options[at] != EMBED_NULL);
         at += 1u)
    {
        skeletonview_check_put(args->checks, command_line_message(own->options[at]),
                               REDDO_SKELETONVIEW_TEXTURE_OPTION + at);
    }
}

static void texture_draw(const SkeletonviewCtx *args, unsigned int pane)
{
    const WorkCfg *const work = args->work;
    const TexturePane *const own = texture_pane(pane);
    const Rect *const parts = args->laid->panes[pane];
    const ReddoSkeletonExporterShown *const exporter = &args->shown->exporter;
    const int label = EMBED_CALL(skeletonview_scaled, SkeletonviewCtx, .work = work, .pixels = TEXTURE_LABEL);
    for (unsigned int row = 0u; row < own->count; row += 1u)
    {
        const TextureRow *const entry = &own->rows[row];
        const Rect field = parts[REDDO_SKELETONVIEW_TEXTURE_ROW + row];
        EMBED_CALL(skeletonview_word_draw, SkeletonviewCtx, .work = work,
                   .rect = (Rect){field.x - label, field.y, label, field.height},
                   .text = command_line_message(entry->label), .lit = 0ULL);
        EMBED_CALL(skeletonview_typed_draw, SkeletonviewCtx, .work = work, .shown = args->shown, .rect = field,
                   .text = exporter->texts[entry->text - REDDO_SKELETON_EXPORTER_INPUT],
                   .at = REDDO_SKELETON_FIELD_EXPORT + entry->text);
        if (entry->task != REDDO_SKELETON_EXPORTER_NONE)
        {
            EMBED_CALL(skeletonview_control_draw, SkeletonviewCtx, .work = work,
                       .rect = parts[REDDO_SKELETONVIEW_TEXTURE_BROWSE + row], .text = "folder",
                       .lit = (exporter->task == entry->task) ? 1ULL : 0ULL);
        }
    }
    const int set = args->shown->panes.pane[REDDO_SKELETON_PANE_PACK].open && (exporter->packs == 1u);
    const int psd = pane == REDDO_SKELETON_PANE_PSD;
    const int first = (pane == REDDO_SKELETON_PANE_PACKER) ? set : (exporter->straight != 0u);
    const int on[REDDO_SKELETONVIEW_TEXTURE_OPTIONS] = {psd ? (exporter->psd.trim != 0u) : first,
                                                        exporter->psd.hidden != 0u, exporter->psd.into == 0u,
                                                        exporter->psd.replace != 0u, exporter->psd.clears != 0u};
    for (unsigned int at = 0u; (at < REDDO_SKELETONVIEW_TEXTURE_OPTIONS) && (own->options[at] != EMBED_NULL); at += 1u)
    {
        EMBED_CALL(skeletonview_word_draw, SkeletonviewCtx, .work = work,
                   .rect = parts[REDDO_SKELETONVIEW_TEXTURE_OPTION + at], .text = own->options[at],
                   .lit = on[at] ? 1ULL : 0ULL);
    }
    const Rect run = parts[REDDO_SKELETONVIEW_TEXTURE_RUN];
    EMBED_CALL(skeletonview_word_draw, SkeletonviewCtx, .work = work, .rect = run,
               .text = command_line_message(own->button), .lit = (exporter->task == own->task) ? 1ULL : 0ULL);
    const Rect option = parts[REDDO_SKELETONVIEW_TEXTURE_OPTION];
    EMBED_CALL(skeletonview_refusal_draw, SkeletonviewCtx, .work = work, .shown = args->shown, .at = own->dialog,
               .rect = (Rect){option.x, run.y, run.x + run.width - option.x, option.height});
}

void skeletonview_packer_laid(const SkeletonviewCtx *args)
{
    texture_laid(args, REDDO_SKELETON_PANE_PACKER);
}

unsigned int skeletonview_packer_press(const SkeletonviewCtx *args)
{
    return texture_press(args, REDDO_SKELETON_PANE_PACKER);
}

void skeletonview_packer_draw(const SkeletonviewCtx *args)
{
    texture_draw(args, REDDO_SKELETON_PANE_PACKER);
}

void skeletonview_unpacker_laid(const SkeletonviewCtx *args)
{
    texture_laid(args, REDDO_SKELETON_PANE_UNPACKER);
}

unsigned int skeletonview_unpacker_press(const SkeletonviewCtx *args)
{
    return texture_press(args, REDDO_SKELETON_PANE_UNPACKER);
}

void skeletonview_unpacker_draw(const SkeletonviewCtx *args)
{
    texture_draw(args, REDDO_SKELETON_PANE_UNPACKER);
}

void skeletonview_psd_laid(const SkeletonviewCtx *args)
{
    texture_laid(args, REDDO_SKELETON_PANE_PSD);
}

unsigned int skeletonview_psd_press(const SkeletonviewCtx *args)
{
    return texture_press(args, REDDO_SKELETON_PANE_PSD);
}

void skeletonview_psd_draw(const SkeletonviewCtx *args)
{
    texture_draw(args, REDDO_SKELETON_PANE_PSD);
}
