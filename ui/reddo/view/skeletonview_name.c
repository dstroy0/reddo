// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_name.c: a name with the color tags of Spine. A tag stands in brackets inside the name, and the view
// draws the text after it in its color. `[RED]` names a color of the table, in large letters. `[#RRGGBB]` and
// `[#RRGGBBAA]` give a color as digits. `[]` goes back to the color before the last tag, and tags nest.
//
// `[[` shows one bracket. A bracket that begins no tag shows as it is, and so does its text. The tags are a part of the
// name in the file, and only the view leaves them out
#include "skeletonview_internal.h"

#include "../../../includes/reddo/reddo2d/svg.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// the bytes of the longest name of a color with its end, and the tags that nest at most
#define NAME_COLOR_BYTES 12u
#define NAME_NEST 8u

// a color of Spine, its name 0 after its end
typedef struct
{
    char name[NAME_COLOR_BYTES];
    Color color;
} NameColor;

// the colors in the order of their names
static const NameColor s_name_colors[] = {
    {"BLACK", 0xff000000u},     {"BLUE", 0xff0000ffu},   {"BROWN", 0xff8b4513u},      {"CHARTREUSE", 0xff7fff00u},
    {"CLEAR", 0x00000000u},     {"CORAL", 0xffff7f50u},  {"CYAN", 0xff00ffffu},       {"DARK_GRAY", 0xff3f3f3fu},
    {"FIREBRICK", 0xffb22222u}, {"FOREST", 0xff228b22u}, {"GOLD", 0xffffd700u},       {"GOLDENROD", 0xffdaa520u},
    {"GRAY", 0xff7f7f7fu},      {"GREEN", 0xff00ff00u},  {"LIGHT_GRAY", 0xffbfbfbfu}, {"LIME", 0xff32cd32u},
    {"MAGENTA", 0xffff00ffu},   {"MAROON", 0xffb03060u}, {"NAVY", 0xff00007fu},       {"OLIVE", 0xff6b8e23u},
    {"ORANGE", 0xffffa500u},    {"PINK", 0xffff69b4u},   {"PURPLE", 0xffa020f0u},     {"RED", 0xffff0000u},
    {"ROYAL", 0xff4169e1u},     {"SALMON", 0xfffa8072u}, {"SCARLET", 0xffff341cu},    {"SKY", 0xff87ceebu},
    {"SLATE", 0xff708090u},     {"TAN", 0xffd2b48cu},    {"TEAL", 0xff007f7fu},       {"VIOLET", 0xffee82eeu},
    {"WHITE", 0xffffffffu},     {"YELLOW", 0xffffff00u}};
#define NAME_COLORS ((unsigned int)(EMBED_SIZEOF(s_name_colors) / EMBED_SIZEOF(s_name_colors[0])))

// The color that the `length` bytes `tag` between two brackets name, into `color`. 1, or 0 for a tag that names none
static int name_colored(const char *tag, unsigned int length, Color *color)
{
    if (tag[0] == '#')
    {
        const int whole = (length == 7u) || (length == 9u);
        return whole && (EMBED_CALL(reddo2d_svg_value.color, Reddo2dSvgValueCfg, .text = tag,
                                    .piece = {.at = 0u, .end_at = length, .length = length},
                                    .color_out = color) == REDDO2D_READ);
    }
    if (length >= NAME_COLOR_BYTES)
    {
        return 0;
    }
    char key[NAME_COLOR_BYTES] = {0};
    memor.cpy(&(MemoriaCfg){.dst = key, .src = tag, .bytes = length});
    unsigned int low = 0u;
    unsigned int high = NAME_COLORS;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        // the order of two names is -1, 0 or 1, which an int holds
        const int order = (int)EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_name_colors[middle].name, .other = key,
                                          .bytes = NAME_COLOR_BYTES);
        if (order == 0)
        {
            *color = s_name_colors[middle].color;
            return 1;
        }
        low = (order < 0) ? (middle + 1u) : low;
        high = (order < 0) ? high : middle;
    }
    return 0;
}

// the bytes `text` put after the parts of `runs` in `color`. No bytes put nothing
static void name_run_put(SkeletonviewNameRuns *runs, const char *text, unsigned long long length, Color color)
{
    if (length != 0ULL)
    {
        runs->run[runs->count] = (SkeletonviewNameRun){.text = text, .length = length, .color = color};
        runs->count += 1u;
    }
}

void reddo_skeletonview_name_read(const char *text, unsigned long long length, Color color, SkeletonviewNameRuns *runs)
{
    Color colors[NAME_NEST + 1u] = {color};
    unsigned int nested = 0u;
    unsigned long long from = 0ULL;
    unsigned long long at = 0ULL;
    runs->count = 0u;
    // the last place of the parts is for the rest of the name
    while (runs->count < (REDDO_SKELETONVIEW_NAME_RUNS - 1u))
    {
        const char *const open =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = text + at, .cap = length - at, .byte = '[');
        if (open == EMBED_NULL)
        {
            break;
        }
        // a bracket inside the name is at or after its start
        const unsigned long long tag = (unsigned long long)(open - text) + 1ULL;
        if ((tag < length) && (text[tag] == '['))
        {
            name_run_put(runs, text + from, tag - from, colors[nested]);
            from = tag + 1ULL;
            at = from;
            continue;
        }
        const char *const close =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = text + tag, .cap = length - tag, .byte = ']');
        if (close == EMBED_NULL)
        {
            break;
        }
        // a name has REDDO2D_CHAIN_BYTES at most, far inside an unsigned int
        const unsigned int wide = (unsigned int)(close - (text + tag));
        Color own = color;
        const int pops = wide == 0u;
        if (!pops && ((nested == NAME_NEST) || !name_colored(text + tag, wide, &own)))
        {
            at = tag;
            continue;
        }
        name_run_put(runs, text + from, (tag - 1ULL) - from, colors[nested]);
        nested = pops ? ((nested > 0u) ? (nested - 1u) : 0u) : (nested + 1u);
        colors[nested] = pops ? colors[nested] : own;
        from = tag + wide + 1ULL;
        at = from;
    }
    name_run_put(runs, text + from, length - from, colors[nested]);
}

// the pixels of the part `run` of a name
static float name_run_width(const WorkCfg *work, const SkeletonviewNameRun *run)
{
    return EMBED_CALL(glyphs_face_size.text_width, GlyphsFaceSizeCfg, .face = FACE_HEAD,
                      .size = EMBED_CALL(skeletonview_size, SkeletonviewCtx, .work = work), .text = run->text,
                      .length = run->length);
}

int skeletonview_name_width(const SkeletonviewCtx *args)
{
    if (!EMBED_CALL(window_glyphs.ready, GlyphsCfg))
    {
        return 0;
    }
    SkeletonviewNameRuns runs;
    reddo_skeletonview_name_read(args->text, args->length, args->color, &runs);
    float wide = 0.0f;
    for (unsigned int at = 0u; at < runs.count; at += 1u)
    {
        wide += name_run_width(args->work, &runs.run[at]);
    }
    // a name's width is a few hundred pixels, far inside an int
    return (int)arith_ceil_f32(wide);
}

void skeletonview_name_draw(const SkeletonviewCtx *args)
{
    SkeletonviewNameRuns runs;
    reddo_skeletonview_name_read(args->text, args->length, args->color, &runs);
    float before = 0.0f;
    for (unsigned int at = 0u; at < runs.count; at += 1u)
    {
        const SkeletonviewNameRun *const run = &runs.run[at];
        // a name's width is a few hundred pixels, far inside an int
        EMBED_CALL(skeletonview_text, SkeletonviewCtx, .work = args->work, .rect = args->rect,
                   .x = args->x + (int)(before + 0.5f), .text = run->text, .length = run->length,
                   .color = args->plain ? args->color : run->color);
        before += ((at + 1u) < runs.count) ? name_run_width(args->work, run) : 0.0f;
    }
}
