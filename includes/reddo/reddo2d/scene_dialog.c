// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// scene_dialog.c: the dialog of a world laid over the view, in the pixels of the window. The window of a text goes
// across the view at its foot, its middle or its top. The name of who talks is on its edge. The choices of a menu and
// the digits of a number stand in a box of their own beside it.
//
// A line of a text breaks at a blank where it is wider than the window. The break comes from the whole text, and thus
// no word moves as the characters come
#include "cellularum_laboro/cellularum_laboro.h"
#include "scene_internal.h"
#include "text_mark.h"

// the marks of one text that the lay takes at most, and the figures of one value
#define DIALOG_UNITS 1024u
#define DIALOG_FIGURES 16u
// The lines that the window of a text has room for at least. Then the pixels of the view around a box, inside it, and
// of its edge
#define DIALOG_LINES 4u
#define DIALOG_MARGIN 6
#define DIALOG_INSIDE 7
// the steps of the world that the mark of a text that waits shows, and then not
#define DIALOG_BLINK 24u

// the colors of the dialog: the ground of a window, its edge, a dim ground, and the ground of the choice that is on
#define DIALOG_GROUND 0xe0101a30u
#define DIALOG_EDGE 0xffd8e0f0u
#define DIALOG_DIM 0xa0000000u
#define DIALOG_CHOSEN 0x50ffffffu

// A glyph of a text on its way to the window. It holds its entry, its place from the left of its line, its line, and
// its color. `mark` is the count of the marks that show before it
typedef struct
{
    embed_u32 entry;
    embed_i32 x;
    unsigned int line;
    Color color;
    unsigned int mark;
} DialogGlyph;

// A lay of the dialog. It holds the scene, the world and the compositor, the whole scale of the view, and the view in
// the window. Then it holds the height of a line. Then come the glyphs of the text that it works on, with their count.
// Then come the lines of that text, and the width of the widest one in 16.16. Last is the count of what does not fit
typedef struct
{
    Reddo2dScene *scene;
    const Reddo2dWorld *world;
    const Compositor *compositor;
    embed_i32 scale;
    CompositorRect view;
    embed_i32 line;
    DialogGlyph glyph[DIALOG_UNITS];
    unsigned int glyphs;
    unsigned int lines;
    embed_i32 widest;
    unsigned int refused;
} DialogLay;

// the advance of the glyph `entry` in 16.16
static embed_i32 dialog_advance(const DialogLay *lay, embed_u32 entry)
{
    const Reddo2dFontBitmap *const bitmap = lay->scene->text_bitmap;
    return (bitmap != EMBED_NULL) ? bitmap->glyphs[entry].advance : lay->compositor->entry[entry].advance;
}

// the glyph `entry` after those of the lay, with the pen `pen` of its line: the pen after it
static embed_i32 dialog_glyph_put(DialogLay *lay, embed_u32 entry, embed_i32 pen, Color color, unsigned int mark)
{
    if (lay->glyphs == DIALOG_UNITS)
    {
        lay->refused += 1u;
        return pen;
    }
    lay->glyph[lay->glyphs] = (DialogGlyph){entry, pen, lay->lines - 1u, color, mark};
    lay->glyphs += 1u;
    return pen + dialog_advance(lay, entry);
}

// The glyphs from `from` on moved to a new line, as they pass the width of the window: the pen after them
static embed_i32 dialog_broken(DialogLay *lay, unsigned int from, embed_i32 pen)
{
    const embed_i32 left = (from < lay->glyphs) ? lay->glyph[from].x : pen;
    lay->lines += 1u;
    for (unsigned int at = from; at < lay->glyphs; at += 1u)
    {
        lay->glyph[at].x -= left;
        lay->glyph[at].line = lay->lines - 1u;
    }
    return pen - left;
}

// The text `text` broken into lines of `wide` in 16.16 at most, 0 for lines of any width. The entries of its characters
// are in the glyphs of the scene from `first` on
static void dialog_text_laid(DialogLay *lay, const char *text, unsigned int first, embed_i32 wide)
{
    const Reddo2dScene *const scene = lay->scene;
    Reddo2dTextMark mark = {.kind = REDDO2D_MARK_LINE};
    Color color = REDDO2D_TEXT_COLOR;
    unsigned int character = first;
    unsigned int marks = 0u;
    unsigned int word = 0u;
    embed_i32 pen = 0;
    embed_i32 reached = 0;
    lay->glyphs = 0u;
    lay->lines = 1u;
    lay->widest = 0;
    for (unsigned int at = 0u; mark.kind != REDDO2D_MARK_END; at += mark.bytes)
    {
        // the read of the game took each mark of the text
        (void)reddo2d_text_mark_read(lay->world->game, text, at, &mark);
        unsigned int figures[DIALOG_FIGURES] = {0u};
        unsigned int count = 0u;
        const int blank = (mark.kind == REDDO2D_MARK_CHARACTER) && (mark.value == ' ');
        switch (mark.kind)
        {
        case REDDO2D_MARK_LINE:
            lay->lines += 1u;
            pen = 0;
            word = lay->glyphs;
            break;
        case REDDO2D_MARK_COLOR:
            color = mark.value;
            break;
        case REDDO2D_MARK_COLOR_END:
            color = REDDO2D_TEXT_COLOR;
            break;
        case REDDO2D_MARK_VALUE:
            count = scene_figures(lay->world->global[mark.value], figures);
            break;
        case REDDO2D_MARK_CHARACTER:
            count = 1u;
            break;
        default:
            break;
        }
        for (unsigned int each = 0u; each < count; each += 1u)
        {
            const int value = mark.kind == REDDO2D_MARK_VALUE;
            const embed_u32 entry = value ? scene->figure_entry[figures[each]] : scene->text_glyphs[character].entry;
            character += value ? 0u : 1u;
            pen = dialog_glyph_put(lay, entry, pen, color, marks);
        }
        // a word past the width goes to the next line, where a word comes before it on its own line
        const int past =
            (wide != 0) && !blank && (count != 0u) && (pen > wide) && (word < lay->glyphs) && (lay->glyph[word].x > 0);
        pen = past ? dialog_broken(lay, word, pen) : pen;
        word = blank ? lay->glyphs : word;
        reached = blank ? reached : pen;
        lay->widest = (reached > lay->widest) ? reached : lay->widest;
        marks += (count != 0u) ? 1u : 0u;
    }
}

// a rectangle of the color `color` over the view
static void dialog_pane_put(DialogLay *lay, CompositorRect rect, Color color)
{
    Reddo2dScene *const scene = lay->scene;
    if (scene->laid_panes_count == REDDO2D_PANES)
    {
        lay->refused += 1u;
        return;
    }
    scene->laid_panes[scene->laid_panes_count] = (Reddo2dScenePane){rect, color};
    scene->laid_panes_count += 1u;
}

// a window at `rect`: its edge, one pixel of the view wide, and its ground inside
static void dialog_window_put(DialogLay *lay, CompositorRect rect)
{
    const embed_i32 edge = lay->scale;
    const CompositorRect inside = {rect.x + edge, rect.y + edge, rect.width - (2 * edge), rect.height - (2 * edge)};
    dialog_pane_put(lay, (CompositorRect){rect.x, rect.y, rect.width, edge}, DIALOG_EDGE);
    dialog_pane_put(lay, (CompositorRect){rect.x, rect.y + rect.height - edge, rect.width, edge}, DIALOG_EDGE);
    dialog_pane_put(lay, (CompositorRect){rect.x, inside.y, edge, inside.height}, DIALOG_EDGE);
    dialog_pane_put(lay, (CompositorRect){rect.x + rect.width - edge, inside.y, edge, inside.height}, DIALOG_EDGE);
    dialog_pane_put(lay, inside, DIALOG_GROUND);
}

// The glyphs of the lay whose marks are below `shown` put at `x`, `y` in the window, a run for each color on its way.
// Only the lines from `top` on show, and each goes up by the lines before it
static void dialog_glyphs_put(DialogLay *lay, embed_i32 x, embed_i32 y, unsigned int shown, unsigned int top)
{
    Reddo2dScene *const scene = lay->scene;
    Color color = 0u;
    int open = 0;
    for (unsigned int at = 0u; at < lay->glyphs; at += 1u)
    {
        const DialogGlyph *const glyph = &lay->glyph[at];
        if ((glyph->mark >= shown) || (glyph->line < top))
        {
            continue;
        }
        const int next = !open || (glyph->color != color);
        if ((scene->laid_glyphs_count == REDDO2D_TEXT_GLYPHS) || (next && (scene->laid_runs == REDDO2D_TEXT_RUNS)))
        {
            lay->refused += 1u;
            return;
        }
        if (next)
        {
            scene->laid_first[scene->laid_runs] = scene->laid_glyphs_count;
            scene->laid_count[scene->laid_runs] = 0u;
            scene->laid_color[scene->laid_runs] = glyph->color;
            scene->laid_runs += 1u;
            color = glyph->color;
            open = 1;
        }
        // a line of a window is far inside an int
        const embed_i32 down = y + ((embed_i32)(glyph->line - top) * lay->line);
        scene->laid_glyphs[scene->laid_glyphs_count] =
            (CompositorGlyph){REDDO2D_FIXED(x) + glyph->x, REDDO2D_FIXED(down) + scene->text_baseline, glyph->entry};
        scene->laid_glyphs_count += 1u;
        scene->laid_count[scene->laid_runs - 1u] += 1u;
    }
}

// the whole pixels that hold a width in 16.16
static embed_i32 dialog_pixels(embed_i32 wide)
{
    return (wide + 0xffff) >> REDDO2D_FIXED_SHIFT;
}

// The window of the text of the dialog, with its name and the mark of a text that waits. The answer is its box, which
// has no size where no text is open
static CompositorRect dialog_says(DialogLay *lay)
{
    const Reddo2dDialog *const dialog = &lay->world->dialog;
    if (dialog->text == REDDO2D_NONE)
    {
        return (CompositorRect){0, 0, 0, 0};
    }
    const Reddo2dRule *const rule = &lay->world->game->rules[dialog->text];
    const embed_i32 margin = DIALOG_MARGIN * lay->scale;
    const embed_i32 pad = DIALOG_INSIDE * lay->scale;
    const embed_i32 inner = lay->view.width - (2 * (margin + pad));
    const unsigned int first = lay->scene->text_first[dialog->text];
    dialog_text_laid(lay, rule->action.name, first, REDDO2D_FIXED((inner > 1) ? inner : 1));
    // the lines that the view has room for, and those that go up out of a text that is longer
    const embed_i32 fits = (lay->view.height - (2 * (margin + pad))) / lay->line;
    const unsigned int most = (fits > 1) ? (unsigned int)fits : 1u;
    const unsigned int least = (most < DIALOG_LINES) ? most : DIALOG_LINES;
    const unsigned int rows = (lay->lines < least) ? least : ((lay->lines > most) ? most : lay->lines);
    unsigned int reached = 0u;
    for (unsigned int at = 0u; at < lay->glyphs; at += 1u)
    {
        reached = (lay->glyph[at].mark < dialog->shown) ? lay->glyph[at].line : reached;
    }
    const unsigned int top = (reached >= rows) ? ((reached + 1u) - rows) : 0u;
    // the rows are as many as the view holds
    const embed_i32 height = ((embed_i32)rows * lay->line) + (2 * pad);
    const embed_i32 place = rule->action.box[0];
    const embed_i32 y = (place == REDDO2D_DIALOG_BOTTOM) ? (lay->view.y + lay->view.height - margin - height)
                        : (place == REDDO2D_DIALOG_TOP)  ? (lay->view.y + margin)
                                                         : (lay->view.y + ((lay->view.height - height) / 2));
    const CompositorRect box = {lay->view.x + margin, y, lay->view.width - (2 * margin), height};
    if (rule->action.box[1] == REDDO2D_DIALOG_WINDOW)
    {
        dialog_window_put(lay, box);
    }
    if (rule->action.box[1] == REDDO2D_DIALOG_DIM)
    {
        dialog_pane_put(lay, (CompositorRect){lay->view.x, box.y, lay->view.width, box.height}, DIALOG_DIM);
    }
    dialog_glyphs_put(lay, box.x + pad, box.y + pad, dialog->shown, top);
    const int waits = (dialog->held != 0u) || ((dialog->whole != 0u) && (dialog->follows == 0u));
    if (waits && (((dialog->age / DIALOG_BLINK) % 2u) == 0u))
    {
        const embed_i32 side = 3 * lay->scale;
        dialog_pane_put(lay, (CompositorRect){box.x + box.width - pad - side, box.y + box.height - pad, side, side},
                        DIALOG_EDGE);
    }
    if (rule->key[0] != '\0')
    {
        dialog_text_laid(lay, rule->key, first + lay->scene->text_count[dialog->text], 0);
        const embed_i32 high = lay->line + (4 * lay->scale);
        const embed_i32 up =
            (place == REDDO2D_DIALOG_TOP) ? (box.y + box.height - lay->scale) : (box.y - high + lay->scale);
        const CompositorRect name = {box.x + pad, up, dialog_pixels(lay->widest) + (2 * pad), high};
        if (rule->action.box[1] == REDDO2D_DIALOG_WINDOW)
        {
            dialog_window_put(lay, name);
        }
        if (rule->action.box[1] == REDDO2D_DIALOG_DIM)
        {
            dialog_pane_put(lay, name, DIALOG_DIM);
        }
        dialog_glyphs_put(lay, name.x + pad, name.y + (2 * lay->scale), REDDO2D_NONE, 0u);
    }
    return box;
}

// The box of `width` by `height` beside the window `said` of the text, at the side `side`. It stands over a window at
// the foot of the view, and under another one. With no text it is in the middle of the view
static CompositorRect dialog_beside(const DialogLay *lay, CompositorRect said, embed_i32 width, embed_i32 height,
                                    embed_i32 side)
{
    const embed_i32 margin = DIALOG_MARGIN * lay->scale;
    const int alone = said.width == 0;
    const int under = said.y < (lay->view.y + (lay->view.height / 2));
    const embed_i32 left = lay->view.x + margin;
    const embed_i32 middle = lay->view.x + ((lay->view.width - width) / 2);
    const embed_i32 right = lay->view.x + lay->view.width - margin - width;
    const embed_i32 y = alone   ? (lay->view.y + ((lay->view.height - height) / 2))
                        : under ? (said.y + said.height + (2 * lay->scale))
                                : (said.y - height - (2 * lay->scale));
    const embed_i32 x = (side == REDDO2D_DIALOG_MIDDLE) ? middle : ((side == REDDO2D_DIALOG_TOP) ? left : right);
    return (CompositorRect){x, y, width, height};
}

// The choices of the menu of the dialog beside the window `said` of the text, each on a line. The one that is on has a
// ground of its own
static void dialog_asks(DialogLay *lay, CompositorRect said)
{
    const Reddo2dDialog *const dialog = &lay->world->dialog;
    const Reddo2dGame *const game = lay->world->game;
    const Reddo2dRule *const menu = &game->rules[dialog->menu];
    const unsigned int first = dialog->menu - menu->detail;
    const embed_i32 pad = DIALOG_INSIDE * lay->scale;
    embed_i32 widest = 0;
    for (unsigned int step = menu->jump; step != REDDO2D_NONE; step = game->rules[first + step].action.object)
    {
        const unsigned int rule = first + step;
        const int choice = game->rules[rule].flow == REDDO2D_FLOW_CHOICE;
        dialog_text_laid(lay, choice ? game->rules[rule].action.name : "", lay->scene->text_first[rule], 0);
        widest = (lay->widest > widest) ? lay->widest : widest;
    }
    // the choices of a menu are as many as its lines
    const embed_i32 height = ((embed_i32)dialog->choices * lay->line) + (2 * pad);
    const CompositorRect box = dialog_beside(lay, said, dialog_pixels(widest) + (2 * pad), height, menu->action.box[0]);
    dialog_window_put(lay, box);
    embed_i32 y = box.y + pad;
    unsigned int at = 0u;
    for (unsigned int step = menu->jump; step != REDDO2D_NONE; step = game->rules[first + step].action.object)
    {
        const unsigned int rule = first + step;
        if (game->rules[rule].flow != REDDO2D_FLOW_CHOICE)
        {
            continue;
        }
        if (at == dialog->chosen)
        {
            const embed_i32 edge = 2 * lay->scale;
            dialog_pane_put(lay, (CompositorRect){box.x + edge, y, box.width - (2 * edge), lay->line}, DIALOG_CHOSEN);
        }
        dialog_text_laid(lay, game->rules[rule].action.name, lay->scene->text_first[rule], 0);
        dialog_glyphs_put(lay, box.x + pad, y, REDDO2D_NONE, 0u);
        y += lay->line;
        at += 1u;
    }
}

// the digits of the number of the dialog beside the window `said` of the text, with a ground under the one that moves
static void dialog_counts(DialogLay *lay, CompositorRect said)
{
    const Reddo2dDialog *const dialog = &lay->world->dialog;
    // the digits are from 1 to REDDO2D_DIALOG_DIGITS
    const unsigned int digits = (unsigned int)lay->world->game->rules[dialog->input].action.box[0];
    const embed_i32 pad = DIALOG_INSIDE * lay->scale;
    const embed_i32 cell = dialog_pixels(lay->scene->figure_advance[0]) + (4 * lay->scale);
    const CompositorRect box =
        dialog_beside(lay, said, ((embed_i32)digits * cell) + (2 * pad), lay->line + (2 * pad), REDDO2D_DIALOG_MIDDLE);
    dialog_window_put(lay, box);
    embed_u32 rest = dialog->value;
    lay->glyphs = 0u;
    lay->lines = 1u;
    for (unsigned int at = digits; at > 0u; at -= 1u)
    {
        const embed_i32 left = ((embed_i32)(at - 1u) * cell) + (2 * lay->scale);
        (void)dialog_glyph_put(lay, lay->scene->figure_entry[rest % 10u], REDDO2D_FIXED(left), REDDO2D_TEXT_COLOR, 0u);
        rest /= 10u;
    }
    const embed_i32 chosen = (embed_i32)dialog->chosen * cell;
    dialog_pane_put(lay, (CompositorRect){box.x + pad + chosen, box.y + pad, cell, lay->line}, DIALOG_CHOSEN);
    dialog_glyphs_put(lay, box.x + pad, box.y + pad, REDDO2D_NONE, 0u);
}

unsigned int scene_dialog_laid(const Reddo2dSceneCfg *args)
{
    const Reddo2dWorld *const world = args->world_read;
    DialogLay lay = {.scene = args->scene,
                     .world = world,
                     .compositor = args->compositor,
                     // a whole scale of a window is far inside an int
                     .scale = (embed_i32)args->scale,
                     .view = args->clip,
                     // a line is a quarter higher than the size of the font
                     .line = (embed_i32)((world->game->font_size * args->scale * 5u) / 4u)};
    if (world->game->font_line == 0u)
    {
        return 0u;
    }
    const CompositorRect said = dialog_says(&lay);
    if (world->dialog.menu != REDDO2D_NONE)
    {
        dialog_asks(&lay, said);
    }
    if (world->dialog.input != REDDO2D_NONE)
    {
        dialog_counts(&lay, said);
    }
    return lay.refused;
}
