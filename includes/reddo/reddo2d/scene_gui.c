// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// scene_gui.c: the texts and the health bars of the draw of the GUI, in the pixels of the window. Before the compose
// of the view, the lay puts each glyph and each bar of one frame at its place. Where they
// differ from the last frame, it gives the box of both frames, and the caller marks that box dirty. The show draws the
// laid bars and texts over the window after the view scales into it, inside the dirty box alone. The bake of the
// glyphs is in scene_text.c
#include "scene_image.h"
#include "scene_internal.h"
#include "text/utf8/utf8.h"

// the farthest place of a text in the window, in pixels, which keeps each place inside 16.16
#define REDDO_REACH 16384

// A lay of the texts of one frame. It holds the scene, the world and the compositor. Then it holds the whole scale of
// the view in the window and the top left of the view in the window. Last, it holds the count of the texts that do not
// fit
typedef struct
{
    Reddo2dScene *scene;
    const Reddo2dWorld *world;
    const Compositor *compositor;
    embed_i32 scale;
    embed_i32 left;
    embed_i32 top;
    unsigned int refused;
} Lay;

// The place in 16.16 in the window of the place `value` of the view in 16.16, at the scale `scale` from the origin
// `origin` of the view in the window. The place keeps inside REDDO_REACH
static embed_i32 reddo_placed(embed_i32 value, embed_i32 scale, embed_i32 origin)
{
    // a whole place of the view times a whole scale fits 64 bits, and the reach keeps the result inside 16.16
    const embed_i64 place = ((embed_i64)(value >> REDDO2D_FIXED_SHIFT) * scale) + origin;
    const embed_i64 kept = (place < -REDDO_REACH) ? -REDDO_REACH : ((place > REDDO_REACH) ? REDDO_REACH : place);
    return REDDO2D_FIXED((embed_i32)kept);
}

// the glyph of the character `code` in the font of the scene, COMPOSITOR_NO_GLYPH for none
static embed_u32 character_found(const Reddo2dScene *scene, const Compositor *compositor, unsigned int code)
{
    if (scene->text_bitmap != EMBED_NULL)
    {
        const unsigned int place =
            EMBED_CALL(reddo2d_font_bitmap.found, Reddo2dFontBitmapCfg, .font_read = scene->text_bitmap, .code = code);
        return (place != REDDO2D_NONE) ? place : COMPOSITOR_NO_GLYPH;
    }
    return EMBED_CALL(compositor_atlas.find, CompositorGlyphFindCfg, .compositor_read = compositor,
                      .face = REDDO2D_TEXT_FACE, .size = scene->text_size, .glyph = code, .phase = 0u);
}

unsigned int scene_value(const Reddo2dScene *scene, const Compositor *compositor, const Reddo2dGame *game,
                         Reddo2dNumber value, embed_u32 *entries)
{
    if (value.kind == REDDO2D_NUMBER_TEXT)
    {
        // a place of a text is below the count of the texts
        const Reddo2dText *const held = &game->texts[(unsigned int)value.whole];
        unsigned int count = 0u;
        for (unsigned long long at = 0ULL; (at < held->bytes) && (count < REDDO2D_CHAIN_BYTES);)
        {
            unsigned long long bytes = 0ULL;
            const unsigned int code = EMBED_CALL(utf8_at.character, Utf8AtCfg, .text = &game->letters[held->first],
                                                 .at = at, .size = held->bytes, .length = &bytes);
            const embed_u32 entry = (code == '\n') ? SCENE_LINE_END : character_found(scene, compositor, code);
            at += bytes;
            entries[count] = entry;
            count += (entry != COMPOSITOR_NO_GLYPH) ? 1u : 0u;
        }
        return count;
    }
    char text[REDDO2D_NUMBER_BYTES];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    // GameMaker writes a number in the same way
    reddo2d_number_put(&line, value);
    // a text of a number is below REDDO2D_NUMBER_BYTES
    const unsigned int count = (unsigned int)mmgr_line_finish(&line);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        // each other byte of the text is a digit
        const unsigned int figure =
            (text[at] == '-') ? 10u : ((text[at] == '.') ? 11u : (unsigned int)(text[at] - '0'));
        entries[at] = scene->figure_entry[figure];
    }
    return count;
}

// The text of the rule `rule` for the row `row`, REDDO2D_NONE for the game, laid at its place in the window. A word
// lays its run, and a variable lays its figures
static void reddo_text(Lay *lay, unsigned int rule, unsigned int row)
{
    Reddo2dScene *const scene = lay->scene;
    const Reddo2dAction *const action = &lay->world->game->rules[rule].action;
    const embed_i32 x = reddo_placed(action->value[0], lay->scale, lay->left);
    const embed_i32 y = reddo_placed(action->value[1], lay->scale, lay->top);
    Reddo2dNumber value = {0};
    // a variable whose source names no instance draws nothing
    if ((action->variable != REDDO2D_NONE) &&
        !EMBED_CALL(reddo2d_world.sourced, Reddo2dWorldCfg, .world_read = lay->world, .rule = rule, .row = row,
                    .value_out = &value))
    {
        return;
    }
    embed_u32 entries[REDDO2D_CHAIN_BYTES];
    const unsigned int count = (action->variable == REDDO2D_NONE)
                                   ? scene->text_count[rule]
                                   : scene_value(scene, lay->compositor, lay->world->game, value, entries);
    const unsigned int first = scene->laid_glyphs_count;
    if ((scene->laid_runs == REDDO2D_TEXT_RUNS) || ((first + count) > REDDO2D_TEXT_GLYPHS))
    {
        lay->refused += 1u;
        return;
    }
    CompositorGlyph *const run = &scene->laid_glyphs[first];
    const CompositorGlyph *const glyphs = &scene->text_glyphs[scene->text_first[rule]];
    embed_i32 pen = x;
    embed_u32 before = REDDO2D_NONE;
    const int word = action->variable == REDDO2D_NONE;
    unsigned int laid = 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const embed_u32 entry = word ? glyphs[at].entry : entries[at];
        if (entry == SCENE_LINE_END)
        {
            // a text of one line has no end of a line
            continue;
        }
        const Reddo2dFontBitmap *const bitmap = scene->text_bitmap;
        // the run of a word has the kernings of its font
        pen += (!word && (bitmap != EMBED_NULL)) ? EMBED_CALL(reddo2d_font_bitmap.kerned, Reddo2dFontBitmapCfg,
                                                              .font_read = bitmap, .before = before, .glyph = entry)
                                                 : 0;
        before = entry;
        run[laid] = word ? (CompositorGlyph){glyphs[at].x + x, glyphs[at].y + y, entry}
                         : (CompositorGlyph){pen, y + scene->text_baseline, entry};
        const embed_i32 advance =
            (bitmap != EMBED_NULL) ? bitmap->glyphs[entry].advance : lay->compositor->entry[entry].advance;
        pen += word ? 0 : advance;
        laid += 1u;
    }
    scene->laid_first[scene->laid_runs] = first;
    scene->laid_count[scene->laid_runs] = laid;
    scene->laid_color[scene->laid_runs] = REDDO2D_TEXT_COLOR;
    scene->laid_runs += 1u;
    scene->laid_glyphs_count += laid;
}

// The health bar of the rule `rule` for the row `row`, laid at its corners in the window, as GameMaker draws one. The
// back is black. The fill goes from the first corner toward the second by the amount, from 0 to 100. Its color goes
// from red at 0 to green at 100
static void reddo_bar(Lay *lay, unsigned int rule, unsigned int row)
{
    Reddo2dScene *const scene = lay->scene;
    const Reddo2dAction *const action = &lay->world->game->rules[rule].action;
    Reddo2dNumber number = {0};
    if (!EMBED_CALL(reddo2d_world.sourced, Reddo2dWorldCfg, .world_read = lay->world, .rule = rule, .row = row,
                    .value_out = &number))
    {
        return;
    }
    if (scene->laid_bars_count == REDDO2D_BARS)
    {
        lay->refused += 1u;
        return;
    }
    const embed_i64 amount = reddo2d_number_fixed(number);
    // the amount stays from 0 to 100, which 16.16 holds
    const embed_i32 kept = (amount < 0) ? 0 : ((amount > REDDO2D_FIXED(100)) ? REDDO2D_FIXED(100) : (embed_i32)amount);
    // the amount in hundredths of 256, whole, as the parts of the fill and of its color take it
    const embed_i32 part = (embed_i32)(((embed_i64)kept * 256) / REDDO2D_FIXED(100));
    const embed_i32 x1 = COMPOSITOR_PIXEL(reddo_placed(action->box[0], lay->scale, lay->left));
    const embed_i32 y1 = COMPOSITOR_PIXEL(reddo_placed(action->box[1], lay->scale, lay->top));
    const embed_i32 x2 = COMPOSITOR_PIXEL(reddo_placed(action->box[2], lay->scale, lay->left));
    const embed_i32 y2 = COMPOSITOR_PIXEL(reddo_placed(action->box[3], lay->scale, lay->top));
    const embed_i32 left = (x1 < x2) ? x1 : x2;
    const embed_i32 top = (y1 < y2) ? y1 : y2;
    const embed_i32 width = ((x1 < x2) ? (x2 - x1) : (x1 - x2)) + lay->scale;
    const embed_i32 height = ((y1 < y2) ? (y2 - y1) : (y1 - y2)) + lay->scale;
    const embed_i32 filled = (width * part) / 256;
    Reddo2dSceneBar *const bar = &scene->laid_bars[scene->laid_bars_count];
    bar->back = (CompositorRect){left, top, width, height};
    bar->fill = (CompositorRect){(x1 <= x2) ? left : (left + width - filled), top, filled, height};
    // each part of the color is below 256
    const embed_u32 green = (embed_u32)((part > 255) ? 255 : part);
    bar->color = 0xff000000u | ((255u - green) << 16u) | (green << 8u);
    scene->laid_bars_count += 1u;
}

// the text or the health bar of each rule of the run `first` to `end` whose conditions hold for the row `row`
static void reddo_texts(Lay *lay, unsigned int first, unsigned int end, unsigned int row)
{
    for (unsigned int rule = first; rule < end; rule += 1u)
    {
        if (!EMBED_CALL(reddo2d_world.held, Reddo2dWorldCfg, .world_read = lay->world, .rule = rule, .row = row))
        {
            continue;
        }
        if (lay->world->game->rules[rule].action.verb == REDDO2D_VERB_DRAW_HEALTHBAR)
        {
            reddo_bar(lay, rule, row);
        }
        else
        {
            reddo_text(lay, rule, row);
        }
    }
}

// the box that covers both `one` and `other`, where an empty box covers nothing
static CompositorRect reddo_joined(CompositorRect one, CompositorRect other)
{
    if ((one.width <= 0) || (one.height <= 0))
    {
        return other;
    }
    if ((other.width <= 0) || (other.height <= 0))
    {
        return one;
    }
    const embed_i32 left = (one.x < other.x) ? one.x : other.x;
    const embed_i32 top = (one.y < other.y) ? one.y : other.y;
    const embed_i32 right =
        ((one.x + one.width) > (other.x + other.width)) ? (one.x + one.width) : (other.x + other.width);
    const embed_i32 bottom =
        ((one.y + one.height) > (other.y + other.height)) ? (one.y + one.height) : (other.y + other.height);
    return (CompositorRect){left, top, right - left, bottom - top};
}

// the part of the box `box` inside `clip`, an empty box where none
static CompositorRect reddo_cut(CompositorRect box, CompositorRect clip)
{
    const embed_i32 left = (box.x > clip.x) ? box.x : clip.x;
    const embed_i32 top = (box.y > clip.y) ? box.y : clip.y;
    const embed_i32 right = ((box.x + box.width) < (clip.x + clip.width)) ? (box.x + box.width) : (clip.x + clip.width);
    const embed_i32 bottom =
        ((box.y + box.height) < (clip.y + clip.height)) ? (box.y + box.height) : (clip.y + clip.height);
    return ((right > left) && (bottom > top)) ? (CompositorRect){left, top, right - left, bottom - top}
                                              : (CompositorRect){0, 0, 0, 0};
}

// The box of the laid glyph `glyph` in the window, an empty box for one that no font holds
static CompositorRect reddo_glyph_box(const Reddo2dScene *scene, const Compositor *compositor,
                                      const CompositorGlyph *glyph)
{
    const Reddo2dFontBitmap *const bitmap = scene->text_bitmap;
    if (bitmap != EMBED_NULL)
    {
        const Reddo2dFontGlyph *const own = &bitmap->glyphs[glyph->entry];
        // a side of the image of a character is far inside an int
        return (CompositorRect){COMPOSITOR_PIXEL(glyph->x) + own->left, COMPOSITOR_PIXEL(glyph->y) - own->top,
                                (embed_i32)own->drawn_width, (embed_i32)own->drawn_height};
    }
    if (glyph->entry >= compositor->limits.glyphs_max)
    {
        return (CompositorRect){0, 0, 0, 0};
    }
    const CompositorGlyphEntry *const entry = &compositor->entry[glyph->entry];
    // a glyph's box is far inside an int
    return (CompositorRect){COMPOSITOR_PIXEL(glyph->x) + entry->left, COMPOSITOR_PIXEL(glyph->y) - entry->top,
                            (embed_i32)entry->width, (embed_i32)entry->height};
}

// The box of the laid glyphs and bars of `scene`, cut to `clip`. The digest of their pens, entries, boxes and colors
// goes into `digest`
static CompositorRect reddo_box(const Reddo2dScene *scene, const Compositor *compositor, CompositorRect clip,
                                embed_u32 *digest)
{
    CompositorRect box = {0, 0, 0, 0};
    embed_u32 fold = 2166136261u;
    for (unsigned int at = 0u; at < scene->laid_bars_count; at += 1u)
    {
        const Reddo2dSceneBar *const bar = &scene->laid_bars[at];
        box = reddo_joined(box, bar->back);
        // the bits of a place go into the fold as they are
        const embed_u32 words[6] = {(embed_u32)bar->back.x,      (embed_u32)bar->back.y,     (embed_u32)bar->back.width,
                                    (embed_u32)bar->back.height, (embed_u32)bar->fill.width, bar->color};
        for (unsigned int word = 0u; word < 6u; word += 1u)
        {
            fold = (fold ^ words[word]) * 16777619u;
        }
    }
    for (unsigned int at = 0u; at < scene->laid_panes_count; at += 1u)
    {
        const Reddo2dScenePane *const pane = &scene->laid_panes[at];
        box = reddo_joined(box, pane->box);
        // the bits of a place go into the fold as they are
        const embed_u32 words[11] = {(embed_u32)pane->box.x,
                                     (embed_u32)pane->box.y,
                                     (embed_u32)pane->box.width,
                                     (embed_u32)pane->box.height,
                                     pane->color,
                                     pane->sprite,
                                     pane->frame,
                                     (embed_u32)pane->part[0],
                                     (embed_u32)pane->part[1],
                                     (embed_u32)pane->part[2],
                                     (embed_u32)pane->part[3]};
        for (unsigned int word = 0u; word < 11u; word += 1u)
        {
            fold = (fold ^ words[word]) * 16777619u;
        }
    }
    for (unsigned int run = scene->laid_dialog; run < scene->laid_runs; run += 1u)
    {
        fold = (fold ^ scene->laid_color[run]) * 16777619u;
    }
    for (unsigned int at = 0u; at < scene->laid_glyphs_count; at += 1u)
    {
        const CompositorGlyph *const glyph = &scene->laid_glyphs[at];
        box = reddo_joined(box, reddo_glyph_box(scene, compositor, glyph));
        // the bits of a place go into the fold as they are
        const embed_u32 words[3] = {(embed_u32)glyph->x, (embed_u32)glyph->y, glyph->entry};
        for (unsigned int word = 0u; word < 3u; word += 1u)
        {
            fold = (fold ^ words[word]) * 16777619u;
        }
    }
    *digest = fold ^ scene->laid_runs ^ (scene->laid_bars_count << 16u);
    return reddo_cut(box, clip);
}

unsigned int reddo2d_scene_laid(const Reddo2dSceneCfg *args)
{
    Reddo2dScene *const scene = args->scene;
    const Reddo2dWorld *const world = args->world_read;
    // a whole scale of a window is far inside an int
    Lay lay = {scene, world, args->compositor, (embed_i32)args->scale, args->left, args->top, 0u};
    scene->laid_glyphs_count = 0u;
    scene->laid_runs = 0u;
    scene->laid_bars_count = 0u;
    scene->laid_panes_count = 0u;
    reddo_texts(&lay, scene->reddo_first, scene->reddo_end, REDDO2D_NONE);
    for (unsigned int at = 0u; at < world->count; at += 1u)
    {
        const unsigned int row = scene_key_row(scene->order[at]);
        const embed_u32 flags = world->flags[row];
        if (REDDO2D_ACTIVE(flags) && ((flags & REDDO2D_VISIBLE) != 0u))
        {
            const Reddo2dRun run = world->runs[world->object[row]][REDDO2D_WORLD_DRAW_GUI];
            reddo_texts(&lay, run.first, run.end, row);
        }
    }
    scene->laid_dialog = scene->laid_runs;
    lay.refused += scene_dialog_laid(args);
    embed_u32 digest = 0u;
    const CompositorRect box = reddo_box(scene, args->compositor, args->clip, &digest);
    *args->box_out = (digest != scene->laid_digest) ? reddo_joined(scene->laid_box, box) : (CompositorRect){0, 0, 0, 0};
    scene->laid_box = box;
    scene->laid_digest = digest;
    return lay.refused;
}

// The runs from `first` to `end` of the lay drawn over the raster of `args`, each in its color. A bitmap font has the
// colors of its image. The answer is the count of the runs whose glyphs the atlas does not hold
static unsigned int reddo_runs_shown(const Reddo2dSceneCfg *args, unsigned int first, unsigned int end)
{
    const Reddo2dScene *const scene = args->scene;
    unsigned int refused = 0u;
    for (unsigned int run = first; run < end; run += 1u)
    {
        const CompositorGlyph *const glyphs = &scene->laid_glyphs[scene->laid_first[run]];
        for (unsigned int at = 0u; (scene->text_bitmap != EMBED_NULL) && (at < scene->laid_count[run]); at += 1u)
        {
            const CompositorRect box = reddo_glyph_box(scene, args->compositor, &glyphs[at]);
            EMBED_CALL(reddo2d_font_bitmap.over, Reddo2dFontBitmapCfg, .font_read = scene->text_bitmap,
                       .glyph = glyphs[at].entry, .x = box.x, .y = box.y, .clip = args->clip, .raster = args->raster);
        }
        const int drawn = (scene->text_bitmap != EMBED_NULL) ||
                          EMBED_CALL(compositor_atlas.over, CompositorGlyphsCfg, .compositor = args->compositor,
                                     .color = scene->laid_color[run], .glyphs = glyphs, .count = scene->laid_count[run],
                                     .raster = args->raster, .clip = args->clip);
        refused += drawn ? 0u : 1u;
    }
    return refused;
}

// The pane `pane` of a sprite put on the raster of `args`. A part that repeats begins at the top left of the box, and
// the box cuts its last ones
static void reddo_pane_shown(const Reddo2dSceneCfg *args, const Reddo2dScenePane *pane)
{
    const Reddo2dScene *const scene = args->scene;
    const Reddo2dSceneFrame *const frame = &scene->drawn_frames[scene->first[pane->sprite] + pane->frame];
    const unsigned int step = scene->image_step[frame->image];
    // the pixels of the image in one pixel of the view, at least 1, as a step is 1 or the scale of the draw
    const unsigned int texels = scene->drawn_scale / step;
    // the parts of a pane lie inside its frame
    SceneImage image = {.page = &args->compositor->image[frame->image],
                        .source_x = frame->source_x + ((embed_u32)pane->part[0] * texels),
                        .source_y = frame->source_y + ((embed_u32)pane->part[1] * texels),
                        .width = (embed_u32)pane->part[2] * texels,
                        .height = (embed_u32)pane->part[3] * texels,
                        .light = (pane->color >> 24u) * 0x01010101u,
                        .mode = COMPOSITOR_NORMAL,
                        .linear = scene->image_filter[frame->image] == COMPOSITOR_FILTER_LINEAR};
    // a whole scale of a window is far inside an int
    const embed_i32 wide = (pane->tiled != 0u) ? (pane->part[2] * (embed_i32)scene->text_scale) : pane->box.width;
    const embed_i32 high = (pane->tiled != 0u) ? (pane->part[3] * (embed_i32)scene->text_scale) : pane->box.height;
    const CompositorRect clip = reddo_cut(pane->box, args->clip);
    for (embed_i32 y = pane->box.y; (high > 0) && (wide > 0) && (y < (pane->box.y + pane->box.height)); y += high)
    {
        for (embed_i32 x = pane->box.x; x < (pane->box.x + pane->box.width); x += wide)
        {
            const double corner[8] = {x, y, x + wide, y, x + wide, y + high, x, y + high};
            for (unsigned int at = 0u; at < 8u; at += 1u)
            {
                image.corner[at] = corner[at];
            }
            scene_image_put(&image, args->raster, clip, args->owner);
        }
    }
}

unsigned int reddo2d_scene_shown(const Reddo2dSceneCfg *args)
{
    const Reddo2dScene *const scene = args->scene;
    unsigned int refused = 0u;
    // the bars go under the texts, each back before its fill. The panes of a dialog go over them, under its own texts
    for (unsigned int at = 0u; at < scene->laid_bars_count; at += 1u)
    {
        const Reddo2dSceneBar *const bar = &scene->laid_bars[at];
        const CompositorRect parts[2] = {reddo_cut(bar->back, args->clip), reddo_cut(bar->fill, args->clip)};
        const Color colors[2] = {0xff000000u, bar->color};
        for (unsigned int part = 0u; part < 2u; part += 1u)
        {
            const CompositorRect *const cut = &parts[part];
            EMBED_CALL(raster_fill, RasterRectColorCfg, .rect = {cut->x, cut->y, cut->width, cut->height},
                       .raster = args->raster, .color = colors[part]);
        }
    }
    refused += reddo_runs_shown(args, 0u, scene->laid_dialog);
    for (unsigned int at = 0u; at < scene->laid_panes_count; at += 1u)
    {
        if (scene->laid_panes[at].sprite != REDDO2D_NONE)
        {
            reddo_pane_shown(args, &scene->laid_panes[at]);
            continue;
        }
        const CompositorRect cut = reddo_cut(scene->laid_panes[at].box, args->clip);
        EMBED_CALL(raster_fill, RasterRectColorCfg, .rect = {cut.x, cut.y, cut.width, cut.height},
                   .raster = args->raster, .color = scene->laid_panes[at].color);
    }
    refused += reddo_runs_shown(args, scene->laid_dialog, scene->laid_runs);
    return refused;
}
