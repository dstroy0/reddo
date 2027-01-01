// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// scene_text.c: the glyphs of the texts of a game, baked once into the atlas of the compositor. A glyph of a `.pen`
// font is a frame of its program, whole (font_bake.c). Its size is the size of the font times the scale of the window.
// Thus a text draws at the pixels of the window, and a change of the scale bakes the texts again.
//
// A glyph goes into the atlas at the first place across a pixel, as a text draws at whole pixels. The atlas finds a
// glyph that a word baked before, so that each glyph bakes once. Each word that a rule draws becomes a run of glyphs,
// each with its pen from the top left of the text.
//
// A bitmap font has the images of its characters, and the texts ask it for them (font_bitmap.h). Its kernings move
// the pen between two characters
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "scene.h"
#include "text/utf8/utf8.h"
#include "text_mark.h"

// the pen of a glyph in percent of the width of its strokes, the width that the font gives
#define TEXT_PEN 100u

// the characters of the figures of a value, in the order of their places in the scene
static const unsigned int s_figures[REDDO2D_TEXT_FIGURES] = {'0', '1', '2', '3', '4', '5',
                                                             '6', '7', '8', '9', '-', '.'};

// A bake of the texts. It holds the scene, the font and its size, and the compositor. Then it holds the room of the
// draw of a frame with its bytes, and the cover of the frame after the room. Then come the baseline in pixels and the
// bitmap font, EMBED_NULL for a `.pen` font
typedef struct
{
    Reddo2dScene *scene;
    const FontProgram *program;
    unsigned int size;
    Compositor *compositor;
    unsigned char *room;
    unsigned long long room_bytes;
    unsigned char *cover;
    embed_i32 baseline;
    Reddo2dFontBitmap *bitmap;
} TextBake;

// The entry in the atlas of the glyph of `code` into `entry`, baked where the atlas does not hold it. The answer is
// REDDO2D_READ, REDDO2D_NAME_UNKNOWN for a character that the font does not hold, or REDDO2D_TABLE_FULL
static unsigned int text_glyph(const TextBake *bake, unsigned int code, embed_u32 *entry)
{
    if (bake->bitmap != EMBED_NULL)
    {
        *entry = EMBED_CALL(reddo2d_font_bitmap.asked, Reddo2dFontBitmapCfg, .font = bake->bitmap, .code = code);
        return (*entry != REDDO2D_NONE) ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
    }
    *entry = EMBED_CALL(compositor_atlas.find, CompositorGlyphFindCfg, .compositor_read = bake->compositor,
                        .face = REDDO2D_TEXT_FACE, .size = bake->size, .glyph = code, .phase = 0u);
    if (*entry != COMPOSITOR_NO_GLYPH)
    {
        return REDDO2D_READ;
    }
    FontSheetGlyph record;
    const unsigned int answer =
        EMBED_CALL(font_bake_table.frame, FontBakeCfg, .program = bake->program, .pixels = bake->size, .tag = "",
                   .pen = TEXT_PEN, .code = code, .stroke = FONT_PROGRAM_STROKES, .share = 0u, .glyph_out = &record,
                   .cover_out = bake->cover, .room = bake->room, .room_bytes = bake->room_bytes);
    if (answer != FONT_READ)
    {
        // the read of the game holds the size and the pen inside their bounds, and the room is the size that a frame
        // asks. Thus the one other refusal of a frame is a character with no glyph
        return REDDO2D_NAME_UNKNOWN;
    }
    // a glyph is 2 columns of a cell at most, far inside 32767 pixels
    const embed_i32 width = (embed_i32)(record.width * FONT_PROGRAM_COLUMN(bake->size));
    *entry = EMBED_CALL(compositor_atlas.bake, CompositorGlyphBakeCfg, .compositor = bake->compositor,
                        .face = REDDO2D_TEXT_FACE, .size = bake->size, .glyph = code, .phase = 0u,
                        .coverage = bake->cover, .width = (embed_u32)width, .height = bake->size, .left = 0,
                        .top = bake->baseline, .advance = REDDO2D_FIXED(width));
    return (*entry != COMPOSITOR_NO_GLYPH) ? REDDO2D_READ : REDDO2D_TABLE_FULL;
}

// the advance of the glyph `entry` in 16.16
static embed_i32 text_advance(const TextBake *bake, embed_u32 entry)
{
    return (bake->bitmap != EMBED_NULL) ? bake->bitmap->glyphs[entry].advance : bake->compositor->entry[entry].advance;
}

// The run of the word of the rule `rule` into the glyphs of the scene, one glyph for each character. The answer is
// REDDO2D_READ, or a refusal
static unsigned int text_word_baked(const TextBake *bake, const Reddo2dRule *rules, unsigned int rule)
{
    Reddo2dScene *const scene = bake->scene;
    const char *const word = rules[rule].action.name;
    const unsigned long long length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = word, .cap = REDDO2D_CHAIN_BYTES);
    scene->text_first[rule] = scene->text_glyphs_count;
    embed_i32 pen = 0;
    embed_u32 before = REDDO2D_NONE;
    unsigned int answer = REDDO2D_READ;
    unsigned long long at = 0ULL;
    // each step reads one character and bakes its glyph
    while ((answer == REDDO2D_READ) && (at < length))
    {
        unsigned long long bytes = 0ULL;
        const unsigned int code =
            EMBED_CALL(utf8_at.character, Utf8AtCfg, .text = word, .at = at, .size = length, .length = &bytes);
        at += bytes;
        embed_u32 entry = COMPOSITOR_NO_GLYPH;
        answer = (scene->text_glyphs_count < REDDO2D_TEXT_BAKED) ? text_glyph(bake, code, &entry) : REDDO2D_TABLE_FULL;
        if (answer == REDDO2D_READ)
        {
            pen += (bake->bitmap != EMBED_NULL)
                       ? EMBED_CALL(reddo2d_font_bitmap.kerned, Reddo2dFontBitmapCfg, .font_read = bake->bitmap,
                                    .before = before, .glyph = entry)
                       : 0;
            before = entry;
            scene->text_glyphs[scene->text_glyphs_count] = (CompositorGlyph){pen, REDDO2D_FIXED(bake->baseline), entry};
            scene->text_glyphs_count += 1u;
            pen += text_advance(bake, entry);
        }
    }
    scene->text_count[rule] = scene->text_glyphs_count - scene->text_first[rule];
    return answer;
}

// The characters of the marked text `text` baked, each as a glyph of the scene. The glyphs have no place, as the lay of
// a dialog gives them their places. `values` takes 1 where the text has a value. The answer is REDDO2D_READ, or a
// refusal
static unsigned int text_marks_baked(const TextBake *bake, const Reddo2dGame *game, const char *text, int *values)
{
    Reddo2dScene *const scene = bake->scene;
    Reddo2dTextMark mark = {.kind = REDDO2D_MARK_LINE};
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (mark.kind != REDDO2D_MARK_END); at += mark.bytes)
    {
        answer = reddo2d_text_mark_read(game, text, at, &mark);
        *values = *values || (mark.kind == REDDO2D_MARK_VALUE);
        if ((answer == REDDO2D_READ) && (mark.kind == REDDO2D_MARK_CHARACTER))
        {
            embed_u32 entry = COMPOSITOR_NO_GLYPH;
            answer = (scene->text_glyphs_count < REDDO2D_TEXT_BAKED) ? text_glyph(bake, mark.value, &entry)
                                                                     : REDDO2D_TABLE_FULL;
            scene->text_glyphs[scene->text_glyphs_count % REDDO2D_TEXT_BAKED] = (CompositorGlyph){0, 0, entry};
            scene->text_glyphs_count += (answer == REDDO2D_READ) ? 1u : 0u;
        }
    }
    return answer;
}

// The texts of the step `rule` of a cutscene baked: its text, and then the name of who talks. `values` is as above, and
// it is 1 for the input of a number too. The answer is REDDO2D_READ, or a refusal
static unsigned int text_step_baked(const TextBake *bake, const Reddo2dGame *game, unsigned int rule, int *values)
{
    Reddo2dScene *const scene = bake->scene;
    const Reddo2dRule *const step = &game->rules[rule];
    const int says = step->flow == REDDO2D_FLOW_TEXT;
    *values = step->action.verb == REDDO2D_VERB_INPUT_NUMBER;
    if (!says && (step->flow != REDDO2D_FLOW_CHOICE))
    {
        return REDDO2D_READ;
    }
    scene->text_first[rule] = scene->text_glyphs_count;
    const unsigned int answer = text_marks_baked(bake, game, step->action.name, values);
    scene->text_count[rule] = scene->text_glyphs_count - scene->text_first[rule];
    return ((answer == REDDO2D_READ) && says) ? text_marks_baked(bake, game, step->key, values) : answer;
}

// The figures of a value baked, with the entry and the advance of each. The answer is REDDO2D_READ, or a refusal
static unsigned int text_figures_baked(const TextBake *bake)
{
    Reddo2dScene *const scene = bake->scene;
    unsigned int answer = REDDO2D_READ;
    for (unsigned int figure = 0u; (answer == REDDO2D_READ) && (figure < REDDO2D_TEXT_FIGURES); figure += 1u)
    {
        answer = text_glyph(bake, s_figures[figure], &scene->figure_entry[figure]);
        scene->figure_advance[figure] = (answer == REDDO2D_READ) ? text_advance(bake, scene->figure_entry[figure]) : 0;
    }
    return answer;
}

// The characters of the texts that the variables of the game take, baked into the atlas. The draw finds each of them
// there. A character that the font does not have has no glyph, as a note of a project can have any. The line of a
// refused text goes into `line`. The answer is REDDO2D_READ, or REDDO2D_TABLE_FULL
static unsigned int text_values_baked(const TextBake *bake, const Reddo2dGame *game, unsigned int *line)
{
    for (unsigned int place = 0u; place < game->count.texts; place += 1u)
    {
        const Reddo2dText *const text = &game->texts[place];
        for (unsigned long long at = 0ULL; at < text->bytes;)
        {
            unsigned long long bytes = 0ULL;
            embed_u32 entry = COMPOSITOR_NO_GLYPH;
            const unsigned int code = EMBED_CALL(utf8_at.character, Utf8AtCfg, .text = &game->letters[text->first],
                                                 .at = at, .size = text->bytes, .length = &bytes);
            at += bytes;
            if ((code != '\n') && (text_glyph(bake, code, &entry) == REDDO2D_TABLE_FULL))
            {
                *line = text->line;
                return REDDO2D_TABLE_FULL;
            }
        }
    }
    return REDDO2D_READ;
}

// The first rule of the draw of the GUI of the game into the scene, and the rule after its last. The sort of the rules
// keeps them together
static void text_gui_found(Reddo2dScene *scene, const Reddo2dGame *game)
{
    scene->reddo_first = game->count.rules;
    scene->reddo_end = game->count.rules;
    for (unsigned int rule = 0u; rule < game->count.rules; rule += 1u)
    {
        const Reddo2dRule *const held = &game->rules[rule];
        if ((held->event == REDDO2D_EVENT_DRAW_GUI) && (held->object == REDDO2D_NONE))
        {
            scene->reddo_first = (rule < scene->reddo_first) ? rule : scene->reddo_first;
            scene->reddo_end = rule + 1u;
        }
    }
}

// The words and the figures of the rules of the game baked through `bake`, and the texts of its variables after them.
// The line of a refused rule or text goes into `refused`. The answer is REDDO2D_READ, or a refusal
static unsigned int text_rules_baked(const TextBake *bake, const Reddo2dGame *game, unsigned int *refused)
{
    unsigned int answer = REDDO2D_READ;
    unsigned int figures = REDDO2D_NONE;
    unsigned int rule = 0u;
    while ((answer == REDDO2D_READ) && (rule < game->count.rules))
    {
        const Reddo2dAction *const action = &game->rules[rule].action;
        const int text = action->verb == REDDO2D_VERB_DRAW_TEXT;
        int values = text && (action->variable != REDDO2D_NONE);
        answer = (text && !values) ? text_word_baked(bake, game->rules, rule) : answer;
        answer = text ? answer : text_step_baked(bake, game, rule, &values);
        figures = (values && (figures == REDDO2D_NONE)) ? rule : figures;
        rule += (answer == REDDO2D_READ) ? 1u : 0u;
    }
    if ((answer == REDDO2D_READ) && (figures != REDDO2D_NONE))
    {
        answer = text_figures_baked(bake);
        rule = figures;
    }
    *refused = (rule < game->count.rules) ? game->rules[rule].line : 0u;
    return ((answer == REDDO2D_READ) && (figures != REDDO2D_NONE)) ? text_values_baked(bake, game, refused) : answer;
}

// The texts of the game in the bitmap font of `args`. The answer is REDDO2D_READ, or a refusal at the line of its rule,
// or at the line of the font
static unsigned int text_bitmap_baked(const Reddo2dSceneCfg *args)
{
    Reddo2dScene *const scene = args->scene;
    const Reddo2dGame *const game = args->game_read;
    EMBED_CALL(reddo2d_font_bitmap.sized, Reddo2dFontBitmapCfg, .font = args->bitmap,
               .size = args->size * scene->text_scale);
    const TextBake bake = {.scene = scene, .bitmap = args->bitmap, .baseline = args->bitmap->baseline};
    unsigned int line = 0u;
    scene->text_bitmap = args->bitmap;
    scene->text_baseline = REDDO2D_FIXED(bake.baseline);
    unsigned int answer = text_rules_baked(&bake, game, &line);
    *args->line_out = (answer != REDDO2D_READ) ? line : game->font_line;
    return (answer == REDDO2D_READ)
               ? EMBED_CALL(reddo2d_font_bitmap.drawn, Reddo2dFontBitmapCfg, .font = args->bitmap, .owner = args->owner)
               : answer;
}

unsigned int reddo2d_scene_texts(const Reddo2dSceneCfg *args)
{
    Reddo2dScene *const scene = args->scene;
    const Reddo2dGame *const game = args->game_read;
    scene->text_glyphs_count = 0u;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = scene->text_count, .val = 0, .bytes = EMBED_SIZEOF(scene->text_count));
    text_gui_found(scene, game);
    scene->text_scale = (args->scale != 0u) ? args->scale : 1u;
    scene->text_bitmap = EMBED_NULL;
    if (args->bitmap != EMBED_NULL)
    {
        return text_bitmap_baked(args);
    }
    if (args->program == EMBED_NULL)
    {
        return REDDO2D_READ;
    }
    const FontProgram *const program = args->program;
    // the size of a font is FONT_PROGRAM_PIXELS_MAX at most, and the size at the scale keeps to it too
    const unsigned int scaled = args->size * scene->text_scale;
    const unsigned int size = (scaled < FONT_PROGRAM_PIXELS_MAX) ? scaled : FONT_PROGRAM_PIXELS_MAX;
    const unsigned long long room_bytes =
        EMBED_CALL(font_bake_table.frame_bytes, FontBakeCfg, .program = program, .pixels = size);
    // the cover of a frame of two columns follows the room
    const unsigned long long cover_bytes = (unsigned long long)size * 2ULL * FONT_PROGRAM_COLUMN(size);
    unsigned char *const room =
        (unsigned char *)g_platform_guard->temporary_buf_alloc(room_bytes + cover_bytes, args->owner);
    if (room == EMBED_NULL)
    {
        *args->line_out = game->font_line;
        return REDDO2D_NO_CELL;
    }
    // the baseline is from 0 to the em, and the size at most FONT_PROGRAM_PIXELS_MAX, which floats hold whole
    const TextBake bake = {scene,
                           program,
                           size,
                           args->compositor,
                           room,
                           room_bytes,
                           room + room_bytes,
                           (embed_i32)arith_round_f32((float)program->baseline * (float)size / (float)program->em),
                           EMBED_NULL};
    scene->text_baseline = REDDO2D_FIXED(bake.baseline);
    scene->text_size = size;
    unsigned int line = 0u;
    const unsigned int answer = text_rules_baked(&bake, game, &line);
    if (answer != REDDO2D_READ)
    {
        *args->line_out = line;
    }
    g_platform_guard->buf_release(room, args->owner);
    return answer;
}
