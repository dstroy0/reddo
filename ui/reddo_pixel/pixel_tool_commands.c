// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_tool_commands.c: the commands of the tools, their options, the grid, the slices, and the menu View. The command
// use-tool draws a stroke of the active tool through the pixels of its words, as the pointer does
#include "pixel_command.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "text/messages/messages.h"

// the most points of a stroke that a command draws
#define USE_MOST 512u

static int tool_chosen(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    studio->tool_before = (studio->tool != args->what) ? studio->tool : studio->tool_before;
    studio->tool = args->what;
    return 1;
}

// the points of the words through the active tool, with the button of `what`. A press goes to the first point, and the
// release to the last one. A tool of many clicks takes a click at each point
static int used(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    int point[2u * USE_MOST];
    const unsigned int count = args->count / 2u;
    for (unsigned int at = 0u; (at < args->count) && (at < (2u * USE_MOST)); at += 1u)
    {
        point[at] = pixel_word_number(args, at, 0);
    }
    if (!pixel_words_good(args) || ((args->count % 2u) != 0u) || (count == 0u) || (count > USE_MOST))
    {
        return studio_refused(studio, STUDIO_SAY_WORDS, args->name);
    }
    const unsigned int button = args->what;
    if (studio->tool > STUDIO_WAND)
    {
        const int free_tool = (studio->tool == STUDIO_EYEDROPPER) || (studio->tool == STUDIO_SLICE);
        if (!free_tool && !studio_paintable(studio))
        {
            return 0;
        }
    }
    const int clicks = (studio->tool == STUDIO_POLYGON) || (studio->tool == STUDIO_LASSO_POLYGON);
    studio_pressed(studio, button, point[0], point[1], 0u);
    for (unsigned int at = 1u; at < count; at += 1u)
    {
        if (clicks)
        {
            studio_released(studio, point[2u * (at - 1u)], point[(2u * (at - 1u)) + 1u], 0u);
            studio_pressed(studio, button, point[2u * at], point[(2u * at) + 1u], 0u);
        }
        else
        {
            studio_moved(studio, point[2u * at], point[(2u * at) + 1u], 0u);
        }
    }
    studio_released(studio, point[2u * (count - 1u)], point[(2u * (count - 1u)) + 1u], 0u);
    studio_stroke_ended(studio);
    return 1;
}

// ---- the options of the active tool ----

#define OPTION_SIZE 0u
#define OPTION_ANGLE 1u
#define OPTION_OPACITY 2u
#define OPTION_TOLERANCE 3u
#define OPTION_RADIUS 4u
#define OPTION_SPRAY_WIDTH 5u
#define OPTION_SPRAY_SPEED 6u
#define OPTION_STABILIZER 7u
#define OPTION_LARGER 8u
#define OPTION_SMALLER 9u

// the field of the option `what`, EMBED_NULL for the angle, which has a sign
static unsigned int *option_number(StudioOptions *option, unsigned int what)
{
    unsigned int *const field[] = {&option->brush.size,  EMBED_NULL,         &option->opacity,
                                   &option->tolerance,   &option->radius,    &option->spray_width,
                                   &option->spray_speed, &option->stabilizer};
    return field[what];
}

static int numbered(const PixelCommandCfg *args)
{
    static const int s_most[] = {(int)PIXEL_BRUSH_MOST, 180, 255, 255, 1024, 256, 100, 64, 0, 0};
    StudioOptions *const option = &args->studio->option[args->studio->tool];
    if (args->what >= OPTION_LARGER)
    {
        const unsigned int size = option->brush.size;
        option->brush.size = (args->what == OPTION_LARGER) ? ((size < PIXEL_BRUSH_MOST) ? (size + 1u) : size)
                                                           : ((size > 1u) ? (size - 1u) : size);
        return 1;
    }
    const int number = pixel_word_number(args, 0u, 0);
    const int least = (args->what == OPTION_ANGLE) ? -180 : ((args->what == OPTION_SIZE) ? 1 : 0);
    if (!pixel_words_good(args) || (number < least) || (number > s_most[args->what]))
    {
        return studio_refused(args->studio, STUDIO_SAY_NUMBER, args->words[0]);
    }
    if (args->what == OPTION_ANGLE)
    {
        option->brush.angle = number;
        return 1;
    }
    unsigned int *const field = option_number(option, args->what);
    // the bounds above leave no number below 0
    *field = (unsigned int)number;
    return 1;
}

// each option that is one of a few: the field, and its value in the low 8 bits
#define CHOICE_BRUSH 0u
#define CHOICE_INK 256u
#define CHOICE_GRADIENT 512u
#define CHOICE_DITHER 768u
#define CHOICE_SELECT 1024u
#define TOGGLE_PERFECT 1280u
#define TOGGLE_CONTIGUOUS 1281u
#define TOGGLE_DIAGONAL 1282u
#define TOGGLE_STOP 1283u
#define TOGGLE_REFER 1284u
#define TOGGLE_SAMPLE 1285u
#define TOGGLE_PATTERN 1286u

static unsigned int *option_field(StudioOptions *option, unsigned int what)
{
    unsigned int *const choice[] = {&option->brush.type, &option->ink, &option->gradient, &option->dither,
                                    &option->select_how};
    unsigned int *const toggle[] = {&option->pixel_perfect, &option->contiguous, &option->diagonal,
                                    &option->stop_grid,     &option->refer_all,  &option->sample_all,
                                    &option->brush.pattern};
    return (what < TOGGLE_PERFECT) ? choice[what >> 8u] : toggle[what & 255u];
}

static int chosen(const PixelCommandCfg *args)
{
    unsigned int *const field = option_field(&args->studio->option[args->studio->tool], args->what);
    *field = (args->what < TOGGLE_PERFECT) ? (args->what & 255u) : ((*field == 0u) ? 1u : 0u);
    return 1;
}

#define TEXT_FACE 0u
#define TEXT_BOLD 256u
#define TEXT_ITALIC 257u
#define TEXT_SMOOTH 258u

// the size of a text at most
#define TEXT_SIZE_MOST 512

static int text_sized(const PixelCommandCfg *args)
{
    const int size = pixel_word_number(args, 0u, 0);
    if (!pixel_words_good(args) || (size < 1) || (size > TEXT_SIZE_MOST))
    {
        return studio_refused(args->studio, STUDIO_SAY_NUMBER, args->words[0]);
    }
    args->studio->text.size = (unsigned int)size;
    return 1;
}

static unsigned int *text_toggle(StudioText *text, unsigned int what)
{
    return (what == TEXT_BOLD) ? &text->bold : ((what == TEXT_ITALIC) ? &text->italic : &text->smooth);
}

static int text_chosen(const PixelCommandCfg *args)
{
    StudioText *const text = &args->studio->text;
    if (args->what < TEXT_BOLD)
    {
        text->face = args->what;
        return 1;
    }
    unsigned int *const field = text_toggle(text, args->what);
    *field = (*field == 0u) ? 1u : 0u;
    return 1;
}

static int text_font(const PixelCommandCfg *args)
{
    StudioText *const text = &args->studio->text;
    pixel_name_put(text->font, STUDIO_PATH, args->words[0]);
    text->face = STUDIO_FACE_FILE;
    return 1;
}

// a text at x, y, or at the selection, or at the left top of the sprite
static int text_inserted(const PixelCommandCfg *args)
{
    const PixelSprite *const sprite = studio_sprite(args->studio);
    const Rect box = (sprite->mask != EMBED_NULL) ? pixel_select_box(sprite) : (Rect){0, 0, 0, 0};
    const int x = pixel_word_number(args, 1u, box.x);
    const int y = pixel_word_number(args, 2u, box.y);
    return pixel_words_good(args) && studio_text_put(args->studio, args->words[0], x, y);
}

// the selected pixels, or the picture of the cel, as the brush of the active tool
static int brush_made(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    const StudioDoc *const doc = studio_doc(studio);
    const PixelSprite *const sprite = studio_sprite(studio);
    if (!studio_paintable(studio))
    {
        return 0;
    }
    PixelImage *const canvas = pixel_cel_canvas(sprite, doc->layer, doc->frame);
    if (canvas == EMBED_NULL)
    {
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    const Rect box =
        (sprite->mask != EMBED_NULL) ? pixel_select_box(sprite) : pixel_image_bounds(canvas, pixel_clear_word(sprite));
    PixelImage *const image = (box.width != 0) ? pixel_image_part(canvas, box, pixel_clear_word(sprite)) : EMBED_NULL;
    pixel_image_free(canvas);
    if (image == EMBED_NULL)
    {
        return studio_refused(studio, STUDIO_SAY_CEL_EMPTY, EMBED_NULL);
    }
    // a brush of pixels draws with the pencil
    studio->tool = STUDIO_PENCIL;
    return pixel_brush_imaged(&studio->option[STUDIO_PENCIL].brush, sprite, image) ||
           studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
}

// ---- the symmetry, the tiles and the grid ----

static int mirrored(const PixelCommandCfg *args)
{
    StudioDoc *const doc = studio_doc(args->studio);
    doc->symmetry ^= args->what;
    return 1;
}

static int wrapped(const PixelCommandCfg *args)
{
    studio_doc(args->studio)->tiled = args->what;
    return 1;
}

static int tiled(const PixelCommandCfg *args)
{
    studio_doc(args->studio)->tile_how = args->what;
    return 1;
}

static int tiles_drawn(const PixelCommandCfg *args)
{
    StudioDoc *const doc = studio_doc(args->studio);
    doc->tile_edit = (doc->tile_edit == 0u) ? 1u : 0u;
    return 1;
}

static int tile_chosen(const PixelCommandCfg *args)
{
    const int tile = pixel_word_number(args, 0u, 0);
    if (!pixel_words_good(args) || (tile < 0))
    {
        return studio_refused(args->studio, STUDIO_SAY_NUMBER, args->words[0]);
    }
    studio_doc(args->studio)->tile = (embed_u32)tile;
    return 1;
}

#define FACE_X 0u
#define FACE_Y 1u
#define FACE_DIAGONAL 2u
#define FACE_ROTATE 3u

// the image with its pixels at the places that the command FACE_* `face` gives them, or EMBED_NULL
static PixelImage *image_faced(PixelImage *image, unsigned int face)
{
    const int crosses = (face == FACE_DIAGONAL) || (face == FACE_ROTATE);
    PixelImage *const turned = crosses ? pixel_image_turned(image, 1u) : pixel_image_held(image);
    PixelImage *const made = ((turned != EMBED_NULL) && (face != FACE_ROTATE))
                                 ? pixel_image_flipped(turned, face != FACE_Y, face == FACE_Y)
                                 : pixel_image_held(turned);
    pixel_image_free(turned);
    return made;
}

// the tile that the tools put, or the picture of the brush where they put pixels, flipped or turned by a quarter
static int faced(const PixelCommandCfg *args)
{
    Studio *const studio = args->studio;
    StudioDoc *const doc = studio_doc(studio);
    const int crosses = (args->what == FACE_DIAGONAL) || (args->what == FACE_ROTATE);
    if (doc->tile_edit != 0u)
    {
        // the flips of the sides come after the diagonal one, and one more diagonal flip changes them for each other
        const embed_u32 tile = doc->tile;
        const embed_u32 sides =
            (((tile & PIXEL_TILE_X) != 0u) ? PIXEL_TILE_Y : 0u) | (((tile & PIXEL_TILE_Y) != 0u) ? PIXEL_TILE_X : 0u);
        const embed_u32 crossed = crosses ? (((tile & ~(PIXEL_TILE_X | PIXEL_TILE_Y)) ^ PIXEL_TILE_D) | sides) : tile;
        doc->tile =
            crossed ^ ((args->what == FACE_Y) ? PIXEL_TILE_Y : ((args->what != FACE_DIAGONAL) ? PIXEL_TILE_X : 0u));
        return 1;
    }
    PixelBrush *const brush = &studio->option[studio->tool].brush;
    if (brush->image == EMBED_NULL)
    {
        return studio_refused(studio, STUDIO_SAY_BRUSH_NONE, EMBED_NULL);
    }
    PixelBrush made = *brush;
    made.image = image_faced(brush->image, args->what);
    made.colors = image_faced(brush->colors, args->what);
    if ((made.image == EMBED_NULL) || (made.colors == EMBED_NULL))
    {
        pixel_brush_free(&made);
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    pixel_brush_free(brush);
    *brush = made;
    return 1;
}

static int gridded(const PixelCommandCfg *args)
{
    const Rect grid = {pixel_word_number(args, 0u, 0), pixel_word_number(args, 1u, 0), pixel_word_number(args, 2u, 16),
                       pixel_word_number(args, 3u, 16)};
    if (!pixel_words_good(args) || (grid.width < 1) || (grid.height < 1))
    {
        return studio_refused(args->studio, STUDIO_SAY_WORDS, args->name);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    sprite->grid = grid;
    return 1;
}

// ---- the slices ----

static int slice_made(const PixelCommandCfg *args)
{
    const Rect box = {pixel_word_number(args, 0u, 0), pixel_word_number(args, 1u, 0), pixel_word_number(args, 2u, 0),
                      pixel_word_number(args, 3u, 0)};
    if (!pixel_words_good(args) || (box.width < 1) || (box.height < 1))
    {
        return studio_refused(args->studio, STUDIO_SAY_WORDS, args->name);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    PixelSlice slice = {.box = box, .note = {.color = args->studio->fore}};
    VerbaLinea line = mmgr_line_over(slice.name, PIXEL_NAME);
    if (args->count > 4u)
    {
        mmgr_line_put(&line, args->words[4]);
    }
    else
    {
        command_line_message_put(&(MessageCfg){.id = "studio.name.slice",
                                               .out = &line,
                                               .number_names = (const char *const[]){"number"},
                                               .numbers = (const unsigned long long[]){sprite->slices + 1ULL},
                                               .number_count = 1u});
    }
    (void)mmgr_line_finish(&line);
    return pixel_slice_added(sprite, sprite->slices, &slice);
}

static int slice_deleted(const PixelCommandCfg *args)
{
    const PixelSprite *const before = studio_sprite(args->studio);
    unsigned int at = 0u;
    while ((at < before->slices) && !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = pixel_slice(before, at).name,
                                                .other = args->words[0], .cap = PIXEL_NAME))
    {
        at += 1u;
    }
    if (at == before->slices)
    {
        return studio_refused(args->studio, STUDIO_SAY_SLICE_UNKNOWN, args->words[0]);
    }
    PixelSprite *const sprite = pixel_command_edit(args);
    if (sprite == EMBED_NULL)
    {
        return 0;
    }
    pixel_slice_removed(sprite, at);
    return 1;
}

#define KEEPS PIXEL_COMMAND_KEEPS
#define FREE (PIXEL_COMMAND_FREE | PIXEL_COMMAND_KEEPS)

// the tools come first, in the order of STUDIO_MARQUEE to STUDIO_TEXT
static const PixelCommand s_tools[] = {
    {"rectangular-marquee", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_MARQUEE},
    {"elliptical-marquee", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_MARQUEE_ELLIPSE},
    {"lasso", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_LASSO},
    {"polygonal-lasso", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_LASSO_POLYGON},
    {"magic-wand", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_WAND},
    {"pencil", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_PENCIL},
    {"spray", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_SPRAY},
    {"eraser", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_ERASER},
    {"eyedropper", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_EYEDROPPER},
    {"zoom", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_ZOOM},
    {"hand", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_HAND},
    {"move", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_MOVE},
    {"slice", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_SLICE},
    {"paint-bucket", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_BUCKET},
    {"gradient", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_GRADIENT},
    {"line", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_LINE},
    {"curve", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_CURVE},
    {"rectangle", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_RECTANGLE},
    {"filled-rectangle", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_RECTANGLE_FILLED},
    {"ellipse", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_ELLIPSE},
    {"filled-ellipse", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_ELLIPSE_FILLED},
    {"contour", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_CONTOUR},
    {"polygon", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_POLYGON},
    {"blur", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_BLUR},
    {"jumble", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_JUMBLE},
    {"text", 0u, PIXEL_COMMAND_FREE, tool_chosen, STUDIO_TEXT},
    {"use-tool", 2u, 0u, used, 0u},
    {"use-tool-right", 2u, 0u, used, 2u},
    {"brush-size", 1u, FREE, numbered, OPTION_SIZE},
    {"brush-larger", 0u, FREE, numbered, OPTION_LARGER},
    {"brush-smaller", 0u, FREE, numbered, OPTION_SMALLER},
    {"brush-angle", 1u, FREE, numbered, OPTION_ANGLE},
    {"brush-circle", 0u, FREE, chosen, CHOICE_BRUSH + PIXEL_BRUSH_CIRCLE},
    {"brush-square", 0u, FREE, chosen, CHOICE_BRUSH + PIXEL_BRUSH_SQUARE},
    {"brush-line", 0u, FREE, chosen, CHOICE_BRUSH + PIXEL_BRUSH_LINE},
    {"brush-pattern", 0u, FREE, chosen, TOGGLE_PATTERN},
    {"new-brush", 0u, 0u, brush_made, 0u},
    {"insert-text", 1u, PIXEL_COMMAND_TEXT, text_inserted, 0u},
    {"text-size", 1u, FREE, text_sized, 0u},
    {"text-sans", 0u, FREE, text_chosen, TEXT_FACE + STUDIO_FACE_SANS},
    {"text-monospace", 0u, FREE, text_chosen, TEXT_FACE + STUDIO_FACE_MONO},
    {"text-font", 1u, FREE | PIXEL_COMMAND_TEXT, text_font, STUDIO_FACE_FILE},
    {"toggle-text-bold", 0u, FREE, text_chosen, TEXT_BOLD},
    {"toggle-text-italic", 0u, FREE, text_chosen, TEXT_ITALIC},
    {"toggle-text-smooth", 0u, FREE, text_chosen, TEXT_SMOOTH},
    {"tool-opacity", 1u, FREE, numbered, OPTION_OPACITY},
    {"tool-tolerance", 1u, FREE, numbered, OPTION_TOLERANCE},
    {"corner-radius", 1u, FREE, numbered, OPTION_RADIUS},
    {"spray-width", 1u, FREE, numbered, OPTION_SPRAY_WIDTH},
    {"spray-speed", 1u, FREE, numbered, OPTION_SPRAY_SPEED},
    {"stabilizer", 1u, FREE, numbered, OPTION_STABILIZER},
    {"ink-simple", 0u, FREE, chosen, CHOICE_INK + PIXEL_INK_SIMPLE},
    {"ink-alpha-compositing", 0u, FREE, chosen, CHOICE_INK + PIXEL_INK_ALPHA},
    {"ink-copy-color-alpha", 0u, FREE, chosen, CHOICE_INK + PIXEL_INK_COPY},
    {"ink-lock-alpha", 0u, FREE, chosen, CHOICE_INK + PIXEL_INK_LOCK},
    {"ink-shading", 0u, FREE, chosen, CHOICE_INK + PIXEL_INK_SHADE},
    {"gradient-linear", 0u, FREE, chosen, CHOICE_GRADIENT + PIXEL_GRADIENT_LINEAR},
    {"gradient-radial", 0u, FREE, chosen, CHOICE_GRADIENT + PIXEL_GRADIENT_RADIAL},
    {"dither-none", 0u, FREE, chosen, CHOICE_DITHER + PIXEL_DITHER_NONE},
    {"dither-bayer-2", 0u, FREE, chosen, CHOICE_DITHER + PIXEL_DITHER_BAYER2},
    {"dither-bayer-4", 0u, FREE, chosen, CHOICE_DITHER + PIXEL_DITHER_BAYER4},
    {"dither-bayer-8", 0u, FREE, chosen, CHOICE_DITHER + PIXEL_DITHER_BAYER8},
    {"selection-replace", 0u, FREE, chosen, CHOICE_SELECT + PIXEL_SELECT_REPLACE},
    {"selection-add", 0u, FREE, chosen, CHOICE_SELECT + PIXEL_SELECT_ADD},
    {"selection-subtract", 0u, FREE, chosen, CHOICE_SELECT + PIXEL_SELECT_SUBTRACT},
    {"selection-intersect", 0u, FREE, chosen, CHOICE_SELECT + PIXEL_SELECT_MEET},
    {"toggle-pixel-perfect", 0u, FREE, chosen, TOGGLE_PERFECT},
    {"toggle-contiguous", 0u, FREE, chosen, TOGGLE_CONTIGUOUS},
    {"toggle-diagonal", 0u, FREE, chosen, TOGGLE_DIAGONAL},
    {"toggle-stop-at-grid", 0u, FREE, chosen, TOGGLE_STOP},
    {"toggle-refer-all-layers", 0u, FREE, chosen, TOGGLE_REFER},
    {"toggle-sample-all-layers", 0u, FREE, chosen, TOGGLE_SAMPLE},
    {"symmetry-horizontal", 0u, KEEPS, mirrored, PIXEL_SYMMETRY_X},
    {"symmetry-vertical", 0u, KEEPS, mirrored, PIXEL_SYMMETRY_Y},
    {"symmetry-diagonal-down", 0u, KEEPS, mirrored, PIXEL_SYMMETRY_DOWN},
    {"symmetry-diagonal-up", 0u, KEEPS, mirrored, PIXEL_SYMMETRY_UP},
    {"tileset-mode-manual", 0u, KEEPS, tiled, PIXEL_TILE_MANUAL},
    {"tileset-mode-auto", 0u, KEEPS, tiled, PIXEL_TILE_AUTO},
    {"tileset-mode-stack", 0u, KEEPS, tiled, PIXEL_TILE_STACK},
    {"toggle-tiles-mode", 0u, 0u, tiles_drawn, 0u},
    {"tile", 1u, KEEPS, tile_chosen, 0u},
    {"flip-tile-horizontal", 0u, KEEPS, faced, FACE_X},
    {"flip-tile-vertical", 0u, KEEPS, faced, FACE_Y},
    {"flip-tile-diagonal", 0u, KEEPS, faced, FACE_DIAGONAL},
    {"rotate-tile", 0u, KEEPS, faced, FACE_ROTATE},
    {"new-slice", 4u, 0u, slice_made, 0u},
    {"delete-slice", 1u, 0u, slice_deleted, 0u},
};

const PixelCommandTable g_pixel_tool_commands = PIXEL_COMMANDS(s_tools);

unsigned int pixel_tool_place(unsigned int tool)
{
    return pixel_command_place(s_tools[(tool < STUDIO_TEXT) ? tool : STUDIO_PENCIL].name);
}

// ---- the menu View ----

static int shown(const PixelCommandCfg *args)
{
    args->studio->show ^= args->what;
    return 1;
}

static const PixelCommand s_views[] = {
    {"tiled-mode-none", 0u, KEEPS, wrapped, 0u},
    {"tiled-mode-both", 0u, KEEPS, wrapped, PIXEL_TILED_X | PIXEL_TILED_Y},
    {"tiled-mode-x", 0u, KEEPS, wrapped, PIXEL_TILED_X},
    {"tiled-mode-y", 0u, KEEPS, wrapped, PIXEL_TILED_Y},
    {"grid-settings", 4u, 0u, gridded, 0u},
    {"toggle-extras", 0u, FREE, shown, STUDIO_SHOW_EXTRAS},
    {"toggle-layer-edges", 0u, FREE, shown, STUDIO_SHOW_LAYER},
    {"toggle-selection-edges", 0u, FREE, shown, STUDIO_SHOW_SELECTION},
    {"toggle-grid", 0u, FREE, shown, STUDIO_SHOW_GRID},
    {"toggle-guides", 0u, FREE, shown, STUDIO_SHOW_GUIDES},
    {"toggle-slices", 0u, FREE, shown, STUDIO_SHOW_SLICES},
    {"toggle-pixel-grid", 0u, FREE, shown, STUDIO_SHOW_PIXELS},
    {"toggle-tile-numbers", 0u, FREE, shown, STUDIO_SHOW_TILES},
    {"toggle-brush-preview", 0u, FREE, shown, STUDIO_SHOW_BRUSH},
    {"toggle-snapping", 0u, FREE, shown, STUDIO_SHOW_SNAP},
    {"toggle-onion-skin", 0u, FREE, shown, STUDIO_SHOW_ONION},
    {"toggle-timeline", 0u, FREE, shown, STUDIO_SHOW_TIMELINE},
    {"toggle-palette-editor", 0u, FREE, shown, STUDIO_SHOW_PALETTE},
    {"toggle-preview", 0u, FREE, shown, STUDIO_SHOW_PREVIEW},
    {"toggle-fullscreen-preview", 0u, FREE, shown, STUDIO_SHOW_FULL},
    {"toggle-advanced-mode", 0u, FREE, shown, STUDIO_SHOW_ADVANCED},
};

const PixelCommandTable g_pixel_view_commands = PIXEL_COMMANDS(s_views);

// the commands of a truth: its name in `checks` of the catalog is that of its command
int pixel_checked(const Studio *studio, const char *name)
{
    const PixelCommand *const command = pixel_command_at(pixel_command_place(name));
    const StudioDoc *const doc = studio_doc(studio);
    if (command == EMBED_NULL)
    {
        return 0;
    }
    if (command->run == shown)
    {
        return (studio->show & command->what) != 0u;
    }
    if (command->run == tool_chosen)
    {
        return studio->tool == command->what;
    }
    if (command->run == chosen)
    {
        // the read of the field changes nothing
        StudioOptions option = studio->option[studio->tool];
        const unsigned int value = *option_field(&option, command->what);
        return (command->what < TOGGLE_PERFECT) ? (value == (command->what & 255u)) : (value != 0u);
    }
    if ((command->run == text_chosen) || (command->run == text_font))
    {
        // the read of the field changes nothing
        StudioText text = studio->text;
        return (command->what < TEXT_BOLD) ? (text.face == command->what) : (*text_toggle(&text, command->what) != 0u);
    }
    return (doc != EMBED_NULL) && (((command->run == mirrored) && ((doc->symmetry & command->what) != 0u)) ||
                                   ((command->run == wrapped) && (doc->tiled == command->what)) ||
                                   ((command->run == tiled) && (doc->tile_how == command->what)) ||
                                   ((command->run == tiles_drawn) && (doc->tile_edit != 0u)));
}

int pixel_option_number(const Studio *studio, const char *name, int *value)
{
    const PixelCommand *const command = pixel_command_at(pixel_command_place(name));
    if ((command != EMBED_NULL) && (command->run == text_sized))
    {
        // at most TEXT_SIZE_MOST
        *value = (int)studio->text.size;
        return 1;
    }
    if ((command == EMBED_NULL) || (command->run != numbered) || (command->what > OPTION_STABILIZER))
    {
        return 0;
    }
    // the read of the field changes nothing
    StudioOptions option = studio->option[studio->tool];
    // the bounds of the options are far below the range of an int
    *value = (command->what == OPTION_ANGLE) ? option.brush.angle : (int)*option_number(&option, command->what);
    return 1;
}
